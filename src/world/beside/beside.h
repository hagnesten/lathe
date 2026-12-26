#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/layouts/own/own.h"
#include "world/patterns/patterns.h"
#include "world/queries/queries.h"
#include "world/world/world.h"

#define BESIDE_OPEN -1
#define BESIDE_NUMBERS 0x80000000u

namespace world {

	enum class beside_state : uint8_t {

		SHUT,
		COMING,
		OPEN

	};

	uint32_t beside_number ( uint64_t name );

	beside_state beside_look ( const world& in, uint64_t name );

	bool beside_live ( const world& in, uint64_t name );

	uint32_t beside_home ( const world& in, uint64_t name );

	uint32_t beside_of ( const world& in, entity one );

	void beside_belong ( world& in, entity made, uint64_t name );

	void beside_mark ( world& in, entity made, uint32_t number );

	bool beside_run ( const world& in, const query& of, uint32_t number, int32_t from, query_chunk& block );

	pattern_library* beside_library ( world& in, uint64_t name );

	void beside_forget ( world& in, uint64_t name );

	void beside_clear ( world& in );

	bool beside_open ( world& in, int32_t file, int32_t pace );

	bool beside_shut ( world& in, uint64_t name, bool mirrored = false );

	bool beside_follow ( world& in, const own_beside& told );

	int32_t beside_coming ( const world& in );

	void beside_step ( world& in );

	bool beside_held ( const world& from, entity source, const world& in, uint32_t number, bool mirrored, const stock::table < uint64_t, entity >& known );

	void beside_place ( world& in, const pattern_library& library, const pattern_part& part, uint32_t number );

	void beside_finish ( world& in, const pattern_library& library, uint32_t number );

	bool beside_links ( const type_registry& types, const type_record& record );

}