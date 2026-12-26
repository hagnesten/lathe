#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/scenes/scenes.h"
#include "code/loader/host/host.h"
#include "code/loader/load/load.h"
#include "code/live/screen/screen.h"
#include "fonts/file/face/face.h"
#include "play/session/session.h"
#include "play/logging/logging.h"
#include "play/mishaps/mishaps.h"
#include "match/online/online.h"
#include "match/feeding/feeding.h"
#include "play/delays/delays.h"
#include "content/fetching/downloads/downloads.h"
#include "content/packs/listing/listing.h"
#include "ship/mods/mods.h"
#include "ship/manifest/manifest.h"
#include "ship/prompting/prompting.h"

#define PLAYER_EXTRA "extra"
#define PLAYER_PARTS_EVERY 1000000000ll

namespace ship {

	struct player_part {

		int32_t packs = 0;
		int32_t asked = 0;
		bool told = false;
		bool wanted = false;
		bool failed = false;
		content::download* coming = nullptr;

	};

	struct player_state {

		game_manifest game;
		stock::text folder;
		world::world* authored = nullptr;
		world::schedule authored_plan;
		code::module_host authored_host;
		world::scene_set set;
		code::loaded_module module;
		play::play_state play;
		stock::list < uint8_t > font_bytes;
		fonts::face font;
		code::live_screen screen;
		match::online online;
		stock::text trouble;
		stock::list < player_part > parts;
		stock::text parts_own;
		int64_t parts_looked = 0;
		bool fetches = true;
		play::delay_watch presses;
		match::match_feed feed;
		play::log_file log;
		prompting_state prompt;
		play::mishap_state mishaps;
		bool modded = false;
		stock::list < game_mod > mods;

		player_state ( ) = default;

		player_state ( const player_state& ) = delete;

		player_state& operator = ( const player_state& ) = delete;

		~player_state ( );

	};

	bool player_open ( player_state& state, const stock::text& path, stock::text& why );

	stock::text player_pack ( const stock::text& folder, const stock::text& name, int32_t number );

	stock::text player_part_file ( const player_state& state, const stock::text& part, int32_t number );

	bool player_mount ( const stock::text& root, const stock::text& name, stock::text& why, const stock::text& part = stock::text ( ) );

	bool player_extra ( const stock::text& folder, stock::text& why );

	void player_learn ( const stock::list < content::billet_entry >& packed, world::world& into );

	bool player_parts_mount ( player_state& state, int64_t now, stock::list < uint8_t >& fresh, stock::text& said );

	void player_parts ( player_state& state, int64_t now, stock::list < stock::text >& came, stock::text& said );

	bool player_stock ( player_state& state, const stock::text& name, stock::text& why );

	bool player_load ( const stock::text& folder, const stock::text& name, stock::list < uint8_t >& bytes, stock::text& why );

	void player_dress ( void* given, play::play_state& play );

	bool player_scene ( void* given, const stock::text& scene, stock::list < uint8_t >& world, stock::text& why );

	bool player_scene_read ( const player_state& state, const stock::text& scene, const char* letters, int32_t size, stock::list < uint8_t >& world, stock::text& why );

	bool player_ticks ( player_state& state, int32_t ticks, const input::device_frame* now );

	uint64_t player_hash ( const player_state& state );

	void player_draw ( player_state& state, graphics::canvas& paint, float width, float height, double time );

	void player_close ( player_state& state );

}