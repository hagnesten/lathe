#pragma once

#include "tests/suite/suite.h"
#include "workshop/project/project.h"
#include "workshop/starter/starter.h"
#include "ship/player/player.h"

namespace tests {

	void project_reads_and_resolves_paths ( check& report );

	void project_texts_are_written_and_read_back ( check& report );

	void project_refuses_mistakes ( check& report );

	void project_ships_from_the_editor ( check& report );

	void project_starter_ships_and_plays ( check& report );

	bool project_starter_open ( check& report, const workshop::starter_kit& kit, const char* test, stock::text& root, ship::player_state& played );

	double project_starter_place ( const ship::player_state& played, uint64_t key, int32_t axis );

	void project_first_person_starter_walks_and_crouches ( check& report );

	void project_third_person_starter_keeps_its_camera_clear ( check& report );

	void project_platformer_starter_jumps_higher_when_held ( check& report );

	void project_top_down_starter_stays_in_its_room ( check& report );

	void project_driving_starter_drives_and_steers ( check& report );

	void project_kits_are_found_by_name ( check& report );

	void project_hub_finds_and_remembers ( check& report );

	void project_zone_write ( stock::list < uint8_t >& out, char version, int32_t wide );

	void project_reads_time_zones ( check& report );

	void project_tests ( suite& into );

}