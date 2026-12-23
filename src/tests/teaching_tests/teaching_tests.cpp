#include "tests/teaching_tests/teaching_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "code/reflect/emit/emit.h"
#include "content/checking/checking.h"
#include "content/cooking/noting/noting.h"
#include "content/cooking/serving/serving.h"
#include "content/links/links.h"
#include "content/packs/mounting/mounting.h"
#include "image/decoding/decoding.h"
#include "image/png/png.h"
#include "models/loading/loading.h"
#include "models/stored/stored.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "sound/formats/reading/reading.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/scenes/scenes.h"
#include "world/store/store.h"

void tests::teaching_dots ( const lathe::import_source& from, lathe::import_result& into ) {

	uint8_t pixels [ TEACHING_TESTS_SIDE * TEACHING_TESTS_SIDE * 4 ];

	for ( int32_t i = 0; i < TEACHING_TESTS_SIDE * TEACHING_TESTS_SIDE * 4; i++ )
		pixels [ i ] = i % 4 == 3 ? 255 : from.size > 0 ? from.bytes [ i / 4 % from.size ] : 0;

	into.picture ( TEACHING_TESTS_SIDE, TEACHING_TESTS_SIDE, pixels );

}

void tests::teaching_shed ( const lathe::import_source& from, lathe::import_result& into ) {

	lathe::import_words words = from.words ( );
	lathe::import_word picture;

	while ( words.next ( ) ) {

		lathe::vector3 points [ 3 ];
		lathe::vector2 uvs [ 3 ] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 0.0f, 0.25f } };
		lathe::import_mesh made;

		if ( words.is ( "picture" ) && words.word ( picture ) && words.done ( ) )
			continue;

		if ( !words.is ( "tri" ) || !words.number ( points [ 0 ] ) || !words.number ( points [ 1 ] ) || !words.number ( points [ 2 ] ) || !words.done ( ) )
			return into.fail ( "a line is picture and its name, or tri and nine numbers", words.line );

		made.name = "Side";
		made.points = points;
		made.uvs = uvs;
		made.count = 3;
		made.picture = picture.get ( );
		made.rough = 0.75f;
		into.mesh ( made );

	}

}

void tests::teaching_beep ( const lathe::import_source& from, lathe::import_result& into ) {

	float samples [ TEACHING_TESTS_FRAMES ];

	for ( int32_t i = 0; i < TEACHING_TESTS_FRAMES; i++ )
		samples [ i ] = i % 2 == 0 ? 0.5f : -0.5f;

	into.sound ( 1, from.size > 0 ? 48000 : 0, samples, TEACHING_TESTS_FRAMES );

}

void tests::teaching_loud ( const lathe::import_source& from, lathe::import_result& into ) {

	for ( int64_t i = 0; i < from.size; i++ ) {

		uint8_t letter = from.bytes [ i ] >= 'a' && from.bytes [ i ] <= 'z' ? static_cast < uint8_t > ( from.bytes [ i ] - 32 ) : from.bytes [ i ];

		into.data ( &letter, 1 );

	}

}

void tests::teaching_nothing ( const lathe::import_source&, lathe::import_result& ) {

}

void tests::teaching_wrong ( const lathe::import_source&, lathe::import_result& into ) {

	const lathe::vector3 points [ 3 ] = { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } };
	const uint32_t corners [ 3 ] = { 0, 1, 3 };
	lathe::import_mesh made;

	made.name = "Roof";
	made.points = points;
	made.count = 3;
	made.corners = corners;
	made.corner_count = 3;
	into.mesh ( made );

}

bool tests::teaching_made ( void ( *run ) ( const lathe::import_source& from, lathe::import_result& into ), lathe::import_kind kind, const char* words, stock::list < uint8_t >& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	bytes.add ( reinterpret_cast < const uint8_t* > ( words ), stock::length ( words ) );

	return code::making_run ( reinterpret_cast < void* > ( run ), stock::text ( "it" ), bytes, out, why, kind );

}

