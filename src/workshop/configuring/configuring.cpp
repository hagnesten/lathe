#include "workshop/configuring/configuring.h"
#include "workshop/project/project.h"
#include "workshop/views/settings/settings.h"
#include "play/session/session.h"
#include "os/files/files/files.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::configuring_register ( action_registry& registry ) {

	stock::writer fields;

	for ( const project_text& one : project_texts )
		fields.add ( one.field ).letter ( ' ' );

	fields.add ( "width height players compiler pictures tick_rate catch_up speed smooth sub_tick by_sound changes seed feed relay" );

	for ( const net::rule_setting& one : net::rules_settings )
		fields.letter ( ' ' ).add ( one.field );

	const action_row rows [ ] = {
		{
			.name = "settings_show",
			.title = "Settings",
			.description = "Shows the Settings view: the editor's own settings, kept for every project, and the open project's settings, kept in its .project file.",
			.menu = "File/Settings",
			.shortcut = "Ctrl+,",
			.keywords = "preferences options settings project configuration",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = configuring_show,
			.arguments = { { .name = "page", .kind = argument_kind::CHOICE, .tip = "The page to show: editor for the editor's own settings, project for the open project's", .choices = "editor project" } }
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
			.description = "Changes one of the open project's settings and writes its .project file; a setting that would make the project unreadable is refused.",
			.keywords = "project settings name scene module actions mixer window compiler pictures textures compression tick rate hz simulation speed catch up random seed",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = configuring_project,
			.arguments = {
				{ .name = "field", .kind = argument_kind::CHOICE, .tip = "The project setting to change", .required = true, .choices = fields.get ( ) },
				{ .name = "value", .tip = "Its new value: a name, a path from the project's folder, a whole number of pixels, 1 to 4 for players, clang or lathe, plain, quick, good or best for pictures, ticks a second for tick_rate, ticks run at most a frame for catch_up, a speed where 1 is real time, input changes kept a tick for changes, on or off for smooth, sub_tick and by_sound, a whole number or new for seed, component names with commas between them for feed, an address for relay, or a number for the network settings", .required = true }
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
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::configuring_system ( action_context& at, const action_values& given, action_result& out ) {

	project changed;
	project checked;
	stock::lines_writer written;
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

	project_write ( changed, written );

	stock::text problem;

	if ( !project_read ( written.out.get ( ), written.out.size ( ), checked, problem ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "refused: " ).add ( problem ).get ( ) );

		return false;

	}

	if ( os::file_replace ( at.game->file, written.out.get ( ), written.out.size ( ) ) != os::file_error::NONE ) {

		out.message = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( at.game->file ).get ( ) );

		return false;

	}

	if ( at.play && at.play->playing ) {

		at.play->time.rules = changed.time.rules;
		play::timing_apply ( at.play->time, at.play->plan );

	}

	*at.game = stock::move ( changed );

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

	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::SETTINGS ) );

	if ( at.settings_page && page && page [ 0 ] )
		*at.settings_page = stock::text ( page ) == "project" ? SETTINGS_PROJECT : SETTINGS_EDITOR;

	out.message = stock::text ( "showing the settings" );

	return true;

}

bool workshop::configuring_zoom ( action_context& at, const action_values& given, action_result& out ) {

	int64_t percent = 100;
	const char* said = given.get ( "percent" );

	stock::scan_number ( said, stock::length ( said ), percent );
	*at.zoom = static_cast < float > ( percent ) / 100.0f;
	out.message = stock::text ( stock::writer ( ).add ( "the interface is at " ).number ( percent ).add ( " percent" ).get ( ) );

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

	if ( play::timing_field ( field ) )
		return play::timing_set ( changed.time, field, value, why );

	if ( net::rules_find ( field.get ( ) ) )
		return net::rules_set ( changed.online, field, value, why );

	if ( field == "compiler" ) {

		if ( !( value == "clang" ) && !( value == "lathe" ) ) {

			why = stock::text ( "the compiler is clang or lathe" );

			return false;

		}

		changed.compiler = value == "lathe" ? code::build_compiler::LATHE : code::build_compiler::CLANG;

		return true;

	}

	const project_text* words = project_text_of ( field );

	if ( words )
		changed.*words->value = value;
	else if ( field == "feed" )
		changed.online.feed = value;
	else if ( field == "relay" )
		changed.online.relay = value;

	return true;

}

bool workshop::configuring_project ( action_context& at, const action_values& given, action_result& out ) {

	project changed;
	project checked;
	stock::lines_writer written;
	stock::text field ( given.get ( "field" ) );
	stock::text value ( given.get ( "value" ) );

	if ( !project_open ( at.game->file, changed, out.message ) )
		return false;

	if ( !configuring_change ( changed, field, value, out.message ) )
		return false;

	project_write ( changed, written );

	stock::text problem;

	if ( !project_read ( written.out.get ( ), written.out.size ( ), checked, problem ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "refused: " ).add ( problem ).get ( ) );

		return false;

	}

	if ( os::file_replace ( at.game->file, written.out.get ( ), written.out.size ( ) ) != os::file_error::NONE ) {

		out.message = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( at.game->file ).get ( ) );

		return false;

	}

	*at.game = stock::move ( changed );
	out.message = stock::text ( stock::writer ( ).add ( "the project's " ).add ( field ).add ( " is " ).add ( value ).get ( ) );

	return true;

}