#include "tests/handles_tests/handles_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "content/ids/ids.h"
#include "content/sidecars/sidecars.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "world/assets/assets.h"
#include "world/lines/lines.h"
#include "world/patterns/patterns.h"
#include "world/scenes/scenes.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "world/leftovers/leftovers.h"

int32_t tests::handles_type ( world::world& in ) {

	world::type_record record;
	stock::text why;
	int32_t type = TYPES_NONE;

	world::world_start ( in );
	record.name = stock::text ( "test::chest" );
	record.size = 8;
	record.align = 8;
	record.role = world::type_role::COMPONENT;
	record.fields.push ( world::field_make ( "inside", world::field_kind::ASSET, 0 ) );

	world::types_add ( in.types, record, type, why );

	return type;

}

uint64_t tests::handles_key ( const world::world& in, world::entity one, int32_t type ) {

	uint64_t key = 0;

	stock::bytes_copy ( &key, world::world_read ( in, one, type ), 8 );

	return key;

}

bool tests::handles_moved ( const void* given, const stock::text& value, stock::text& id, stock::text& now ) {

	now = id == HANDLES_HERO ? stock::text ( static_cast < const char* > ( given ) ) : value;

	return !id.empty ( );

}

void tests::handles_come_from_the_file_id ( check& report ) {

	world::world in;

	world::world_start ( in );
	report.expect ( world::assets_key ( stock::text ( "hero.png" ), stock::text ( HANDLES_HERO ) ) == 0xda338c6702f824beull, "a handle is the first half of the file's id" );
	report.expect ( world::assets_key ( stock::text ( "hero.png#grid=16x16" ), stock::text ( HANDLES_HERO ) ) != 0xda338c6702f824beull, "a part of a picture has a handle of its own" );
	report.expect ( world::assets_key ( stock::text ( ), stock::text ( ) ) == 0 && world::assets_key ( stock::text ( "a.png" ), stock::text ( ) ) != world::assets_key ( stock::text ( "b.png" ), stock::text ( ) ), "no file is no handle, and files without ids go by their paths" );
	world::assets_learn ( in, stock::text ( "hero.png" ), stock::text ( HANDLES_HERO ) );
	report.expect ( world::assets_find ( in, stock::text ( "hero.png" ) ) == 0xda338c6702f824beull && stock::equal ( world::assets_path ( in, 0xda338c6702f824beull ), "hero.png" ), "a known file is found by its path and gives it back" );
	report.expect ( world::assets_find ( in, stock::text ( "villain.png" ) ) == 0 && stock::equal ( world::assets_path ( in, 5 ), "" ), "a file the game does not have gives no handle" );

}

void tests::handles_are_written_as_paths_and_follow_their_file ( check& report ) {

	const char* scene = "lathe scene 1\nasset \"hero.png\" \"" HANDLES_HERO "\"\n@1 entity\n@1 test::chest.inside \"hero.png\"\n@2 entity\n@2 test::chest.inside \"\"\n@3 entity\n@3 test::chest.inside \"unknown:00000000000000ff\"\n";
	world::world in;
	world::world play;
	world::scene_set set;
	stock::lines_writer saved;
	stock::text why;
	int32_t type = handles_type ( in );

	world::scenes_start ( set, 3 );

	uint32_t opened = world::scenes_load ( in, set, "level", scene, stock::length ( scene ), why );

	if ( !report.expect ( opened != SCENE_NONE, why.get ( ) ) )
		return;

	world::entity one = world::scenes_find ( in, 1 );

	report.expect ( handles_key ( in, one, type ) == 0xda338c6702f824beull && handles_key ( in, world::scenes_find ( in, 2 ), type ) == 0 && handles_key ( in, world::scenes_find ( in, 3 ), type ) == 0xff, "a scene names the file and the field holds its handle" );
	world::scenes_save ( in, opened, saved );
	report.expect ( stock::text ( saved.out.get ( ), saved.out.size ( ) ) == scene, "saving writes the same scene, an unknown handle and the id line included" );
	report.same ( world::assets_follow ( in, handles_moved, "art/hero.png" ), 1, "the field follows the file that moved" );
	report.expect ( handles_key ( in, one, type ) == 0xda338c6702f824beull && stock::equal ( world::assets_path ( in, 0xda338c6702f824beull ), "art/hero.png" ), "its handle stays the same and now names the new place" );

	int32_t there = handles_type ( play );
	world::entity copy = world::world_create_with ( play, &there, 1 );
	stock::table < uint64_t, world::entity > links;

	world::patterns_copy ( in, world::world_read ( in, one, type ), play, world::world_write ( play, copy, there ), in.types.types [ type ], links );
	report.expect ( handles_key ( play, copy, there ) == 0xda338c6702f824beull && stock::equal ( world::assets_path ( play, 0xda338c6702f824beull ), "art/hero.png" ), "a copy into another world holds the same handle and still finds its file" );

	const char* bad = "lathe scene 1\n@9 entity\n@9 test::chest.inside 7\n";
	uint32_t kept = world::scenes_load ( in, set, "bad", bad, stock::length ( bad ), why );
	stock::lines_writer again;

	if ( !report.expect ( kept != SCENE_NONE && handles_key ( in, world::scenes_find ( in, 9 ), type ) == 0 && world::leftovers_count ( in ) == 1, why.empty ( ) ? "a number where a file belongs is not taken for one" : why.get ( ) ) )
		return;

	world::scenes_save ( in, kept, again );
	report.expect ( stock::text ( again.out.get ( ), again.out.size ( ) ).find ( "@9 test::chest.inside 7\n" ) >= 0, again.out.get ( ) );

}

