#pragma once

#include "stock/ciphers/curves/curves.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "net/web/secure/secure.h"
#include "tests/suite/suite.h"

#define SECURE_TEST_TODAY 1766361600000000000ll

namespace tests {

	struct secure_signer {

		stock::curve on;
		stock::modular_number secret;
		uint8_t open [ 65 ] = { };

		void start ( uint64_t seed );

		void sign ( const void* message, int64_t size, stock::list < uint8_t >& out );

	};

	struct secure_paper {

		const char* subject = "Test server";
		const char* issuer = "Test root";
		const char* from = "250101000000Z";
		const char* until = "270101000000Z";
		const char* name = nullptr;
		const char* only_under = nullptr;
		bool authority = false;
		int32_t below_most = -1;
		bool for_clients = false;
		bool strange = false;

	};

	struct secure_host {

		secure_signer key;
		stock::list < net::certificate > chain;
		net::secure_suite suite = net::secure_suite::CHACHA_20;
		bool asks = false;
		bool open = false;
		stock::sha256 said;
		uint8_t master [ SECRETS_BYTES ] = { };
		uint8_t next_in [ SECRETS_BYTES ] = { };
		net::traffic_secret inward;
		net::traffic_secret outward;
		stock::list < uint8_t > received;
		stock::list < uint8_t > outgoing;
		stock::list < uint8_t > plain;
		int32_t odd = 0;

		void say ( net::secure_message kind, const stock::list < uint8_t >& body );

		void greet ( const uint8_t* hello, int32_t size );

		void feed ( const uint8_t* bytes, int32_t size );

		void take ( net::record_kind kind, const uint8_t* bytes, int32_t size );

		void send ( const char* letters );

	};

	void secure_piece ( uint8_t tag, const stock::list < uint8_t >& inside, stock::list < uint8_t >& out );

	void secure_text_piece ( uint8_t tag, const char* letters, stock::list < uint8_t >& out );

	void secure_hex ( const char* hex, stock::list < uint8_t >& out );

	void secure_called ( const char* name, stock::list < uint8_t >& out );

	void secure_extra ( const char* object, bool critical, const stock::list < uint8_t >& value, stock::list < uint8_t >& out );

	void secure_extras ( const secure_paper& paper, stock::list < uint8_t >& out );

	void secure_certificate ( const secure_paper& paper, const secure_signer& holder, secure_signer& by, stock::list < net::certificate >& out );

	void secure_party ( secure_host& host, stock::list < net::certificate >& roots );

	void secure_talk ( net::secure_client& client, secure_host& host );

	net::certificate_fault secure_judged ( const secure_paper* papers, int32_t count, const char* name );

	void a_handshake_matches_the_rfc_8448_trace ( check& report );

	void a_client_and_a_server_agree_and_talk ( check& report );

	void certificates_are_refused_for_every_reason ( check& report );

	void a_changed_or_damaged_handshake_is_refused ( check& report );

	void damaged_certificates_are_read_safely ( check& report );

	void secure_tests ( suite& into );

}