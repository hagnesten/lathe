#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/loader/host/host.h"
#include "input/actions/actions.h"
#include "play/session/session.h"
#include "play/timing/timing.h"
#include "play/trials/trials.h"
#include "world/world/world.h"

#define PROVING_CLOSE 0.0001
#define PROVING_WHOLE -1

namespace play {

	struct proof_wish {

		const world::world* stocked = nullptr;
		const stock::list < code::module_entry >* modules = nullptr;
		const stock::list < stock::text >* tags = nullptr;
		const input::action_map* controls = nullptr;
		stock::text root;
		timing time;

	};

	struct proof {

		stock::text path;
		bool ran = false;
		bool fine = false;
		int32_t step = PROVING_WHOLE;
		int64_t ticks = 0;
		int64_t took = 0;
		stock::text why;

	};

	void proving_run ( const proof_wish& wish, const trial& of, proof& out );

	bool proving_open ( const proof_wish& wish, const trial& of, play_state& state, stock::text& why );

	bool proving_scene ( const proof_wish& wish, const trial& of, const stock::text& letters, world::world& into, stock::text& why );

	bool proving_play ( play_state& state, const trial& of, proof& out );

	bool proving_act ( play_state& state, const trial_step& one, double step, stock::text& why );

	bool proving_holds ( play_state& state, const trial_step& one, stock::text& why );

	bool proving_compare ( trial_test test, double now, double wanted );

	bool proving_quiet ( const play_state& state, stock::text& why );

}