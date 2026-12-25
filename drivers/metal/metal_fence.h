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
		std::atomic<uint32_t> pending{ 1 };
		std::atomic<bool> failed{ false };
		std::atomic<int64_t> error_code{ 0 };
		std::atomic<Error> result{ ERR_BUSY };
		dispatch_semaphore_t ready = dispatch_semaphore_create(0);

		void complete(bool p_success, int64_t p_error_code = 0) {
			if (!p_success && !failed.exchange(true)) {
				error_code.store(p_error_code);
			}
			if (pending.fetch_sub(1) == 1) {
				// A timeout already reported to the owner cannot become success.
				Error expected = ERR_BUSY;
				result.compare_exchange_strong(expected, failed.load() ? FAILED : OK);
				dispatch_semaphore_signal(ready);
			}
		}

		~Submission() {
			dispatch_release(ready);
		}
	};

private:
	std::shared_ptr<Submission> active;
	Error last_result = OK;

public:
	MetalFence() = default;
	MetalFence(const MetalFence &) = delete;
	MetalFence &operator=(const MetalFence &) = delete;

	Error begin() {
		if (active || last_result != OK) {
			return ERR_BUSY;
		}
		active = std::make_shared<Submission>();
		return OK;
	}

	std::shared_ptr<Submission> track() {
		active->pending.fetch_add(1);
		return active;
	}

	void seal() {
		active->complete(true);
	}

	template <typename Clock = std::chrono::steady_clock>
	Error wait(uint32_t p_interval_ms = 2000) {
		if (!active) {
			return last_result;
		}

		// Budget one CPU wait for 15 diagnostic periods (30 seconds by default).
		// Queue allocation, commit and other submissions are outside this wait.
		// This is neither a GPU completion deadline nor a shutdown time limit.
		const auto interval = std::chrono::milliseconds(p_interval_ms);
		const auto deadline = Clock::now() + 15 * interval;
		while (active->result.load() == ERR_BUSY) {
			const auto now = Clock::now();
			if (now >= deadline) {
				Error expected = ERR_BUSY;
				active->result.compare_exchange_strong(expected, ERR_TIMEOUT);
				break;
			}
			const auto until = now + interval < deadline ? now + interval : deadline;
			const int64_t delay = std::chrono::duration_cast<std::chrono::nanoseconds>(until - now).count();
			if (dispatch_semaphore_wait(active->ready, dispatch_time(DISPATCH_TIME_NOW, delay)) != 0) {
#ifdef DEBUG_ENABLED
				ERR_PRINT("Still waiting for a Metal submission.");
#else
				print_verbose("Still waiting for a Metal submission.");
#endif
			}
		}

		last_result = active->result.load();
		if (last_result == FAILED) {
			ERR_PRINT(vformat("Metal command buffer failed (code %d).", active->error_code.load()));
		}
		active.reset();
		return last_result;
	}
};

} // namespace MTL3
