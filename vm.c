#include "vm.h"
#include "sneknew.h"
#include "snekobject.c"

vm_t* vm_new() {

	vm_t* vm = malloc(sizeof(*vm));
	if (vm == NULL) { return NULL; }

	vm->frames = stack_new(8);
	if (vm->frames == NULL) {
		free(vm);
		return NULL;
	}

	vm->objects = stack_new(8);
	if (vm->objects == NULL) {
		stack_free(vm->frames);
		free(vm);
		return NULL;
	}

	return vm;
}

void vm_free(vm_t *vm) {

	if (vm == NULL) { return; }

	for (int i = 0; i < vm->frames->count; i++) {
		free(vm->frames->data[i]);
	}
	stack_free(vm->frames);

	for (int i = 0; i < vm->objects->count; i++) {
		free(vm->objects->data[i]);
	}
	stack_free(vm->objects);

	free(vm);
}

void vm_frame_push(vm_t* vm, frame_t* frame) {

	if (vm == NULL || frame == NULL) { return; }
	stack_push(vm->frames, (void*) frame);
}

frame_t* vm_new_frame(vm_t* vm) {

	if (vm == NULL) { return NULL; }

	frame_t* frame = malloc(sizeof(*frame));
	if (frame == NULL) { return NULL; }

	frame->references = stack_new(8);
	if (frame->references == NULL) {
		free(frame);
		return NULL;
	}

	stack_push(vm, frame);	
	return frame;
}
	

void frame_free(frame_t* frame) {

	if (frame == NULL) { return; }

	stack_free(frame->references);
	free(frame);
}

void vm_track_object(vm_t* vm, snek_object_t* obj) {

	if (vm == NULL || obj == NULL) { return NULL; }
	stack_push(vm->objects, (void*) obj);
}

void frame_reference_object(frame_t* frame, snek_object_t* obj) {

	if (frame == NULL || obj == NULL) { return; }
	stack_push(frame->references, (void*) obj);
}

void mark(vm_t* vm) {

	if (vm == NULL) { return; }

	stack_t* frames = vm->frames;
	for (int i = 0; i < frames->count; i++) {
		
		frame_t* current_frame = (frame_t*) (frames->data[i]);
		for (int j = 0; j < current_frame->references->count; j++) {
			snek_object_t* current_reference = (snek_object_t*) (current_frame->references->data[j]);
			current_reference->is_marked = true;
		}
	}
}

void trace(vm_t* vm) {

	if (vm == NULL) { return; }

	stack_t* gray_objects = stack_new(8);
	if (gray_objects == NULL) { return; }

	for (int i = 0; i < vm->objects->count; i++) {

		snek_object_t* current_obj = (snek_object_t*) (vm->objects->data[i]);
		if (current_obj != NULL && current_obj->is_marked) {
			stack_push(gray_objects, current_obj);
		}
	}

	while (gray_objects->count > 0) {
		trace_blacken_object(gray_objects, stack_pop(gray_objects));
	}

	stack_free(gray_objects);
}

void trace_blacken_object(stack_t* gray_objects, snek_object_t* obj) {

	if (gray_objects == NULL || obj == NULL) { return; }

	switch (obj->kind) {

		case INTEGER: return;
		case FLOAT: return;
		case STRING: return;
		case VECTOR3: {
			trace_mark_object(gray_objects, obj->data.v_vector3.x);
			trace_mark_object(gray_objects, obj->data.v_vector3.y);
			trace_mark_object(gray_objects, obj->data.v_vector3.y);
			return;
		}
		case ARRAY: {
			for (int i = 0; i < obj->data.v_array.size; i++) {
				trace_mark_object(gray_objects, snek_array_get(obj, i));
			}
			return;
		}
	}
}

void trace_mark_object(stack_t* gray_objects, snek_object_t* obj) {

	if (obj == NULL || obj->is_marked) { return; }

	obj->is_marked = true;
	stack_push(gray_objects, (void*) obj);
}

void vm_collect_garbage(vm_t* vm) {

	if (vm == NULL) { return; }

	mark(vm);
	trace(vm);
	sweep(vm);
}

void sweep(vm_t* vm) {

	if (vm == NULL) { return; }

	for (int i = 0; i < vm->objects->count; i++) {

		snek_object_t* current_obj = (snek_object_t*) vm->objects->data[i];
		if (current_obj->is_marked) {
			current_obj->is_marked = false;
		} else {
			snek_object_free(current_obj);
			vm->objects->data[i] = NULL;
		}
	}

	stack_remove_nulls(vm);
}