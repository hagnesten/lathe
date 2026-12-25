#pragma once

#include "tests/suite/suite.h"
#include "image/atlas/atlas.h"
#include "image/picture/picture.h"
#include "stock/strings/text/text.h"

#define ATLAS_TESTS_ROUNDS 4000

namespace tests {

	stock::text atlas_sample ( bool listed );

	void atlas_sheet ( image::picture& out );

	void atlas_reads_both_kinds_of_file ( check& report );

	void atlas_turns_and_places_what_was_packed ( check& report );

	void atlas_makes_clips_from_numbered_names ( check& report );

	void atlas_refuses_damaged_files ( check& report );

	void atlas_makes_sprites_and_ships_with_its_picture ( check& report );

	stock::text atlas_split ( int32_t page );

	void atlas_reads_sheets_of_several_pictures ( check& report );

	void atlas_tests ( suite& into );

}