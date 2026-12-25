#include "tests/generator_tests/generator_tests.h"
#include "code/reflect/emit/emit.h"
#include "world/layouts/listing/listing.h"
#include "stock/strings/writer/writer.h"

const char* tests::generator_header ( ) {

	return
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"enum class mood : uint8_t { calm, angry };\n"
		"struct [[lathe::value]] lane_pair { int32_t left = 0; int32_t right = 1; };\n"
		"struct [[lathe::component]] mover {\n"
		"\tfloat speed = 4;\n"
		"\tlane_pair lanes;\n"
		"\tmood feeling = mood::calm;\n"
		"\tlathe::entity target;\n"
		"\tlathe::vector3 aim;\n"
		"\t[[lathe::was ( pace )]] double rate = 2;\n"
		"\tint32_t slots [ 3 ];\n"
		"};\n"
		"struct [[lathe::tag]] frozen { };\n"
		"struct [[lathe::resource]] score { int64_t points = 0; };\n"
		"struct [[lathe::event]] bumped { lathe::entity who; int32_t by = 1; };\n"
		"struct [[lathe::component ( frame )]] glow { float amount = 0; };\n"
		"}\n";

}

const char* tests::generator_code ( ) {

	return
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick, before ( count_bumps ) )]]\n"
		"void move_things ( lathe::query < lathe::position&, const mover& > things, const lathe::tick& now, lathe::commands make, lathe::emit < bumped > tell ) {\n"
		"\tfor ( auto [ at, how ] : things )\n"
		"\t\tat.value.x += how.speed * now.step;\n"
		"}\n"
		"[[lathe::system ( after_tick )]]\n"
		"void count_bumps ( lathe::events < bumped > heard, score& total ) {\n"
		"\tfor ( const bumped& one : heard )\n"
		"\t\ttotal.points += one.by;\n"
		"}\n"
		"[[lathe::system ( draw )]]\n"
		"void paint ( lathe::query < const lathe::position&, const glow& > shown ) { }\n"
		"}\n";

}

bool tests::generator_build ( const char* header, const char* code, code::model& out, code::problems& report ) {

	code::source_file header_file;
	code::source_file code_file;
	code::declared_unit header_unit;
	code::declared_unit code_unit;
	stock::list < code::model_source > sources;

	code::source_read ( "game.h", header, stock::length ( header ), header_file, report );
	code::source_read ( "game.cpp", code, stock::length ( code ), code_file, report );

	if ( !code::declare_read ( header_file, header_unit, report ) || !code::declare_read ( code_file, code_unit, report ) )
		return false;

	sources.push ( code::model_source { stock::text ( "game.h" ), &header_unit, true } );
	sources.push ( code::model_source { stock::text ( "game.cpp" ), &code_unit, false } );

	return code::model_build ( "game", sources, out, report );

}

bool tests::generator_refuses ( const char* header, const char* code, const char* says ) {

	code::model made;
	code::problems report;

	return !generator_build ( header, code, made, report ) && report.has ( says );

}

