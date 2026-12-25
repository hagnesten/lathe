#include "tests/labeling_tests/labeling_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "code/build/diagnostics/diagnostics.h"
#include "code/loader/load/load.h"
#include "code/loader/host/host.h"
#include "code/reflect/emit/emit.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

world::field_record* tests::labeling_field ( world::type_registry& types, const char* type, const char* field ) {

	int32_t found = world::types_find ( types, type );

	if ( found == TYPES_NONE )
		return nullptr;

	for ( world::field_record& one : types.types [ found ].fields )
		if ( one.name == field )
			return &one;

	return nullptr;

}

void tests::labeling_reads_ranges_units_and_tips ( check& report ) {

	const char* header =
		"namespace game {\n"
		"struct [[lathe::component]] engine {\n"
		"\t[[lathe::range ( -2, 7.5 ), lathe::unit ( \"m/s\" ), lathe::tip ( \"How \\\"fast\\\" it goes\" )]] float speed = 1.0f;\n"
		"\t[[lathe::hidden]] int32_t count = 0;\n"
		"\tfloat plain = 0.0f;\n"
		"};\n"
		"}\n";
	code::model made;
	code::problems problems;

	if ( !report.expect ( generator_build ( header, "", made, problems ) && problems.errors == 0, "a component with marked fields builds its model" ) )
		return;

	int32_t engine = code::model_find_type ( made, stock::text ( "game::engine" ), stock::text ( ) );

	if ( !report.expect ( engine >= 0 && made.types [ engine ].fields.count ( ) == 3, "with all three fields" ) )
		return;

	const code::model_field& speed = made.types [ engine ].fields [ 0 ];
	const code::model_field& plain = made.types [ engine ].fields [ 2 ];

	report.expect ( speed.least == "-2" && speed.most == "7.5" && speed.unit == "m/s" && speed.tip == "How \"fast\" it goes", "a range, a unit and a tip are read as written" );
	report.expect ( made.types [ engine ].fields [ 1 ].hidden && !speed.hidden, "and only the marked field is hidden" );
	report.expect ( plain.least.empty ( ) && plain.unit.empty ( ) && plain.tip.empty ( ) && !plain.hidden, "a field without marks has none" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] a { [[lathe::range ( 5, 1 )]] float x; };", "", "lathe::range takes two numbers" ), "a range that runs backward is refused" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] a { [[lathe::range ( 5 )]] float x; };", "", "lathe::range takes two numbers" ), "and one with a single number" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] a { [[lathe::unit]] float x; };", "", "lathe::unit takes one text" ), "a unit needs its text" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] a { [[lathe::tip]] float x; };", "", "lathe::tip takes one text" ), "and so does a tip" );

}

void tests::labeling_reads_what_a_save_leaves_out ( check& report ) {

	const char* header =
		"namespace game {\n"
		"struct [[lathe::component]] lamp {\n"
		"\t[[lathe::saved ( off )]] float glow = 1.0f;\n"
		"\t[[lathe::saved]] float oil = 5.0f;\n"
		"\tfloat plain = 0.0f;\n"
		"};\n"
		"}\n";
	code::model made;
	code::problems problems;

	if ( !report.expect ( generator_build ( header, "", made, problems ) && problems.errors == 0, "a component with a field left out of saves builds its model" ) )
		return;

	int32_t lamp = code::model_find_type ( made, stock::text ( "game::lamp" ), stock::text ( ) );

	if ( !report.expect ( lamp >= 0 && made.types [ lamp ].fields.count ( ) == 3, "with all three fields" ) )
		return;

	report.expect ( made.types [ lamp ].fields [ 0 ].unsaved, "saved ( off ) leaves its field out" );
	report.expect ( !made.types [ lamp ].fields [ 1 ].unsaved && !made.types [ lamp ].fields [ 2 ].unsaved, "a plain saved or no mark keeps it" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] a { [[lathe::saved ( never )]] float x; };", "", "lathe::saved takes only off" ), "any other word is refused" );

}

