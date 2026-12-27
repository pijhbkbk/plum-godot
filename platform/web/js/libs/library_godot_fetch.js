/**************************************************************************/
/*  library_godot_fetch.js                                                */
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

const GodotFetch = {
	$GodotFetch__deps: ['$IDHandler', '$GodotRuntime'],
	$GodotFetch: {

		onread: function (id, result) {
			const request_state = IDHandler.get(id);
			if (!request_state) {
				return;
			}
			if (result.value) {
				request_state.chunks.push(result.value);
			}
			request_state.reading = false;
			request_state.done = result.done;
		},

		onresponse: function (id, response) {
			const request_state = IDHandler.get(id);
			if (!request_state) {
				return;
			}
			let chunked = false;
			response.headers.forEach(function (value, header) {
				const normalized_value = value.toLowerCase().trim();
				const normalized_header = header.toLowerCase().trim();
				if (normalized_header === 'transfer-encoding' && normalized_value === 'chunked') {
					chunked = true;
				}
			});
			request_state.status = response.status;
			request_state.response = response;
			// `body` can be null per spec (for example, in cases where the request method is HEAD).
			// As of the time of writing, Chromium (127.0.6533.72) does not follow the spec but Firefox (131.0.3) does.
			// See godotengine/godot#76825 for more information.
			// See Chromium revert (of the change to follow the spec):
			// https://chromium.googlesource.com/chromium/src/+/135354b7bdb554cd03c913af7c90aceead03c4d4
			request_state.reader = response.body?.getReader();
			request_state.chunked = chunked;
		},

		onerror: function (id, request_error) {
			GodotRuntime.error(request_error);
			const request_state = IDHandler.get(id);
			if (!request_state) {
				return;
			}
			request_state.error = request_error;
		},

		create: function (method, url, headers, body) {
			const request_state = {
				request: null,
				response: null,
				reader: null,
				error: null,
				done: false,
				reading: false,
				status: 0,
				chunks: [],
			};
			const id = IDHandler.add(request_state);
			const init = {
				method: method,
				headers: headers,
				body: body,
			};
			request_state.request = fetch(url, init);
			request_state.request.then(GodotFetch.onresponse.bind(null, id)).catch(GodotFetch.onerror.bind(null, id));
			return id;
		},

		free: function (id) {
			const request_state = IDHandler.get(id);
			if (!request_state) {
				return;
			}
			IDHandler.remove(id);
			if (!request_state.request) {
				return;
			}
			// Try to abort
			request_state.request.then(function (response) {
				response.abort();
			}).catch(function (e) { /* nothing to do */ });
		},

		read: function (id) {
			const request_state = IDHandler.get(id);
			if (!request_state) {
				return;
			}
			if (request_state.reader && !request_state.reading) {
				if (request_state.done) {
					request_state.reader = null;
					return;
				}
				request_state.reading = true;
				request_state.reader.read().then(GodotFetch.onread.bind(null, id)).catch(GodotFetch.onerror.bind(null, id));
			} else if (request_state.reader == null && request_state.response.body == null) {
				// Emulate a stream closure to maintain the request lifecycle.
				request_state.reading = true;
				GodotFetch.onread(id, { value: undefined, done: true });
			}
		},
	},

	godot_js_fetch_create__proxy: 'sync',
	godot_js_fetch_create__sig: 'iiiiiii',
	godot_js_fetch_create: function (p_method, p_url, p_headers, p_headers_size, p_body, p_body_size) {
		const method = GodotRuntime.parseString(p_method);
		const url = GodotRuntime.parseString(p_url);
		const headers = GodotRuntime.parseStringArray(p_headers, p_headers_size);
		const body = p_body_size ? GodotRuntime.heapSlice(HEAP8, p_body, p_body_size) : null;
		return GodotFetch.create(method, url, headers.map(function (header_line) {
			const separator_index = header_line.indexOf(':');
			if (separator_index <= 0) {
				return [];
			}
			return [
				header_line.slice(0, separator_index).trim(),
				header_line.slice(separator_index + 1).trim(),
			];
		}).filter(function (header_pair) {
			return header_pair.length === 2;
		}), body);
	},

	godot_js_fetch_state_get__proxy: 'sync',
	godot_js_fetch_state_get__sig: 'ii',
	godot_js_fetch_state_get: function (p_id) {
		const request_state = IDHandler.get(p_id);
		if (!request_state) {
			return -1;
		}
		if (request_state.error) {
			return -1;
		}
		if (!request_state.response) {
			return 0;
		}
		// If the reader is nullish, but there is no body, and the request is not marked as done,
		// the same status should be returned as though the request is currently being read
		// so that the proper lifecycle closure can be handled in `read()`.
		if (request_state.reader || (request_state.response.body == null && !request_state.done)) {
			return 1;
		}
		if (request_state.done) {
			return 2;
		}
		return -1;
	},

	godot_js_fetch_http_status_get__proxy: 'sync',
	godot_js_fetch_http_status_get__sig: 'ii',
	godot_js_fetch_http_status_get: function (p_id) {
		const request_state = IDHandler.get(p_id);
		if (!request_state || !request_state.response) {
			return 0;
		}
		return request_state.status;
	},

	godot_js_fetch_read_headers__proxy: 'sync',
	godot_js_fetch_read_headers__sig: 'iiii',
	godot_js_fetch_read_headers: function (p_id, p_parse_cb, p_ref) {
		const request_state = IDHandler.get(p_id);
		if (!request_state || !request_state.response) {
			return 1;
		}
		const parse_headers = GodotRuntime.get_func(p_parse_cb);
		const header_lines = [];
		request_state.response.headers.forEach(function (header_value, header_name) {
			header_lines.push(`${header_name}:${header_value}`);
		});
		const header_array_ptr = GodotRuntime.allocStringArray(header_lines);
		parse_headers(header_lines.length, header_array_ptr, p_ref);
		GodotRuntime.freeStringArray(header_array_ptr, header_lines.length);
		return 0;
	},

	godot_js_fetch_read_chunk__proxy: 'sync',
	godot_js_fetch_read_chunk__sig: 'iiii',
	godot_js_fetch_read_chunk: function (p_id, p_buf, p_buf_size) {
		const request_state = IDHandler.get(p_id);
		if (!request_state || !request_state.response) {
			return 0;
		}
		let to_read = p_buf_size;
		const chunks = request_state.chunks;
		while (to_read && chunks.length) {
			const chunk = request_state.chunks[0];
			if (chunk.length > to_read) {
				GodotRuntime.heapCopy(HEAP8, chunk.slice(0, to_read), p_buf);
				chunks[0] = chunk.slice(to_read);
				to_read = 0;
			} else {
				GodotRuntime.heapCopy(HEAP8, chunk, p_buf);
				to_read -= chunk.length;
				chunks.pop();
			}
		}
		if (!chunks.length) {
			GodotFetch.read(p_id);
		}
		return p_buf_size - to_read;
	},

	godot_js_fetch_is_chunked__proxy: 'sync',
	godot_js_fetch_is_chunked__sig: 'ii',
	godot_js_fetch_is_chunked: function (p_id) {
		const request_state = IDHandler.get(p_id);
		if (!request_state || !request_state.response) {
			return -1;
		}
		return request_state.chunked ? 1 : 0;
	},

	godot_js_fetch_free__proxy: 'sync',
	godot_js_fetch_free__sig: 'vi',
	godot_js_fetch_free: function (id) {
		GodotFetch.free(id);
	},
};

autoAddDeps(GodotFetch, '$GodotFetch');
mergeInto(LibraryManager.library, GodotFetch);
