#include "workshop/sketching/sketching.h"
#include "workshop/starter/starter.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::sketch_kind workshop::sketching_rows [ SKETCHING_COUNT ] = {
	{
		.key = "component",
		.title = "Component",
		.about = "Values an entity holds, with fields in the Inspector",
		.files = {
			{
				"%.h",
				"#pragma once\n"
				"\n"
				"#include \"lathe.h\"\n"
				"\n"
				"namespace game {\n"
				"\n"
				"\tstruct [[lathe::component]] % {\n"
				"\n"
				"\t\t[[lathe::tip ( \"What this number is for\" )]] float amount = 1.0f;\n"
				"\n"
				"\t};\n"
				"\n"
				"}"
			}
		}
	},
	{
		.key = "behavior",
		.title = "Behavior",
		.about = "A component and the system that runs every entity that has it",
		.files = {
			{
				"%.h",
				"#pragma once\n"
				"\n"
				"#include \"lathe.h\"\n"
				"\n"
				"namespace game {\n"
				"\n"
				"\tstruct [[lathe::component]] % {\n"
				"\n"
				"\t\t[[lathe::unit ( \"m/s\" ), lathe::tip ( \"How fast it rises\" )]] float speed = 1.0f;\n"
				"\n"
				"\t};\n"
				"\n"
				"\t[[lathe::system ( tick )]]\n"
				"\tvoid %_run ( lathe::query < lathe::position&, const % > found, const lathe::tick& now );\n"
				"\n"
				"}"
			},
			{
				"%.cpp",
				"#include \"@%.h\"\n"
				"\n"
				"void game::%_run ( lathe::query < lathe::position&, const % > found, const lathe::tick& now ) {\n"
				"\n"
				"\tfor ( auto [ position, own ] : found )\n"
				"\t\tposition.value.y += own.speed * now.step;\n"
				"\n"
				"}"
			}
		}
	},
	{
		.key = "system",
		.title = "System",
		.about = "A function that runs every tick over the entities it asks for",
		.files = {
			{
				"%.h",
				"#pragma once\n"
				"\n"
				"#include \"lathe.h\"\n"
				"\n"
				"namespace game {\n"
				"\n"
				"\t[[lathe::system ( tick )]]\n"
				"\tvoid % ( lathe::query < lathe::position& > found, const lathe::tick& now );\n"
				"\n"
				"}"
			},
			{
				"%.cpp",
				"#include \"@%.h\"\n"
				"\n"
				"void game::% ( lathe::query < lathe::position& > found, const lathe::tick& now ) {\n"
				"\n"
				"\tdouble speed = 0.0;\n"
				"\n"
				"\tfor ( auto [ position ] : found )\n"
				"\t\tposition.value.x += speed * now.step;\n"
				"\n"
				"}"
			}
		}
	},
	{
		.key = "resource",
		.title = "Resource",
		.about = "Values the whole game has once, such as a score",
		.files = {
			{
				"%.h",
				"#pragma once\n"
				"\n"
				"#include \"lathe.h\"\n"
				"\n"
				"namespace game {\n"
				"\n"
				"\tstruct [[lathe::resource]] % {\n"
				"\n"
				"\t\tint32_t count = 0;\n"
				"\n"
				"\t};\n"
				"\n"
				"}"
			}
		}
	},
	{
		.key = "event",
		.title = "Event",
		.about = "Something that happened, told by one system and read by others",
		.files = {
			{
				"%.h",
				"#pragma once\n"
				"\n"
				"#include \"lathe.h\"\n"
				"\n"
				"namespace game {\n"
				"\n"
				"\tstruct [[lathe::event]] % {\n"
				"\n"
				"\t\tlathe::entity who;\n"
				"\t\tfloat amount = 0.0f;\n"
				"\n"
				"\t};\n"
				"\n"
				"}"
			}
		}
	},
	{
		.key = "module",
		.title = "Module",
		.about = "A folder for one part of the game, with its components and its systems",
		.files = {
			{
				"parts/parts.h",
				"#pragma once\n"
				"\n"
				"#include \"lathe.h\"\n"
				"\n"
				"namespace % {\n"
				"\n"
				"\tstruct [[lathe::component]] member {\n"
				"\n"
				"\t\t[[lathe::unit ( \"m/s\" ), lathe::tip ( \"How fast it rises\" )]] float speed = 1.0f;\n"
				"\n"
				"\t};\n"
				"\n"
				"}"
			},
			{
				"rules/rules.h",
				"#pragma once\n"
				"\n"
				"#include \"@parts/parts.h\"\n"
				"\n"
				"namespace % {\n"
				"\n"
				"\t[[lathe::system ( tick )]]\n"
				"\tvoid %_run ( lathe::query < lathe::position&, const member > members, const lathe::tick& now );\n"
				"\n"
				"}"
			},
			{
				"rules/rules.cpp",
				"#include \"@rules/rules.h\"\n"
				"\n"
				"void %::%_run ( lathe::query < lathe::position&, const member > members, const lathe::tick& now ) {\n"
				"\n"
				"\tfor ( auto [ position, member ] : members )\n"
				"\t\tposition.value.y += member.speed * now.step;\n"
				"\n"
				"}"
			}
		}
	}
};

