/**************************************************************************/
/*  default_certificates_macos.mm                                         */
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

#include "crypto_mbedtls.h"

#include "core/io/certs_compressed.gen.h"
#include "core/io/compression.h"
#include "core/os/condition_variable.h"
#import "platform/macos/os_macos.h"

#include <pthread.h>

namespace {

// One load per crypto lifetime. Only the producer touches pending. The client
// never sees that object until its parser has returned and ownership moves.
struct DefaultCertificateStore {
	enum class State {
		CLOSED,
		UNCONFIGURED,
		LOADING_FILE,
		PREPARING,
		READY,
		EMPTY,
		INVALID,
		START_FAILED,
	};

	BinaryMutex mutex;
	ConditionVariable changed;
	State state = State::CLOSED;
	uint64_t generation = 0;
	bool starting = false;
	bool joining = false;
	pthread_t worker = nullptr;
	Ref<X509CertificateMbedTLS> pending;
	Ref<X509CertificateMbedTLS> published;
#ifdef TESTS_ENABLED
	String (*provider)() = nullptr;
	bool fail_start = false;
#endif
};

using CertificateState = DefaultCertificateStore::State;
DefaultCertificateStore store;
thread_local bool is_certificate_producer = false;

CertificateState parse_certificates(const uint8_t *p_data, size_t p_size) {
	// Do not dispatch verbose/error log callbacks to scripts on a native
	// worker. As in load_from_memory(), a positive count is partial success.
	const int result = mbedtls_x509_crt_parse(store.pending->get_context(), p_data, p_size);
	return result < 0 ? CertificateState::INVALID : CertificateState::READY;
}

CertificateState parse_system_certificates() {
#ifdef TESTS_ENABLED
	String pem = store.provider ? store.provider() : OS_MacOS::read_system_ca_certificates(false);
#else
	String pem = OS_MacOS::read_system_ca_certificates(false);
#endif
	if (!pem.is_empty()) {
		CharString bytes = pem.utf8();
		// Never change sources when a nonempty system chain fails to parse.
		return parse_certificates((const uint8_t *)bytes.get_data(), bytes.size());
	}
#ifdef BUILTIN_CERTS_ENABLED
	PackedByteArray certs;
	if (certs.resize(_certs_uncompressed_size + 1) != OK) {
		return CertificateState::INVALID;
	}
	const int64_t size = Compression::decompress(certs.ptrw(), _certs_uncompressed_size, _certs_compressed, _certs_compressed_size, Compression::MODE_ZSTD);
	if (size != _certs_uncompressed_size) {
		return CertificateState::INVALID;
	}
	certs.write[_certs_uncompressed_size] = 0;
	return parse_certificates(certs.ptr(), certs.size());
#else
	return CertificateState::EMPTY;
#endif
}

void publish_certificates(uint64_t p_generation, CertificateState p_result) {
	// A fatal parser error can leave a partially populated context. Preserve
	// the empty trust set, never an unfinished chain, for this terminal state.
	if (p_result == CertificateState::INVALID) {
		mbedtls_x509_crt_free(store.pending->get_context());
		mbedtls_x509_crt_init(store.pending->get_context());
	}

	MutexLock lock(store.mutex);
	if (store.generation != p_generation || store.state == CertificateState::CLOSED) {
		return;
	}
	store.published = std::move(store.pending);
	store.state = p_result;
}

void *prepare_default_certificates(void *) {
	is_certificate_producer = true;
	@autoreleasepool {
		// The launcher sets up the private chain before pthread_create. A
		// new generation cannot start until this thread has been joined.
		const uint64_t generation = store.generation;
		publish_certificates(generation, parse_system_certificates());
	}
	is_certificate_producer = false;
	return nullptr;
}

} // namespace

void CryptoMbedTLS::initialize_default_certificates() {
	MutexLock lock(store.mutex);
	if (store.state != CertificateState::CLOSED || store.worker || store.joining || store.starting) {
		lock.temp_unlock();
		ERR_FAIL_MSG("Previous default certificate loader still active.");
	}
	++store.generation;
	store.state = CertificateState::UNCONFIGURED;
}

