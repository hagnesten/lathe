#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/cooking/serving/serving.h"
#include "image/picture/picture.h"
#include "sound/sources/clip/clip.h"

#define COOKING_ROUNDS 400

namespace tests {

	struct cooking_bench {

		stock::text root;
		stock::text game;
		stock::text project_file;
		content::serving_hold served;

		~cooking_bench ( );

	};

	bool cooking_make ( cooking_bench& bench, check& report );

	void cooking_stripes ( const stock::text& path );

	void cooking_tone ( const stock::text& path );

	bool cooking_picture ( const cooking_bench& bench, const char* path, image::picture& out );

	bool cooking_sound ( const cooking_bench& bench, const char* path, sound::clip& out );

	bool cooking_set ( const cooking_bench& bench, const char* path, const char* name, const char* value );

	void cooking_settings_come_from_the_file_then_its_folders ( check& report );

	void cooking_shapes_pictures_by_their_settings ( check& report );

	void cooking_shapes_sounds_by_their_settings ( check& report );

	void cooking_does_the_work_once ( check& report );

	void cooking_shares_what_was_made ( check& report );

	void cooking_makes_the_same_bytes_twice ( check& report );

	void cooking_activity_is_told ( check& report );

	void cooking_packs_hold_what_was_made ( check& report );

	void cooking_refuses_damaged_files ( check& report );

	void cooking_actions_set_files_folders_and_presets ( check& report );

	void cooking_inspector_changes_a_picked_file ( check& report );

	void cooking_tests ( suite& into );

}