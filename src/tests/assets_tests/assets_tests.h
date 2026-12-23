#pragma once

#include "tests/suite/suite.h"
#include "graphics/pictures/pictures.h"
#include "stock/strings/text/text.h"
#include "world/scenes/scenes.h"

namespace workshop {

	struct shell;

}

namespace tests {

	bool assets_bench ( stock::text& root, stock::text& game );

	void asset_ids_are_random_and_read_back ( check& report );

	void asset_sidecars_round_trip_and_refuse_bad_text ( check& report );

	void asset_kinds_come_from_endings ( check& report );

	void content_scan_keeps_asset_ids ( check& report );

	void content_import_copies_files_with_their_asset_files ( check& report );

	void asset_sidecars_start_once ( check& report );

	void content_import_action_brings_files_into_the_game ( check& report );

	void assets_changes_beside_a_model_reload_it ( check& report );

	void dialog_splits_picked_files ( check& report );

	void dialog_makes_a_folder_picker ( check& report );

	void querying_shortens_only_paths_inside ( check& report );

	bool assets_png ( const stock::text& path, int32_t width, int32_t height, uint8_t red );

	void assets_reload_in_place ( check& report );
	void assets_thumbnails_keep_to_a_frame_limit ( check& report );

	void assets_a_model_brings_its_files ( check& report );

	void assets_thumbnails_load_in_the_background ( check& report );

	void assets_thumbnails_come_a_few_a_frame ( check& report );

	void assets_pictures_make_room ( check& report );

	bool assets_pictures_frame ( graphics::picture_cache& cache, gpu::device on );

	int32_t assets_thumbnail_wait ( graphics::picture_cache& cache, gpu::device on, const stock::text& path );

	void assets_settle ( workshop::shell& made );

	void assets_changes_rescan_and_reload ( check& report );

	world::entity assets_sprite ( world::world& in, world::scene_set& set, uint32_t scene, const char* picture );

	void scenes_find_files_that_moved ( check& report );

	void assets_tests ( suite& into );

}