content::taught_reader tests::teaching_reader ( const char* ending, uint64_t stamp, const void* owner ) {

	content::taught_reader made;

	made.ending = stock::text ( ending );
	made.kind = content::asset_kind::PICTURE;
	made.stamp = stamp;
	made.make = code::making_run_as < lathe::import_kind::PICTURE >;
	made.run = reinterpret_cast < void* > ( teaching_dots );
	made.owner = owner;

	return made;

}

void tests::importers_are_read_from_code ( check& report ) {

	const char* takes = " void a ( const lathe::import_source& from, lathe::import_result& into ) { }";
	code::model made;
	code::problems problems;
	stock::writer out;
	stock::writer said;

	bool read = generator_build ( "", "namespace game {\n[[lathe::importer ( model, \"hut\", \"shed\", version ( 3 ) )]]\nvoid read_hut ( const lathe::import_source& from, lathe::import_result& into ) { }\n}\n", made, problems );

	code::problems_write ( problems, said );

	if ( !report.expect ( read && made.importers.count ( ) == 1, read ? "an importer is read" : said.get ( ) ) )
		return;

	report.expect ( made.importers [ 0 ].kind == "model" && made.importers [ 0 ].endings.count ( ) == 2 && made.importers [ 0 ].version == "3", "with what it makes, its endings and its version" );

	code::emit_module ( made, out );

	stock::text text ( out.get ( ), out.size ( ) );

	report.expect ( text.find ( "info.run = ::game::read_hut;" ) > 0 && text.find ( "info.ending = \"shed\";" ) > 0 && text.find ( "calls->importer_add ( into, &info )" ) > 0, "the generated code registers it for both" );

	const char* const refused [ 7 ] [ 2 ] = {
		{ "[[lathe::importer ( model )]]", "needs what it makes and the ending" },
		{ "[[lathe::importer ( \"hut\" )]]", "needs what it makes and the ending" },
		{ "[[lathe::importer ( model, \"png\" )]]", "cannot be the ending of an importer" },
		{ "[[lathe::importer ( model, \"scene\" )]]", "cannot be the ending of an importer" },
		{ "[[lathe::importer ( model, \".hut\" )]]", "without its dot" },
		{ "[[lathe::importer ( model, \"hut\", version ( 1.5 ) )]]", "takes a whole number as its version" },
		{ "[[lathe::importer ( model, \"hut\" )]] void b ( const lathe::import_source& from, lathe::import_result& into ) { } [[lathe::importer ( data, \"hut\" )]]", "and so does" }
	};

	for ( const char* const* one : refused )
		report.expect ( generator_refuses ( "", stock::writer ( ).add ( one [ 0 ] ).add ( takes ).get ( ), one [ 1 ] ), one [ 0 ] );

	report.expect ( generator_refuses ( "", "[[lathe::importer ( model, \"hut\" )]] void a ( lathe::import_result& into ) { }", "so it takes const lathe::import_source&" ), "a function that takes something else is refused" );

}

