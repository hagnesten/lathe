#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/scenes/scenes.h"
#include "code/live/session/session.h"
#include "play/enrolling/enrolling.h"
#include "play/screening/screening.h"
#include "graphics/canvas/canvas.h"
#include "play/lineup/lineup.h"
#include "workshop/actions/actions.h"
#include "content/cooking/serving/serving.h"

#define DOING_EMPTY_SCENE "lathe scene 1\n"
#define DOING_LOOK 250000000ll

namespace program {

	struct doing_state {

		world::world* game = nullptr;
		world::schedule plan;
		code::live_session* live = nullptr;
		play::lineup_shelf lineup;
		play::screening_state films;
		graphics::scene_keep kept;
		world::scene_set set;
		workshop::document doc;
		workshop::action_registry registry;
		workshop::action_context at;
		stock::text file;
		stock::text file_text;
		int64_t file_stamp = 0;
		int64_t file_size = -1;
		int64_t file_checked = 0;
		stock::text file_problem;
		stock::text adopted;
		uint32_t scene = 0;
		workshop::project opened;
		content::serving_hold served;
		stock::list < play::enroll_note > tables;
		stock::text module_folder;
		stock::text launch;
		code::problems built;
		int64_t built_took = 0;
		bool built_fine = false;

	};

	bool doing_open ( doing_state& state, const char* file, const char* module, const char* actor, stock::writer& out, const char* build_name = nullptr );

	bool doing_project ( doing_state& state, const stock::list < stock::text >& arguments, const char* scene, const char* actor, stock::writer& out );

	bool doing_tables ( doing_state& state, const stock::text& only );

	stock::text doing_table_said ( const play::enroll_note& one );

	void doing_controls ( const doing_state& state, play::play_state& play );

	void doing_follow ( doing_state& state );

	bool doing_save ( doing_state& state, stock::text& why );

	void doing_known ( doing_state& state, const char* text, int32_t size );

	bool doing_adopt ( doing_state& state, stock::text& why );

	bool doing_look ( doing_state& state, int64_t now, stock::text& why );

	bool doing_switch ( doing_state& state, const char* file, stock::text& why );

	bool doing_opener ( void* given, const char* path, stock::text& why );

	void doing_close ( doing_state& state );

	void doing_reset ( doing_state& state );

	stock::text doing_line ( const stock::list < stock::text >& arguments, int32_t first );

	int32_t doing_run ( const stock::list < stock::text >& arguments );

	int32_t doing_tools ( );

}