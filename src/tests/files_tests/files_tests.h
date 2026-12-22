#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"
#include "stock/containers/list/list.h"
#include "os/files/watching/watching.h"

#define FILES_PROOF_LONG 300
#define FILES_PROOF_WATCH_LIMIT 5000000000ll
#define FILES_PROOF_SETTLE 50000000ll

namespace tests {

	bool files_scratch ( check& report, stock::text& folder );

	void files_clean ( check& report, const stock::text& folder );

	stock::text files_in ( const stock::text& folder, const char* name );

	bool files_holds ( const stock::text& path, const char* wanted );

	void files_write_read_seek_and_truncate ( check& report );

	void files_read_and_write_at_offsets ( check& report );

	void whole_files_save_load_and_replace ( check& report );

	void file_facts_report_existence_kind_size_and_time ( check& report );

	void files_remove_rename_and_copy ( check& report );

	void missing_files_fail_with_not_found ( check& report );

	void files_held_without_sharing_report_busy ( check& report );

	void files_let_go_after_a_while ( void* given );

	void files_replace_waits_for_a_brief_reader ( check& report );

	void files_replace_always_moves_the_time_on ( check& report );

	void folders_where_files_are_expected_are_refused ( check& report );

	void closed_files_and_bad_requests_fail_cleanly ( check& report );

	void names_with_spaces_and_non_ascii_letters_work ( check& report );

	void paths_longer_than_260_characters_work ( check& report );

	void files_open_everything ( const stock::text& folder );

	void file_work_leaks_no_handles ( check& report );

	void folders_are_created_with_parents_and_removed ( check& report );

	void folder_listings_are_sorted_and_carry_facts ( check& report );

	void folder_walks_visit_the_whole_tree_in_order ( check& report );

	void known_places_are_found ( check& report );

	void paths_join_and_split_into_parent_name_stem_and_extension ( check& report );

	void paths_normalize_dots_and_slashes ( check& report );

	void paths_know_absolute_from_relative ( check& report );

	void paths_relative_to_a_base ( check& report );

	void maps_read_a_file_and_write_through_to_it ( check& report );

	void maps_grow_empty_files_and_fail_cleanly ( check& report );

	void files_watch_gather ( os::folder_watch& watch, stock::list < os::watch_event >& out );

	bool files_watch_one ( check& report, os::folder_watch& watch, os::watch_change change, const char* path, const char* what );

	void watches_report_created_changed_renamed_and_removed ( check& report );

	void watches_turn_a_safe_replace_into_one_change ( check& report );

	void watches_see_new_folders_and_files_deep_in_the_tree ( check& report );

	void watches_fail_cleanly_and_stay_quiet_when_nothing_changes ( check& report );

	void files_tests ( suite& into );

}