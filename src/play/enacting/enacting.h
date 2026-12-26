#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "input/actions/actions.h"
#include "play/deeds/deeds.h"
#include "play/telling/telling.h"
#include "sdk/lathe/lathe.h"
#include "world/commands/commands.h"
#include "world/schedule/schedule.h"
#include "world/world/world.h"

#define ENACTING_SYSTEM "lathe_deeds"
#define ENACTING_HEARING "lathe_deeds_hear"
#define ENACTING_STEP 0.0166666667
#define ENACTING_IDLE -1
#define ENACTING_SAID_MOST 256
#define ENACTING_LEAVES 16

namespace play {

	struct enacted_file {

		stock::text full;
		deed_book made;
		stock::text problem;
		bool told = false;

	};

	struct enacting_button {

		stock::text name;
		uint32_t bit = 0;

	};

	struct enacting_shelf {

		stock::list < enacted_file* > files;
		stock::list < enacting_button > buttons;
		stock::list < stock::text > said;

	};

	struct enacting_hold {

		enacting_shelf* open = nullptr;
		stock::spin guard;

	};

	struct deed_memory {

		float time = 0.0f;
		float wait = 0.0f;
		int32_t at = ENACTING_IDLE;
		uint32_t was = 0;
		world::entity other;

	};

	struct deed_touch {

		world::entity one;
		world::entity other;
		bool ends = false;

	};

	struct enacting_news {

		uint32_t pressed = 0;
		stock::list < deed_touch > touches;

	};

	struct enacting_run {

		world::world* in = nullptr;
		world::command_list* commands = nullptr;
		world::entity one;
		const deed_book* book = nullptr;
		lathe::deeds now;
		stock::list < deed_memory > memory;

	};

	struct enacting_leaf {

		const world::field_record* field = nullptr;
		int32_t offset = 0;

	};

	extern enacting_hold enacting_now;

	const enacted_file* enacting_find ( const char* path );

	void enacting_forget ( const stock::text& full );

	void enacting_close ( );

	void enacting_buttons ( const input::action_map& from );

	void enacting_ready ( const input::action_map& from );

	uint32_t enacting_button_bit ( const stock::text& name );

	void enacting_say ( const stock::text& words );

	void enacting_check ( telling_state& telling, const world::world& in );

	void enacting_add ( world::schedule& plan );

	void enacting_tick ( world::system_context& context );

	bool enacting_ruled ( const world::world& in );

	void enacting_hear ( world::system_context& context );

	void enacting_hear_one ( enacting_run& run, const lathe::deed_sent* words, int32_t count );

	void enacting_news_read ( const world::world& in, enacting_news& out );

	bool enacting_open ( enacting_run& run );

	void enacting_keep ( enacting_run& run );

	void enacting_one ( enacting_run& run, const enacting_news& news, float step );

	bool enacting_starts ( enacting_run& run, int32_t which, const enacting_news& news, bool fresh, float step );

	void enacting_go ( enacting_run& run, int32_t which );

	void enacting_do ( enacting_run& run, const deed& of, const deed_step& step, world::entity other );

	void enacting_make ( enacting_run& run, const deed& of, const deed_step& step, world::entity at );

	bool enacting_called ( const world::world& in, world::entity one, const stock::text& word );

	world::entity enacting_who ( const enacting_run& run, const stock::text& who, world::entity other );

	world::entity enacting_named ( world::world& in, const stock::text& name );

	bool enacting_reach ( const world::world& in, world::entity one, const stock::text& word, int32_t& type, stock::list < enacting_leaf >& out, stock::text& why );

	void enacting_leaves ( const world::type_registry& types, const world::field_record& field, int32_t offset, stock::list < enacting_leaf >& out );

	bool enacting_field ( enacting_run& run, world::entity one, const deed_step& step, world::entity other, stock::text& why );

	bool enacting_put ( enacting_run& run, const enacting_leaf& leaf, const stock::text& word, world::entity other, uint8_t* cell );

}