void tests::generator_model_reads_a_module ( check& report ) {

	code::model made;
	code::problems problems;

	report.expect ( generator_build ( generator_header ( ), generator_code ( ), made, problems ) && problems.errors == 0, "a module with every kind of type and system builds its model" );

	int32_t mover = code::model_find_type ( made, stock::text ( "mover" ), stock::text ( "game" ) );
	int32_t pair = code::model_find_type ( made, stock::text ( "game::lane_pair" ), stock::text ( ) );
	int32_t vector3 = code::model_find_type ( made, stock::text ( "lathe::vector3" ), stock::text ( "game" ) );

	int32_t shown = 0;

	for ( int32_t i = 0; i < world::listing_count; i++ )
		shown += world::listing_rows [ i ].options.inner ? 0 : 1;

	report.same ( made.types.count ( ), shown + 6, "every built-in type game code can name and six of the module's" );

	if ( !report.expect ( mover >= 0 && pair >= 0 && vector3 >= 0, "types are found by their short name inside their namespace" ) )
		return;

	const code::model_type& one = made.types [ mover ];

	report.expect ( one.register_name == "game::mover" && one.role == code::model_role::COMPONENT && one.fields.count ( ) == 7, "the component with its qualified name and all seven fields" );

	if ( one.fields.count ( ) == 7 ) {

		report.expect ( one.fields [ 0 ].kind == code::model_kind::FLOAT32 && one.fields [ 1 ].kind == code::model_kind::RECORD && one.fields [ 1 ].record == pair, "numbers and records of the module's own values" );
		report.expect ( one.fields [ 2 ].kind == code::model_kind::UINT8, "an enum is stored as its underlying type" );
		report.expect ( one.fields [ 3 ].kind == code::model_kind::ENTITY && one.fields [ 4 ].kind == code::model_kind::RECORD && one.fields [ 4 ].record == vector3, "entities and the SDK's own values" );
		report.expect ( one.fields [ 5 ].kind == code::model_kind::FLOAT64 && one.fields [ 5 ].was == "pace", "a renamed field remembers its old name" );
		report.expect ( one.fields [ 6 ].kind == code::model_kind::INT32 && one.fields [ 6 ].count == 3, "arrays keep their size" );

	}

	int32_t frozen = code::model_find_type ( made, stock::text ( "game::frozen" ), stock::text ( ) );
	int32_t glow = code::model_find_type ( made, stock::text ( "game::glow" ), stock::text ( ) );

	report.expect ( frozen >= 0 && made.types [ frozen ].role == code::model_role::TAG && made.types [ frozen ].fields.empty ( ), "a tag with no fields" );
	report.expect ( glow >= 0 && made.types [ glow ].frame, "frame state is marked" );
	report.expect ( made.headers.count ( ) == 1 && made.headers [ 0 ] == "game.h", "only headers are included by the generated code" );

	if ( !report.same ( made.systems.count ( ), 3, "three systems" ) )
		return;

	const code::model_system& move = made.systems [ 0 ];
	const code::model_system& count = made.systems [ 1 ];
	const code::model_system& paint = made.systems [ 2 ];

	report.expect ( move.name == "move_things" && move.function == "::game::move_things" && move.when == code::model_phase::TICK && move.before.count ( ) == 1 && move.before [ 0 ] == "count_bumps", "a tick system with its order" );
	report.expect ( move.parameters.count ( ) == 4 && move.parameters [ 0 ].kind == code::parameter_kind::QUERY && move.parameters [ 1 ].kind == code::parameter_kind::RESOURCE_READ && move.parameters [ 2 ].kind == code::parameter_kind::COMMANDS && move.parameters [ 3 ].kind == code::parameter_kind::EMIT, "a query, a resource read, commands and an event sent" );
	report.expect ( move.parameters [ 0 ].terms.count ( ) == 2 && move.parameters [ 0 ].terms [ 0 ].write && !move.parameters [ 0 ].terms [ 1 ].write && move.parameters [ 0 ].terms [ 1 ].type == mover, "the query writes position and reads mover" );
	report.expect ( move.parameters [ 0 ].type_text == "lathe::query < ::lathe::position&, const ::game::mover& >", "parameter types are written out in full" );
	report.expect ( count.when == code::model_phase::AFTER_TICK && count.parameters.count ( ) == 2 && count.parameters [ 0 ].kind == code::parameter_kind::EVENTS && count.parameters [ 1 ].kind == code::parameter_kind::RESOURCE_WRITE, "events read and a resource written" );
	report.expect ( paint.when == code::model_phase::DRAW && paint.parameters.count ( ) == 1 && !paint.parameters [ 0 ].terms [ 0 ].write && !paint.parameters [ 0 ].terms [ 1 ].write, "a draw system that only reads" );

}

