#include "workshop/configuring/configuring.h"
#include "workshop/project/project.h"
#include "workshop/views/settings/settings.h"
#include "os/files/files/files.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::configuring_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;
	action_argument percent = actions_argument ( "percent", argument_kind::WHOLE, "How large the interface is, from 50 to 200 percent of its own size", true, nullptr );
	action_argument checking = actions_argument ( "checking", argument_kind::CHOICE, "on checks code as it is typed, off waits for a save", true, nullptr );
	action_argument field = actions_argument ( "field", argument_kind::CHOICE, "The project setting to change", true, nullptr );
	action_argument value = actions_argument ( "value", argument_kind::TEXT, "Its new value: a name, a path from the project's folder, a whole number of pixels, clang or lathe, ticks a second for tick_rate, ticks run at most a frame for catch_up, a speed where 1 is real time, or on or off for smooth", true, nullptr );
	const char* fields [ 11 ] = { "name", "scene", "module", "actions", "width", "height", "compiler", "tick_rate", "catch_up", "speed", "smooth" };
	action_argument page = actions_argument ( "page", argument_kind::CHOICE, "The page to show: editor for the editor's own settings, project for the open project's", false, "" );

	page.choices.push ( stock::text ( "editor" ) );
	page.choices.push ( stock::text ( "project" ) );
	percent.least = CONFIGURING_ZOOM_LEAST;
	percent.most = CONFIGURING_ZOOM_MOST;
	checking.choices.push ( stock::text ( "on" ) );
	checking.choices.push ( stock::text ( "off" ) );

	for ( const char* one : fields )
		field.choices.push ( stock::text ( one ) );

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
	made.keywords = stock::text ( "project settings name scene module actions window compiler tick rate hz simulation speed catch up" );
	made.run = configuring_project;
	actions_register ( registry, made, why );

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

	if ( play::timing_field ( field ) )
		return play::timing_set ( changed.time, field, value, why );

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

	if ( at.project_changed )
		*at.project_changed = true;

	out.message = stock::text ( stock::writer ( ).add ( "the project's " ).add ( field ).add ( " is " ).add ( value ).get ( ) );

	return true;

}