#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/ciphers/curves/curves.h"
#include "stock/ciphers/signing/signing.h"
#include "stock/containers/list/list.h"
#include "stock/formats/der/der.h"
#include "stock/strings/text/text.h"

#define CERTIFICATES_CHAIN_MOST 8
#define CERTIFICATES_CHECKS_MOST 32
#define CERTIFICATES_NAMES_MOST 1024
#define CERTIFICATES_RSA_BITS_LEAST 2048
#define CERTIFICATES_USE_SIGNS_CERTIFICATES 0x04

namespace net {

	enum class certificate_key : uint8_t {

		RSA,
		P256,
		P384

	};

	enum class certificate_signature : uint8_t {

		UNKNOWN,
		RSA_PLAIN,
		RSA_SALTED,
		CURVE

	};

	enum class certificate_fault : uint8_t {

		NONE,
		DAMAGED,
		EXPIRED,
		EARLY,
		OTHER_NAME,
		OTHER_USE,
		WEAK,
		UNTRUSTED

	};

	struct certificate_range {

		int32_t at = 0;
		int32_t size = 0;

	};

	struct certificate {

		stock::list < uint8_t > bytes;
		certificate_range body;
		certificate_range issuer;
		certificate_range subject;
		certificate_range key;
		certificate_range signature;
		certificate_key key_kind = certificate_key::RSA;
		certificate_signature signed_with = certificate_signature::UNKNOWN;
		stock::digest_kind digest = stock::digest_kind::SHA256;
		int64_t from = 0;
		int64_t until = 0;
		stock::list < stock::text > names;
		stock::list < stock::text > addresses;
		stock::list < stock::text > only_under;
		stock::list < stock::text > never_under;
		bool limited = false;
		bool authority = false;
		bool strong = true;
		int32_t below_most = -1;
		uint8_t uses = 0xFF;
		bool for_servers = true;

	};

	bool certificate_read ( const uint8_t* bytes, int32_t size, certificate& out );

	bool certificate_dates ( stock::der_reader& body, certificate& out );

	bool certificate_public ( const stock::der_piece& given, certificate& out );

	bool certificate_strong ( const uint8_t* key, int32_t size );

	bool certificate_signed_how ( const stock::der_piece& given, certificate& out );

	bool certificate_extension ( const stock::der_piece& name, bool critical, const stock::der_piece& value, certificate& out );

	bool certificate_name_take ( const stock::der_piece& from, stock::list < stock::text >& out );

	bool certificate_names ( const stock::der_piece& value, certificate& out );

	bool certificate_limits ( const stock::der_piece& value, certificate& out );

	certificate_range certificate_where ( const certificate& of, const stock::der_piece& piece );

	bool certificate_same ( const certificate& a, const certificate_range& at_a, const certificate& b, const certificate_range& at_b );

	bool certificate_verify ( const certificate& by, certificate_signature how, stock::digest_kind kind, const uint8_t* message, int64_t message_size, const uint8_t* signature, int32_t size );

	bool certificate_name_fits ( const stock::text& pattern, const stock::text& name );

	bool certificate_name_under ( const stock::text& name, const stock::text& above );

	bool certificate_serves ( const certificate& of, const stock::text& name );

	bool certificate_allows ( const certificate& authority, const certificate& leaf );

	bool certificate_signs ( const certificate& authority, const certificate& below, int32_t between, int64_t now );

	bool certificate_climb ( const stock::list < certificate >& chain, const stock::list < certificate >& roots, int32_t at, int32_t depth, uint32_t used, int64_t now, int32_t& checks );

	certificate_fault certificate_chain ( const stock::list < certificate >& chain, const stock::list < certificate >& roots, const stock::text& name, int64_t now );

	const char* certificate_fault_name ( certificate_fault fault );

	void certificate_trusted ( const stock::list < certificate >& chain, stock::list < certificate >& out );

	int32_t certificate_roots ( const char* letters, int32_t size, stock::list < certificate >& out );

}