void tests::generator_model_reports_mistakes ( check& report ) {

	const char* plain = "namespace game { struct [[lathe::resource]] score { int x; }; struct [[lathe::event]] hit { int x; }; struct [[lathe::component ( frame )]] glow { float a; }; }";

	report.expect ( generator_refuses ( "struct [[lathe::compnent]] a { int x; };", "", "did you mean lathe::component?" ), "a misspelled attribute is named with the closest one" );
	report.expect ( generator_refuses ( "struct [[lathe::tag]] t { int x; };", "", "is a tag and holds no data" ), "a tag with data" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] p { int* x; };", "", "pointer or reference" ), "a pointer field" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] d : other { int x; };", "", "base classes" ), "a base class" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] u { thing x; };", "", "does not know: thing" ), "a field of an unknown type" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] b { int x : 3; };", "", "bit field" ), "a bit field" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] l { lathe::buffer < lathe::text > names; };", "", "stored text or lists; a list holds plain data" ), "a list of text" );
	report.expect ( generator_refuses ( "struct [[lathe::value]] inner { lathe::text name; }; struct [[lathe::value]] outer { inner one; }; struct [[lathe::component]] l { lathe::buffer < outer > rows; };", "", "items that keep text or lists of their own" ), "a list of items with text further in" );
	report.expect ( generator_refuses ( "struct mark { int x; }; struct [[lathe::component]] l { lathe::buffer < mark > marks; };", "", "is marked [[lathe::value]]: mark" ), "a list of a struct nobody marked" );
	report.expect ( generator_refuses ( "struct [[lathe::component ( fast )]] f { int x; };", "", "takes only frame or interpolated" ), "an unknown type option" );
	report.expect ( generator_refuses ( "", "struct [[lathe::component]] c { int x; };", "belongs in a header" ), "a reflected type outside a header" );
	report.expect ( generator_refuses ( plain, "[[lathe::system]] void f ( lathe::commands make ) { }", "needs its phase" ), "a system without a phase" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tik )]] void f ( ) { }", "did you mean tick?" ), "a misspelled phase" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( after_swap, always )]] void f ( ) { }", "runs once around a swap" ), "a swap system marked always" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick, draw )]] void f ( ) { }", "names two phases" ), "two phases" );
	report.expect ( generator_refuses ( "struct [[lathe::event ( to_clients, guessed )]] g { int x; };", "", "needs int32_t guess and int32_t target" ), "a guessed event with nowhere for the number" );
	report.expect ( generator_refuses ( "struct [[lathe::event ( to_server, guessed )]] g { int32_t guess; int32_t target; };", "", "is guessed only when it goes to_clients" ), "a guessed event to the server" );
	report.expect ( generator_refuses ( "struct [[lathe::event ( to_clients, needs ( kick ) )]] g { int x; };", "", "needs a right only when it goes to_server" ), "an event to clients that needs a right" );
	report.expect ( generator_refuses ( "struct [[lathe::event ( to_server, needs )]] g { int x; };", "", "needs with the name of a right" ), "and one that does not name it" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( draw, ahead )]] void f ( ) { }", "only a system of a tick phase can also run ahead" ), "a draw system running ahead" );
	report.expect ( generator_refuses ( plain, "[[lathe::sytem ( tick )]] void f ( ) { }", "did you mean lathe::system?" ), "a misspelled system attribute" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick )]] void f ( lathe::query < const game::glow& > q ) { }", "cannot see frame state" ), "a tick system reading frame state" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( draw )]] void f ( lathe::query < lathe::position& > q ) { }", "draws and cannot write" ), "a draw system writing" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( draw )]] void f ( lathe::commands make ) { }", "draws and cannot change" ), "a draw system with commands" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick, before ( nowhere ) )]] void f ( ) { }", "which is not a system" ), "ordered against a system that is not there" );
	report.expect ( generator_refuses ( plain, "namespace a { [[lathe::system ( tick )]] void f ( ) { } } namespace b { [[lathe::system ( tick )]] void f ( ) { } }", "two systems are named f" ), "two systems with one name" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick )]] void f ( game::score s ) { }", "does not know: game::score" ), "a resource taken by value" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick )]] void f ( lathe::events < game::score > e ) { }", "not an event" ), "events of something that is not an event" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick )]] void f ( lathe::gained < game::hit > e ) { }", "waits for something that is not a component" ), "waiting for an event as if it were a component" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( frame )]] void f ( lathe::lost < lathe::position > e ) { }", "does not run on the tick" ), "waiting for a component outside the tick" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick )]] void f ( lathe::query < game::score& > q ) { }", "not a component" ), "a query of a resource" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick )]] void f ( lathe::query < lathe::entity&, lathe::position& > q ) { }", "without the &" ), "a query that would change which entity a row belongs to" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick )]] void f ( lathe::query < lathe::entity > q ) { }", "without saying which" ), "a query of entities alone" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( frame )]] void f ( lathe::draw paint ) { }", "runs in the draw phase" ), "painting outside the draw phase" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( draw )]] void f ( lathe::sounds noise ) { }", "cannot play sounds" ), "sounds from a draw system" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick )]] void f ( lathe::online party ) { }", "the only one that can host" ), "hosting from a tick system, which prediction runs again" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick )]] void f ( lathe::controls held ) { }", "is not in the frame phase, the only one that reads this player's own controls" ), "reading this player's controls from a tick system" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick )]] void f ( const lathe::view& seen ) { }", "cannot see frame state" ), "the view read on the tick" );
	report.expect ( generator_refuses ( plain, "[[lathe::system ( tick )]] void f ( lathe::cursor& told ) { }", "cannot see frame state" ), "the cursor set on the tick" );

	code::model made;
	code::problems problems;

	generator_build ( "struct [[lathe::compnent]] a { int x; };", "", made, problems );
	report.expect ( problems.items.count ( ) == 1 && problems.items [ 0 ].file == "game.h" && problems.items [ 0 ].line == 1 && problems.items [ 0 ].column > 1, "problems say where" );

}

