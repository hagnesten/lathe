#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "content/turned/turned.h"

#define TURNED_TEST_COLOR 0x945067c4f9cc82caull
#define TURNED_TEST_NORMALS 0xdf132829427c8585ull
#define TURNED_TEST_DEPTH 0xefaae13ea7ca0ac2ull
#define TURNED_TEST_MATERIAL "{ \"pbrMetallicRoughness\": { \"baseColorFactor\": [ 0.8, 0.35, 0.2, 1 ], \"metallicFactor\": 0, \"roughnessFactor\": 1 } }"
#define TURNED_TEST_OTHER "{ \"pbrMetallicRoughness\": { \"baseColorFactor\": [ 0.2, 0.5, 0.9, 1 ], \"metallicFactor\": 0, \"roughnessFactor\": 1 } }"

namespace tests {

	struct turned_pictures {

		image::picture color;
		image::picture normals;
		image::picture depth;

	};

	void turned_cube ( const char* material, stock::list < uint8_t >& file );

	bool turned_write ( const stock::text& folder, const char* name, const stock::list < uint8_t >& file );

	bool turned_draw ( check& report, const stock::text& root, const content::turned_sheet& sheet, turned_pictures& out );

	uint64_t turned_hash ( const image::picture& made );

	const uint8_t* turned_pixel ( const image::picture& made, int32_t x, int32_t y );

	void turned_sheets_read_back_what_they_write ( check& report );

	void turned_palettes_parse_gather_and_hold ( check& report );

	void turned_fit_holds_every_frame_and_angle ( check& report );

	void turned_cube_gives_fixed_pixels_on_the_reference ( check& report );

	void turned_palette_is_honored_exactly ( check& report );

	void turned_changes_mark_the_sheet_stale ( check& report );

	void turned_side_files_mark_the_sheet_stale ( check& report );

	void turned_use_sets_up_a_sprite_and_flipbook ( check& report );

	void turned_view_turns_and_shows_the_sheet ( check& report );

	void turned_tests ( suite& into );

}