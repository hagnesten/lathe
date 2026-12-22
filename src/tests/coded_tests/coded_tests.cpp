#include "tests/coded_tests/coded_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "code/build/driver/driver.h"
#include "code/loader/load/load.h"
#include "code/reflect/emit/emit.h"
#include "play/hearing/hearing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"

void tests::square_block::run ( lathe::sound_span& span ) {

	for ( int32_t i = 0; i < span.frames; i++ ) {

		span.samples [ 0 ] [ i ] = phase < 0.5f ? 0.5f : -0.5f;
		phase += pitch / span.rate;
		phase = phase >= 1.0f ? phase - 1.0f : phase;

	}

}

void tests::blip_block::run ( lathe::sound_span& span ) {

	for ( int32_t i = 0; i < span.frames; i++, left-- )
		span.samples [ 0 ] [ i ] = 0.25f;

	span.ended = left <= 0;

}

void tests::dim_block::run ( lathe::sound_span& span ) {

	for ( int32_t c = 0; c < span.channels; c++ )
		for ( int32_t i = 0; i < span.frames; i++ )
			span.samples [ c ] [ i ] *= amount;

}

void tests::block_flat ( void*, lathe::sound_span& span ) {

	for ( int32_t i = 0; i < span.frames; i++ )
		span.samples [ 0 ] [ i ] = 0.125f;

}

void tests::coded_all ( stock::list < code::module_block >& into ) {

	code::module_block square = block_of < square_block > ( "square" );
	code::module_block dim = block_of < dim_block > ( "dim" );

	square.knobs.push ( { stock::text ( "pitch" ), 0, 20.0f, 2000.0f, 480.0f } );
	dim.knobs.push ( { stock::text ( "amount" ), 0, 0.0f, 1.0f, 0.5f } );
	into.push ( square );
	into.push ( dim );
	into.push ( block_of < blip_block > ( "blip" ) );

}

void tests::coded_blocks_play_as_sounds ( check& report ) {

	play::hearing_state state;
	stock::list < code::module_block > coded;
	stock::list < float > frames;

	coded_all ( coded );
	state.coded = &coded;
	play::hearing_start ( state, false );
	frames.resize ( CODED_TESTS_FRAMES * 2 );

	int32_t start = state.mixer.latency ( );

	report.expect ( play::hearing_play ( state, "blip.block", "", 1.0f, 1.0f ), "a block plays by its name" );
	state.mixer.mix ( frames.data ( ), CODED_TESTS_FRAMES );
	report.close ( frames [ ( start + 127 ) * 2 ], 0.25 * CODED_TESTS_SIDE, 1e-5, "its last sample is heard" );
	report.expect ( frames [ ( start + 128 ) * 2 ] == 0.0f, "and the voice ends on the frame the block says it did" );
	play::hearing_play ( state, "square.block", "", 1.0f, 1.0f );
	state.mixer.mix ( frames.data ( ), CODED_TESTS_FRAMES );
	report.close ( frames [ ( start + 10 ) * 2 ], 0.5 * CODED_TESTS_SIDE, 1e-5, "480 Hz at 48000 is up for 50 frames" );
	report.close ( frames [ ( start + 60 ) * 2 ], -0.5 * CODED_TESTS_SIDE, 1e-5, "and down for 50" );
	report.close ( frames [ ( start + 110 ) * 2 ], 0.5 * CODED_TESTS_SIDE, 1e-5, "then up again" );

	lathe::sound_request turn;

	turn.act = lathe::sound_act::TUNE;
	turn.name = "square";
	turn.setting = "pitch";
	turn.value = 5000.0f;
	report.expect ( play::hearing_ask ( state, turn ) && stock::float_from_bits ( state.rack.kinds [ 0 ]->knobs [ 0 ].wanted.load ( ) ) == 2000.0f, "game code turns a setting, held to its range" );
	turn.setting = "volume";
	report.expect ( !play::hearing_ask ( state, turn ), "a setting it does not have is refused" );
	state.mixer.mix ( frames.data ( ), CODED_TESTS_FRAMES );

	int32_t turns = 0;

	for ( int32_t i = 1200; i < 2399; i++ )
		turns += frames [ i * 2 ] < 0.0f && frames [ i * 2 + 2 ] > 0.0f ? 1 : 0;

	report.expect ( turns == 49 || turns == 50, "2000 Hz turns up fifty times in 1200 frames" );
	report.expect ( !play::hearing_play ( state, "siren.block", "", 1.0f, 1.0f ) && state.problem.find ( "siren.block" ) > 0, "a block the code does not have is named" );
	play::hearing_stop ( state );

}

