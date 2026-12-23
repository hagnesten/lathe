#pragma once

#include "tests/suite/suite.h"
#include "code/loader/host/host.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	struct module_mover {

		float speed = 4.0f;
		int32_t lane = 0;

	};

	struct module_made {

		int32_t count = 0;

	};

	struct module_tally {

		int32_t heard = 0;

	};

	struct module_bump {

		lathe::entity who;
		int32_t by = 1;

	};

	struct module_kin {

		lathe::entity cart;
		lathe::entity crate;
		lathe::entity above;
		lathe::entity top;
		int32_t children = 0;
		int32_t step = 0;
		double stands = 0.0;

	};

	struct module_ids {

		int32_t mover = -1;
		int32_t made = -1;
		int32_t tally = -1;
		int32_t position = -1;
		int32_t tick = -1;

	};

	extern module_ids module_known;

	extern module_kin module_relations;

	void module_relate ( lathe::context& at );

	void module_move ( lathe::query < lathe::position&, lathe::entity, const module_mover& > things, const lathe::tick& now, lathe::commands make, lathe::emit < module_made > tell );

	void module_count ( lathe::events < module_made > heard, module_tally& total );

	void module_move_glue ( lathe::context& at );

	void module_count_glue ( lathe::context& at );

	int32_t module_entry ( lathe::registry* into );

	void modules_register_types_and_systems ( check& report );

	void modules_run_systems_through_the_sdk ( check& report );

	void modules_hold_entities_beside_small_fields ( check& report );

	void modules_step_over_sprites_and_particles ( check& report );

	void modules_attach_and_turn_off_through_the_sdk ( check& report );

	void modules_tests ( suite& into );

}