void tests::labeling_reaches_the_engine ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "labeling_reaches_the_engine", tools, sdk, root ) )
		return;

	const char* header =
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::component]] engine {\n"
		"\t[[lathe::range ( -2, 7.5 ), lathe::unit ( \"m/s\" ), lathe::tip ( \"How \\\"fast\\\" it goes\" )]] float speed = 1.0f;\n"
		"\t[[lathe::hidden, lathe::saved ( off )]] int32_t count = 0;\n"
		"};\n"
		"}\n";
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void run ( lathe::query < engine& > all ) {\n"
		"\tfor ( auto [ one ] : all )\n"
		"\t\tone.count++;\n"
		"}\n"
		"}\n";
	code::loaded_module loaded;
	code::build_request asked;
	code::build_result made;
	stock::writer said;
	stock::text why;

	build_write ( root, "game/game.h", header );
	build_write ( root, "game/game.cpp", code );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game/game.h" ) );
	asked.sources.push ( stock::path_join ( root, "game/game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;

	bool built = code::build_module ( tools, asked, made );

	code::problems_write ( made.report, said );

	if ( report.expect ( built && code::load_module ( made.library, 1, loaded, why ), built ? why.get ( ) : said.get ( ) ) ) {

		world::world game;
		world::schedule plan;
		code::module_host host;

		world::world_start ( game );
		code::module_host_start ( host, game, plan );

		if ( report.expect ( code::module_register ( host, loaded.entry, why ), why.get ( ) ) ) {

			const world::field_record* speed = labeling_field ( game.types, "game::engine", "speed" );
			const world::field_record* count = labeling_field ( game.types, "game::engine", "count" );

			report.expect ( speed && speed->least == -2.0 && speed->most == 7.5 && speed->unit == "m/s" && speed->tip == "How \"fast\" it goes", "a compiled game hands its ranges, units and tips to the engine" );
			report.expect ( count && count->hidden && speed && !speed->hidden, "and which fields are hidden" );
			report.expect ( count && count->unsaved && speed && !speed->unsaved, "and which a save leaves out" );

		}

		code::module_host_stop ( host );

	}

	code::load_release ( loaded );
	os::folder_remove_tree ( root );

}

void tests::labeling_shows_in_the_inspector ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );
	world::field_record* amount = labeling_field ( bench.game.types, "health", "amount" );

	if ( !report.expect ( amount != nullptr, "the test component has an amount" ) )
		return;

	amount->least = 0.0;
	amount->most = 10.0;
	amount->unit = stock::text ( "hp" );
	amount->tip = stock::text ( "What is left" );
	workshop::journal_set ( bench.doc, one, "health.amount", "3.5" );
	shell_bench_open ( bench );
	made.selected = one;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node field;
	gui::node unit;
	gui::node name;

	if ( !shell_take ( report, shell_field ( made, "3.5" ), "3.5", field ) || !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "hp" ), "hp", unit ) || !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "Amount" ), "Amount", name ) )
		return;

	float middle = field.y + field.height * 0.5f - unit.y - unit.height * 0.5f;

	report.expect ( unit.x >= field.x + field.width && middle < 1.0f && middle > -1.0f, "the unit stands after the number, centered on it" );
	report.expect ( name.tip == "What is left", "the tip belongs to the field's name" );

	float x = field.x + field.width * 0.5f;
	float y = field.y + field.height * 0.5f;

	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, true );
	shell_frame_point ( made, x + 10.0f, y, true );
	report.expect ( journal_text ( bench ).find ( "health.amount 4.0" ) >= 0, "dragging crosses the range in two hundred pixels" );
	shell_frame_point ( made, x + 900.0f, y, true );
	shell_frame_point ( made, x + 900.0f, y, false );
	shell_frame_point ( made, x + 900.0f, y, false );
	report.expect ( journal_text ( bench ).find ( "health.amount 10.0" ) >= 0, "and stops at its end" );

	amount = labeling_field ( bench.game.types, "health", "amount" );
	amount->hidden = true;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !shell_node ( made, gui::node_kind::TEXT, "Amount" ), "a hidden field has no row" );

}

void tests::labeling_tests ( suite& into ) {

	into.add ( "labeling_reads_ranges_units_and_tips", labeling_reads_ranges_units_and_tips );
	into.add ( "labeling_reads_what_a_save_leaves_out", labeling_reads_what_a_save_leaves_out );
	into.add ( "labeling_reaches_the_engine", labeling_reaches_the_engine );
	into.add ( "labeling_shows_in_the_inspector", labeling_shows_in_the_inspector );

}