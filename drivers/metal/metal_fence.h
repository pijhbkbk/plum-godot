/**************************************************************************/
/*  metal_fence.h                                                        */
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

#pragma once

#include "core/error/error_list.h"
#include "core/error/error_macros.h"
#include "core/string/print_string.h"
#include "core/variant/variant.h"

#include <dispatch/dispatch.h>

#include <atomic>
#include <chrono>
#include <memory>

namespace MTL3 {

// One recording/waiting owner (the frame or locked transfer worker). Only the
// per-submission state is shared with Metal. A handler never borrows the fence.
class MetalFence {
public:
	struct Submission {
		// The submitter holds one count until all handlers have been registered.
		std::atomic<uint32_t> pending_completion_count{ 1 };
		std::atomic<bool> failed{ false };
		std::atomic<int64_t> error_code{ 0 };
		std::atomic<Error> result{ ERR_BUSY };
		dispatch_semaphore_t completion_signal = dispatch_semaphore_create(0);

		void complete(bool p_success, int64_t p_error_code = 0) {
			if (!p_success && !failed.exchange(true)) {
				error_code.store(p_error_code);
			}
			if (pending_completion_count.fetch_sub(1) == 1) {
				// A timeout already reported to the owner cannot become success.
				Error expected = ERR_BUSY;
				result.compare_exchange_strong(expected, failed.load() ? FAILED : OK);
				dispatch_semaphore_signal(completion_signal);
			}
		}

		~Submission() {
			dispatch_release(completion_signal);
		}
	};

private:
	std::shared_ptr<Submission> active_submission;
	Error last_result = OK;

public:
	MetalFence() = default;
	MetalFence(const MetalFence &) = delete;
	MetalFence &operator=(const MetalFence &) = delete;

	Error begin() {
		if (active_submission || last_result != OK) {
			return ERR_BUSY;
		}
		active_submission = std::make_shared<Submission>();
		return OK;
	}

	std::shared_ptr<Submission> track() {
		active_submission->pending_completion_count.fetch_add(1);
		return active_submission;
	}

	void seal() {
		active_submission->complete(true);
	}

	template <typename Clock = std::chrono::steady_clock>
	Error wait(uint32_t p_wait_interval_msec = 2000) {
		if (!active_submission) {
			return last_result;
		}

		// Budget one CPU wait for 15 diagnostic periods (30 seconds by default).
		// Queue allocation, commit and other submissions are outside this wait.
		// This is neither a GPU completion deadline nor a shutdown time limit.
		const auto interval = std::chrono::milliseconds(p_wait_interval_msec);
		const auto deadline = Clock::now() + 15 * interval;
		while (active_submission->result.load() == ERR_BUSY) {
			const auto now = Clock::now();
			if (now >= deadline) {
				Error expected = ERR_BUSY;
				active_submission->result.compare_exchange_strong(expected, ERR_TIMEOUT);
				break;
			}
			const auto next_wakeup = now + interval < deadline ? now + interval : deadline;
			const int64_t wait_nsec = std::chrono::duration_cast<std::chrono::nanoseconds>(next_wakeup - now).count();
			if (dispatch_semaphore_wait(active_submission->completion_signal, dispatch_time(DISPATCH_TIME_NOW, wait_nsec)) != 0) {
#ifdef DEBUG_ENABLED
				ERR_PRINT("Still waiting for a Metal submission.");
#else
				print_verbose("Still waiting for a Metal submission.");
#endif
			}
		}

		last_result = active_submission->result.load();
		if (last_result == FAILED) {
			ERR_PRINT(vformat("Metal command buffer failed (code %d).", active_submission->error_code.load()));
		}
		active_submission.reset();
		return last_result;
	}
};

} // namespace MTL3
