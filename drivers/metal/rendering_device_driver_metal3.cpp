/**************************************************************************/
/*  rendering_device_driver_metal3.cpp                                    */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "rendering_device_driver_metal3.h"

#include "core/config/project_settings.h"
#include "core/os/os.h"
#include "core/string/ustring.h"
#include "drivers/metal/metal_fence.h"
#include "drivers/metal/pixel_formats.h"
#include "drivers/metal/rendering_context_driver_metal.h"

namespace MTL3 {

#pragma mark - Constructor / Destructor

RenderingDeviceDriverMetal::RenderingDeviceDriverMetal(RenderingContextDriverMetal *p_context_driver) :
		::RenderingDeviceDriverMetal(p_context_driver) {
}

RenderingDeviceDriverMetal::~RenderingDeviceDriverMetal() {
	for (MDCommandBuffer *cb : command_buffers) {
		memdelete(cb);
	}
}

#pragma mark - Initialization

Error RenderingDeviceDriverMetal::_create_device() {
	Error err = ::RenderingDeviceDriverMetal::_create_device();
	ERR_FAIL_COND_V(err, err);

	device_queue = NS::TransferPtr(device->newCommandQueue());
	ERR_FAIL_NULL_V(device_queue.get(), ERR_CANT_CREATE);
	device_queue->setLabel(MTLSTR("Godot Main Command Queue"));

	return OK;
}

void RenderingDeviceDriverMetal::_resolve_sync_mode() {
	if (sync_mode == Barriers) {
		print_verbose("Metal 3: Barrier synchronization enabled.");
		base_hazard_tracking = MTL::ResourceHazardTrackingModeUntracked;
		// Apple GPUs only sample counters at stage boundaries, which is all the
		// timestamp encoders rely on.
		timestamp_queries_supported = device->supportsCounterSampling(MTL::CounterSamplingPointAtStageBoundary);
		if (timestamp_queries_supported) {
			timestamp_fence = NS::TransferPtr(device->newFence());
		}
	} else {
		print_verbose("Metal 3: Native hazard tracking enabled.");
	}
}

Error RenderingDeviceDriverMetal::initialize(uint32_t p_device_index, uint32_t p_frame_count) {
	ERR_FAIL_COND_V(is_stopped(), ERR_UNAVAILABLE);
	Error err = _initialize(p_device_index, p_frame_count);
	ERR_FAIL_COND_V(err, err);

	return OK;
}

#pragma mark - Residency

void RenderingDeviceDriverMetal::add_residency_set_to_main_queue(MTL::ResidencySet *p_set) {
}

void RenderingDeviceDriverMetal::remove_residency_set_to_main_queue(MTL::ResidencySet *p_set) {
}

#pragma mark - Fences

RDD::FenceID RenderingDeviceDriverMetal::fence_create() {
	return FenceID(memnew(Fence));
}

Error RenderingDeviceDriverMetal::fence_wait(FenceID p_fence) {
	Fence *fence = (Fence *)(p_fence.id);
	const Error result = fence->wait();
	if (result != OK) {
		stopped.store(true);
	}
	return result;
}

void RenderingDeviceDriverMetal::fence_free(FenceID p_fence) {
	Fence *fence = (Fence *)(p_fence.id);
	memdelete(fence);
}

#pragma mark - Semaphores

RDD::SemaphoreID RenderingDeviceDriverMetal::semaphore_create() {
	if (sync_mode != HazardTracking) {
		Semaphore *sem = memnew(Semaphore(NS::TransferPtr(device->newEvent())));
		return SemaphoreID(sem);
	}
	return SemaphoreID(1);
}

void RenderingDeviceDriverMetal::semaphore_free(SemaphoreID p_semaphore) {
	if (sync_mode != HazardTracking) {
		Semaphore *sem = (Semaphore *)(p_semaphore.id);
		memdelete(sem);
	}
}

#pragma mark - Command Queues

RDD::CommandQueueID RenderingDeviceDriverMetal::command_queue_create(CommandQueueFamilyID p_cmd_queue_family, bool p_identify_as_main_queue) {
	return CommandQueueID(1);
}

Error RenderingDeviceDriverMetal::_execute_and_present(CommandQueueID p_cmd_queue, VectorView<SemaphoreID> p_wait_sem, VectorView<CommandBufferID> p_cmd_buffers, VectorView<SemaphoreID> p_cmd_sem, FenceID p_cmd_fence, VectorView<SwapChainID> p_swap_chains) {
	// A swap chain may have to present its last drawable without a draw list.
	if (!p_cmd_buffers.size() && p_swap_chains.size()) {
		MDCommandBuffer presentation_commands(device_queue.get(), this);
		presentation_commands.begin();
		const CommandBufferID presentation_buffer_id(&presentation_commands);
		return _execute_and_present(p_cmd_queue, p_wait_sem, presentation_buffer_id, p_cmd_sem, p_cmd_fence, p_swap_chains);
	}

	for (uint32_t i = 0; i < p_cmd_buffers.size(); i++) {
		MDCommandBuffer *cmd = (MDCommandBuffer *)p_cmd_buffers[i].id;
		ERR_FAIL_NULL_V(cmd, ERR_INVALID_PARAMETER);
		cmd->end();
		ERR_FAIL_COND_V(cmd->has_recording_failed(), ERR_CANT_CREATE);
		if (i + 1 == p_cmd_buffers.size() && p_swap_chains.size()) {
			ERR_FAIL_NULL_V(cmd->get_present_command_buffer(), ERR_CANT_CREATE);
		}
	}

	Fence intermediate;
	Fence &fence = p_cmd_fence ? *(Fence *)p_cmd_fence.id : intermediate;
	RETURN_IF_ERROR(fence.begin());

	// Allocate both auxiliary buffers before committing any work. A missing
	// signal buffer must not leave another submission waiting for its event.
	const bool uses_explicit_barriers = sync_mode != HazardTracking;
	MTL::CommandBuffer *wait_cb = nullptr;
	MTL::CommandBuffer *signal_cb = nullptr;
	if (uses_explicit_barriers && p_wait_sem.size()) {
		wait_cb = device_queue->commandBuffer();
		ERR_FAIL_NULL_V(wait_cb, ERR_CANT_CREATE);
	}
	if (uses_explicit_barriers && p_cmd_sem.size()) {
		signal_cb = device_queue->commandBuffer();
		ERR_FAIL_NULL_V(signal_cb, ERR_CANT_CREATE);
	}

	if (wait_cb) {
#ifdef DEV_ENABLED
		wait_cb->setLabel(MTLSTR("Wait Command Buffer"));
#endif
		for (uint32_t i = 0; i < p_wait_sem.size(); i++) {
			Semaphore *sem = (Semaphore *)p_wait_sem[i].id;
			wait_cb->encodeWait(sem->event.get(), sem->value);
		}
		_track_command_buffer_completion(fence, wait_cb);
		wait_cb->commit();
	}

	for (uint32_t i = 0; i < p_cmd_buffers.size(); i++) {
		MDCommandBuffer *cmd = (MDCommandBuffer *)p_cmd_buffers[i].id;
		if (i + 1 == p_cmd_buffers.size() && p_swap_chains.size()) {
			for (uint32_t j = 0; j < p_swap_chains.size(); j++) {
				SwapChain *swap_chain = (SwapChain *)p_swap_chains[j].id;
				RenderingContextDriverMetal::Surface *surface = (RenderingContextDriverMetal::Surface *)swap_chain->surface;
				surface->present(cmd);
			}
		}

		// Native buffers are allocated lazily. An empty wrapper still needs
		// to finish its recording, but cannot acknowledge any earlier work.
		if (MTL::CommandBuffer *native_command_buffer = cmd->get_command_buffer()) {
			_track_command_buffer_completion(fence, native_command_buffer);
		}
		cmd->commit();
	}

	if (signal_cb) {
		for (uint32_t i = 0; i < p_cmd_sem.size(); i++) {
			Semaphore *sem = (Semaphore *)p_cmd_sem[i].id;
			sem->value++;
			signal_cb->encodeSignalEvent(sem->event.get(), sem->value);
		}
		_track_command_buffer_completion(fence, signal_cb);
		signal_cb->commit();
	}

	fence.seal();
	// RD gives only the last command of a split frame a fence. Resolve
	// unfenced segments here so an empty tail cannot hide their failure.
	return p_cmd_fence ? OK : intermediate.wait();
}

Error RenderingDeviceDriverMetal::command_queue_execute_and_present(CommandQueueID p_cmd_queue, VectorView<SemaphoreID> p_wait_sem, VectorView<CommandBufferID> p_cmd_buffers, VectorView<SemaphoreID> p_cmd_sem, FenceID p_cmd_fence, VectorView<SwapChainID> p_swap_chains) {
	ERR_FAIL_COND_V(is_stopped(), ERR_UNAVAILABLE);
	const Error submission_result = _execute_and_present(p_cmd_queue, p_wait_sem, p_cmd_buffers, p_cmd_sem, p_cmd_fence, p_swap_chains);
	if (submission_result != OK) {
		stopped.store(true);
		return submission_result;
	}

	if (p_swap_chains.size() > 0 && device_scope) {
		// Used as a signal that we're presenting, so this is the end of a frame.
		MTL::CaptureScope *scope = device_scope.get();
		scope->endScope();
		scope->beginScope();
	}

	return OK;
}

void RenderingDeviceDriverMetal::command_queue_free(CommandQueueID p_cmd_queue) {
}

#pragma mark - Command Pools

RDD::CommandPoolID RenderingDeviceDriverMetal::command_pool_create(CommandQueueFamilyID p_cmd_queue_family, CommandBufferType p_cmd_buffer_type) {
	DEV_ASSERT(p_cmd_buffer_type == COMMAND_BUFFER_TYPE_PRIMARY);
	// There is one queue, so the pool only records the family.
	return CommandPoolID(p_cmd_queue_family.id);
}

bool RenderingDeviceDriverMetal::command_pool_reset(CommandPoolID p_cmd_pool) {
	return true;
}

void RenderingDeviceDriverMetal::command_pool_free(CommandPoolID p_cmd_pool) {
	// Nothing to free - the device_queue is managed by SharedPtr.
}

#pragma mark - Timestamp

RDD::QueryPoolID RenderingDeviceDriverMetal::timestamp_query_pool_create(uint32_t p_query_count) {
	if (timestamp_queries_supported) {
		QueryPool *pool = QueryPool::create(device, p_query_count);
		if (pool != nullptr) {
			return QueryPoolID(pool);
		}
		WARN_PRINT_ONCE("Metal 3: The device does not expose the timestamp counter set; GPU timestamps are unavailable.");
		timestamp_queries_supported = false;
	}
	return ::RenderingDeviceDriverMetal::timestamp_query_pool_create(p_query_count);
}

void RenderingDeviceDriverMetal::timestamp_query_pool_free(QueryPoolID p_pool_id) {
	if (!timestamp_queries_supported) {
		return ::RenderingDeviceDriverMetal::timestamp_query_pool_free(p_pool_id);
	}
	QueryPool *pool = (QueryPool *)(p_pool_id.id);
	memdelete(pool);
}

void RenderingDeviceDriverMetal::timestamp_query_pool_get_results(QueryPoolID p_pool_id, uint32_t p_query_count, uint64_t *r_results) {
	if (!timestamp_queries_supported) {
		return ::RenderingDeviceDriverMetal::timestamp_query_pool_get_results(p_pool_id, p_query_count, r_results);
	}
	QueryPool *pool = (QueryPool *)(p_pool_id.id);
	pool->get_results(p_query_count, r_results);
}

uint64_t RenderingDeviceDriverMetal::timestamp_query_result_to_time(uint64_t p_result) {
	return p_result; // Already converted to nanoseconds in get_results.
}

void RenderingDeviceDriverMetal::command_timestamp_write(CommandBufferID p_cmd_buffer, QueryPoolID p_pool_id, uint32_t p_index) {
	if (!timestamp_queries_supported) {
		return ::RenderingDeviceDriverMetal::command_timestamp_write(p_cmd_buffer, p_pool_id, p_index);
	}
	MDCommandBuffer *cmd = (MDCommandBuffer *)(p_cmd_buffer.id);
	QueryPool *pool = (QueryPool *)(p_pool_id.id);
	cmd->timestamp_write(pool, p_index, timestamp_fence.get());
}

#pragma mark - Command Buffers

RDD::CommandBufferID RenderingDeviceDriverMetal::command_buffer_create(CommandPoolID p_cmd_pool) {
	// Transfer workers record concurrently and are ordered by semaphores, so they use no level fences.
	bool use_level_fences = sync_mode != HazardTracking && p_cmd_pool.id == COMMAND_QUEUE_FAMILY_GRAPHICS_BIT;
	MDLevelFences *level_fences = use_level_fences ? &main_level_fences : nullptr;
	MDCommandBuffer *obj = memnew(MDCommandBuffer(device_queue.get(), this, level_fences));
	command_buffers.push_back(obj);
	return CommandBufferID(obj);
}

} // namespace MTL3