void tests::coded_blocks_run_on_a_bus ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-blocks", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text file = stock::path_join ( root, "game.mixer" );
	const char* written = "effect low block code dim amount 0.25\nmood calm\nmood calm effect low block amount 0.75\n";
	play::hearing_state state;
	stock::list < code::module_block > coded;
	stock::list < float > frames;

	coded_all ( coded );
	hearing_write ( file, stock::writer ( ).add ( "lathe mixer 1\nbus low\n" ).add ( written ).get ( ) );
	state.coded = &coded;
	state.root = root;
	state.mixer_file = file;
	play::hearing_start ( state, false );
	frames.resize ( CODED_TESTS_FRAMES * 2 );

	int32_t start = state.mixer.latency ( );

	report.expect ( state.mixer_problem.empty ( ) && sound::desk_text ( state.desk ).find ( "code dim amount 0.25" ) > 0 && sound::desk_text ( state.desk ).find ( "mood calm effect low block amount 0.75" ) > 0, "the mixer file names the block and its settings, and they are written back" );
	play::hearing_play ( state, "square.block", "low", 1.0f, 1.0f );
	state.mixer.mix ( frames.data ( ), CODED_TESTS_FRAMES );
	report.close ( frames [ ( start + 10 ) * 2 ], 0.5 * 0.25 * CODED_TESTS_SIDE, 1e-5, "the bus goes through it at the file's setting" );
	play::hearing_mood ( state, "calm", 0.0f );
	state.mixer.mix ( frames.data ( ), CODED_TESTS_FRAMES );
	report.close ( stock::abs ( frames [ 2000 * 2 ] ), 0.5 * 0.75 * CODED_TESTS_SIDE, 1e-5, "a mood turns it" );
	report.expect ( sound::rig_effect_set ( state.rig, "low", "block", "amount", 7.0f, 0 ) && state.rig.buses [ 1 ].effects [ 0 ].values [ 0 ] == 1.0f, "and game code, held to its range" );
	play::hearing_stop ( state );
	os::folder_remove_tree ( root );

}

void tests::coded_blocks_play_on_through_new_code ( check& report ) {

	play::hearing_state state;
	stock::list < code::module_block > coded;
	stock::list < float > frames;

	coded_all ( coded );
	state.coded = &coded;
	play::hearing_start ( state, false );
	frames.resize ( CODED_TESTS_FRAMES * 2 );
	play::hearing_play ( state, "square.block", "", 1.0f, 1.0f );
	state.mixer.mix ( frames.data ( ), CODED_TESTS_FRAMES );
	play::blocks_drop ( state.rack );
	coded [ 0 ].run = block_flat;
	play::hearing_code ( state );
	state.mixer.mix ( frames.data ( ), CODED_TESTS_FRAMES );
	report.close ( frames [ 2000 * 2 ], 0.125 * CODED_TESTS_SIDE, 1e-5, "new code with the same data takes over the sound that plays" );
	play::blocks_drop ( state.rack );
	coded [ 0 ] = block_of < blip_block > ( "square" );
	play::hearing_code ( state );
	state.mixer.mix ( frames.data ( ), CODED_TESTS_FRAMES );
	report.expect ( frames [ 2000 * 2 ] == 0.0f && state.rack.voices [ 0 ]->source.users.load ( ) == 0, "with other data the sound ends, since what it kept no longer fits" );
	play::hearing_play ( state, "square.block", "", 1.0f, 1.0f );
	state.mixer.mix ( frames.data ( ), CODED_TESTS_FRAMES );
	report.close ( frames [ ( state.mixer.latency ( ) + 20 ) * 2 ], 0.25 * CODED_TESTS_SIDE, 1e-5, "and the next one runs the new code" );
	play::blocks_drop ( state.rack );
	coded.remove ( 0 );
	play::hearing_code ( state );
	report.expect ( !play::hearing_play ( state, "square.block", "", 1.0f, 1.0f ), "a block taken out of the code no longer plays" );
	play::hearing_stop ( state );

}

