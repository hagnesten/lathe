#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/sha/sha.h"
#include "stock/numbers/modular/modular.h"

#define SIGNING_KEY_BITS_LEAST 1024
#define SIGNING_KNOWN_BYTES 19

namespace stock {

	enum class digest_kind : uint8_t {

		SHA256,
		SHA384,
		SHA512

	};

	struct rsa_key {

		modulus value;
		modular_number exponent;
		int32_t bits = 0;

	};

	int32_t signing_digest_size ( digest_kind kind );

	void signing_digest ( digest_kind kind, const void* data, int64_t size, uint8_t* out );

	bool signing_key ( const uint8_t* value, int32_t size, const uint8_t* exponent, int32_t exponent_size, rsa_key& out );

	bool signing_undo ( const rsa_key& key, const uint8_t* signature, int32_t size, uint8_t* out );

	bool signing_plain ( const rsa_key& key, digest_kind kind, const uint8_t* digest, const uint8_t* signature, int32_t size );

	bool signing_salted ( const rsa_key& key, digest_kind kind, const uint8_t* digest, const uint8_t* signature, int32_t size );

}