void tests::generator_warns_of_what_saves_leave_out ( check& report ) {

	const char* header = "namespace game { struct [[lathe::component]] lamp { float glow = 1.0f; static int32_t lit; static constexpr int32_t most = 4; [[lathe::saved ( off )]] static int32_t seen; }; }";
	const char* code =
		"int32_t game::lamp::lit = 0;\n"
		"int32_t score = 0;\n"
		"namespace game {\n"
		"static float times [ 4 ];\n"
		"const int32_t rounds = 3;\n"
		"constexpr float pace = 2.0f;\n"
		"extern int32_t other;\n"
		"[[lathe::saved ( off )]] int32_t drawn = 0;\n"
		"int32_t twice ( int32_t of ) { int32_t made = of * 2; return made; }\n"
		"}\n";
	code::model made;
	code::problems problems;

	report.expect ( generator_build ( header, code, made, problems ) && problems.errors == 0, "a module that keeps things where no save finds them still builds" );
	report.same ( problems.warnings, 3, "with a warning for each" );
	report.expect ( problems.has ( "lit is static, so every entity shares it and saves leave it out" ), "a static member of a component" );
	report.expect ( problems.has ( "score is a variable outside the world" ) && problems.has ( "times is a variable outside the world" ), "and variables of the module" );
	report.expect ( !problems.has ( "most" ) && !problems.has ( "seen" ) && !problems.has ( "rounds" ) && !problems.has ( "pace" ) && !problems.has ( "other" ) && !problems.has ( "drawn" ) && !problems.has ( "made" ), "but not what never changes, is marked, or lives inside a function" );

	for ( const code::problem& one : problems.items )
		if ( one.message.starts ( "score" ) )
			report.expect ( one.file == "game.cpp" && one.line == 2 && one.level == code::problem_level::WARNING, "each says where" );

}

void tests::generator_suggests_close_names ( check& report ) {

	const char* known [ 3 ] = { "tick", "after_tick", "draw" };

	report.same ( code::model_distance ( "kitten", "sitting" ), 3, "edit distance counts changes" );
	report.same ( code::model_distance ( "", "draw" ), 4, "and inserts" );
	report.expect ( code::model_suggest ( "aftr_tick", known, 3 ) == "after_tick", "a close name is suggested" );
	report.expect ( code::model_suggest ( "physics", known, 3 ).empty ( ), "and nothing when nothing is close" );

}

