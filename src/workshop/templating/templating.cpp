#include "workshop/templating/templating.h"
#include "workshop/actions/actions.h"
#include "workshop/starter/starter.h"
#include "ship/manifest/manifest.h"
#include "world/scenes/scenes.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::templating_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "scene_new",
			.title = "New scene",
			.description = "Makes a scene file from a template, Empty, 2D, 3D or one of the project's own, saves the open scene and opens the new one. A path without a folder goes beside the project file.",
			.keywords = "create level make blank template",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = templating_new,
			.arguments = {
				{ .name = "path", .tip = "The new scene file; .scene is added when left out", .required = true },
				{ .name = "template", .tip = "Empty, 2D, 3D or the name of one of the project's templates", .fallback = "Empty" }
			}
		},
		{
			.name = "scene_template_save",
			.title = "Save scene as template",
			.description = "Saves the open scene as a template in the project's templates folder, to start new scenes from.",
			.menu = "File/Save scene as template",
			.keywords = "template keep reuse starting point",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = templating_save,
			.arguments = {
				{ .name = "name", .tip = "The template's name, a plain file name", .required = true },
				{ .name = "replace", .kind = argument_kind::TRUTH, .tip = "true writes over a template of that name", .fallback = "false" }
			}
		},
		{
			.name = "scene_templates",
			.title = "Scene templates",
			.description = "Lists the templates new scenes can start from, one a line as name, then what it holds.",
			.keywords = "templates list new scene",
			.journaled = false,
			.run = templating_listed
		},
		{
			.name = "scene_new_pick",
			.title = "New scene",
			.description = "Shows the New scene panel over the editor, to pick a template and a name.",
			.menu = "File/New scene",
			.shortcut = "Ctrl+N",
			.keywords = "create level make blank template",
			.needs = ACTION_NEEDS_WINDOW | ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = templating_ask
		}
	};

	actions_rows ( registry, rows );

}

const char* workshop::templating_builtin_text ( int32_t which ) {

	const char* texts [ TEMPLATING_BUILTIN ] = {
		"lathe scene 1\n",
		"lathe scene 1\n"
		"@1 entity\n"
		"@1 name.value \"Camera\"\n"
		"@1 position.value 0.0 0.0 0.0\n"
		"@1 camera_2d.height 10.0\n"
		"@2 entity\n"
		"@2 name.value \"Global light\"\n"
		"@2 light_2d.kind 1\n"
		"@2 light_2d.color 0.4 0.42 0.5 1.0\n",
		"lathe scene 1\n"
		"@1 entity\n"
		"@1 name.value \"Camera\"\n"
		"@1 position.value 0.0 3.0 8.0\n"
		"@1 rotation.value -0.17 0.0 0.0 0.985\n"
		"@1 camera_3d.field_y 60.0\n"
		"@2 entity\n"
		"@2 name.value \"Sun\"\n"
		"@2 position.value 0.0 6.0 0.0\n"
		"@2 rotation.value -0.4215 0.2223 0.1074 0.8721\n"
		"@2 light_3d.kind 0\n"
		"@3 entity\n"
		"@3 name.value \"Sky\"\n"
		"@3 sky_3d.intensity 1.0\n"
		"@4 entity\n"
		"@4 name.value \"Ground\"\n"
		"@4 position.value 0.0 0.0 0.0\n"
		"@4 scale.value 10.0 1.0 10.0\n"
		"@4 mesh_3d.shape 2\n"
		"@4 mesh_3d.color 0.45 0.47 0.5 1.0\n"
	};

	return which >= 0 && which < TEMPLATING_BUILTIN ? texts [ which ] : texts [ 0 ];

}

stock::text workshop::templating_folder ( const stock::text& project_folder ) {

	return stock::path_join ( project_folder, TEMPLATING_FOLDER );

}

void workshop::templating_list ( const stock::text& project_folder, stock::list < scene_template >& out ) {

	const char* names [ TEMPLATING_BUILTIN ] = { "Empty", "2D", "3D" };
	const char* abouts [ TEMPLATING_BUILTIN ] = { "Nothing in it", "A 2D camera and a dim global light", "A camera, a sun, a sky and a ground plane" };
	stock::list < os::folder_entry > found;

	out.clear ( );

	for ( int32_t i = 0; i < TEMPLATING_BUILTIN; i++ ) {

		scene_template one;

		one.name = stock::text ( names [ i ] );
		one.about = stock::text ( abouts [ i ] );
		one.builtin = i;
		out.push ( one );

	}

	if ( project_folder.empty ( ) || os::folder_list ( templating_folder ( project_folder ), found ) != os::file_error::NONE )
		return;

	os::folder_sort ( found );

	for ( const os::folder_entry& entry : found ) {

		if ( entry.folder || !entry.name.ends ( ".scene" ) || entry.name.starts ( "." ) )
			continue;

		scene_template one;

		one.name = entry.name.part ( 0, entry.name.size ( ) - 6 );
		one.path = stock::path_join ( templating_folder ( project_folder ), entry.name );
		one.about = stock::text ( stock::writer ( ).add ( TEMPLATING_FOLDER ).letter ( '/' ).add ( entry.name ).get ( ) );
		out.push ( one );

	}

}

