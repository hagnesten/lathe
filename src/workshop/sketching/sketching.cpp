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
	},
	{
		.key = "match",
		.title = "Match",
		.about = "Rounds, sides, scores and coming back, for a game with players against each other",
		.files = {
			{
				"parts/parts.h",
				"#pragma once\n"
				"\n"
				"#include \"lathe.h\"\n"
				"\n"
				"namespace % {\n"
				"\n"
				"\tconstexpr int32_t NOBODY = -1;\n"
				"\n"
				"\tenum match_phase : int32_t {\n"
				"\n"
				"\t\tWARMUP,\n"
				"\t\tPLAYING,\n"
				"\t\tBETWEEN_ROUNDS,\n"
				"\t\tFINISHED\n"
				"\n"
				"\t};\n"
				"\n"
				"\tstruct [[lathe::component ( replicated )]] board {\n"
				"\n"
				"\t\t[[lathe::unit ( \"s\" ), lathe::tip ( \"How long a round lasts\" )]] float round_time = 90.0f;\n"
				"\t\t[[lathe::unit ( \"s\" ), lathe::tip ( \"The wait between two rounds\" )]] float between_time = 4.0f;\n"
				"\t\t[[lathe::unit ( \"s\" ), lathe::tip ( \"How soon a player is back; 0 waits for the next round\" )]] float back_time = 0.0f;\n"
				"\t\t[[lathe::tip ( \"Rounds a side needs to win the match\" )]] int32_t rounds_to_win = 3;\n"
				"\t\t[[lathe::unit ( \"s\" ), lathe::tip ( \"Time left in this phase; at the start, the warmup\" )]] float time_left = 3.0f;\n"
				"\t\tint32_t phase = WARMUP;\n"
				"\t\tint32_t round = 0;\n"
				"\t\tint32_t winner = NOBODY;\n"
				"\n"
				"\t};\n"
				"\n"
				"\tstruct [[lathe::component ( replicated )]] side {\n"
				"\n"
				"\t\tint32_t number = 0;\n"
				"\t\tint32_t points = 0;\n"
				"\t\tint32_t wins = 0;\n"
				"\n"
				"\t};\n"
				"\n"
				"\tstruct [[lathe::component ( replicated )]] contender {\n"
				"\n"
				"\t\t[[lathe::tip ( \"The number of the side they play for\" )]] int32_t side = 0;\n"
				"\t\tint32_t knockouts = 0;\n"
				"\t\tint32_t losses = 0;\n"
				"\t\tfloat waited = 0.0f;\n"
				"\t\tbool alive = true;\n"
				"\t\tbool placed = false;\n"
				"\n"
				"\t};\n"
				"\n"
				"\tstruct [[lathe::component]] start_place {\n"
				"\n"
				"\t\t[[lathe::tip ( \"The number of the side that starts here\" )]] int32_t side = 0;\n"
				"\n"
				"\t};\n"
				"\n"
				"\tstruct [[lathe::event]] knocked_out {\n"
				"\n"
				"\t\tlathe::entity who;\n"
				"\t\tlathe::entity by;\n"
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
				"\t[[lathe::system ( after_tick )]]\n"
				"\tvoid %_count ( lathe::events < knocked_out > seen, lathe::query < contender& > players, lathe::query < side& > sides, lathe::query < const board& > boards, const lathe::network& net );\n"
				"\n"
				"\t[[lathe::system ( after_tick, after ( %_count ) )]]\n"
				"\tvoid %_clock ( lathe::query < board& > boards, lathe::query < side& > sides, lathe::query < contender& > players, const lathe::network& net, const lathe::tick& now );\n"
				"\n"
				"\t[[lathe::system ( after_tick, after ( %_clock ) )]]\n"
				"\tvoid %_return ( lathe::query < const board& > boards, lathe::query < contender& > players, const lathe::network& net, const lathe::tick& now );\n"
				"\n"
				"\t[[lathe::system ( after_tick, after ( %_return ) )]]\n"
				"\tvoid %_place ( lathe::query < lathe::entity, contender&, lathe::position& > players, lathe::query < const start_place&, const lathe::position& > places, const lathe::network& net );\n"
				"\n"
				"\tvoid begin_round ( board& match, lathe::query < side& >& sides, lathe::query < contender& >& players );\n"
				"\n"
				"\tvoid end_round ( board& match, lathe::query < side& >& sides, int32_t winner );\n"
				"\n"
				"\tbool one_side_left ( lathe::query < side& >& sides, lathe::query < contender& >& players, int32_t& winner );\n"
				"\n"
				"\tint32_t most_points ( lathe::query < side& >& sides );\n"
				"\n"
				"}"
			},
			{
				"rules/rules.cpp",
				"#include \"@rules/rules.h\"\n"
				"\n"
				"void %::%_count ( lathe::events < knocked_out > seen, lathe::query < contender& > players, lathe::query < side& > sides, lathe::query < const board& > boards, const lathe::network& net ) {\n"
				"\n"
				"\tbool playing = false;\n"
				"\n"
				"\tfor ( auto [ match ] : boards )\n"
				"\t\tplaying = match.phase == PLAYING;\n"
				"\n"
				"\tif ( !playing || net.role == lathe::NETWORK_CLIENT )\n"
				"\t\treturn;\n"
				"\n"
				"\tfor ( const knocked_out& one : seen ) {\n"
				"\n"
				"\t\tauto hit = players.find ( one.who );\n"
				"\t\tauto from = players.find ( one.by );\n"
				"\n"
				"\t\tif ( !hit )\n"
				"\t\t\tcontinue;\n"
				"\n"
				"\t\tauto [ fallen ] = *hit;\n"
				"\n"
				"\t\tif ( !fallen.alive )\n"
				"\t\t\tcontinue;\n"
				"\n"
				"\t\tfallen.alive = false;\n"
				"\t\tfallen.waited = 0.0f;\n"
				"\t\tfallen.losses++;\n"
				"\n"
				"\t\tif ( !from )\n"
				"\t\t\tcontinue;\n"
				"\n"
				"\t\tauto [ scorer ] = *from;\n"
				"\n"
				"\t\tif ( scorer.side == fallen.side )\n"
				"\t\t\tcontinue;\n"
				"\n"
				"\t\tscorer.knockouts++;\n"
				"\n"
				"\t\tfor ( auto [ team ] : sides )\n"
				"\t\t\tif ( team.number == scorer.side )\n"
				"\t\t\t\tteam.points++;\n"
				"\n"
				"\t}\n"
				"\n"
				"}\n"
				"\n"
				"void %::%_clock ( lathe::query < board& > boards, lathe::query < side& > sides, lathe::query < contender& > players, const lathe::network& net, const lathe::tick& now ) {\n"
				"\n"
				"\tif ( net.role == lathe::NETWORK_CLIENT )\n"
				"\t\treturn;\n"
				"\n"
				"\tfor ( auto [ match ] : boards ) {\n"
				"\n"
				"\t\tif ( match.phase == FINISHED )\n"
				"\t\t\tcontinue;\n"
				"\n"
				"\t\tmatch.time_left -= static_cast < float > ( now.step );\n"
				"\n"
				"\t\tint32_t winner = NOBODY;\n"
				"\t\tbool time_is_up = match.time_left <= 0.0f;\n"
				"\n"
				"\t\tif ( match.phase != PLAYING ) {\n"
				"\n"
				"\t\t\tif ( time_is_up )\n"
				"\t\t\t\tbegin_round ( match, sides, players );\n"
				"\n"
				"\t\t} else if ( match.back_time <= 0.0f && one_side_left ( sides, players, winner ) ) {\n"
				"\n"
				"\t\t\tend_round ( match, sides, winner );\n"
				"\n"
				"\t\t} else if ( time_is_up ) {\n"
				"\n"
				"\t\t\tend_round ( match, sides, most_points ( sides ) );\n"
				"\n"
				"\t\t}\n"
				"\n"
				"\t}\n"
				"\n"
				"}\n"
				"\n"
				"void %::%_return ( lathe::query < const board& > boards, lathe::query < contender& > players, const lathe::network& net, const lathe::tick& now ) {\n"
				"\n"
				"\tif ( net.role == lathe::NETWORK_CLIENT )\n"
				"\t\treturn;\n"
				"\n"
				"\tfor ( auto [ match ] : boards ) {\n"
				"\n"
				"\t\tif ( match.phase != PLAYING || match.back_time <= 0.0f )\n"
				"\t\t\tcontinue;\n"
				"\n"
				"\t\tfor ( auto [ player ] : players ) {\n"
				"\n"
				"\t\t\tif ( player.alive )\n"
				"\t\t\t\tcontinue;\n"
				"\n"
				"\t\t\tplayer.waited += static_cast < float > ( now.step );\n"
				"\n"
				"\t\t\tif ( player.waited >= match.back_time ) {\n"
				"\n"
				"\t\t\t\tplayer.alive = true;\n"
				"\t\t\t\tplayer.placed = false;\n"
				"\n"
				"\t\t\t}\n"
				"\n"
				"\t\t}\n"
				"\n"
				"\t}\n"
				"\n"
				"}\n"
				"\n"
				"void %::%_place ( lathe::query < lathe::entity, contender&, lathe::position& > players, lathe::query < const start_place&, const lathe::position& > places, const lathe::network& net ) {\n"
				"\n"
				"\tif ( net.role == lathe::NETWORK_CLIENT )\n"
				"\t\treturn;\n"
				"\n"
				"\tfor ( auto [ who, player, position ] : players ) {\n"
				"\n"
				"\t\tif ( player.placed )\n"
				"\t\t\tcontinue;\n"
				"\n"
				"\t\tint32_t before = 0;\n"
				"\t\tint32_t count = 0;\n"
				"\n"
				"\t\tfor ( auto [ other, mate, spot ] : players ) {\n"
				"\n"
				"\t\t\tif ( other == who )\n"
				"\t\t\t\tbreak;\n"
				"\n"
				"\t\t\tif ( mate.side == player.side )\n"
				"\t\t\t\tbefore++;\n"
				"\n"
				"\t\t}\n"
				"\n"
				"\t\tfor ( auto [ place, spot ] : places )\n"
				"\t\t\tif ( place.side == player.side )\n"
				"\t\t\t\tcount++;\n"
				"\n"
				"\t\tif ( count == 0 )\n"
				"\t\t\tcontinue;\n"
				"\n"
				"\t\tint32_t left = before %% count;\n"
				"\n"
				"\t\tfor ( auto [ place, spot ] : places ) {\n"
				"\n"
				"\t\t\tif ( place.side != player.side )\n"
				"\t\t\t\tcontinue;\n"
				"\n"
				"\t\t\tif ( left == 0 )\n"
				"\t\t\t\tposition.value = spot.value;\n"
				"\n"
				"\t\t\tleft--;\n"
				"\n"
				"\t\t}\n"
				"\n"
				"\t\tplayer.placed = true;\n"
				"\n"
				"\t}\n"
				"\n"
				"}\n"
				"\n"
				"void %::begin_round ( board& match, lathe::query < side& >& sides, lathe::query < contender& >& players ) {\n"
				"\n"
				"\tmatch.phase = PLAYING;\n"
				"\tmatch.time_left = match.round_time;\n"
				"\tmatch.winner = NOBODY;\n"
				"\tmatch.round++;\n"
				"\n"
				"\tfor ( auto [ team ] : sides )\n"
				"\t\tteam.points = 0;\n"
				"\n"
				"\tfor ( auto [ player ] : players ) {\n"
				"\n"
				"\t\tplayer.alive = true;\n"
				"\t\tplayer.placed = false;\n"
				"\n"
				"\t}\n"
				"\n"
				"}\n"
				"\n"
				"void %::end_round ( board& match, lathe::query < side& >& sides, int32_t winner ) {\n"
				"\n"
				"\tmatch.phase = BETWEEN_ROUNDS;\n"
				"\tmatch.time_left = match.between_time;\n"
				"\tmatch.winner = winner;\n"
				"\n"
				"\tfor ( auto [ team ] : sides ) {\n"
				"\n"
				"\t\tif ( team.number != winner )\n"
				"\t\t\tcontinue;\n"
				"\n"
				"\t\tteam.wins++;\n"
				"\n"
				"\t\tif ( team.wins >= match.rounds_to_win )\n"
				"\t\t\tmatch.phase = FINISHED;\n"
				"\n"
				"\t}\n"
				"\n"
				"}\n"
				"\n"
				"bool %::one_side_left ( lathe::query < side& >& sides, lathe::query < contender& >& players, int32_t& winner ) {\n"
				"\n"
				"\tint32_t taking_part = 0;\n"
				"\tint32_t standing = 0;\n"
				"\n"
				"\twinner = NOBODY;\n"
				"\n"
				"\tfor ( auto [ team ] : sides ) {\n"
				"\n"
				"\t\tbool has_players = false;\n"
				"\t\tbool has_standing = false;\n"
				"\n"
				"\t\tfor ( auto [ player ] : players ) {\n"
				"\n"
				"\t\t\tif ( player.side != team.number )\n"
				"\t\t\t\tcontinue;\n"
				"\n"
				"\t\t\thas_players = true;\n"
				"\t\t\thas_standing = has_standing || player.alive;\n"
				"\n"
				"\t\t}\n"
				"\n"
				"\t\tif ( has_players )\n"
				"\t\t\ttaking_part++;\n"
				"\n"
				"\t\tif ( has_standing ) {\n"
				"\n"
				"\t\t\tstanding++;\n"
				"\t\t\twinner = team.number;\n"
				"\n"
				"\t\t}\n"
				"\n"
				"\t}\n"
				"\n"
				"\treturn taking_part > 1 && standing < 2;\n"
				"\n"
				"}\n"
				"\n"
				"int32_t %::most_points ( lathe::query < side& >& sides ) {\n"
				"\n"
				"\tint32_t best = 0;\n"
				"\tint32_t winner = NOBODY;\n"
				"\n"
				"\tfor ( auto [ team ] : sides ) {\n"
				"\n"
				"\t\tif ( team.points > best ) {\n"
				"\n"
				"\t\t\tbest = team.points;\n"
				"\t\t\twinner = team.number;\n"
				"\n"
				"\t\t} else if ( team.points == best ) {\n"
				"\n"
				"\t\t\twinner = NOBODY;\n"
				"\n"
				"\t\t}\n"
				"\n"
				"\t}\n"
				"\n"
				"\treturn winner;\n"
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
			.description = "Makes a new piece of the game's code in a folder of its own: a component, a behavior (a component with the system that runs it), a system, a resource, an event, a module with parts and rules, or the rules of a match with rounds, sides and scores. It builds as it is and is the project's to change.",
			.menu = "Game/New/New code",
			.keywords = "create add class script template component behavior system resource event module match rounds teams score respawn spawn game mode rules",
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

		if ( *at == '%' && at [ 1 ] == '%' )
			out.letter ( *at++ );
		else if ( *at == '%' )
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