#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define MODS_FOLDER "mods"
#define MODS_LIST "mods.list"
#define MODS_ABOUT "mod.about"
#define MODS_VERSION 1
#define MODS_MOST 256
#define MODS_ABOUT_MOST 65536
#define MODS_WORDS_MOST 4000

namespace ship {

	struct mod_about {

		stock::text title;
		stock::text author;
		stock::text version;
		stock::text about;
		stock::text game;

	};

	struct game_mod {

		stock::text name;
		stock::text path;
		mod_about about;
		stock::text trouble;
		bool on = true;
		bool used = false;

	};

	void mods_about_write ( const mod_about& about, stock::writer& out );

	bool mods_about_read ( const char* letters, int32_t size, mod_about& out, stock::text& why );

	void mods_look ( const stock::text& folder, const stock::text& settings, const stock::text& game, stock::list < game_mod >& out );

	void mods_look_in ( const stock::text& folder, const stock::text& game, stock::list < game_mod >& out );

	void mods_open ( game_mod& one, const stock::text& game );

	int32_t mods_find ( const stock::list < game_mod >& all, const stock::text& name );

	void mods_arrange ( const stock::text& settings, stock::list < game_mod >& all );

	bool mods_keep ( const stock::text& settings, const stock::list < game_mod >& all );

	bool mods_switch ( const stock::text& settings, stock::list < game_mod >& all, const stock::text& name, bool on, stock::text& why );

	bool mods_move ( const stock::text& settings, stock::list < game_mod >& all, const stock::text& name, int32_t to, stock::text& why );

	void mods_mount ( const stock::text& root, stock::list < game_mod >& all );

	void mods_list_write ( const stock::list < game_mod >& all, stock::writer& out );

	bool mods_make ( const stock::text& folder, const stock::text& to, const mod_about& about, int32_t& files, stock::text& why );

}