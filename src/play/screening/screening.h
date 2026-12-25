#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "films/rolling/rolling.h"
#include "graphics/canvas/canvas.h"
#include "play/hearing/hearing.h"
#include "play/music/music.h"
#include "os/threading/threads/threads.h"
#include "sdk/lathe/lathe.h"
#include "world/schedule/schedule.h"
#include "world/world/world.h"

#define SCREENING_SYSTEM "lathe_film"
#define SCREENING_DRIFT 0.12
#define SCREENING_SETTLE 30
#define SCREENING_FADE 256
#define SCREENING_IDLE 120
#define SCREENING_UNWATCHED 30
#define SCREENING_REST 5000000ll

namespace play {

	struct screening_file {

		stock::text path;
		bool fine = false;
		bool waiting = false;
		double length = 0.0;
		int32_t channels = 0;
		int32_t width = 0;
		int32_t height = 0;
		stock::text unheard;
		stock::text why;

	};

	struct screening_opening {

		stock::text full;
		screening_file found;
		os::thread thread;
		stock::atomic < int32_t > stop;
		stock::atomic < int32_t > done;

	};

	struct screening_screen {

		stock::text name;
		stock::text own;
		stock::text path;
		films::roll* roll = nullptr;
		uint64_t version = 0;
		int32_t shown = -1;
		int64_t seen = 0;
		int64_t touched = -1;
		int32_t unwatched = 0;
		bool sent = false;
		int64_t made = -1;
		films::roll_view view;

	};

	struct screening_voice {

		uint64_t key = 0;
		stock::text path;
		music_track* track = nullptr;
		int32_t rate = 0;
		int64_t length = 0;
		int32_t settling = 0;
		bool paused = false;
		bool seen = false;

	};

	struct screening_state {

		stock::text root;
		stock::list < screening_file > files;
		stock::list < screening_opening* > openings;
		stock::list < screening_screen > screens;
		stock::list < screening_voice > voices;
		music_state sounds;
		int64_t round = 0;
		int64_t shown = 0;
		int64_t seeks = 0;
		stock::text problem;

		screening_state ( ) = default;
		screening_state ( const screening_state& ) = delete;
		screening_state& operator = ( const screening_state& ) = delete;
		~screening_state ( );

	};

	void screening_add ( world::schedule& plan, screening_state* state );

	void screening_run ( world::system_context& context );

	bool screening_read ( const world::world& in, world::entity one, lathe::film& cell, stock::text& file );

	stock::text screening_full ( const screening_state& state, const stock::text& path );

	void screening_open ( screening_file& to, const stock::text& full, const stock::atomic < int32_t >* stop );

	void screening_open_away ( void* given );

	bool screening_opened ( screening_state& state, screening_file& to );

	const screening_file& screening_look ( screening_state& state, const stock::text& path );

	void screening_step ( lathe::film& one, double step, double length );

	void screening_show ( screening_state& state, world::world& in, graphics::canvas& paint );

	void screening_show_begin ( screening_state& state, const graphics::canvas& paint );

	void screening_show_end ( screening_state& state, graphics::canvas& paint );

	stock::text screening_key ( const graphics::canvas& paint, const stock::text& name );

	void screening_show_one ( screening_state& state, const stock::text& path, const stock::text& name, const lathe::film& one, graphics::canvas& paint );

	void screening_look_at ( screening_screen& screen, graphics::canvas& paint, const stock::text& key );

	uint64_t screening_version ( const screening_screen& screen, graphics::canvas& paint );

	void screening_show_part ( screening_state& state, screening_screen& screen, const films::roll_frame& frame, graphics::canvas& paint, const stock::text& key );

	bool screening_watched ( screening_screen& screen, graphics::canvas& paint, const stock::text& key );

	void screening_hear ( screening_state& state, hearing_state& hearing, world::world& in );

	void screening_hear_one ( screening_state& state, hearing_state& hearing, world::world& in, world::entity one, const lathe::film& cell, const stock::text& path );

	void screening_hear_begin ( screening_state& state );

	void screening_hear_end ( screening_state& state, hearing_state& hearing );

	void screening_hear_as ( screening_state& state, hearing_state& hearing, uint64_t key, const lathe::film& cell, const stock::text& path, const hearing_way& way, float volume, int32_t bus );

	void screening_voice_follow ( screening_state& state, screening_voice& voice, hearing_state& hearing, const lathe::film& cell, const hearing_way& way, float volume );

	void screening_voice_drop ( screening_voice& voice, hearing_state& hearing );

	bool screening_reload ( screening_state& state, const stock::text& full );

	void screening_hush ( screening_state& state );

	void screening_stop ( screening_state& state );

}