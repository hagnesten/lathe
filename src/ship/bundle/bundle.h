#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/build/driver/driver.h"
#include "code/build/tools/tools.h"
#include "code/loader/load/load.h"
#include "code/reflect/problems/problems.h"
#include "content/checking/checking.h"
#include "content/links/links.h"
#include "content/packs/writing/writing.h"
#include "graphics/packs/packs.h"
#include "content/intros/intros.h"
#include "content/parts/parts.h"
#include "ship/history/history.h"
#include "ship/manifest/manifest.h"
#include "world/world/world.h"

#define BUNDLE_MODULE "game"
#define BUNDLE_CHECK_TICKS 60
#define BUNDLE_MODEL_FIELD "model_3d.path"
#define BUNDLE_MODELS "models"
#define BUNDLE_FRESH "fresh"
#define BUNDLE_NOTE "scene_note"
#define BUNDLE_STRINGS "strings"
#define BUNDLE_SERVER "-server"
#define BUNDLE_LEVELS "levels"
#define BUNDLE_FINDINGS_MOST 20

namespace ship {

	struct ship_request {

		stock::text name;
		stock::text scene;
		stock::text scene_text;
		stock::text module;
		stock::text actions;
		stock::text style;
		stock::text strings;
		stock::text language;
		stock::text mixer;
		stock::text out;
		stock::text build;
		stock::text sdk;
		stock::text program;
		stock::text lighter;
		stock::text content;
		stock::text cache;
		stock::text since;
		int32_t width = 1280;
		int32_t height = 720;
		bool windowed = false;
		stock::text console;
		play::sketch_shipped sketches = play::sketch_shipped::OUT;
		play::timing time;
		net::session_rules rules;
		content::check_levels checks;
		stock::list < content::game_part > parts;
		stock::list < content::intro_film > intros;
		stock::list < stock::text > tags;
		stock::list < world::pattern_file > fresh;
		stock::text host;
		bool server = false;
		play::meeting_rules layers;
		code::build_compiler compiler = code::build_compiler::CLANG;
		graphics::pack_care pictures = graphics::pack_care::PLAIN;

	};

	struct ship_result {

		bool fine = false;
		stock::text problem;
		code::problems report;
		stock::list < stock::text > files;
		stock::list < content::billet_source > packed;
		stock::group < stock::text > packed_keys;
		stock::group < stock::text > stored_keys;
		stock::group < stock::text > surface_keys;
		content::billet_report pack;
		stock::list < history_step > steps;
		int64_t step_began = 0;
		stock::text record_problem;
		stock::text apart;
		stock::text game;
		uint64_t hash = 0;

	};

	struct ship_twin {

		int64_t size = 0;
		uint64_t hash = 0;
		int32_t part = 0;
		int32_t at = 0;

	};

	bool ship_make ( const ship_request& asked, const code::toolset& tools, ship_result& result );

	bool ship_fail ( ship_result& result, const char* what, const stock::text& detail );

	bool ship_shown ( const stock::text& path );

	bool ship_importers ( const code::build_result& made, code::loaded_module& held, ship_result& result );

	bool ship_check ( const ship_request& asked, ship_result& result );

	bool ship_code ( const ship_request& asked, const stock::text& library, const stock::text& program, game_manifest& game, ship_result& result );

	void ship_step ( ship_result& result, const char* name );

	void ship_record ( const ship_request& asked, const ship_result& result, history_ship& out );

	bool ship_copy ( const stock::text& from, const stock::text& folder, const stock::text& name, ship_result& result );

	void ship_scene_files ( const stock::text& scene, stock::list < stock::text >& out );

	bool ship_packs ( const ship_request& asked, ship_result& result );

	bool ship_boards ( const ship_request& asked, ship_result& result );

	bool ship_files ( const ship_request& asked, const stock::text& scene, ship_result& result );

	bool ship_scene_assets ( const ship_request& asked, const stock::text& scene, ship_result& result );

	bool ship_levels ( const ship_request& asked, ship_result& result );

	void ship_sheet_files ( const stock::text& content, const stock::text& relative, stock::list < stock::text >& out );

	bool ship_inside ( const stock::text& relative );

	bool ship_used ( const content::link_file& one );

	bool ship_posed ( const content::link_file& one );

	bool ship_intro_files ( const ship_request& asked, ship_result& result );

	bool ship_part_files ( const ship_request& asked, ship_result& result );

	bool ship_surface ( const content::link_file& one );

	void ship_surface_pictures ( const content::asset_links& links, ship_result& result );

	bool ship_code_files ( const ship_request& asked, ship_result& result );

	bool ship_named_file ( const ship_request& asked, const stock::text& relative, bool required, ship_result& result );

	bool ship_model ( const ship_request& asked, const stock::text& relative, ship_result& result );

	void ship_pack_file ( const ship_request& asked, const stock::text& relative, ship_result& result, const stock::text& made = stock::text ( ) );

	bool ship_pack ( const ship_request& asked, ship_result& result );

	int32_t ship_twins_end ( const stock::list < ship_twin >& all, int32_t first, bool hashed, bool& apart );

	void ship_pack_lend ( stock::list < stock::list < content::billet_source > >& split );

	bool ship_pack_sums ( const ship_request& asked, game_manifest& game, ship_result& result );

	bool ship_pack_part ( const ship_request& asked, const stock::text& part, stock::list < content::billet_source >& files, const content::billet*& below, stock::list < content::billet* >& opened, ship_result& result );

	stock::text ship_unnoted ( const stock::text& scene );

	stock::text ship_fresh ( const ship_request& asked, const stock::text& name, stock::text& letters );

	void ship_stock ( const ship_request& asked, stock::list < stock::text >& out, ship_result& result );

	void ship_sound_files ( const ship_request& asked, stock::list < stock::text >& out );

	bool ship_set_files ( const stock::text& set, stock::list < stock::text >& out, ship_result& result );

	bool ship_style ( const ship_request& asked, game_manifest& game, ship_result& result );

	bool ship_strings ( const ship_request& asked, game_manifest& game, ship_result& result );

	bool ship_spoken ( const ship_request& asked, const stock::text& code, ship_result& result );

}