void tests::handles_reach_game_code ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	stock::text root;

	if ( !driver_prepare ( "handles_reach_game_code", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );
	content::sidecar side;
	stock::text why;

	os::folder_create ( module );
	build_write ( module, "game.h",
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::component]] chest { lathe::asset inside; lathe::asset found; int32_t same = 0; int32_t named = 0; int32_t missing = 0; };\n"
		"}\n" );
	build_write ( module, "game.cpp",
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void look ( lathe::query < chest& > chests, lathe::assets files ) {\n"
		"\tfor ( auto [ one ] : chests ) {\n"
		"\t\tconst char* path = files.path ( one.inside );\n"
		"\t\tone.found = files.find ( \"coin.png\" );\n"
		"\t\tone.same = one.found == one.inside;\n"
		"\t\tone.named = path [ 0 ] == 'c' && path [ 4 ] == '.';\n"
		"\t\tone.missing = !files.find ( \"nothing.png\" ).valid ( );\n"
		"\t}\n"
		"}\n"
		"}\n" );
	build_write ( root, "level.scene", "lathe scene 1\nasset \"coin.png\" \"" HANDLES_COIN "\"\n@7 entity\n@7 game::chest.inside \"coin.png\"\n" );
	build_write ( root, "coin.png", "a coin" );
	content::ids_read ( HANDLES_COIN, IDS_LETTERS, side.id );
	side.kind = content::asset_kind::PICTURE;
	content::sidecars_save ( stock::path_join ( root, "coin.png" ), side, why );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Chest" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.content = root;
	asked.out = stock::path_join ( root, "Chest" );
	asked.build = stock::path_join ( root, "objects" );

	bool shipped = ship::ship_make ( asked, tools, made );
	stock::writer said;

	code::problems_write ( made.report, said.add ( made.problem ).letter ( ' ' ) );

	if ( report.expect ( shipped, said.get ( ) ) ) {

		ship::player_state played;

		if ( report.expect ( ship::player_open ( played, made.game, why ) && ship::player_ticks ( played, 1, nullptr ), why.empty ( ) ? "the shipped game opens and runs a tick" : why.get ( ) ) ) {

			int32_t type = world::types_find ( played.play.in->types, "game::chest" );
			const uint8_t* cell = world::world_read ( *played.play.in, world::scenes_find ( *played.play.in, 7 ), type );
			uint64_t keys [ 2 ] = { };
			int32_t seen [ 3 ] = { };

			stock::bytes_copy ( keys, cell, 16 );
			stock::bytes_copy ( seen, cell + 16, 12 );
			report.expect ( keys [ 0 ] == 0x0123456789abcdefull && keys [ 1 ] == keys [ 0 ] && seen [ 0 ] == 1, "game code finds by path the same handle the scene holds" );
			report.expect ( seen [ 1 ] == 1 && seen [ 2 ] == 1, "gets its path back, and no handle for a file the game lacks" );

		}

	}

	os::folder_remove_tree ( root );

}

void tests::handles_tests ( suite& into ) {

	into.add ( "handles_come_from_the_file_id", handles_come_from_the_file_id );
	into.add ( "handles_are_written_as_paths_and_follow_their_file", handles_are_written_as_paths_and_follow_their_file );
	into.add ( "handles_reach_game_code", handles_reach_game_code );

}