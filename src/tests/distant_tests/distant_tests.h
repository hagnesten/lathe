#pragma once

#include "tests/suite/suite.h"
#include "tests/packed_films_tests/packed_films_tests.h"

#define DISTANT_TESTS_SIZE 3000000
#define DISTANT_TESTS_READS 60
#define DISTANT_TESTS_ROUNDS 300
#define DISTANT_TESTS_FRAMES ( PACKED_FILMS_TESTS_FRAMES * DISTANT_TESTS_ROUNDS )

namespace tests {

	void distant_long_film ( stock::list < uint8_t >& out );

	void distant_files_are_read_from_any_place ( check& report );

	void distant_files_say_why_they_cannot_be_read ( check& report );

	void distant_reads_can_be_left ( check& report );

	void long_films_start_before_they_are_read ( check& report );

	void films_play_from_the_web ( check& report );

	void stills_wait_for_films_from_the_web ( check& report );

	void distant_tests ( suite& into );

}