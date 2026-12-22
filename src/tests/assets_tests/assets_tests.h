#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"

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

	void content_import_action_brings_files_into_the_game ( check& report );

	void dialog_splits_picked_files ( check& report );

	bool assets_png ( const stock::text& path, int32_t width, int32_t height, uint8_t red );

	void assets_reload_in_place ( check& report );

	void assets_settle ( workshop::shell& made );

	void assets_changes_rescan_and_reload ( check& report );

	void assets_tests ( suite& into );

}