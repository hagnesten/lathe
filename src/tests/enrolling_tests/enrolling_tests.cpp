#include "tests/enrolling_tests/enrolling_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "content/ids/ids.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/assets/assets.h"
#include "world/curves/curves.h"
#include "world/scenes/scenes.h"

bool tests::enrolling_type ( world::world& in, stock::text& why ) {

	world::world_start ( in );

	return enrolling_add ( in, why );

}

bool tests::enrolling_add ( world::world& in, stock::text& why ) {

	world::type_record record;
	enrolled_weapon plain = { };
	int32_t type = TYPES_NONE;

	static_assert ( sizeof ( enrolled_weapon ) == ENROLLING_SIZE );
	record.name = stock::text ( "test::weapon" );
	record.size = ENROLLING_SIZE;
	record.align = 8;
	record.role = world::type_role::ROW;
	record.roster = stock::text ( ENROLLING_FILE );
	record.fields.push ( world::field_make ( "title", world::field_kind::LABEL, __builtin_offsetof ( enrolled_weapon, title ) ) );
	record.fields.push ( world::field_make ( "damage", world::field_kind::FLOAT32, __builtin_offsetof ( enrolled_weapon, damage ) ) );
	record.fields.push ( world::field_make ( "level", world::field_kind::INT8, __builtin_offsetof ( enrolled_weapon, level ) ) );
	record.fields.push ( world::field_make ( "rare", world::field_kind::BOOLEAN, __builtin_offsetof ( enrolled_weapon, rare ) ) );
	record.fields.push ( world::field_make ( "shots", world::field_kind::UINT16, __builtin_offsetof ( enrolled_weapon, shots ), 3 ) );
	record.fields.push ( world::field_make ( "tint", world::field_kind::RECORD, __builtin_offsetof ( enrolled_weapon, tint ), 1, in.types.vector4 ) );
	record.fields.push ( world::field_make ( "offset", world::field_kind::RECORD, __builtin_offsetof ( enrolled_weapon, offset ), 1, in.types.vector3 ) );
	record.fields.push ( world::field_make ( "element", world::field_kind::ENUM, __builtin_offsetof ( enrolled_weapon, element ) ) );
	record.fields.push ( world::field_make ( "icon", world::field_kind::ASSET, __builtin_offsetof ( enrolled_weapon, icon ) ) );
	record.fields.push ( world::field_make ( "serial", world::field_kind::UINT64, __builtin_offsetof ( enrolled_weapon, serial ) ) );
	record.fields.push ( world::field_make ( "weight", world::field_kind::FLOAT64, __builtin_offsetof ( enrolled_weapon, weight ) ) );
	record.fields [ 0 ].words = stock::text ( "no title" );
	record.fields [ 1 ].was = stock::text ( "hurt" );
	record.fields [ 5 ].color = true;
	record.fields [ 7 ].names.push ( stock::text ( "FIRE" ) );
	record.fields [ 7 ].names.push ( stock::text ( "ICE" ) );
	plain.damage = 5.0f;
	plain.weight = 1.5;
	record.defaults.add ( reinterpret_cast < const uint8_t* > ( &plain ), ENROLLING_SIZE );

	return world::types_add ( in.types, record, type, why );

}

const world::roster* tests::enrolling_put ( world::world& in, const stock::text& root, const char* words, stock::text& said, bool& fine ) {

	stock::list < play::enroll_note > notes;
	stock::writer out;

	build_write ( root, ENROLLING_FILE, words );
	fine = play::enrolling_load ( in, root, stock::text ( ), notes );

	for ( const play::enroll_note& one : notes )
		out.add ( one.failed ? "failed " : "note " ).add ( one.path ).add ( ": " ).add ( one.words ).letter ( '\n' );

	said = out.take ( );

	return world::rosters_at ( in, world::types_find ( in.types, "test::weapon" ) );

}