void tests::generator_emits_registration_and_glue ( check& report ) {

	code::model made;
	code::problems problems;
	stock::writer out;

	if ( !report.expect ( generator_build ( generator_header ( ), generator_code ( ), made, problems ), "the module builds its model" ) )
		return;

	code::emit_module ( made, out );

	stock::text text ( out.get ( ), out.size ( ) );
	const char* parts [ 14 ] = {
		"#include \"lathe.h\"\n#include \"game.h\"\n",
		"template < >\nint32_t lathe::id_of < ::game::mover > ( ) {",
		"namespace game {\n\nvoid move_things ( lathe::query < ::lathe::position&, const ::game::mover& > things, const ::lathe::tick& now, lathe::commands make, lathe::emit < ::game::bumped > tell );",
		"\tlathe::query < ::lathe::position&, const ::game::mover& > part_0;\n",
		"\t::game::move_things ( part_0, lathe::resource < ::lathe::tick > ( at, false ), part_2, part_3 );",
		"\t::game::count_bumps ( part_0, lathe::resource < ::game::score > ( at, true ) );",
		"extern \"C\" __declspec ( dllexport ) int32_t lathe_module ( lathe::registry* into ) {",
		"calls->type_find ( into, \"position\" );",
		"__builtin_offsetof ( ::game::mover, rate )",
		"fields [ 5 ].was = \"pace\";",
		"info.clock = lathe::type_clock::FRAME;",
		"info.when = lathe::phase::DRAW;",
		"const lathe::access query_accesses_0 [ 2 ] = { lathe::access::WRITE, lathe::access::READ };",
		"const char* const before [ 1 ] = { \"count_bumps\" };"
	};
	bool all = true;

	for ( const char* part : parts ) {

		if ( text.find ( part ) >= 0 )
			continue;

		report.expect ( false, part );
		all = false;

	}

	report.expect ( all, "the generated code holds its includes, ids, declarations, glue and registration" );
	report.expect ( text.find ( "info.name = \"game::lane_pair\"" ) < text.find ( "info.name = \"game::mover\"" ), "a value registers before the component holding it" );
	report.expect ( text.find ( "info.name = \"game::frozen\"" ) >= 0 && text.find ( "::game::frozen defaults" ) < 0, "a tag has no defaults" );

	stock::writer again;

	code::emit_module ( made, again );
	report.expect ( again.size ( ) == out.size ( ) && text == again.get ( ), "the same model writes the same text" );

}

void tests::generator_orders_records_first ( check& report ) {

	const char* header = "struct [[lathe::value]] c { b inner; }; struct [[lathe::value]] b { a inner; vector_like v; }; struct [[lathe::value]] vector_like { float x; }; struct [[lathe::value]] a { int x; };";
	code::model made;
	code::problems problems;
	stock::list < int32_t > order;

	if ( !report.expect ( generator_build ( header, "", made, problems ), "values declared in any order build" ) )
		return;

	code::emit_order ( made, order );

	int32_t a = code::model_find_type ( made, stock::text ( "a" ), stock::text ( ) );
	int32_t b = code::model_find_type ( made, stock::text ( "b" ), stock::text ( ) );
	int32_t c = code::model_find_type ( made, stock::text ( "c" ), stock::text ( ) );
	int32_t place_a = -1;
	int32_t place_b = -1;
	int32_t place_c = -1;

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		place_a = order [ i ] == a ? i : place_a;
		place_b = order [ i ] == b ? i : place_b;
		place_c = order [ i ] == c ? i : place_c;

	}

	report.same ( order.count ( ), 4, "every module type is placed once and built-ins not at all" );
	report.expect ( place_a >= 0 && place_a < place_b && place_b < place_c, "each record is registered before the types that hold it" );

}

void tests::generator_reads_rays_as_physics_reads ( check& report ) {

	code::model made;
	code::problems problems;
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void look_down ( lathe::query < lathe::position&, const mover& > things, lathe::rays sight ) { }\n"
		"}\n";

	if ( !report.expect ( generator_build ( generator_header ( ), code, made, problems ) && problems.errors == 0 && made.systems.count ( ) == 1, "a system may take lathe::rays" ) )
		return;

	const code::model_system& one = made.systems [ 0 ];
	int32_t tiles = code::model_find_type ( made, stock::text ( "lathe::tile_map_2d" ), stock::text ( ) );
	int32_t colliders = code::model_find_type ( made, stock::text ( "lathe::collider_2d" ), stock::text ( ) );
	bool reads_tiles = false;
	bool reads_colliders = false;
	bool writes = false;

	for ( const code::model_term& term : one.parameters [ 1 ].terms ) {

		reads_tiles = reads_tiles || term.type == tiles;
		reads_colliders = reads_colliders || term.type == colliders;
		writes = writes || term.write;

	}

	report.expect ( one.parameters.count ( ) == 2 && one.parameters [ 1 ].kind == code::parameter_kind::RAYS && reads_tiles && reads_colliders && !writes, "and so reads, never writes, everything a ray can hit: bodies, colliders, tile maps and transforms" );

	stock::writer glue;

	code::emit_glue ( made, 0, glue );
	report.expect ( stock::text ( glue.get ( ) ).find ( "part_1.at = &at;" ) >= 0, "the glue hands the rays the system's context" );
	report.expect ( generator_refuses ( generator_header ( ), "[[lathe::system ( tick, parallel )]] void f ( lathe::query < lathe::position& > q, lathe::family kin ) { }", "moves things" ), "a system split across cores cannot read where others are while it moves them" );
	report.expect ( !generator_refuses ( generator_header ( ), "[[lathe::system ( tick, parallel )]] void f ( lathe::query < const lathe::position& > q, lathe::family kin ) { }", "" ), "but may while it moves nothing" );

}

