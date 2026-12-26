#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "content/intros/intros.h"
#include "content/parts/parts.h"
#include "play/sketches/sketches.h"
#include "play/timing/timing.h"
#include "net/sessions/rules/rules.h"
#include "play/meeting/meeting.h"

#define MANIFEST_VERSION 1
#define MANIFEST_EXTENSION ".game"
#define MANIFEST_SMALLEST 64
#define MANIFEST_LARGEST 16384
#define MANIFEST_WINDOWED "windowed"
#define MANIFEST_SUM 32
#define MANIFEST_PACKS_MOST 1000

namespace ship {

	struct manifest_pack {

		stock::text part;
		int32_t number = 0;
		int64_t size = 0;
		uint8_t sum [ MANIFEST_SUM ] = { };

	};

	struct game_manifest {

		stock::text name;
		stock::text scene;
		stock::text scene_path;
		stock::text module;
		stock::text actions;
		stock::text style;
		stock::text strings;
		stock::text language;
		stock::text mixer;
		int32_t width = 1280;
		int32_t height = 720;
		bool windowed = false;
		stock::text console;
		play::sketch_shipped sketches = play::sketch_shipped::OUT;
		play::timing time;
		net::session_rules rules;
		bool server = false;
		play::meeting_rules layers;
		stock::list < content::game_part > parts;
		stock::list < content::intro_film > intros;
		stock::list < stock::text > tags;
		stock::text host;
		stock::list < manifest_pack > packs;

	};

	void manifest_write ( const game_manifest& game, stock::lines_writer& out );

	bool manifest_read ( const char* letters, int32_t size, game_manifest& out, stock::text& why );

	bool manifest_pack_read ( const stock::lines_document& document, int32_t line, game_manifest& out );

	bool manifest_text ( const stock::lines_document& document, int32_t line, stock::text& out );

	bool manifest_windowed ( const stock::lines_document& document, int32_t line, bool& out );

	bool manifest_file_name ( const stock::text& name );

}