void workshop::sketching_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "code_new",
			.title = "New code",
			.description = "Makes a new piece of the game's code in a folder of its own: a component, a behavior (a component with the system that runs it), a system, a resource, an event, or a module with parts and rules. It builds as it is and is the project's to change.",
			.menu = "Game/New code",
			.keywords = "create add class script template component behavior system resource event module",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = sketching_new,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What to make", .required = true, .choices = SKETCHING_KINDS },
				{ .name = "name", .tip = "Its name in code: small letters, digits and _, such as guard", .required = true },
				{ .name = "folder", .tip = "The folder of the game's code it goes in; the top one when left out" }
			}
		}
	};

	actions_rows ( registry, rows );

}

const workshop::sketch_kind* workshop::sketching_find ( const stock::text& key ) {

	for ( const sketch_kind& one : sketching_rows )
		if ( key == one.key )
			return &one;

	return nullptr;

}

void workshop::sketching_titles ( stock::list < stock::text >& out ) {

	for ( const sketch_kind& one : sketching_rows )
		out.push ( stock::text ( one.title ) );

}

bool workshop::sketching_name_fits ( const stock::text& name, stock::text& why ) {

	bool fits = !name.empty ( ) && name.size ( ) <= SKETCHING_NAME_MOST && name [ 0 ] >= 'a' && name [ 0 ] <= 'z';

	for ( int32_t i = 0; i < name.size ( ) && fits; i++ )
		fits = ( name [ i ] >= 'a' && name [ i ] <= 'z' ) || ( name [ i ] >= '0' && name [ i ] <= '9' ) || name [ i ] == '_';

	if ( !fits ) {

		why = stock::text ( "a name in code starts with a small letter and has only small letters, digits and _, such as guard_dog" );

		return false;

	}

	stock::text word = stock::writer ( ).letter ( ' ' ).add ( name ).letter ( ' ' ).take ( );

	if ( stock::text ( SKETCHING_TAKEN ).find ( word.get ( ) ) < 0 )
		return true;

	why = stock::writer ( ).add ( name ).add ( " already means something in code; pick another name" ).take ( );

	return false;

}

stock::text workshop::sketching_fill ( const char* letters, const stock::text& name, const stock::text& place ) {

	stock::writer out;

	for ( const char* at = letters; *at; at++ ) {

		if ( *at == '%' )
			out.add ( name );
		else if ( *at == '@' )
			out.add ( place );
		else
			out.letter ( *at );

	}

	return out.take ( );

}

bool workshop::sketching_make ( const project& game, const sketch_kind& kind, const stock::text& name, const stock::text& folder, stock::list < stock::text >& made, stock::text& why ) {

	if ( game.module.empty ( ) ) {

		why = stock::text ( "the project has no code folder; set one in the project settings first" );

		return false;

	}

	stock::text module = stock::path_normalize ( project_path ( game, game.module ) );
	stock::text into = folder.empty ( ) ? module : stock::path_normalize ( folder );
	stock::text own = stock::path_join ( into, name );
	stock::text place;

	if ( !sketching_name_fits ( name, why ) )
		return false;

	if ( ( into != module && !stock::path_holds ( module, into ) ) || !stock::path_relative_to ( own, module, place ) ) {

		why = stock::text ( "code goes in the game's code folder" );

		return false;

	}

	if ( os::file_exists ( own ) || os::file_is_folder ( own ) ) {

		why = stock::writer ( ).add ( place ).add ( " is already there" ).take ( );

		return false;

	}

	place = stock::writer ( ).add ( place ).letter ( '/' ).take ( );

	for ( const sketch_file& one : kind.files ) {

		if ( !one.path )
			continue;

		stock::text path = stock::path_join ( own, sketching_fill ( one.path, name, place ) );

		if ( !starter_folder ( own, why ) || !starter_folder ( stock::path_parent ( path ), why ) || !starter_write ( path, sketching_fill ( one.letters, name, place ).get ( ), why ) )
			return false;

		made.push ( path );

	}

	return true;

}

bool workshop::sketching_new ( action_context& at, const action_values& given, action_result& out ) {

	const sketch_kind* kind = sketching_find ( stock::text ( given.get ( "kind" ) ) );
	stock::text name ( given.get ( "name" ) );
	stock::text folder ( given.get ( "folder" ) );
	stock::list < stock::text > made;

	if ( !kind ) {

		out.message = stock::writer ( ).add ( "pick one of " ).add ( SKETCHING_KINDS ).take ( );

		return false;

	}

	if ( !folder.empty ( ) && !stock::path_is_absolute ( folder ) )
		folder = stock::path_join ( project_path ( *at.game, at.game->module ), folder );

	if ( !sketching_make ( *at.game, *kind, name, folder, made, out.message ) )
		return false;

	out.value = made.back ( );
	out.message = stock::writer ( ).add ( "made the " ).add ( kind->key ).letter ( ' ' ).add ( name ).take ( );

	return true;

}