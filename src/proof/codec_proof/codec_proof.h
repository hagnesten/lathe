#pragma once

#include "proof/suite/suite.h"

namespace proof {

	void endian_reads_and_writes_both_orders ( check& report );

	void crc32_matches_the_published_check_values ( check& report );

	void crc32c_matches_the_rfc_3720_vectors ( check& report );

	void crc_continues_across_pieces ( check& report );

	void adler32_matches_hand_worked_sums ( check& report );

	void adler32_survives_long_runs_of_high_bytes ( check& report );

	void sha_constants_come_out_as_published ( check& report );

	void sha1_matches_the_fips_vectors ( check& report );

	void sha256_matches_the_fips_vectors ( check& report );

	void sha512_matches_the_fips_vectors ( check& report );

	void sha_digest_does_not_depend_on_piece_sizes ( check& report );

	void base64_matches_the_rfc_4648_vectors ( check& report );

	void base64_url_and_bare_forms ( check& report );

	void base64_rejects_malformed_text ( check& report );

	void base64_round_trips_every_short_length ( check& report );

	void hex_round_trips_and_rejects_bad_digits ( check& report );

	void codec_tests ( suite& into );

}