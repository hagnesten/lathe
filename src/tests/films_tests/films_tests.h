#pragma once
#include "tests/suite/suite.h"
#include "films/files/reading/reading.h"
#include "films/making/making.h"

#define FILMS_TESTS_DAMAGED 1500

namespace tests {

	struct films_bench {

		stock::text root;

		~films_bench ( );

	};

	bool films_bench_start ( films_bench& bench, check& report );

	void films_paint ( int32_t width, int32_t height, int32_t which, bool alpha, stock::list < uint8_t >& rgba );

	double films_error ( const uint8_t* a, const uint8_t* b, int64_t count );

	void films_plain ( const stock::text& path, int32_t width, int32_t height, int32_t frames, const char* colors );

	void films_colors_follow_the_standards ( check& report );

	void films_waves_come_back ( check& report );

	void films_frames_come_back ( check& report );

	void films_are_kept_in_a_file ( check& report );

	void films_are_made_of_pictures_and_sound ( check& report );

	void films_are_made_of_other_films ( check& report );

	void films_survive_damage ( check& report );

	void films_tests ( suite& into );

}