void CryptoMbedTLS::load_default_certificates(const String &p_path) {
	const bool use_system = p_path.is_empty();
	{
		MutexLock lock(store.mutex);
		if (store.state != CertificateState::UNCONFIGURED) {
			lock.temp_unlock();
			ERR_FAIL_MSG("Default certificates already configured or closed.");
		}
		store.starting = true;
		store.state = use_system ? CertificateState::PREPARING : CertificateState::LOADING_FILE;
	}

	// Allocate the Godot object on the configuring thread. A native thread
	// gives us an explicit start error and doesn't attach to script languages.
	is_certificate_producer = true;
	store.pending.instantiate();
	pthread_t worker = nullptr;
	bool started = false;
	if (use_system) {
#ifdef TESTS_ENABLED
		if (!store.fail_start)
#endif
		{
			started = pthread_create(&worker, nullptr, prepare_default_certificates, nullptr) == 0;
		}
	} else {
		Error err = store.pending->load(p_path);
		publish_certificates(store.generation, err == OK ? CertificateState::READY : CertificateState::INVALID);
	}
	is_certificate_producer = false;
	{
		MutexLock lock(store.mutex);
		if (started) {
			store.worker = worker;
		} else if (use_system && store.state != CertificateState::CLOSED) {
			store.state = CertificateState::START_FAILED;
		}
		store.starting = false;
		store.changed.notify_all();
	}
}

Error CryptoMbedTLS::get_default_certificates(Ref<X509CertificateMbedTLS> &r_certificates, uint64_t &r_generation) {
	Ref<X509CertificateMbedTLS> snapshot;
	{
		MutexLock lock(store.mutex);
		if (r_generation != 0 && r_generation != store.generation) {
			return ERR_UNCONFIGURED;
		}
		switch (store.state) {
			case CertificateState::PREPARING:
				r_generation = store.generation;
				return ERR_BUSY;
			case CertificateState::START_FAILED:
				return ERR_CANT_CREATE;
			case CertificateState::READY:
			case CertificateState::INVALID:
			case CertificateState::EMPTY:
				// Preserve the original empty trust set on source errors.
				// Success here only means that configuration is complete.
				// Verification policy is still selected by TLSOptions.
				snapshot = store.published;
				break;
			default:
				return ERR_UNCONFIGURED;
		}
	}
	r_certificates = std::move(snapshot);
	return OK;
}

void CryptoMbedTLS::finish_default_certificates() {
	pthread_t worker;
	{
		MutexLock lock(store.mutex);
		const uint64_t generation = store.generation;
		store.state = CertificateState::CLOSED;
		if (is_certificate_producer) {
			// A reentrant close can revoke publication but cannot join itself.
			// The owning cleanup path still has the handle.
			return;
		}
		while (store.starting || store.joining) {
			store.changed.wait(lock);
			if (generation != store.generation) {
				return;
			}
		}
		store.joining = true;
		worker = store.worker;
	}
	if (worker) {
		const int result = pthread_join(worker, nullptr);
		CRASH_COND_MSG(result != 0, "Failed to join the default certificate loader.");
	}

	// Ref destruction can reenter the engine. Release only after unlocking.
	Ref<X509CertificateMbedTLS> retired;
	Ref<X509CertificateMbedTLS> discarded;
	{
		MutexLock lock(store.mutex);
		retired = std::move(store.published);
		discarded = std::move(store.pending);
		store.worker = nullptr;
		store.joining = false;
		store.changed.notify_all();
	}
}

#ifdef TESTS_ENABLED
void CryptoMbedTLS::set_default_certificate_provider_for_testing(String (*p_provider)(), bool p_fail_start) {
	MutexLock lock(store.mutex);
	if (store.state != CertificateState::UNCONFIGURED) {
		lock.temp_unlock();
		ERR_FAIL_MSG("Test provider must be installed before configuration.");
	}
	store.provider = p_provider;
	store.fail_start = p_fail_start;
}

bool CryptoMbedTLS::is_default_certificate_store_unconfigured_for_testing() {
	MutexLock lock(store.mutex);
	return store.state == CertificateState::UNCONFIGURED;
}

void CryptoMbedTLS::reset_default_certificates_for_testing() {
	finish_default_certificates();
	initialize_default_certificates();
	set_default_certificate_provider_for_testing(nullptr);
}
#endif
