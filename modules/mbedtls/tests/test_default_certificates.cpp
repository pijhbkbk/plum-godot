/**************************************************************************/
/*  test_default_certificates.cpp                                         */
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

#if defined(TESTS_ENABLED) && defined(MACOS_ENABLED) && defined(THREADS_ENABLED)

#include "../packet_peer_mbed_dtls.h"
#include "../stream_peer_mbedtls.h"

#include "core/io/file_access.h"
#include "core/io/stream_peer_tcp.h"
#include "core/os/os.h"
#include "core/os/thread.h"
#include "tests/test_macros.h"
#include "tests/test_utils.h"

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <pthread.h>

namespace TestDefaultCertificates {

namespace {

struct CertificateGate {
	static inline CertificateGate *active = nullptr;

	std::mutex mutex;
	std::condition_variable changed;
	String pem;
	bool entered = false;
	bool released = false;
	bool timed_out = false;
	bool engine_main = false;
	bool system_main = false;
	int calls = 0;

	static String provide() {
		CertificateGate &gate = *active;
		std::unique_lock lock(gate.mutex);
		gate.calls++;
		gate.engine_main = Thread::is_main_thread();
		gate.system_main = pthread_main_np() != 0;
		gate.entered = true;
		gate.changed.notify_all();
		// A synchronous mutant must fail the test without deadlocking the suite.
		gate.timed_out = !gate.changed.wait_for(lock, std::chrono::seconds(5), [&gate] { return gate.released; });
		return gate.pem;
	}

	void release() {
		std::lock_guard lock(mutex);
		released = true;
		changed.notify_all();
	}

	CertificateGate(bool p_fail_start = false) {
		active = this;
		CryptoMbedTLS::set_default_certificate_provider_for_testing(provide, p_fail_start);
	}

	~CertificateGate() {
		release();
		CryptoMbedTLS::reset_default_certificates_for_testing();
		active = nullptr;
	}
};

} // namespace

void test_pending_connections() {
	REQUIRE(CryptoMbedTLS::is_default_certificate_store_unconfigured_for_testing());
	Ref<StreamPeerTCP> disconnected;
	disconnected.instantiate();
	StreamPeerMbedTLS tls;
	ERR_PRINT_OFF;
	CHECK(tls.connect_to_stream(disconnected, "localhost", TLSOptions::server(Ref<CryptoKey>(), Ref<X509Certificate>())) == ERR_INVALID_PARAMETER);
	CHECK(tls.connect_to_stream(disconnected, "localhost", TLSOptions::client()) == ERR_UNCONFIGURED);
	ERR_PRINT_ON;

	CertificateGate gate;
	gate.pem = FileAccess::get_file_as_string(TestUtils::get_data_path("crypto/in.crt"));
	REQUIRE_FALSE(gate.pem.is_empty());
	Crypto::load_default_certificates(String());
	{
		std::unique_lock lock(gate.mutex);
		REQUIRE(gate.changed.wait_for(lock, std::chrono::seconds(5), [&gate] { return gate.entered; }));
		CHECK_FALSE(gate.engine_main);
		CHECK_FALSE(gate.system_main);
		CHECK_FALSE(gate.timed_out);
	}

	Ref<StreamPeerBuffer> buffer;
	buffer.instantiate();
	Ref<TLSOptions> options = TLSOptions::client();
	CHECK(tls.connect_to_stream(disconnected, "localhost", options) == FAILED);
	CHECK(tls.get_status() == StreamPeerTLS::STATUS_DISCONNECTED);
	REQUIRE(tls.connect_to_stream(buffer, "localhost", options) == OK);

	// Keep the UDP peer local even if a regression starts DTLS too early.
	Ref<PacketPeerUDP> sink;
	sink.instantiate();
	Ref<PacketPeerUDP> udp;
	udp.instantiate();
	IPAddress loopback("127.0.0.1");
	REQUIRE(sink->bind(0, loopback) == OK);
	REQUIRE(udp->connect_to_host(loopback, sink->get_local_port()) == OK);
	PacketPeerMbedDTLS dtls;
	REQUIRE(dtls.connect_to_peer(udp, "localhost", options) == OK);
	options.unref();

	for (int i = 0; i < 3; i++) {
		tls.poll();
		dtls.poll();
	}
	CHECK(tls.get_status() == StreamPeerTLS::STATUS_HANDSHAKING);
	CHECK(dtls.get_status() == PacketPeerDTLS::STATUS_HANDSHAKING);
	CHECK(buffer->get_size() == 0);
	CHECK(sink->get_available_packet_count() == 0);

	Ref<X509CertificateMbedTLS> ca;
	ca.instantiate();
	REQUIRE(ca->load_from_string(gate.pem) == OK);
	Ref<StreamPeerBuffer> other;
	other.instantiate();
	StreamPeerMbedTLS explicit_tls;
	REQUIRE(explicit_tls.connect_to_stream(other, "localhost", TLSOptions::client(ca)) == OK);
	CHECK(other->get_size() > 0);
	explicit_tls.disconnect_from_stream();

	ERR_PRINT_OFF;
	CHECK(tls.connect_to_stream(disconnected, "localhost", TLSOptions::client()) == ERR_ALREADY_IN_USE);
	CHECK(tls.connect_to_stream(other, "localhost", TLSOptions::client()) == ERR_ALREADY_IN_USE);
	ERR_PRINT_ON;
	CHECK(tls.get_stream() == buffer);
	dtls.disconnect_from_peer();
	dtls.disconnect_from_peer();
	gate.release();

	const uint64_t start_usec = OS::get_singleton()->get_ticks_usec();
	while (buffer->get_size() == 0 && tls.get_status() == StreamPeerTLS::STATUS_HANDSHAKING && OS::get_singleton()->get_ticks_usec() - start_usec < 5000000) {
		tls.poll();
		OS::get_singleton()->delay_usec(1000);
	}
	CHECK(buffer->get_size() > 0);
	CHECK(dtls.get_status() == PacketPeerDTLS::STATUS_DISCONNECTED);
	CHECK(sink->get_available_packet_count() == 0);
	CHECK(dtls.connect_to_peer(udp, "localhost", TLSOptions::client()) == OK);
	dtls.disconnect_from_peer();
	tls.disconnect_from_stream();
	{
		std::lock_guard lock(gate.mutex);
		CHECK(gate.calls == 1);
		CHECK_FALSE(gate.timed_out);
	}
}

void test_scheduling_failure() {
	REQUIRE(CryptoMbedTLS::is_default_certificate_store_unconfigured_for_testing());
	CertificateGate gate(true);
	Ref<StreamPeerBuffer> buffer;
	buffer.instantiate();
	StreamPeerMbedTLS tls;
	ERR_PRINT_OFF;
	Crypto::load_default_certificates(String());
	const Error err = tls.connect_to_stream(buffer, "localhost", TLSOptions::client());
	ERR_PRINT_ON;
	CHECK(err != OK);
	CHECK(err != ERR_BUSY);
	CHECK(tls.get_status() == StreamPeerTLS::STATUS_DISCONNECTED);
	CHECK(buffer->get_size() == 0);
}

} // namespace TestDefaultCertificates

#endif // TESTS_ENABLED && MACOS_ENABLED && THREADS_ENABLED
