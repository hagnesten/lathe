#pragma once

#include "tests/suite/suite.h"
#include "tests/films_tests/films_tests.h"
#include "films/rolling/rolling.h"
#include "graphics/canvas/canvas.h"
#include "play/screening/screening.h"

#define TILED_FILMS_TESTS_WIDTH 2048
#define TILED_FILMS_TESTS_HEIGHT 1024
#define TILED_FILMS_TESTS_SHOT 64
#define TILED_FILMS_TESTS_DAMAGED 400

namespace tests {

	struct tiled_supply {

		stock::list < uint8_t > bytes;
		int64_t read = 0;

	};

	struct tiled_shot {

		play::screening_state films;
		lathe::film cell;
		stock::text root;
		graphics::picture_sight sight;
		double u = 0.0;
		double v = 0.0;

	};

	void tiled_paint ( int32_t width, int32_t height, int32_t which, stock::list < uint8_t >& rgba );

	bool tiled_film ( const stock::text& path, int32_t width, int32_t height, int32_t frames, bool tiled, check& report );

	os::file_error tiled_supply_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got );

	bool tiled_shot_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void tiled_films_keep_every_size ( check& report );

	void tiled_films_read_only_what_is_seen ( check& report );

	void tiled_films_follow_the_view ( check& report );

	void tiled_films_survive_damage ( check& report );

	void sights_know_what_is_on_screen ( check& report );

	void tiled_films_are_drawn_in_parts ( check& report );

	void tiled_films_tests ( suite& into );

}