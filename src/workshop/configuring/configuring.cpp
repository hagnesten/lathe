#include "workshop/configuring/configuring.h"
#include "workshop/project/project.h"
#include "workshop/views/settings/settings.h"
#include "play/session/session.h"
#include "os/files/files/files.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::configuring_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;
	action_argument percent = actions_argument ( "percent", argument_kind::WHOLE, "How large the interface is, from 50 to 200 percent of its own size", true, nullptr );
	action_argument checking = actions_argument ( "checking", argument_kind::CHOICE, "on checks code as it is typed, off waits for a save", true, nullptr );
	action_argument field = actions_argument ( "field", argument_kind::CHOICE, "The project setting to change", true, nullptr );
	action_argument value = actions_argument ( "value", argument_kind::TEXT, "Its new value: a name, a path from the project's folder, a whole number of pixels, 1 to 4 for players, clang or lathe, ticks a second for tick_rate, ticks run at most a frame for catch_up, a speed where 1 is real time, input changes kept a tick for changes, on or off for smooth and sub_tick, component names with commas between them for feed, or a number for the network settings", true, nullptr );
	const char* fields [ 19 ] = { "name", "scene", "module", "actions", "style", "strings", "language", "mixer", "width", "height", "players", "compiler", "tick_rate", "catch_up", "speed", "smooth", "sub_tick", "changes", "feed" };
	action_argument page = actions_argument ( "page", argument_kind::CHOICE, "The page to show: editor for the editor's own settings, project for the open project's", false, "" );

	page.choices.push ( stock::text ( "editor" ) );
	page.choices.push ( stock::text ( "project" ) );
	percent.least = CONFIGURING_ZOOM_LEAST;
	percent.most = CONFIGURING_ZOOM_MOST;
	checking.choices.push ( stock::text ( "on" ) );
	checking.choices.push ( stock::text ( "off" ) );

	for ( const char* one : fields )
		field.choices.push ( stock::text ( one ) );

	for ( const net::rule_setting& one : net::rules_settings )
		field.choices.push ( stock::text ( one.field ) );

	made.journaled = false;
	made.needs = ACTION_NEEDS_WINDOW;
	made.name = stock::text ( "settings_show" );
	made.title = stock::text ( "Settings" );
	made.description = stock::text ( "Shows the Settings view: the editor's own settings, kept for every project, and the open project's settings, kept in its .project file." );
	made.menu = stock::text ( "File/Settings" );
	made.shortcut = stock::text ( "Ctrl+," );
	made.keywords = stock::text ( "preferences options settings project configuration" );
	made.arguments.push ( page );
	made.run = configuring_show;
	actions_register ( registry, made, why );

	made.shortcut = stock::text ( );
	made.menu = stock::text ( );
	made.arguments.clear ( );
	made.arguments.push ( percent );
	made.name = stock::text ( "zoom_set" );
	made.title = stock::text ( "Interface size" );
	made.description = stock::text ( "Sets how large the whole interface is, from 50 to 200 percent." );
	made.keywords = stock::text ( "zoom scale size interface percent larger smaller" );
	made.run = configuring_zoom;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( checking );
	made.name = stock::text ( "code_checking" );
	made.title = stock::text ( "Check code while typing" );
	made.description = stock::text ( "Turns the checks of code that is not saved yet on or off; the build after a save still reports everything." );
	made.keywords = stock::text ( "intellisense live errors squiggles check typing" );
	made.run = configuring_checking;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( field );
	made.arguments.push ( value );
	made.needs = ACTION_NEEDS_PROJECT;
	made.name = stock::text ( "project_set" );
	made.title = stock::text ( "Change project setting" );
	made.description = stock::text ( "Changes one of the open project's settings and writes its .project file; a setting that would make the project unreadable is refused." );
	made.keywords = stock::text ( "project settings name scene module actions mixer window compiler tick rate hz simulation speed catch up" );
	made.run = configuring_project;
	actions_register ( registry, made, why );

	action_argument system = actions_argument ( "name", argument_kind::TEXT, "The system's name, as the Settings view and the profiler show it", true, nullptr );
	action_argument every = actions_argument ( "every", argument_kind::WHOLE, "Run it once every this many ticks, 1 for every tick", false, "1" );
	action_argument offset = actions_argument ( "offset", argument_kind::WHOLE, "Which of those ticks it runs on, from 0", false, "0" );
	action_argument running = actions_argument ( "on", argument_kind::CHOICE, "off stops it running at all", false, "on" );

	every.least = 1.0;
	every.most = TIMING_EVERY_MOST;
	offset.least = 0.0;
	running.choices.push ( stock::text ( "on" ) );
	running.choices.push ( stock::text ( "off" ) );
	made.arguments.clear ( );
	made.arguments.push ( system );
	made.arguments.push ( every );
	made.arguments.push ( offset );
	made.arguments.push ( running );
	made.name = stock::text ( "system_set" );
	made.title = stock::text ( "Set a system's rate" );
	made.description = stock::text ( "Runs one of the game's or the engine's systems every tick, once every few ticks, or not at all, kept in the project file and used from the next Play, or at once while playing." );
	made.keywords = stock::text ( "system rate every tick off disable enable throttle schedule" );
	made.run = configuring_system;
	actions_register ( registry, made, why );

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

	if ( !at.zoom || !said || !stock::scan_number ( said, stock::length ( said ), percent ).fine ) {

		out.message = stock::text ( "there is no interface to size here" );

		return false;

	}

	*at.zoom = static_cast < float > ( percent ) / 100.0f;
	out.message = stock::text ( stock::writer ( ).add ( "the interface is at " ).number ( percent ).add ( " percent" ).get ( ) );

	return true;

}

bool workshop::configuring_checking ( action_context& at, const action_values& given, action_result& out ) {

	const char* said = given.get ( "checking" );

	if ( !at.check_off ) {

		out.message = stock::text ( "there is no code editor here" );

		return false;

	}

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

	if ( field == "name" )
		changed.name = value;
	else if ( field == "scene" )
		changed.scene = value;
	else if ( field == "module" )
		changed.module = value;
	else if ( field == "actions" )
		changed.actions = value;
	else if ( field == "style" )
		changed.style = value;
	else if ( field == "strings" )
		changed.strings = value;
	else if ( field == "language" )
		changed.language = value;
	else if ( field == "mixer" )
		changed.mixer = value;
	else if ( field == "feed" )
		changed.online.feed = value;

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