#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/text/text.h"
#include "play/recording/recording.h"
#include "play/session/session.h"

#define FUZZING_RUNS_MOST 100000
#define FUZZING_CHANGES 8
#define FUZZING_STRETCH 4
#define FUZZING_KINDS 6

namespace play {

	struct fuzz_wish {

		const world::world_replay* from = nullptr;
		const world::world* authored = nullptr;
		const stock::list < code::module_entry >* modules = nullptr;
		timing time;
		uint64_t seed = 1;
		int32_t runs = 0;
		uint32_t buttons = 0;
		stock::text trace;

	};

	struct fuzz_found {

		bool fine = false;
		int32_t runs = 0;
		world::world_replay tape;
		stock::text problem;

	};

	void fuzzing_search ( const fuzz_wish& wish, fuzz_found& out );

	bool fuzzing_run ( const fuzz_wish& wish, world::world_replay& tape, stock::text& why );

	bool fuzzing_keep ( const fuzz_wish& wish, world::world_replay& tape, stock::text& why );

	void fuzzing_vary ( const world::world_replay& from, uint32_t buttons, stock::random_state& dice, world::world_replay& out );

	void fuzzing_change ( stock::list < lathe::input >& given, int32_t from, int32_t count, uint32_t buttons, stock::random_state& dice );

	void fuzzing_mend ( stock::list < lathe::input >& given, const stock::list < bool >& changed );

	uint32_t fuzzing_buttons ( const world::world_replay& from );

	bool fuzzing_numbers ( const world::world& in, stock::text& odd );

	bool fuzzing_named ( const stock::text& outside, stock::text& odd );

	bool fuzzing_number ( const world::type_registry& types, const world::type_record& record, const uint8_t* cell, stock::text& odd );

}