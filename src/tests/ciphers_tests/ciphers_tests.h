#pragma once

#include "stock/essentials/bits/bits.h"
#include "tests/suite/suite.h"

namespace tests {

	stock::list < uint8_t > ciphers_bytes ( const char* hex );

	stock::list < uint8_t > ciphers_run ( uint8_t from, int32_t count );

	stock::text ciphers_poly1305 ( const char* key, const char* message, int32_t first );

	stock::text ciphers_curve ( const char* secret, const char* point );

	void chacha20_matches_the_rfc_8439_vectors ( check& report );

	void poly1305_matches_the_rfc_8439_vectors ( check& report );

	void sealing_matches_the_rfc_8439_vector ( check& report );

	void sealing_refuses_any_changed_bit ( check& report );

	void deriving_matches_the_rfc_5869_vectors ( check& report );

	void curve25519_matches_the_rfc_7748_vectors ( check& report );

	void curve25519_refuses_points_of_low_order ( check& report );

	bool ciphers_curve_signed ( bool large, const char* key, const char* message, const char* r, const char* s );

	void aes_matches_the_fips_197_and_gcm_vectors ( check& report );

	void aes_counting_refuses_any_changed_bit ( check& report );

	uint64_t ciphers_remainder ( stock::uint128_t of, uint64_t by );

	void modular_numbers_agree_with_small_sums ( check& report );

	void curves_match_the_rfc_6979_signatures ( check& report );

	void curves_refuse_points_and_signatures_out_of_range ( check& report );

	void ciphers_tests ( suite& into );

}