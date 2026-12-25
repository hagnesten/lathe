#pragma once

#include "play/saving/saving.h"
#include "tests/suite/suite.h"
#include "world/scenes/scenes.h"
#include "world/world/world.h"

namespace tests {

	bool saving_house ( check& report, world::world& game, world::scene_set& set );

	void saves_come_back_to_the_same_hash ( check& report );

	void saves_are_described_without_reading_the_world ( check& report );

	void damaged_saves_leave_the_game_alone ( check& report );

	void saves_of_another_game_are_refused ( check& report );

	void save_slots_are_names_and_not_paths ( check& report );

	void a_loaded_game_goes_on_as_it_would_have ( check& report );

	int32_t saving_kind ( world::world& game, const char* name, world::type_role role, stock::text& why );

	void saves_leave_out_marked_fields ( check& report );

	void saving_tests ( suite& into );

}