void tests::importers_make_every_kind ( check& report ) {

	stock::list < uint8_t > made;
	stock::text why;
	image::picture picture;
	models::model shape;
	sound::clip clip;

	report.expect ( teaching_made ( teaching_dots, lathe::import_kind::PICTURE, "Az", made, why ) && image::decoding_plain ( made.data ( ), made.count ( ), picture, why ), "a picture is made" );
	report.expect ( picture.width == TEACHING_TESTS_SIDE && picture.pixels && picture.pixels [ 0 ] == 'A' && picture.pixels [ 4 ] == 'z' && picture.pixels [ 7 ] == 255, "with the pixels given" );
	report.expect ( teaching_made ( teaching_shed, lathe::import_kind::MODEL, "picture \"red brick.png\"\n\n  tri 0 0 0  1 0 0  0 2 0\ntri 0,0,1, 1,0,1, 0,1,1\n", made, why ) && models::stored_read ( made.data ( ), made.count ( ), shape, why ), why.empty ( ) ? "a model is made" : why.get ( ) );
	report.expect ( shape.parts.count ( ) == 2 && shape.nodes.count ( ) == 2 && shape.vertices.count ( ) == 6 && shape.high [ 1 ] == 2.0f && shape.high [ 2 ] == 1.0f, "with a part and a node for each mesh" );
	report.expect ( shape.images.count ( ) == 1 && shape.images [ 0 ].name == "red brick.png" && shape.images [ 0 ].bytes.empty ( ) && shape.parts [ 1 ].image == 0, "which name their picture and do not hold it" );
	report.expect ( shape.vertices.count ( ) == 6 && shape.vertices [ 0 ].normal [ 2 ] == 1.0f && shape.vertices [ 2 ].uv [ 1 ] == 0.25f && shape.parts [ 0 ].rough == 0.75f, "faces get their normals, and a picture's top left stays at zero" );
	report.expect ( teaching_made ( teaching_beep, lathe::import_kind::SOUND, "x", made, why ) && sound::reading_clip ( made.data ( ), made.count ( ), clip, why ), "a sound is made" );
	report.expect ( clip.frames == TEACHING_TESTS_FRAMES && clip.sample_rate == 48000 && clip.samples && clip.samples [ 1 ] == -0.5f, "with the samples given" );
	report.expect ( teaching_made ( teaching_loud, lathe::import_kind::DATA, "once", made, why ) && made.count ( ) == 4 && stock::bytes_equal ( made.data ( ), "ONCE", 4 ), "data is made piece by piece" );

}

void tests::importers_say_what_is_wrong ( check& report ) {

	stock::list < uint8_t > made;
	stock::text why;

	report.expect ( !teaching_made ( teaching_shed, lathe::import_kind::MODEL, "tri 0 0 0 1 0 0 0 1 0\n\ntri 0 0\n", made, why ) && why.starts ( "line 3: a line is picture" ) && made.empty ( ), why.get ( ) );
	report.expect ( !teaching_made ( teaching_shed, lathe::import_kind::MODEL, "", made, why ) && why == "the importer gave no model", why.get ( ) );
	report.expect ( !teaching_made ( teaching_nothing, lathe::import_kind::DATA, "", made, why ) && why == "the importer gave no data", why.get ( ) );
	report.expect ( !teaching_made ( teaching_dots, lathe::import_kind::MODEL, "a", made, why ) && why == "the importer is marked model but gave a picture", why.get ( ) );
	report.expect ( !teaching_made ( teaching_wrong, lathe::import_kind::MODEL, "", made, why ) && why == "Roof uses point 3 and has 3", why.get ( ) );
	report.expect ( !teaching_made ( teaching_beep, lathe::import_kind::SOUND, "", made, why ) && why.starts ( "a sound cannot have" ), why.get ( ) );

}

void tests::importers_read_words ( check& report ) {

	const char* letters = "\r\n# note\n  door -1.5e1 7,8  \"two words\" tail\r\n\nend";
	lathe::import_source from;

	from.calls = &code::making_calls;
	from.bytes = reinterpret_cast < const uint8_t* > ( letters );
	from.size = stock::length ( letters );

	lathe::import_words words = from.words ( );
	lathe::import_word word;
	float real = 0.0f;
	int32_t whole = 0;
	lathe::vector2 pair;
	uint32_t raw = 0;

	report.expect ( words.next ( ) && words.line == 2 && words.word ( word ) && stock::equal ( word.get ( ), "#" ), "empty lines are passed and counted" );
	report.expect ( words.next ( ) && words.line == 3 && !words.is ( "doo" ) && !words.is ( "doors" ) && words.is ( "door" ), "a word is matched whole" );
	report.expect ( !words.number ( whole ) || whole == -15, "a number with an exponent is read" );

	words = from.words ( );
	words.next ( );
	words.next ( );
	words.is ( "door" );

	report.expect ( words.number ( real ) && real == -15.0f && words.number ( pair ) && pair.x == 7.0f && pair.y == 8.0f, "numbers stand apart by spaces or commas" );
	report.expect ( !words.number ( real ) && words.word ( word ) && stock::equal ( word.get ( ), "two words" ) && words.is ( "tail" ) && words.done ( ), "a quoted word keeps its spaces" );
	report.expect ( words.next ( ) && words.line == 5 && words.is ( "end" ) && words.done ( ) && !words.next ( ) && !words.next ( ), "and the last line needs no end" );
	report.expect ( from.read ( from.size - 4, raw ) && !from.read ( from.size - 3, raw ) && !from.read ( -1, raw ), "bytes are only read inside the file" );

}

