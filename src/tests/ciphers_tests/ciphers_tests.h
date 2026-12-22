#pragma once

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

	void ciphers_tests ( suite& into );

}