void tests::enrolling_fills_every_kind_of_field ( check& report ) {

	world::world in;
	stock::text root;
	stock::text why;
	bool fine = false;

	if ( !report.expect ( os::folder_temp_make ( "lathe-rows", root ) == os::file_error::NONE && enrolling_type ( in, why ), why.get ( ) ) )
		return;

	os::folder_create ( stock::path_join ( root, "data" ) );

	const world::roster* rows = enrolling_put ( in, root,
		"id,title,hurt,level,rare,shots,shots.1,tint,offset.y,element,icon,serial,weight,notes\n"
		"sword,\"The, blade\",12.5,-3,yes,1 2 3,,#ff8000,2,ice,art/sword.png,18446744073709551615,0.1,x\n"
		"bow,,,,,,9,0.5 0.25 1 0.5,,1,,,,\n", why, fine );

	if ( !report.expect ( fine && rows && rows->count == 2, why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	const enrolled_weapon& sword = reinterpret_cast < const enrolled_weapon* > ( rows->first ) [ 0 ];
	const enrolled_weapon& bow = reinterpret_cast < const enrolled_weapon* > ( rows->first ) [ 1 ];
	bool numbers = sword.damage == 12.5f && sword.level == -3 && sword.rare && sword.serial == 18446744073709551615ull && sword.weight == 0.1;

	report.expect ( numbers, "numbers and truths, and a column under a field's earlier name" );
	report.expect ( stock::equal ( sword.title, "The, blade" ) && stock::equal ( bow.title, "no title" ), "words, and the words the code gives for an empty one" );
	report.expect ( sword.shots [ 0 ] == 1 && sword.shots [ 2 ] == 3 && bow.shots [ 0 ] == 0 && bow.shots [ 1 ] == 9, "several values in one column, or one of them in its own" );
	report.expect ( sword.tint [ 0 ] == 1.0f && stock::abs ( sword.tint [ 1 ] - 128.0f / 255.0f ) < 0.0001f && sword.tint [ 3 ] == 1.0f && bow.tint [ 1 ] == 0.25f && bow.tint [ 3 ] == 0.5f, "a color as # and hex digits, or as numbers" );
	report.expect ( sword.offset [ 0 ] == 0.0f && sword.offset [ 1 ] == 2.0f && sword.element == 1 && bow.element == 1, "a part of a vector, and a choice by name or number" );
	report.expect ( sword.icon == world::assets_read ( in, stock::text ( "art/sword.png" ) ) && sword.icon != 0 && bow.icon == 0, "a file by its handle" );
	report.expect ( bow.damage == 5.0f && bow.weight == 1.5 && !bow.rare, "an empty value leaves what the code gives" );
	report.expect ( why == "note data/weapons.csv: test::weapon has no field for the column notes, which is left out\n", why.get ( ) );
	report.expect ( world::rosters_find ( *rows, "bow" ) == 1 && world::rosters_find ( *rows, "axe" ) == -1 && rows->keys [ 0 ] == "sword", "rows are found by their key" );
	os::folder_remove_tree ( root );

}

void tests::enrolling_fills_curves ( check& report ) {

	world::world in;
	world::type_record record;
	content::grid read;
	stock::list < play::enroll_note > notes;
	stock::text why;
	int32_t type = TYPES_NONE;

	world::world_start ( in );
	record.name = stock::text ( "test::falloff" );
	record.size = static_cast < int32_t > ( sizeof ( world::curve ) );
	record.align = 4;
	record.role = world::type_role::ROW;
	record.roster = stock::text ( "data/falloff.csv" );
	record.fields.push ( world::field_make ( "damage", world::field_kind::RECORD, 0, 1, in.types.curve ) );

	if ( !report.expect ( world::types_add ( in.types, record, type, why ), why.get ( ) ) )
		return;

	const char* good = "id,damage\nrifle,0:1 0.5:0.8 1:0.25\npistol,\nsling,2 0 1 0 0 0 0 0 0 3 4 0 0 0 0 0 0\n";

	content::grids_read ( record.roster, reinterpret_cast < const uint8_t* > ( good ), stock::text ( good ).size ( ), read, why );

	world::roster* rows = play::enrolling_make ( in, type, read, notes );

	if ( !report.expect ( rows && rows->count == 3 && notes.empty ( ), notes.empty ( ) ? "a table of curves" : notes [ 0 ].words.get ( ) ) )
		return;

	const world::curve* curves = reinterpret_cast < const world::curve* > ( rows->first );

	report.expect ( curves [ 0 ].keys == 3 && world::curve_sample ( curves [ 0 ], 0.0f ) == 1.0f && world::curve_sample ( curves [ 0 ], 0.5f ) == 0.8f && world::curve_sample ( curves [ 0 ], 1.0f ) == 0.25f, "a place and a level for each key" );
	report.expect ( curves [ 1 ].keys == 0, "an empty value leaves the curve the code gives" );
	report.expect ( curves [ 2 ].keys == 2 && curves [ 2 ].level [ 0 ] == 3.0f && curves [ 2 ].level [ 1 ] == 4.0f, "and all of a curve's numbers still work" );
	report.expect ( world::curve_words ( curves [ 0 ] ) == "0:1 0.5:0.8 1:0.25", world::curve_words ( curves [ 0 ] ).get ( ) );
	stock::destroy ( rows );

	const char* wrong [ ] [ 2 ] = {
		{ "0:1 half:2", "a key of a curve is a place and a level such as 0.5:1, not half:2" },
		{ "0:1 0.5:", "a key of a curve is a place and a level such as 0.5:1, not 0.5:" },
		{ "0:1 :2", "a key of a curve is a place and a level such as 0.5:1, not :2" },
		{ "0:1 0.5", "a key of a curve is a place and a level such as 0.5:1, not 0.5" },
		{ "0:1 1.5:0", "a key of a curve is at a place from 0 to 1, not 1.5" },
		{ "0:1 0:1 0:1 0:1 0:1 0:1 0:1 0:1 1:0", "a curve holds at most eight keys" }
	};

	for ( const auto& one : wrong ) {

		world::curve kept;

		kept.keys = 7;
		report.expect ( !world::curve_scan ( stock::text ( one [ 0 ] ), kept, why ) && why == one [ 1 ] && kept.keys == 7, why.get ( ) );

	}

}

void tests::enrolling_says_what_is_wrong_and_keeps_the_rows ( check& report ) {

	world::world in;
	stock::text root;
	stock::text why;
	bool fine = false;

	if ( !report.expect ( os::folder_temp_make ( "lathe-rows", root ) == os::file_error::NONE && enrolling_type ( in, why ), why.get ( ) ) )
		return;

	os::folder_create ( stock::path_join ( root, "data" ) );

	const world::roster* before = enrolling_put ( in, root, "id,damage\nsword,1\n", why, fine );

	const char* wrong [ ] [ 2 ] = {
		{ "id,damage\nsword,1\nbow,much\n", "line 3, damage of bow: takes a number, not much" },
		{ "id,level\nsword,128\n", "line 2, level of sword: takes a whole number from -128 to 127, not 128" },
		{ "id,serial\nsword,-1\n", "line 2, serial of sword: takes a whole number from 0, not -1" },
		{ "id,rare\nsword,maybe\n", "line 2, rare of sword: takes true or false, not maybe" },
		{ "id,tint\nsword,#12345\n", "line 2, tint of sword: a color is # and 6 or 8 hex digits, not #12345" },
		{ "id,offset\nsword,1 2\n", "line 2, offset of sword: takes 3 values with spaces between them, not 2" },
		{ "id,element\nsword,earth\n", "line 2, element of sword: takes one of FIRE, ICE, not earth" },
		{ "id,damage\nsword,1\nsword,2\n", "line 3 has the same id as line 2: sword" }
	};

	for ( const auto& one : wrong ) {

		const world::roster* now = enrolling_put ( in, root, one [ 0 ], why, fine );

		report.expect ( !fine && now == before && why == stock::writer ( ).add ( "failed data/weapons.csv: " ).add ( one [ 1 ] ).letter ( '\n' ).take ( ), why.get ( ) );

	}

	os::folder_remove_tree ( root );

	stock::list < play::enroll_note > notes;

	report.expect ( !play::enrolling_load ( in, root, stock::text ( ), notes ) && notes.count ( ) == 1 && notes [ 0 ].words == "cannot be read; test::weapon takes its rows from it", "a table that is not there is named with the type that needs it" );

}

void tests::enrolling_shares_rows_between_worlds ( check& report ) {

	world::world authored;
	stock::text root;
	stock::text why;
	bool fine = false;

	if ( !report.expect ( os::folder_temp_make ( "lathe-rows", root ) == os::file_error::NONE && enrolling_type ( authored, why ), why.get ( ) ) )
		return;

	os::folder_create ( stock::path_join ( root, "data" ) );

	const world::roster* rows = enrolling_put ( authored, root, "id,damage\nsword,1\n", why, fine );
	int32_t type = world::types_find ( authored.types, "test::weapon" );

	{

		world::world played;

		enrolling_type ( played, why );
		world::assets_share ( authored, played );
		report.expect ( rows && world::rosters_at ( played, type ) == rows && rows->holders.load ( ) == 2, "a running game reads the same rows, with no copy" );

		const world::roster* now = enrolling_put ( authored, root, "id,damage\nsword,1\nbow,2\n", why, fine );

		report.expect ( now != rows && now->count == 2 && world::rosters_at ( played, type )->count == 1, "a changed file makes new rows, and the old ones live while a world reads them" );
		world::assets_share ( authored, played );
		report.expect ( world::rosters_at ( played, type ) == now, "until it takes the new ones" );
		enrolling_type ( played, why );
		world::rosters_link ( played, type );
		report.expect ( world::rosters_at ( played, type ) == now, "and they stay when new code starts the world over" );

	}

	report.expect ( world::rosters_at ( authored, type )->holders.load ( ) == 1, "a world that ends lets go of them" );
	os::folder_remove_tree ( root );

}

stock::text tests::enrolling_said ( const stock::list < play::enroll_note >& notes ) {

	stock::writer out;

	for ( const play::enroll_note& one : notes )
		out.add ( one.failed ? "failed " : "note " ).add ( one.path ).add ( ": " ).add ( one.words ).letter ( '\n' );

	return out.take ( );

}

void tests::objects_are_read_from_a_folder ( check& report ) {

	world::world in;
	stock::list < play::enroll_note > notes;
	stock::text root;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-objects", root ) == os::file_error::NONE && enrolling_type ( in, why ), why.get ( ) ) )
		return;

	int32_t type = world::types_find ( in.types, "test::weapon" );

	in.types.types [ type ].roster = stock::text ( "data/weapons/" );
	report.expect ( play::enrolling_load ( in, root, stock::text ( ), notes ) && notes.empty ( ) && world::rosters_at ( in, type )->count == 0, "a folder that is not there holds no objects" );
	os::folder_ready ( stock::path_join ( root, "data/weapons/bows" ) );
	build_write ( root, "data/weapons/sword.json", "{\n\t// heavy\n\t\"title\": \"The blade\",\n\t\"hurt\": 12.5,\n\t\"shots\": [ 1, 2, 3 ],\n\t\"offset\": { \"y\": 2 },\n\t\"element\": \"ice\",\n}\n" );
	build_write ( root, "data/weapons/bows/long.json", "{ \"rare\": true }" );
	build_write ( root, "data/weapons/axe.json", "{ }" );
	build_write ( root, "data/weapons/notes.txt", "not an object" );
	build_write ( root, "data/weapons.json", "[ ]" );

	bool fine = play::enrolling_load ( in, root, stock::text ( ), notes );
	const world::roster* rows = world::rosters_at ( in, type );

	if ( report.expect ( fine && notes.empty ( ) && rows && rows->count == 3, enrolling_said ( notes ).get ( ) ) ) {

		const enrolled_weapon* all = reinterpret_cast < const enrolled_weapon* > ( rows->first );

		report.expect ( rows->keys [ 0 ] == "axe" && rows->keys [ 1 ] == "bows/long" && rows->keys [ 2 ] == "sword", "each file is an object named by its path, in order of name" );
		report.expect ( all [ 2 ].damage == 12.5f && all [ 2 ].shots [ 2 ] == 3 && all [ 2 ].offset [ 1 ] == 2.0f && all [ 2 ].element == 1 && stock::equal ( all [ 2 ].title, "The blade" ), "a file gives its values, one of them under a field's earlier name" );
		report.expect ( all [ 1 ].rare && all [ 1 ].damage == 5.0f && all [ 0 ].damage == 5.0f && stock::equal ( all [ 0 ].title, "no title" ), "and what it leaves out is what the code gives" );

	}

	const world::type_record& record = in.types.types [ type ];

	report.expect ( play::enrolling_reads ( in, stock::text ( "data/weapons/bows/long.json" ) ) && play::enrolling_key ( record, stock::text ( "data/weapons/bows/long.json" ) ) == "bows/long", "a changed file is known as one of the folder's" );
	report.expect ( !play::enrolling_reads ( in, stock::text ( "data/weapons/notes.txt" ) ) && !play::enrolling_reads ( in, stock::text ( "data/weapons.json" ) ) && !play::enrolling_reads ( in, stock::text ( "data/weapons/.json" ) ), "and others are not" );
	os::file_remove ( stock::path_join ( root, "data/weapons/sword.json" ) );
	report.expect ( play::enrolling_load ( in, root, stock::text ( "data/weapons/sword.json" ), notes ) && world::rosters_at ( in, type )->count == 2, "a removed file takes its object along" );
	os::folder_remove_tree ( root );

}

void tests::objects_say_what_is_wrong ( check& report ) {

	world::world in;
	stock::list < play::enroll_note > notes;
	stock::text root;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-objects", root ) == os::file_error::NONE && enrolling_type ( in, why ), why.get ( ) ) )
		return;

	int32_t type = world::types_find ( in.types, "test::weapon" );

	in.types.types [ type ].roster = stock::text ( "data/weapons/" );
	os::folder_ready ( stock::path_join ( root, "data/weapons" ) );
	build_write ( root, "data/weapons/axe.json", "{ \"damage\": 1 }" );
	play::enrolling_load ( in, root, stock::text ( ), notes );

	const world::roster* before = world::rosters_at ( in, type );

	const char* wrong [ ] [ 2 ] = {
		{ "{ \"damage\": \"much\" }", "damage: takes a number, not much" },
		{ "{ \"level\": 128 }", "level: takes a whole number from -128 to 127, not 128" },
		{ "{ \"element\": \"earth\" }", "element: takes one of FIRE, ICE, not earth" },
		{ "[ 1 ]", "a file in a folder of objects holds one object, with its values between { and }" }
	};

	for ( const auto& one : wrong ) {

		notes.clear ( );
		build_write ( root, "data/weapons/sword.json", one [ 0 ] );

		bool fine = play::enrolling_load ( in, root, stock::text ( ), notes );
		stock::text said = enrolling_said ( notes );

		report.expect ( !fine && world::rosters_at ( in, type ) == before && said == stock::writer ( ).add ( "failed data/weapons/sword.json: " ).add ( one [ 1 ] ).letter ( '\n' ).take ( ), said.get ( ) );

	}

	os::folder_remove_tree ( root );

}

void tests::enrolling_reaches_a_shipped_game ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	stock::text root;
	stock::text why;

	if ( !driver_prepare ( "enrolling_reaches_a_shipped_game", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );

	os::folder_create ( module );
	os::folder_create ( stock::path_join ( root, "data" ) );
	build_write ( module, "game.h",
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"enum class element : uint8_t { NONE, FIRE, ICE };\n"
		"struct [[lathe::row ( \"data/weapons.csv\" )]] weapon { const char* title = \"plain\"; float damage = 3.0f; lathe::vector3 offset; lathe::asset icon; element kind = element::NONE; };\n"
		"struct [[lathe::row ( \"data/waves/\" )]] wave { int32_t count = 1; lathe::asset banner; };\n"
		"struct [[lathe::component]] arena { float damage = 0.0f; float sum = 0.0f; int32_t rows = 0; int32_t letters = 0; int32_t waves = 0; int32_t missing = 0; lathe::asset icon; [[lathe::object ( wave )]] lathe::asset next; };\n"
		"}\n" );
	build_write ( module, "game.cpp",
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void count_weapons ( lathe::query < arena& > arenas, lathe::rows < weapon > weapons, lathe::rows < wave > waves ) {\n"
		"\tconst weapon* bow = weapons.find ( \"long bow\" );\n"
		"\tfor ( auto [ one ] : arenas ) {\n"
		"\t\tone.rows = weapons.count ( );\n"
		"\t\tone.missing = weapons.find ( \"axe\" ) == nullptr && bow->kind == element::ICE && weapons.key ( bow ) [ 5 ] == 'b';\n"
		"\t\tone.damage = bow ? bow->damage + bow->offset.y : -1.0f;\n"
		"\t\tone.icon = bow ? bow->icon : lathe::asset { };\n"
		"\t\tone.sum = 0.0f;\n"
		"\t\tone.letters = 0;\n"
		"\t\tfor ( const weapon& each : weapons ) {\n"
		"\t\t\tone.sum += each.damage;\n"
		"\t\t\tfor ( const char* at = each.title; *at; at++ )\n"
		"\t\t\t\tone.letters++;\n"
		"\t\t}\n"
		"\t\tone.waves = waves.count ( ) == 2 && waves.find ( one.next ) && !waves.find ( one.icon ) ? waves.find ( one.next )->count : -1;\n"
		"\t}\n"
		"}\n"
		"}\n" );
	build_write ( root, "level.scene", "lathe scene 1\n@7 entity\n@7 game::arena.rows 0\n@7 game::arena.next \"data/waves/first.json\"\n" );
	build_write ( root, "data/weapons.csv", "name,title,damage,offset.y,icon,kind\nsword,Blade,10,,,\nlong bow,,4,0.5,bow.png,ice\n" );
	os::folder_create ( stock::path_join ( root, "data/waves" ) );
	build_write ( root, "data/waves/first.json", "{ \"count\": 6, \"banner\": \"banner.png\" }" );
	build_write ( root, "data/waves/calm.json", "{ }" );
	assets_png ( stock::path_join ( root, "bow.png" ), 4, 4, 90 );
	assets_png ( stock::path_join ( root, "banner.png" ), 4, 4, 90 );
	assets_png ( stock::path_join ( root, "spare.png" ), 4, 4, 90 );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Arena" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.content = root;
	asked.out = stock::path_join ( root, "Arena" );
	asked.build = stock::path_join ( root, "objects" );

	bool shipped = ship::ship_make ( asked, tools, made );
	stock::writer said;

	code::problems_write ( made.report, said.add ( made.problem ).letter ( ' ' ) );

	if ( report.expect ( shipped, said.get ( ) ) ) {

		ship::player_state played;
		bool opened = ship::player_open ( played, made.game, why );
		stock::text beside = stock::path_parent ( made.game );

		if ( report.expect ( opened, opened ? "the shipped game opens" : why.get ( ) ) ) {

			int32_t type = world::types_find ( played.play.in->types, "game::arena" );
			world::entity arena = world::scenes_find ( *played.play.in, 7 );
			float reals [ 2 ] = { };
			int32_t counts [ 4 ] = { };
			uint64_t icon = 0;

			ship::player_ticks ( played, 1, nullptr );

			const uint8_t* cell = world::world_read ( *played.play.in, arena, type );

			stock::bytes_copy ( reals, cell, 8 );
			stock::bytes_copy ( counts, cell + 8, 16 );
			stock::bytes_copy ( &icon, cell + 24, 8 );
			report.expect ( counts [ 0 ] == 2 && counts [ 3 ] == 1 && reals [ 0 ] == 4.5f && reals [ 1 ] == 14.0f, "game code reads every row and finds one by its key" );
			report.expect ( counts [ 1 ] == 10 && counts [ 2 ] == 6, "with its words, and the object a field of a component holds" );
			report.expect ( content::mounting_exists ( stock::path_join ( beside, "banner.png" ) ), "a file only an object names ships too" );
			report.expect ( icon != 0 && stock::text ( world::assets_path ( *played.play.in, icon ) ) == "bow.png", "and a file a row names" );
			report.expect ( content::mounting_exists ( stock::path_join ( beside, "bow.png" ) ) && !content::mounting_exists ( stock::path_join ( beside, "spare.png" ) ), "which ships because the table names it" );

		}

	}

	os::folder_remove_tree ( root );

}

void tests::enrolling_tests ( suite& into ) {

	into.add ( "enrolling_fills_every_kind_of_field", enrolling_fills_every_kind_of_field );
	into.add ( "enrolling_fills_curves", enrolling_fills_curves );
	into.add ( "enrolling_says_what_is_wrong_and_keeps_the_rows", enrolling_says_what_is_wrong_and_keeps_the_rows );
	into.add ( "enrolling_shares_rows_between_worlds", enrolling_shares_rows_between_worlds );
	into.add ( "objects_are_read_from_a_folder", objects_are_read_from_a_folder );
	into.add ( "objects_say_what_is_wrong", objects_say_what_is_wrong );
	into.add ( "enrolling_reaches_a_shipped_game", enrolling_reaches_a_shipped_game );

}