void tests::importers_survive_damaged_files ( check& report ) {

	const char* whole = "picture brick.png\ntri 0 0 0 1 0 0 0 1 0\ntri 0 0 1 1 0 1 0 1 1\n";
	stock::random_state luck = stock::random_seeded ( 91, 4 );
	int32_t fine = 0;
	int32_t silent = 0;

	for ( int32_t turn = 0; turn < TEACHING_TESTS_DAMAGE; turn++ ) {

		stock::list < uint8_t > bytes;
		stock::list < uint8_t > made;
		stock::text why;
		models::model shape;

		bytes.add ( reinterpret_cast < const uint8_t* > ( whole ), stock::length ( whole ) );

		for ( int32_t i = stock::random_range ( luck, 1, 5 ); i > 0; i-- )
			bytes [ stock::random_range ( luck, 0, bytes.count ( ) - 1 ) ] = static_cast < uint8_t > ( stock::random_range ( luck, 0, 255 ) );

		bytes.resize ( stock::random_range ( luck, 0, bytes.count ( ) ) );

		bool read = code::making_run ( reinterpret_cast < void* > ( teaching_shed ), stock::text ( "it" ), bytes, made, why, lathe::import_kind::MODEL );

		fine += read && models::stored_read ( made.data ( ), made.count ( ), shape, why ) ? 1 : 0;
		silent += !read && ( why.empty ( ) || !made.empty ( ) ) ? 1 : 0;

	}

	report.expect ( fine > 0 && silent == 0, "every damaged file is read or refused with a reason" );

}