void tests::coded_blocks_are_read_from_code ( check& report ) {

	code::model made;
	code::problems problems;
	stock::writer out;
	stock::writer said;

	bool read = generator_build ( "namespace game {\nstruct [[lathe::sound_block ( stereo )]] siren {\n[[lathe::setting ( -20, 2000.5f )]] float pitch = 440;\nfloat phase = 0;\nvoid run ( lathe::sound_span& span );\n};\n}\n", "", made, problems );

	code::problems_write ( problems, said );

	if ( !report.expect ( read && made.blocks.count ( ) == 1 && made.blocks [ 0 ].knobs.count ( ) == 1, read ? "a sound block and its setting are read" : said.get ( ) ) )
		return;

	report.expect ( made.blocks [ 0 ].stereo && made.blocks [ 0 ].register_name == "siren" && made.blocks [ 0 ].knobs [ 0 ].least == "-20" && made.blocks [ 0 ].knobs [ 0 ].most == "2000.5f", "with its range, below zero too" );
	code::emit_module ( made, out );

	stock::text text ( out.get ( ), out.size ( ) );

	report.expect ( text.find ( "static_cast < ::game::siren* > ( self )->run ( span );" ) > 0 && text.find ( "calls->block_add ( into, &info )" ) > 0, "the generated code registers it" );
	report.expect ( generator_refuses ( "struct [[lathe::sound_block]] a { [[lathe::setting ( 1, 0 )]] float b = 0; void run ( lathe::sound_span& span ); };", "", "needs its least and most" ), "a range that runs backwards is refused" );
	report.expect ( generator_refuses ( "struct [[lathe::sound_block]] a { [[lathe::setting ( 0, 1 )]] int32_t b = 0; void run ( lathe::sound_span& span ); };", "", "which is one float" ), "so is a setting that is no float" );
	report.expect ( generator_refuses ( "struct [[lathe::sound_block]] a { float b = 0; };", "", "needs void run" ), "and a block that does nothing" );
	report.expect ( generator_refuses ( "", "struct [[lathe::sound_block]] a { void run ( lathe::sound_span& span ); };", "belongs in a header" ), "and one outside a header" );

}

void tests::coded_blocks_build_with_the_game ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "coded_blocks_build_with_the_game", tools, sdk, root ) )
		return;

	code::loaded_module loaded;
	code::build_request asked;
	code::build_result made;
	stock::text why;

	build_write ( root, "game.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::sound_block]] ramp {\n[[lathe::setting ( 0, 1 )]] float top = 0.5f;\nint32_t at = 0;\nvoid run ( lathe::sound_span& span ) {\n\tfor ( int32_t i = 0; i < span.frames; i++, at++ )\n\t\tspan.samples [ 0 ] [ i ] = top * static_cast < float > ( at ) / 1000.0f;\n\tspan.ended = at >= 960;\n}\n};\n}\n" );
	build_write ( root, "game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::system ( tick )]]\nvoid idle ( ) { }\n}\n" );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game.h" ) );
	asked.sources.push ( stock::path_join ( root, "game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;
	asked.debug_info = false;

	bool opened = code::build_module ( tools, asked, made ) && code::load_module ( made.library, 1, loaded, why );
	stock::writer said;

	code::problems_write ( made.report, said );

	if ( report.expect ( opened, why.empty ( ) ? said.get ( ) : why.get ( ) ) ) {

		world::world game;
		world::schedule plan;
		code::module_host host;
		play::hearing_state state;
		stock::list < float > frames;

		world::world_start ( game );
		code::module_host_start ( host, game, plan );
		report.expect ( code::module_register ( host, loaded.entry, why ) && host.blocks.count ( ) == 1, why.empty ( ) ? "the game's block registers" : why.get ( ) );
		state.coded = &host.blocks;
		play::hearing_start ( state, false );
		frames.resize ( CODED_TESTS_FRAMES * 2 );
		play::hearing_play ( state, "ramp.block", "", 1.0f, 1.0f );
		state.mixer.mix ( frames.data ( ), CODED_TESTS_FRAMES );
		report.close ( frames [ ( state.mixer.latency ( ) + 800 ) * 2 ], 0.4 * CODED_TESTS_SIDE, 1e-5, "and what it computes is heard" );
		report.expect ( frames [ ( state.mixer.latency ( ) + 960 ) * 2 ] == 0.0f, "until it ends" );
		play::hearing_stop ( state );
		code::module_host_stop ( host );

	}

	code::load_release ( loaded );
	os::folder_remove_tree ( root );

}

void tests::coded_tests ( suite& into ) {

	into.add ( "coded_blocks_play_as_sounds", coded_blocks_play_as_sounds );
	into.add ( "coded_blocks_run_on_a_bus", coded_blocks_run_on_a_bus );
	into.add ( "coded_blocks_play_on_through_new_code", coded_blocks_play_on_through_new_code );
	into.add ( "coded_blocks_are_read_from_code", coded_blocks_are_read_from_code );
	into.add ( "coded_blocks_build_with_the_game", coded_blocks_build_with_the_game );

}