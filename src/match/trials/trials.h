#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "code/loader/host/host.h"
#include "image/picture/picture.h"
#include "match/hosted/hosted.h"
#include "match/joined/joined.h"
#include "play/acting/acting.h"
#include "play/session/session.h"
#include "net/sessions/rules/rules.h"
#include "world/commands/commands.h"
#include "world/schedule/schedule.h"

#define TRIALS_FAULTS_MOST 20
#define TRIALS_NONE -1
#define TRIALS_KEPT "tests"
#define TRIALS_MADE ".lathe/tests"
#define TRIALS_PLAYERS_MOST 32
#define TRIALS_CLOCK 1000000000ll
#define TRIALS_JOIN_SECONDS 10.0

namespace match {

	enum class trial_state : uint8_t {

		FRESH,
		WAITING,
		PASSED,
		FAILED

	};

	struct trial_picture {

		stock::text title;
		bool fine = false;
		bool fresh = false;
		double share = 0.0;
		stock::text kept;
		stock::text made;
		stock::text marked;

	};

	struct trial_fault {

		stock::text words;
		stock::text file;
		int32_t line = 0;
		int64_t tick = 0;
		int32_t picture = TRIALS_NONE;

	};

	struct trial_result {

		code::module_trial of;
		trial_state state = trial_state::FRESH;
		stock::list < trial_fault > faults;
		stock::list < trial_picture > pictures;
		int64_t ticks = 0;
		int64_t took = 0;

	};

	struct trial_wish {

		const world::world* files = nullptr;
		const play::play_state* like = nullptr;
		net::session_rules rules;
		const stock::list < code::module_entry >* modules = nullptr;
		stock::list < stock::text > tags;
		stock::text root;
		float width = ACTING_WIDTH;
		float height = ACTING_HEIGHT;

	};

	struct trial_visit;

	struct trial_side {

		trial_visit* visit = nullptr;
		play::play_state* play = nullptr;
		joined* guest = nullptr;
		bool left = false;
		world::command_list pending;
		world::system_record record;
		world::system_context place;
		code::module_system owner;
		code::module_bridge bridge;
		lathe::context at;
		int64_t heard = 0;
		play::acting_hand hand;
		stock::list < stock::list < char > > kept;

		trial_side ( ) = default;

		trial_side ( const trial_side& ) = delete;

		trial_side& operator = ( const trial_side& ) = delete;

	};

	struct trial_visit {

		const trial_wish* wish = nullptr;
		trial_result* out = nullptr;
		lathe::trial_calls calls;
		play::play_state play;
		net::wire_hub* hub = nullptr;
		hosted* served = nullptr;
		int64_t now = TRIALS_CLOCK;
		int64_t most = 0;
		bool over = false;
		stock::list < trial_side* > sides;

		trial_visit ( ) = default;

		trial_visit ( const trial_visit& ) = delete;

		trial_visit& operator = ( const trial_visit& ) = delete;

		~trial_visit ( );

	};

	bool trials_gather ( const stock::list < code::module_entry >& modules, stock::list < trial_result >& out, stock::text& why );

	bool trials_named ( const trial_result& one, const stock::text& wanted );

	void trials_run ( const trial_wish& wish, trial_result& out );

	bool trials_open ( const trial_wish& wish, trial_visit& visit );

	void trials_dress ( const trial_wish& wish, play::play_state& play );

	trial_side& trials_side ( trial_visit& visit, play::play_state& play, joined* guest );

	void trials_seat ( trial_side& side, play::play_state& play );

	bool trials_serve ( void* self, const lathe::report_spot* where, int32_t players, const lathe::trial_line* line );

	bool trials_join ( trial_visit& visit, const lathe::trial_line& line, stock::text& why );

	bool trials_joined ( const trial_visit& visit );

	void trials_player ( void* self, int32_t player, lathe::trial* out );

	void trials_leave ( void* self );

	bool trials_picture ( void* self, const lathe::report_spot* title, const lathe::picture_rules* rules );

	bool trials_drawn ( trial_side& side, image::picture& out, stock::text& why );

	bool trials_compared ( trial_side& side, const image::picture& got, const lathe::picture_rules& rules, trial_picture& into, stock::text& why );

	bool trials_stored ( const stock::text& root, const stock::text& path, const image::picture& shot, stock::text& why );

	bool trials_accept ( const stock::text& root, trial_result& of, const stock::text& title, int32_t& accepted, stock::text& why );

	stock::text trials_file ( const char* folder, const trial_side& side, const char* title, const char* ending );

	int64_t trials_now ( const trial_visit& visit );

	void trials_calls ( lathe::trial_calls& out );

	void trials_fail ( trial_side& side, const stock::text& words, const char* file = "", int32_t line = 0 );

	int32_t trials_hear ( trial_side& side, bool keep );

	bool trials_beat ( void* self );

	void trials_view ( void* self, bool on );

	bool trials_round ( trial_visit& visit );

	bool trials_step ( void* self, int64_t ticks );

	int64_t trials_tick ( void* self );

	double trials_length ( void* self );

	bool trials_hold ( void* self, const lathe::report_spot* action, int64_t ticks, float x, float y, int32_t player );

	void trials_refuse ( void* self, const lathe::report_spot* where, const lathe::report_value* given, int32_t count );

	int32_t trials_ask ( void* self, const lathe::query_info* asked );

	void trials_settle ( void* self );

	lathe::entity trials_made ( void* self, lathe::entity which );

	lathe::entity trials_find ( void* self, const char* name );

	const void* trials_look ( void* self, lathe::entity which, int32_t type );

	int32_t trials_faults ( void* self );

	void trials_screen ( void* self, float width, float height );

	const char* trials_keep ( trial_side& side, const stock::text& words );

	void trials_widget ( void* self, const char* name, lathe::ui_kind kind, lathe::widget* out );

	bool trials_act ( void* self, const lathe::widget_act* wanted );

}