void tests::importers_go_through_the_cache_and_settings ( check& report ) {

	stock::text root;
	stock::text why;
	stock::list < uint8_t > bytes;
	image::picture picture;
	int32_t owner = 0;

	if ( !report.expect ( os::folder_temp_make ( "lathe-taught", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "wall.dots9" );

	{

		content::serving_hold served;

		served.open ( root );
		os::file_save ( path, "Az", 2 );

		report.expect ( content::kinds_of ( path ) == content::asset_kind::NONE && content::links_role ( path ) == content::link_role::OTHER, "a file no one reads is just a file" );

		content::teaching_add ( teaching_reader ( "dots9", 1, &owner ) );

		int32_t cooked = content::serving_now.cooked.load ( );
		int32_t reused = content::serving_now.reused.load ( );

		report.expect ( content::kinds_of ( path ) == content::asset_kind::PICTURE && content::links_role ( path ) == content::link_role::ASSET && content::kinds_patterns ( ).find ( "*.dots9;" ) >= 0 && content::kinds_patterns_of ( content::asset_kind::PICTURE ).ends ( ";*.dots9" ) && content::kinds_patterns_of ( content::asset_kind::MODEL ).find ( "dots9" ) < 0, "with an importer it is a picture everywhere" );
		report.expect ( content::mounting_load ( path, bytes ) == os::file_error::NONE && image::decoding_plain ( bytes.data ( ), bytes.count ( ), picture, why ) && picture.width == TEACHING_TESTS_SIDE, "and loads as one" );
		report.expect ( content::mounting_load ( path, bytes ) == os::file_error::NONE && content::serving_now.cooked.load ( ) == cooked + 1 && content::serving_now.reused.load ( ) == reused + 1, "the second time from the cache" );

		content::teaching_add ( teaching_reader ( "dots9", 2, &owner ) );

		report.expect ( content::mounting_load ( path, bytes ) == os::file_error::NONE && content::serving_now.cooked.load ( ) == cooked + 2, "changed code imports it again" );

		build_write ( root, "wall.dots9.asset", "lathe asset 1\nid \"0123456789abcdef0123456789abcdef\"\nkind picture\nsetting green \"yes\"\n" );

		stock::list < content::settled_setting > settled;

		report.expect ( content::serving_settled ( path, settled ), "it takes the settings of a picture" );
		report.expect ( content::mounting_load ( path, bytes ) == os::file_error::NONE && image::decoding_plain ( bytes.data ( ), bytes.count ( ), picture, why ) && picture.pixels [ 1 ] == 255 - 'A', "which are applied to what the importer made" );
		content::teaching_drop ( &owner );
		report.expect ( content::kinds_of ( path ) == content::asset_kind::NONE && content::mounting_load ( path, bytes ) == os::file_error::NONE && bytes.count ( ) == 2, "without the importer it is just a file again" );

	}

	os::folder_remove_tree ( root );

}

void tests::importers_come_and_go_with_the_code ( check& report ) {

	int32_t before = 0;
	int32_t after = 0;
	int32_t changes = content::teaching_now.changes.load ( );
	content::taught_reader found;
	stock::text path ( "wall.dots8" );

	content::teaching_add ( teaching_reader ( "dots8", 1, &before ) );
	content::teaching_add ( teaching_reader ( "dots8", 1, &before ) );
	report.same ( content::teaching_now.changes.load ( ) - changes, 1, "the same code registered twice is one change" );
	content::teaching_add ( teaching_reader ( "dots8", 1, &after ) );
	content::teaching_drop ( &before );
	report.expect ( content::teaching_find ( path, found ) && found.owner == &after && content::teaching_now.changes.load ( ) == changes + 1, "code built again without a change to it takes over silently" );
	content::teaching_add ( teaching_reader ( "dots8", 2, &before ) );
	report.expect ( content::teaching_find ( path, found ) && found.stamp == 2 && content::teaching_now.changes.load ( ) == changes + 2, "a change is told" );
	content::teaching_drop ( &before );
	report.expect ( content::teaching_find ( path, found ) && found.stamp == 1 && content::teaching_now.changes.load ( ) == changes + 3, "and taking it back brings the old one back" );
	content::teaching_drop ( &after );
	report.expect ( !content::teaching_find ( path, found ), "until none is left" );

}

void tests::importers_ship_with_the_game ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	stock::text root;
	stock::text why;

	if ( !driver_prepare ( "importers_ship_with_the_game", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );
	stock::list < uint8_t > png;
	image::picture red;

	os::folder_create ( module );
	os::folder_create ( stock::path_join ( root, "data" ) );
	red.create ( 2, 2, image::layout::RGBA8 );
	stock::bytes_fill ( red.pixels, 200, red.bytes ( ) );
	image::png_write ( red, png );
	os::file_save ( stock::path_join ( root, "data/brick.png" ), png.data ( ), png.count ( ) );

	build_write ( module, "game.h",
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::component]] reader { int32_t size = 0; int32_t first = 0; };\n"
		"}\n" );
	build_write ( module, "game.cpp",
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void read_tale ( lathe::query < reader& > readers, lathe::assets files ) {\n"
		"\tlathe::file_data words = files.read ( files.find ( \"data/start.tale\" ) );\n"
		"\tfor ( auto [ one ] : readers ) {\n"
		"\t\tone.size = static_cast < int32_t > ( words.size );\n"
		"\t\tone.first = words.text ( ) [ 0 ];\n"
		"\t}\n"
		"}\n"
		"[[lathe::importer ( data, \"tale\" )]]\n"
		"void import_tale ( const lathe::import_source& from, lathe::import_result& into ) {\n"
		"\tfor ( int64_t i = from.size - 1; i >= 0; i-- )\n"
		"\t\tinto.data ( from.bytes + i, 1 );\n"
		"}\n"
		"[[lathe::importer ( model, \"hut\" )]]\n"
		"void import_hut ( const lathe::import_source& from, lathe::import_result& into ) {\n"
		"\tlathe::import_words words = from.words ( );\n"
		"\twhile ( words.next ( ) ) {\n"
		"\t\tlathe::vector3 points [ 3 ];\n"
		"\t\tif ( !words.is ( \"tri\" ) || !words.number ( points [ 0 ] ) || !words.number ( points [ 1 ] ) || !words.number ( points [ 2 ] ) )\n"
		"\t\t\treturn into.fail ( \"a line is tri and nine numbers\", words.line );\n"
		"\t\tlathe::import_mesh side;\n"
		"\t\tside.points = points;\n"
		"\t\tside.count = 3;\n"
		"\t\tside.picture = \"brick.png\";\n"
		"\t\tinto.mesh ( side );\n"
		"\t}\n"
		"}\n"
		"}\n" );
	build_write ( root, "level.scene", "lathe scene 1\n@7 entity\n@7 game::reader.size 0\n@8 entity\n@8 model_3d.path \"data/shed.hut\"\n" );
	build_write ( root, "data/start.tale", "ecno" );
	build_write ( root, "data/shed.hut", "tri 0 0 0 1 0 0 0 3 0\ntri 0 0\n" );

	os::program_path ( asked.program );
	asked.name = stock::text ( "Tale" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.content = root;
	asked.out = stock::path_join ( root, "Tale" );
	asked.build = stock::path_join ( root, "objects" );

	bool shipped = ship::ship_make ( asked, tools, made );

	report.expect ( !shipped && made.problem.find ( "data/shed.hut" ) >= 0 && made.problem.find ( "line 2: a line is tri and nine numbers" ) >= 0, made.problem.get ( ) );

	build_write ( root, "data/shed.hut", "tri 0 0 0 1 0 0 0 3 0\n" );
	asked.checks.of [ static_cast < int32_t > ( content::check_rule::UNREADABLE ) ] = content::check_level::STOP;
	shipped = ship::ship_make ( asked, tools, made );

	stock::writer said;

	code::problems_write ( made.report, said.add ( made.problem ).letter ( ' ' ) );

	if ( report.expect ( shipped, said.get ( ) ) ) {

		ship::player_state played;
		models::model shape;
		stock::text beside = stock::path_parent ( made.game );
		stock::text shed = stock::path_join ( beside, "data/shed.hut" );
		bool opened = ship::player_open ( played, made.game, why );

		if ( report.expect ( opened, opened ? "the shipped game opens" : why.get ( ) ) ) {

			world::entity reader = world::scenes_find ( *played.play.in, 7 );
			int32_t type = world::types_find ( played.play.in->types, "game::reader" );
			int32_t counts [ 2 ] = { };

			ship::player_ticks ( played, 1, nullptr );
			stock::bytes_copy ( counts, world::world_read ( *played.play.in, reader, type ), 8 );
			report.expect ( counts [ 0 ] == 4 && counts [ 1 ] == 'o', "game code reads what the importer made of its file" );
			report.expect ( models::model_load ( shed, shape, why ) && shape.parts.count ( ) == 1 && shape.high [ 1 ] == 3.0f, why.empty ( ) ? "the model is in the pack as the importer made it" : why.get ( ) );
			report.expect ( shape.images.count ( ) == 1 && shape.images [ 0 ].bytes.count ( ) == png.count ( ), "with the picture it names" );

		}

	}

	report.expect ( content::teaching_kind ( stock::text ( "hut" ) ) == content::asset_kind::NONE, "a closed game leaves no importer behind" );
	os::folder_remove_tree ( root );

}

void tests::teaching_tests ( suite& into ) {

	into.add ( "importers_are_read_from_code", importers_are_read_from_code );
	into.add ( "importers_make_every_kind", importers_make_every_kind );
	into.add ( "importers_say_what_is_wrong", importers_say_what_is_wrong );
	into.add ( "importers_read_words", importers_read_words );
	into.add ( "importers_survive_damaged_files", importers_survive_damaged_files );
	into.add ( "importers_go_through_the_cache_and_settings", importers_go_through_the_cache_and_settings );
	into.add ( "importers_come_and_go_with_the_code", importers_come_and_go_with_the_code );
	into.add ( "importers_ship_with_the_game", importers_ship_with_the_game );

}