void tests::generator_gives_systems_random_numbers ( check& report ) {

	code::model made;
	code::problems problems;
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void scatter ( lathe::query < lathe::position&, const mover& > things, lathe::random dice ) { }\n"
		"}\n";

	if ( !report.expect ( generator_build ( generator_header ( ), code, made, problems ) && problems.errors == 0 && made.systems.count ( ) == 1, "a system may take lathe::random" ) )
		return;

	const code::model_parameter& dice = made.systems [ 0 ].parameters [ 1 ];
	int32_t settings = code::model_find_type ( made, stock::text ( "lathe::random_settings" ), stock::text ( ) );
	stock::writer glue;
	bool reads = false;
	bool writes = false;

	for ( const code::model_term& term : dice.terms ) {

		reads = reads || term.type == settings;
		writes = writes || term.write;

	}

	report.expect ( dice.kind == code::parameter_kind::RANDOM && reads && !writes, "and so reads the seed, after any system that sets it" );
	code::emit_glue ( made, 0, glue );
	report.expect ( stock::text ( glue.get ( ) ).find ( "part_1.at = &at;" ) >= 0, "the glue hands it the system's context" );

}

void tests::generator_reads_tiles_with_their_places ( check& report ) {

	code::model made;
	code::problems problems;
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void step_on ( lathe::query < lathe::position&, const mover& > things, lathe::tiles ground, lathe::emit < lathe::lay_2d > lays ) { }\n"
		"}\n";

	if ( !report.expect ( generator_build ( generator_header ( ), code, made, problems ) && problems.errors == 0 && made.systems.count ( ) == 1, "a system may take lathe::tiles and lay tiles with an event" ) )
		return;

	const code::model_system& one = made.systems [ 0 ];
	const char* needed [ 3 ] = { "lathe::tile_map_2d", "lathe::position", "lathe::scale_2d" };
	bool reads [ 3 ] = { };
	bool writes = false;

	for ( const code::model_term& term : one.parameters [ 1 ].terms ) {

		for ( int32_t i = 0; i < 3; i++ )
			reads [ i ] = reads [ i ] || term.type == code::model_find_type ( made, stock::text ( needed [ i ] ), stock::text ( ) );

		writes = writes || term.write;

	}

	report.expect ( one.parameters [ 1 ].kind == code::parameter_kind::TILES && reads [ 0 ] && reads [ 1 ] && reads [ 2 ] && !writes, "and so reads, never writes, the maps and the transforms that place them" );

	stock::writer glue;

	code::emit_glue ( made, 0, glue );
	report.expect ( stock::text ( glue.get ( ) ).find ( "part_1.at = &at;" ) >= 0, "the glue hands the tiles the system's context" );

}

void tests::generator_tests ( suite& into ) {

	into.add ( "generator_model_reads_a_module", generator_model_reads_a_module );
	into.add ( "generator_reads_rays_as_physics_reads", generator_reads_rays_as_physics_reads );
	into.add ( "generator_gives_systems_random_numbers", generator_gives_systems_random_numbers );
	into.add ( "generator_reads_tiles_with_their_places", generator_reads_tiles_with_their_places );
	into.add ( "generator_model_reports_mistakes", generator_model_reports_mistakes );
	into.add ( "generator_warns_of_what_saves_leave_out", generator_warns_of_what_saves_leave_out );
	into.add ( "generator_suggests_close_names", generator_suggests_close_names );
	into.add ( "generator_emits_registration_and_glue", generator_emits_registration_and_glue );
	into.add ( "generator_orders_records_first", generator_orders_records_first );

}