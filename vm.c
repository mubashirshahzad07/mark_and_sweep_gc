#include "vm.h"
#include "sneknew.h"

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