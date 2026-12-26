#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "code/loader/host/host.h"
#include "play/acting/acting.h"
#include "play/session/session.h"
#include "world/commands/commands.h"
#include "world/schedule/schedule.h"

#define TRIALS_FAULTS_MOST 20

namespace play {

	enum class trial_state : uint8_t {

		FRESH,
		WAITING,
		PASSED,
		FAILED

	};

	struct trial_fault {

		stock::text words;
		stock::text file;
		int32_t line = 0;
		int64_t tick = 0;

	};

	struct trial_result {

		code::module_trial of;
		trial_state state = trial_state::FRESH;
		stock::list < trial_fault > faults;
		int64_t ticks = 0;
		int64_t took = 0;

	};

	struct trial_wish {

		const world::world* files = nullptr;
		const play_state* like = nullptr;
		const stock::list < code::module_entry >* modules = nullptr;
		stock::list < stock::text > tags;
		float width = ACTING_WIDTH;
		float height = ACTING_HEIGHT;

	};

	struct trial_visit {

		play_state play;
		trial_result* out = nullptr;
		world::command_list pending;
		world::system_record record;
		world::system_context place;
		code::module_system owner;
		code::module_bridge bridge;
		lathe::context at;
		int64_t most = 0;
		int64_t heard = 0;
		bool over = false;
		acting_hand hand;
		stock::list < stock::list < char > > kept;

	};

	bool trials_gather ( const stock::list < code::module_entry >& modules, stock::list < trial_result >& out, stock::text& why );

	bool trials_named ( const trial_result& one, const stock::text& wanted );

	void trials_run ( const trial_wish& wish, trial_result& out );

	bool trials_open ( const trial_wish& wish, trial_visit& visit );

	void trials_calls ( lathe::trial_calls& out );

	void trials_fail ( trial_visit& visit, const stock::text& words, const char* file = "", int32_t line = 0 );

	int32_t trials_hear ( trial_visit& visit, bool keep );

	bool trials_beat ( void* self );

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

	const char* trials_keep ( trial_visit& visit, const stock::text& words );

	void trials_widget ( void* self, const char* name, lathe::ui_kind kind, lathe::widget* out );

	bool trials_act ( void* self, const lathe::widget_act* wanted );

}