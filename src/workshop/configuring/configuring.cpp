#include "workshop/configuring/configuring.h"
#include "workshop/browsing/browsing.h"
#include "workshop/project/project.h"
#include "workshop/views/settings/settings.h"
#include "ship/prompting/prompting.h"
#include "content/cooking/serving/serving.h"
#include "content/depot/speaking/speaking.h"
#include "content/fetching/web/web.h"
#include "play/session/session.h"
#include "os/files/files/files.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::configuring_register ( action_registry& registry ) {

	stock::writer fields;

	for ( const project_text& one : project_texts )
		fields.add ( one.field ).letter ( ' ' );

	fields.add ( "width height screen players compiler guard pictures sketches tick_rate catch_up frames speed smooth sub_tick by_sound changes seed posed_joints picture_budget model_budget stencils picture_pages tight_sprites keep feed relay" );

	for ( const graphics::cull_row& one : graphics::cull_rows )
		fields.letter ( ' ' ).add ( one.name );

	for ( const net::rule_setting& one : net::rules_settings )
		fields.letter ( ' ' ).add ( one.field );

	for ( const content::check_facts& one : content::checking_facts )
		fields.add ( " " CONFIGURING_CHECK ).add ( one.name );

	for ( int32_t t = 0; t < BUDGETS_TAGS; t++ )
		fields.add ( " " BUDGETS_FIELD ).add ( stock::memory_tag_name ( static_cast < stock::memory_tag > ( t ) ) );

	const action_row rows [ ] = {
		{
			.name = "settings_show",
			.title = "Settings",
			.description = "Shows the Settings view: the editor's own settings, kept for every project, and the open project's settings, kept in its .lathe file.",
			.menu = "File/Settings",
			.shortcut = "Ctrl+,",
			.keywords = "preferences options settings project configuration",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = configuring_show,
			.arguments = { { .name = "page", .kind = argument_kind::CHOICE, .tip = "The page to show: editor for the editor's own settings, project for the open project's, physics for its physics layers, code for the colors and size of code", .choices = "editor project physics code" },{ .name = "row", .tip = "The first words of a setting or a heading on it to scroll to, as Intro films" } }
		},
		{
			.name = "zoom_set",
			.title = "Interface size",
			.description = "Sets how large the whole interface is, from 50 to 200 percent.",
			.keywords = "zoom scale size interface percent larger smaller",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = configuring_zoom,
			.arguments = { { .name = "percent", .kind = argument_kind::WHOLE, .tip = "How large the interface is, from 50 to 200 percent of its own size", .required = true, .least = CONFIGURING_ZOOM_LEAST, .most = CONFIGURING_ZOOM_MOST } }
		},
		{
			.name = "code_checking",
			.title = "Check code while typing",
			.description = "Turns the checks of code that is not saved yet on or off; the build after a save still reports everything.",
			.keywords = "intellisense live errors squiggles check typing",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = configuring_checking,
			.arguments = { { .name = "checking", .kind = argument_kind::CHOICE, .tip = "on checks code as it is typed, off waits for a save", .required = true, .choices = "on off" } }
		},
		{
			.name = "project_set",
			.title = "Change project setting",
			.description = "Changes one of the open project's settings and writes its .lathe file; a setting that would make the project unreadable is refused.",
			.keywords = "project settings name scene module actions mixer window compiler pictures textures compression sketches debug drawing tick rate hz simulation speed catch up random seed",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = configuring_project,
			.arguments = {
				{ .name = "field", .kind = argument_kind::CHOICE, .tip = "The project setting to change", .required = true, .choices = fields.get ( ) },
				{ .name = "value", .tip = "Its new value: a name, a path from the project's folder (for cache a folder anywhere, such as a shared one, or lathe:// and the address of a cache server, for vault a folder or web address that large files are kept in, for host the web address of the folder players get parts from), a whole number of pixels, 1 to 4 for players, clang or lathe, plain, quick, good or best for pictures, out, hidden or shown for sketches, ticks a second for tick_rate, ticks run at most a frame for catch_up, a speed where 1 is real time, input changes kept a tick for changes, on or off for smooth, sub_tick, by_sound, picture_pages, tight_sprites and the culling settings, a whole number or new for seed, the most joints posed a tick or 0 for posed_joints, the most stencils a 2D view draws for stencils, the most MB material pictures take or 0 for picture_budget, the most MB models take or 0 for model_budget, seconds for keep, component names with commas between them for feed, off, say or stop for a check, the megabytes a kind of memory may use or 0 for no budget, an address for relay, or a number for the network settings", .required = true }
			}
		},
		{
			.name = "system_set",
			.title = "Set a system's rate",
			.description = "Runs one of the game's or the engine's systems every tick, once every few ticks, or not at all, kept in the project file and used from the next Play, or at once while playing.",
			.keywords = "system rate every tick off disable enable throttle schedule",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = configuring_system,
			.arguments = {
				{ .name = "name", .tip = "The system's name, as the Settings view and the profiler show it", .required = true },
				{ .name = "every", .kind = argument_kind::WHOLE, .tip = "Run it once every this many ticks, 1 for every tick", .fallback = "1", .least = 1.0, .most = TIMING_EVERY_MOST },
				{ .name = "offset", .kind = argument_kind::WHOLE, .tip = "Which of those ticks it runs on, from 0", .fallback = "0", .least = 0.0 },
				{ .name = "on", .kind = argument_kind::CHOICE, .tip = "off stops it running at all", .fallback = "on", .choices = "on off" }
			}
		},
		{
			.name = "layer_touch",
			.title = "Set which physics layers touch",
			.description = "Makes the colliders of two physics layers touch or pass through each other, kept in the project file and used at once while playing.",
			.keywords = "physics collision layer matrix mask filter ignore touch",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = configuring_layer_touch,
			.arguments = {
				{ .name = "a", .tip = "A physics layer, by its name or its number from 0 to 31", .required = true },
				{ .name = "b", .tip = "The other, or the same one", .required = true },
				{ .name = "on", .kind = argument_kind::CHOICE, .tip = "on when the two layers touch, off when they pass through each other", .required = true, .choices = "on off" }
			}
		},
		{
			.name = "layer_name",
			.title = "Name a physics layer",
			.description = "Names one of the 32 physics layers, kept in the project file and shown in the inspector and the Settings view.",
			.keywords = "physics collision layer name rename filter",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = configuring_layer_name,
			.arguments = {
				{ .name = "layer", .tip = "The physics layer, by its name or its number from 0 to 31", .required = true },
				{ .name = "name", .tip = "What to call it; empty takes its name away", .required = true }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::configuring_keep ( const action_context& at, project& changed, action_result& out ) {

	return configuring_store ( *at.game, changed, out.message );

}

bool workshop::configuring_layer ( const action_values& given, const char* argument, const project& in, int32_t& layer, action_result& out ) {

	layer = play::meeting_find ( in.layers, stock::text ( given.get ( argument ) ) );

	if ( layer == MEETING_NONE )
		out.message = stock::writer ( ).add ( "no physics layer is called " ).add ( given.get ( argument ) ).add ( "; use a layer's name or a number from 0 to 31" ).take ( );

	return layer != MEETING_NONE;

}

bool workshop::configuring_layer_name ( action_context& at, const action_values& given, action_result& out ) {

	project changed;
	stock::text name ( given.get ( "name" ) );
	int32_t layer = 0;

	if ( !project_open ( at.game->file, changed, out.message ) || !configuring_layer ( given, "layer", changed, layer, out ) )
		return false;

	if ( !play::meeting_name ( changed.layers, layer, name, out.message ) || !configuring_keep ( at, changed, out ) )
		return false;

	out.message = stock::writer ( ).add ( "layer " ).number ( layer ).add ( name.empty ( ) ? " has no name" : " is called " ).add ( name ).take ( );

	return true;

}

bool workshop::configuring_layer_touch ( action_context& at, const action_values& given, action_result& out ) {

	project changed;
	int32_t a = 0;
	int32_t b = 0;
	bool touch = stock::text ( given.get ( "on" ) ) == "on";

	if ( !project_open ( at.game->file, changed, out.message ) || !configuring_layer ( given, "a", changed, a, out ) || !configuring_layer ( given, "b", changed, b, out ) )
		return false;

	play::meeting_part ( changed.layers, a, b, !touch );

	if ( !configuring_keep ( at, changed, out ) )
		return false;

	if ( at.play && at.play->playing ) {

		at.play->layers = at.game->layers;
		play::meeting_apply ( at.play->layers, *at.play->in );

	}

	out.message = stock::writer ( ).add ( play::meeting_label ( at.game->layers, a ) ).add ( " and " ).add ( play::meeting_label ( at.game->layers, b ) ).add ( touch ? " touch" : " pass through each other" ).take ( );

	return true;

}

bool workshop::configuring_system ( action_context& at, const action_values& given, action_result& out ) {

	project changed;
	stock::text name ( given.get ( "name" ) );
	int64_t every = 1;
	int64_t offset = 0;
	const char* every_text = given.get ( "every" );
	const char* offset_text = given.get ( "offset" );
	const char* running = given.get ( "on" );
	bool off = running && stock::text ( running ) == "off";

	if ( every_text && every_text [ 0 ] )
		stock::scan_number ( every_text, stock::length ( every_text ), every );

	if ( offset_text && offset_text [ 0 ] )
		stock::scan_number ( offset_text, stock::length ( offset_text ), offset );

	if ( !project_open ( at.game->file, changed, out.message ) )
		return false;

	if ( !play::timing_rule_set ( changed.time, name, static_cast < int32_t > ( every ), static_cast < int32_t > ( offset ), off, out.message ) )
		return false;

	if ( !configuring_keep ( at, changed, out ) )
		return false;

	if ( at.play && at.play->playing ) {

		at.play->time.rules = at.game->time.rules;
		play::timing_apply ( at.play->time, at.play->plan );

	}

	stock::writer said;

	said.add ( name );

	if ( off )
		said.add ( " is off" );
	else if ( every > 1 )
		said.add ( " runs once every " ).number ( every ).add ( " ticks" );
	else
		said.add ( " runs every tick" );

	out.message = stock::text ( said.get ( ), said.size ( ) );

	return true;

}

bool workshop::configuring_show ( action_context& at, const action_values& given, action_result& out ) {

	const char* page = given.get ( "page" );
	const char* row = given.get ( "row" );

	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::SETTINGS ) );

	if ( at.settings_page && page && page [ 0 ] )
		*at.settings_page = stock::text ( page ) == "project" ? SETTINGS_PROJECT : stock::text ( page ) == "physics" ? SETTINGS_PHYSICS : stock::text ( page ) == "code" ? SETTINGS_CODE : SETTINGS_EDITOR;

	if ( at.settings_row )
		*at.settings_row = row ? stock::text ( row ) : stock::text ( );

	out.message = stock::text ( "showing the settings" );

	return true;

}

bool workshop::configuring_zoom ( action_context& at, const action_values& given, action_result& out ) {

	int64_t percent = 100;
	const char* said = given.get ( "percent" );

	stock::scan_number ( said, stock::length ( said ), percent );
	*at.zoom = static_cast < float > ( percent ) / 100.0f;
	out.message = stock::writer ( ).add ( "the interface is at " ).number ( percent ).add ( " percent" ).take ( );

	return true;

}

bool workshop::configuring_checking ( action_context& at, const action_values& given, action_result& out ) {

	const char* said = given.get ( "checking" );

	*at.check_off = said && stock::text ( said ) == "off";
	out.message = stock::text ( *at.check_off ? "code is checked when it is saved" : "code is checked as it is typed" );

	return true;

}

bool workshop::configuring_change ( project& changed, const stock::text& field, const stock::text& value, stock::text& why ) {

	int64_t number = 0;

	if ( field == "width" || field == "height" ) {

		if ( !stock::scan_number ( value.get ( ), value.size ( ), number ).fine ) {

			why = stock::text ( "the window's size is a whole number of pixels" );

			return false;

		}

		if ( field == "width" )
			changed.width = static_cast < int32_t > ( number );
		else
			changed.height = static_cast < int32_t > ( number );

		return true;

	}

	if ( field == "screen" ) {

		if ( !( value == CONFIGURING_FULL ) && !( value == CONFIGURING_WINDOW ) ) {

			why = stock::text ( "a shipped game starts on the full screen or in a window" );

			return false;

		}

		changed.windowed = value == CONFIGURING_WINDOW;

		return true;

	}

	if ( field == "players" ) {

		if ( !stock::scan_number ( value.get ( ), value.size ( ), number ).fine || number < 1 || number > PROJECT_PLAYERS_MOST ) {

			why = stock::text ( stock::writer ( ).add ( "the editor plays 1 to " ).number ( PROJECT_PLAYERS_MOST ).add ( " players" ).get ( ) );

			return false;

		}

		changed.players = static_cast < int32_t > ( number );

		return true;

	}

	if ( field == "pictures" ) {

		if ( graphics::packs_care_read ( value, changed.pictures ) )
			return true;

		why = stock::text ( "pictures are packed quick, good or best, or kept plain" );

		return false;

	}

	if ( field == SKETCHES_WORD ) {

		if ( play::sketches_way ( value, changed.sketches ) )
			return true;

		why = stock::text ( "sketches are left out of a shipped game, or in it hidden or shown" );

		return false;

	}

	if ( play::timing_field ( field ) )
		return play::timing_set ( changed.time, field, value, why );

	if ( net::rules_find ( field.get ( ) ) )
		return net::rules_set ( changed.online, field, value, why );

	if ( field == "guard" ) {

		if ( !( value == "on" ) && !( value == "off" ) ) {

			why = stock::text ( "guard is on or off" );

			return false;

		}

		changed.guarded = value == "on";

		return true;

	}

	if ( field == "compiler" ) {

		if ( !( value == "clang" ) && !( value == "lathe" ) ) {

			why = stock::text ( "the compiler is clang or lathe" );

			return false;

		}

		changed.compiler = value == "lathe" ? code::build_compiler::LATHE : code::build_compiler::CLANG;

		return true;

	}

	if ( field.starts ( BUDGETS_FIELD ) )
		return tools::budgets_set ( changed.budgets, field, value, why );

	if ( field.starts ( CONFIGURING_CHECK ) ) {

		int32_t rule = content::checking_rule_named ( field.part ( stock::length ( CONFIGURING_CHECK ), field.size ( ) - stock::length ( CONFIGURING_CHECK ) ) );
		int32_t level = content::checking_level_named ( value );

		if ( rule < 0 || level < 0 ) {

			why = stock::text ( "a check is off, say or stop" );

			return false;

		}

		changed.checks.of [ rule ] = static_cast < content::check_level > ( level );

		return true;

	}

	const project_text* words = project_text_of ( field );

	if ( field == "console" && !value.empty ( ) && !ship::prompting_key ( value ) ) {

		why = stock::writer ( ).add ( "there is no key called " ).add ( value ).add ( "; a key is written as F1, ` or Home" ).take ( );

		return false;

	}

	if ( words )
		changed.*words->value = value;
	else if ( field == "feed" )
		changed.online.feed = value;
	else if ( field == "relay" )
		changed.online.relay = value;

	os::net_address place;
	stock::text named;

	net::place web;

	if ( content::web_is ( changed.vault ) && !content::web_read ( changed.vault, web, why ) )
		return false;

	if ( !changed.host.empty ( ) && !content::web_read ( changed.host, web, why ) )
		return false;

	return !content::speaking_is ( changed.cache ) || content::speaking_address ( changed.cache, place, named, why );

}

bool workshop::configuring_store ( project& game, project& changed, stock::text& why ) {

	project checked;
	stock::lines_writer written;
	stock::text problem;

	project_write ( changed, written );

	if ( !project_read ( written.out.get ( ), written.out.size ( ), checked, problem ) ) {

		why = stock::writer ( ).add ( "refused: " ).add ( problem ).take ( );

		return false;

	}

	if ( os::file_replace ( game.file, written.out.get ( ), written.out.size ( ) ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( game.file ).take ( );

		return false;

	}

	game = stock::move ( changed );

	return true;

}

bool workshop::configuring_project ( action_context& at, const action_values& given, action_result& out ) {

	project changed;
	stock::text field ( given.get ( "field" ) );
	stock::text value ( given.get ( "value" ) );

	if ( !project_open ( at.game->file, changed, out.message ) || !configuring_change ( changed, field, value, out.message ) || !configuring_store ( *at.game, changed, out.message ) )
		return false;

	if ( field == "cache" )
		content::serving_share ( browsing_root ( *at.game ), project_cache ( *at.game ) );

	if ( field == "strings" )
		content::serving_speak ( browsing_root ( *at.game ), project_path ( *at.game, at.game->strings ) );

	out.message = stock::writer ( ).add ( "the project's " ).add ( field ).add ( " is " ).add ( value ).take ( );

	return true;

}