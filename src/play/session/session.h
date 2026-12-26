#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "jobs/gang/gang.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/snapshots/snapshots.h"
#include "world/replays/replays.h"
#include "world/links/smoothing/smoothing.h"
#include "world/ahead/ahead.h"
#include "code/loader/host/host.h"
#include "code/live/screen/screen.h"
#include "graphics/canvas/canvas.h"
#include "gui/game/stage/stage.h"
#include "jobs/pool/pool.h"
#include "input/actions/actions.h"
#include "input/remapping/remapping.h"
#include "input/seating/seating.h"
#include "input/devices/devices.h"
#include "play/asking/asking.h"
#include "play/storing/storing.h"
#include "play/photos/photos.h"
#include "play/minding/minding.h"
#include "play/screening/screening.h"
#include "play/gripping/gripping.h"
#include "play/handling/handling.h"
#include "play/phoning/phoning.h"
#include "play/hearing/hearing.h"
#include "play/keeping/keeping.h"
#include "play/lineup/lineup.h"
#include "play/telling/telling.h"
#include "play/sketches/sketches.h"
#include "play/staying/staying.h"
#include "play/prelude/prelude.h"
#include "play/timing/timing.h"
#include "play/meeting/meeting.h"

#define PLAY_MARK_EVERY 30
#define PLAY_MARKS_MOST 1200
#define PLAY_MARKS_BYTES 536870912ll

namespace play {

	struct play_hold {

		int32_t action = 0;
		int32_t player = 0;
		int64_t until = 0;
		float x = 1.0f;
		float y = 0.0f;
		bool started = false;

	};

	struct play_change {

		int64_t tick = 0;
		uint64_t id = 0;
		stock::text path;
		stock::text values;

	};

	struct play_past {

		stock::list < world::snapshot > marks;
		stock::list < lathe::input > inputs;
		stock::list < play_change > changes;
		stock::list < lathe::local_inputs > shared;
		int64_t first = 0;
		int64_t last = 0;

	};

	struct play_watch {

		bool on = false;
		world::world_replay tape;
		world::reel_view view;
		int32_t side = 0;
		int32_t index = 0;
		bool marked = false;

	};

	struct play_state {

		world::world* in = nullptr;
		world::schedule plan;
		jobs::pool workers;
		code::module_host host;
		bool playing = false;
		bool paused = false;
		int64_t ticks = 0;
		int64_t lost_changes = 0;
		stock::text problem;
		input::action_map controls;
		input::remap_desk desk;
		input::action_player player;
		input::action_player steering;
		input::seating seats;
		lathe::local_inputs everyone;
		bool shared = false;
		bool controlled = false;
		stock::list < play_hold > holds;
		play_past past;
		bool remembering = true;
		world::world_replay tape;
		bool recording = false;
		int64_t recorded_from = 0;
		stock::list < world::replay_mark > marks;
		play_watch watch;
		hearing_state hearing;
		asking_state asking;
		storing_state storing;
		photo_state photos;
		minding_state minding;
		telling_state telling;
		sketches_state sketches;
		staying_state staying;
		screening_state films;
		prelude_state prelude;
		keeping_state keeping;
		gripping_state gripping;
		handling_state handling;
		phoning_state phoning;
		bool aloud = false;
		timing time;
		meeting_rules layers;
		world::smoothing smooth;
		graphics::scene_keep kept;
		lineup_shelf lineup;
		world::ahead_state ahead;
		gui::stage stage;
		content::spoken_files spoken;
		jobs::pool* crew = nullptr;
		bool readied = false;

		play_state ( ) = default;

		play_state ( const play_state& ) = delete;

		play_state& operator = ( const play_state& ) = delete;

		~play_state ( );

	};

	void play_systems ( world::schedule& plan, code::module_output& output, const world::type_registry& types );

	bool play_start ( play_state& state, const world::world& authored, const stock::list < code::module_entry >& modules );

	bool play_open ( play_state& state, const uint8_t* bytes, int32_t size, const stock::list < code::module_entry >& modules, bool fresh );

	bool play_controls ( play_state& state, const char* text, int32_t size, stock::text& why );

	void play_players_start ( play_state& state );

	void play_controls_share ( const play_state& from, play_state& to );

	void play_controls_drop ( play_state& state );

	bool play_tick ( play_state& state, const input::device_frame* now );

	bool play_hold_action ( play_state& state, const char* name, int32_t ticks, float x, float y, stock::text& why, int32_t player = 0 );

	bool play_prelude ( play_state& state, const input::device_frame* now );

	void play_apply_holds ( play_state& state, input::action_player& of, int32_t player );

	void play_holds_end ( play_state& state );

	void play_apply_presses ( play_state& state );

	void play_input ( play_state& state, const input::device_frame* now, lathe::input& given );

	void play_controls_read ( play_state& state, const input::device_frame* now, double step, lathe::input& given );

	void play_seats_read ( play_state& state, const input::device_frame* now, double step, lathe::input& given );

	void play_player_read ( play_state& state, int32_t player, const input::device_frame& held, double step, lathe::input& given );

	input::action_player& play_player ( play_state& state, int32_t player );

	bool play_run_tick ( play_state& state, const lathe::input* given );

	void play_told ( play_state& state );

	void play_remember ( play_state& state, const lathe::input& used );

	void play_forget_after ( play_state& state, int64_t tick );

	bool play_rewind ( play_state& state, int64_t tick, stock::text& why );

	bool play_resume ( play_state& state, const stock::list < uint8_t >& saved, stock::text& why );

	bool play_swap ( play_state& state, const stock::list < code::module_entry >& modules, stock::text& why );

	void play_speak ( play_state& state );

	void play_draw ( world::world& in, world::schedule& plan, code::module_host& host, code::live_screen& screen, graphics::canvas& paint, float x, float y, float width, float height, double time, const world::smoothing* smooth );

	void play_show ( world::world& in, world::schedule& plan, code::module_host& host, code::live_screen& screen, float x, float y, float width, float height, double time, const world::smoothing* smooth );

	void play_blend ( play_state& state, int64_t waited, int64_t interval );

	void play_systems_known ( const world::world& in, const world::schedule* authoring, world::schedule& out );

	double play_shown_time ( const play_state& state );

	void play_stop ( play_state& state );

}