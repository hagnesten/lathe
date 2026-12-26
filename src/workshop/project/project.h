#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "code/build/tools/tools.h"
#include "graphics/packs/packs.h"
#include "content/checking/checking.h"
#include "content/intros/intros.h"
#include "content/parts/parts.h"
#include "play/sketches/sketches.h"
#include "play/timing/timing.h"
#include "play/meeting/meeting.h"
#include "net/sessions/rules/rules.h"
#include "tools/profiler/budgets/budgets.h"

#define PROJECT_VERSION 1
#define PROJECT_EXTENSION ".lathe"
#define PROJECT_PLAYERS_MOST 4
#define PROJECT_TEXTS 12

namespace workshop {

	struct project {

		stock::text file;
		stock::text folder;
		stock::text name;
		stock::text scene;
		stock::text module;
		stock::text actions;
		stock::text style;
		stock::text strings;
		stock::text language;
		stock::text mixer;
		stock::text cache;
		stock::text host;
		stock::text vault;
		stock::text console;
		int32_t width = 1280;
		int32_t height = 720;
		bool windowed = false;
		int32_t players = 1;
		bool guarded = false;
		code::build_compiler compiler = code::build_compiler::CLANG;
		graphics::pack_care pictures = graphics::pack_care::GOOD;
		play::timing time;
		play::meeting_rules layers;
		net::session_rules online;
		content::check_levels checks;
		stock::list < content::game_part > parts;
		stock::list < content::intro_film > intros;
		stock::list < stock::text > tags;
		tools::memory_budgets budgets;
		play::sketch_shipped sketches = play::sketch_shipped::OUT;

	};

	struct project_text {

		const char* field = "";
		stock::text project::* value = nullptr;
		bool needed = false;
		bool ( *fits ) ( const stock::text& value ) = nullptr;

	};

	extern const project_text project_texts [ PROJECT_TEXTS ];

	bool project_filled ( const stock::text& value );

	const project_text* project_text_of ( const stock::text& field );

	void project_write ( const project& made, stock::lines_writer& out );

	bool project_check_read ( const stock::lines_document& document, int32_t line, content::check_levels& out );

	bool project_read ( const char* letters, int32_t size, project& out, stock::text& why );

	bool project_read_line ( const stock::lines_document& document, int32_t line, project& out, stock::text& why );

	bool project_read_whole ( const stock::lines_document& document, int32_t line, int32_t at, int32_t least, int32_t most, int32_t& out );

	bool project_open ( const stock::text& path, project& out, stock::text& why );

	bool project_locate ( const stock::text& path, stock::text& out, stock::text& why );

	stock::text project_path ( const project& made, const stock::text& relative );

	stock::text project_cache ( const project& made );

	stock::text project_vault ( const project& made );

}