int32_t workshop::templating_find ( const stock::list < scene_template >& all, const char* name ) {

	for ( int32_t i = 0; i < all.count ( ); i++ )
		if ( stock::equal_folded ( all [ i ].name.get ( ), name ? name : "" ) )
			return i;

	return -1;

}

bool workshop::templating_text ( const scene_template& one, stock::text& out, stock::text& why ) {

	if ( one.builtin >= 0 ) {

		out = stock::text ( templating_builtin_text ( one.builtin ) );

		return true;

	}

	stock::list < uint8_t > bytes;

	if ( os::file_load ( one.path, bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( one.path ).get ( ) );

		return false;

	}

	out = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return true;

}

stock::text workshop::templating_scene_path ( const stock::text& project_folder, const stock::text& wanted ) {

	stock::text named = wanted.ends ( ".scene" ) ? wanted : stock::text ( stock::writer ( ).add ( wanted ).add ( ".scene" ).get ( ) );

	return stock::path_is_absolute ( named ) ? named : stock::path_join ( project_folder, named );

}

bool workshop::templating_new ( action_context& at, const action_values& given, action_result& out ) {

	stock::text wanted ( given.get ( "path" ) ? given.get ( "path" ) : "" );
	stock::list < scene_template > all;
	stock::text text;

	if ( wanted.empty ( ) || stock::path_name ( wanted ) == ".scene" ) {

		out.message = stock::text ( "a new scene needs a name" );

		return false;

	}

	if ( !at.opener ) {

		out.message = stock::text ( "scenes can be made in the editor and over MCP, not here" );

		return false;

	}

	templating_list ( at.game->folder, all );

	int32_t which = templating_find ( all, given.get ( "template" ) );

	if ( which < 0 ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no template " ).add ( given.get ( "template" ) ).add ( "; scene_templates lists them" ).get ( ) );

		return false;

	}

	stock::text path = templating_scene_path ( at.game->folder, wanted );

	if ( os::file_exists ( path ) ) {

		out.message = stock::text ( stock::writer ( ).add ( stock::path_name ( path ) ).add ( " is already there; pick another name" ).get ( ) );

		return false;

	}

	if ( !templating_text ( all [ which ], text, out.message ) || !starter_folder ( stock::path_parent ( path ), out.message ) || !starter_write ( path, text.get ( ), out.message ) )
		return false;

	if ( !at.opener ( at.opener_given, path.get ( ), out.message ) )
		return false;

	at.selection.clear ( );
	out.value = path;
	out.message = stock::text ( stock::writer ( ).add ( "made " ).add ( stock::path_name ( path ) ).add ( " from " ).add ( all [ which ].name ).add ( " and opened it" ).get ( ) );

	return true;

}

bool workshop::templating_save ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) ? given.get ( "name" ) : "" );
	stock::list < scene_template > all;
	const char* replace = given.get ( "replace" );

	templating_list ( stock::text ( ), all );

	if ( !ship::manifest_file_name ( name ) || templating_find ( all, name.get ( ) ) >= 0 ) {

		out.message = stock::text ( "a template's name is a plain file name, and not Empty, 2D or 3D" );

		return false;

	}

	stock::text path = stock::path_join ( templating_folder ( at.game->folder ), stock::text ( stock::writer ( ).add ( name ).add ( ".scene" ).get ( ) ) );

	if ( os::file_exists ( path ) && !( replace && stock::text ( replace ) == "true" ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is already a template " ).add ( name ).add ( "; replace=true writes over it" ).get ( ) );

		return false;

	}

	stock::lines_writer saved;

	world::scenes_save ( *at.doc->in, at.doc->scene, saved );

	stock::text text ( saved.out.get ( ), saved.out.size ( ) );

	if ( !starter_folder ( templating_folder ( at.game->folder ), out.message ) || !starter_write ( path, text.get ( ), out.message ) )
		return false;

	out.value = path;
	out.message = stock::text ( stock::writer ( ).add ( "saved the scene as the template " ).add ( name ).get ( ) );

	return true;

}

bool workshop::templating_listed ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < scene_template > all;
	stock::writer lines;

	templating_list ( at.game ? at.game->folder : stock::text ( ), all );

	for ( const scene_template& one : all )
		lines.add ( one.name ).letter ( '\t' ).add ( one.about ).letter ( '\n' );

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::text ( stock::writer ( ).number ( all.count ( ) ).add ( " templates" ).get ( ) );

	return true;

}

bool workshop::templating_ask ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.scene_asked ) {

		out.message = stock::text ( "the New scene panel is in the editor's window" );

		return false;

	}

	*at.scene_asked = true;
	out.message = stock::text ( "choose a template and a name" );

	return true;

}