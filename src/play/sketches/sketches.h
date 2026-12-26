#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "stock/threading/atomic/atomic.h"
#include "world/world/world.h"
#include "code/loader/host/host.h"
#include "sdk/lathe/lathe.h"

#define SKETCHES_BYTES_MOST 67108864ll
#define SKETCHES_MARKS_MOST 100000
#define SKETCHES_LETTERS_MOST 500
#define SKETCHES_NUMBERS_MOST 1024
#define SKETCHES_SECONDS_MOST 86400.0
#define SKETCHES_NOBODY -1
#define SKETCHES_KINDS 6
#define SKETCHES_SHIPPED 3
#define SKETCHES_WORD "sketches"

namespace play {

	enum class sketch_shipped : uint8_t {

		OUT,
		HIDDEN,
		SHOWN

	};

	struct sketch_choice {

		bool off = false;
		stock::list < stock::text > names_off;
		stock::text system;
		uint64_t entity = 0;
		bool server = false;

	};

	struct sketch_mark {

		lathe::sketch_kind kind = lathe::sketch_kind::LINE;
		bool flat = false;
		bool over = false;
		bool ticked = false;
		int32_t phase = 0;
		uint32_t position = 0;
		int32_t block = 0;
		int32_t name = 0;
		int32_t system = 0;
		int32_t who = SKETCHES_NOBODY;
		world::entity one;
		int64_t tick = 0;
		int64_t until = 0;
		stock::vector3d from;
		stock::vector3d to;
		stock::quaternion turn;
		float color [ 4 ] = { };
		float least = 0.0f;
		float most = 0.0f;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct sketch_sheet {

		stock::list < sketch_mark > marks;
		stock::list < char > letters;
		stock::list < float > numbers;

	};

	struct sketch_page {

		int64_t tick = 0;
		int64_t until = 0;
		int64_t bytes = 0;
		sketch_sheet ticked;
		sketch_sheet framed;

	};

	struct sketch_name {

		stock::text name;
		bool on = true;
		float color [ 4 ] = { };

	};

	struct sketch_who {

		uint64_t id = 0;
		stock::text label;

	};

	struct sketch_seen {

		const sketch_sheet* sheet = nullptr;
		const sketch_mark* mark = nullptr;

	};

	struct sketches_state {

		bool on = false;
		bool quiet = false;
		bool remembering = false;
		const bool* hushed = nullptr;
		const sketches_state* server = nullptr;
		sketch_choice choice;
		stock::list < sketch_name > names;
		stock::list < stock::text > systems;
		stock::table < uint64_t, int32_t > known;
		stock::list < sketch_who > whos;
		stock::list < sketch_page > pages;
		sketch_sheet waiting;
		stock::spin guard;
		int64_t now = 0;
		int64_t longest = 1;
		int64_t bytes = 0;
		int64_t dropped = 0;

	};

	extern const char* const sketches_kinds [ SKETCHES_KINDS ];

	extern const char* const sketches_ways [ SKETCHES_SHIPPED ];

	bool sketches_way ( const stock::text& word, sketch_shipped& out );

	void sketches_turn ( sketch_choice& choice, const stock::text& name, bool on );

	void sketches_share ( const sketches_state& from, sketches_state& to );

	bool sketches_wanted ( void* given, const char* name, const char* system );

	void sketches_hear ( void* given, const code::module_sketch& one );

	int32_t sketches_name ( sketches_state& state, const char* name );

	int32_t sketches_system ( sketches_state& state, const char* system );

	int32_t sketches_who ( sketches_state& state, const world::world& in, world::entity one );

	bool sketches_off ( const sketch_choice& choice, const stock::text& name );

	void sketches_hue ( const stock::text& name, float* out );

	void sketches_choose ( sketches_state& state, const sketch_choice& choice );

	void sketches_copy ( const sketch_sheet& from, const sketch_mark& mark, sketch_sheet& to );

	int64_t sketches_weigh ( const sketch_sheet& of );

	int32_t sketches_page ( const sketches_state& state, int64_t tick );

	sketch_page& sketches_page_make ( sketches_state& state, int64_t tick );

	void sketches_measure ( sketches_state& state, sketch_page& page );

	void sketches_drop ( sketches_state& state, int32_t pages );

	void sketches_again ( sketches_state& state, int64_t tick );

	void sketches_ran ( sketches_state& state, const world::world& in );

	void sketches_framed ( sketches_state& state, const world::world& in );

	void sketches_settle ( sketches_state& state, const world::world& in );

	bool sketches_before ( const sketch_mark& a, const sketch_mark& b );

	void sketches_forget_after ( sketches_state& state, int64_t tick );

	void sketches_forget_before ( sketches_state& state, int64_t tick );

	void sketches_clear ( sketches_state& state );

	const sketches_state& sketches_source ( const sketches_state& state );

	bool sketches_fits ( const sketches_state& state, const sketch_mark& mark );

	void sketches_shown ( const sketches_state& state, stock::list < sketch_seen >& out );

	void sketches_count ( const sketches_state& state, stock::list < int32_t >& out );

}