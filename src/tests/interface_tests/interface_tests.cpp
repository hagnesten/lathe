#include "tests/interface_tests/interface_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "fonts/builtin/pixel/pixel.h"
#include "gui/widgets/slider/slider.h"
#include "code/loader/load/load.h"
#include "world/resources/resources.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit tests::interface_ids tests::interface_known;

void tests::interface_menu_glue ( lathe::context& at ) {

	lathe::ui screen;
	lathe::tick now;
	const void* found = at.calls->resource ( &at, interface_known.tick, false );
	stock::writer said;

	if ( found )
		stock::bytes_copy ( &now, found, sizeof ( lathe::tick ) );

	said.add ( "Tick " ).number ( now.number );
	screen.at = &at;
	screen.panel ( "menu" );
	screen.label ( said.get ( ), 0, "tick" );

	if ( screen.button ( "Resume" ) )
		screen.press ( "resume" );

	if ( screen.button ( "Quit" ) )
		screen.press ( "quit" );

	screen.end ( );
	screen.size ( 160.0f, 0.0f );

}

int32_t tests::interface_menu_entry ( lathe::registry* into ) {

	const lathe::engine* calls = into->calls;
	lathe::system_info menu;

	interface_known.tick = calls->type_find ( into, "tick" );

	const int32_t reads [ 1 ] = { interface_known.tick };

	menu.name = "interface_menu";
	menu.when = lathe::phase::FRAME;
	menu.run = interface_menu_glue;
	menu.reads = reads;
	menu.read_count = 1;

	return interface_known.tick >= 0 && calls->system_add ( into, &menu ) >= 0 ? 0 : 1;

}

bool tests::interface_menu_start ( interface_menu& menu, check& report ) {

	stock::text why;
	stock::list < code::module_entry > modules;
	const char* controls = "lathe actions 1\naction resume button 0\naction quit button 1\nbind resume key \"Enter\"\nbind quit key \"Escape\"\n";

	world::world_start ( menu.authored );
	code::module_host_start ( menu.authoring, menu.authored, menu.plan );
	modules.push ( interface_menu_entry );

	if ( !report.expect ( fonts::pixel_font_open ( menu.font_bytes, menu.font ), "the pixel font opens" ) )
		return false;

	if ( !report.expect ( code::module_register ( menu.authoring, interface_menu_entry, why ), "the menu module registers" ) )
		return false;

	if ( !report.expect ( play::play_controls ( menu.play, controls, stock::length ( controls ), why ), "the action file reads" ) )
		return false;

	if ( !report.expect ( play::play_start ( menu.play, menu.authored, modules ), menu.play.problem.get ( ) ) )
		return false;

	menu.job.play = &menu.play;
	menu.job.screen.font = &menu.font;
	menu.job.screen.stage = &menu.play.stage;

	return true;

}

bool tests::interface_job_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	interface_job& job = *static_cast < interface_job* > ( given );
	play::play_state& state = *job.play;

	play::play_draw ( *state.in, state.plan, state.host, job.screen, paint, 0.0f, 0.0f, INTERFACE_TEST_WIDTH, INTERFACE_TEST_HEIGHT, 0.0, nullptr );

	return true;

}

bool tests::interface_frame ( gpu::device on, interface_job& job, float x, float y, bool down, stock::list < uint8_t >& pixels ) {

	gui::pointer_state& pointer = job.play->stage.pointer;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	stock::text why;

	pointer.x = x;
	pointer.y = y;
	pointer.inside = x >= 0.0f;
	pointer.down = down;

	return graphics::offscreen_draw ( on, INTERFACE_TEST_WIDTH, INTERFACE_TEST_HEIGHT, clear, interface_job_fill, &job, pixels, why );

}

const gui::node* tests::interface_find ( const gui::stage& on, gui::node_kind kind, const char* words ) {

	for ( const gui::node& one : on.ui.nodes )
		if ( one.kind == kind && ( !words || one.words == words ) )
			return &one;

	return nullptr;

}

bool tests::interface_bench_add ( lathe::context* at, const lathe::ui_item* item, lathe::ui_result* out ) {

	return gui::stage_add ( *static_cast < gui::stage* > ( at->self ), *item, *out );

}

void tests::interface_bench_set ( lathe::context* at, lathe::ui_property what, const float* values, int32_t count ) {

	gui::stage_set ( *static_cast < gui::stage* > ( at->self ), what, values, count );

}

bool tests::interface_bench_press ( lathe::context* at, const char* action ) {

	return gui::stage_press ( *static_cast < gui::stage* > ( at->self ), action );

}

bool tests::interface_bench_start ( interface_bench& bench ) {

	bench.calls.ui_add = interface_bench_add;
	bench.calls.ui_set = interface_bench_set;
	bench.calls.ui_press = interface_bench_press;
	bench.at.calls = &bench.calls;
	bench.at.self = &bench.on;
	bench.screen.at = &bench.at;

	return fonts::pixel_font_open ( bench.font_bytes, bench.font );

}

void tests::interface_bench_frame ( interface_bench& bench, float x, float y, bool down ) {

	const lathe::ui& screen = bench.screen;

	bench.on.pointer.x = x;
	bench.on.pointer.y = y;
	bench.on.pointer.inside = x >= 0.0f;
	bench.on.pointer.down = down;
	gui::stage_begin ( bench.on, &bench.font, 1u, INTERFACE_BENCH_WIDTH, INTERFACE_BENCH_HEIGHT );
	screen.panel ( "options" );
	screen.label ( "Options" );

	if ( screen.button ( "Play" ) ) {

		bench.clicks++;
		screen.press ( "play" );
		screen.press ( "play" );

	}

	screen.grow ( );

	if ( screen.check ( "Sound", bench.checked ) )
		bench.checks++;

	if ( screen.slider ( "volume", bench.volume, 0.0f, 1.0f ) )
		bench.slides++;

	if ( screen.field ( "name", bench.name, INTERFACE_TEST_NAME ) )
		bench.typed++;

	screen.picture ( "missing.png", 24.0f, 24.0f );
	screen.progress ( "loading", 0.25f );
	screen.end ( );
	screen.size ( 240.0f, 0.0f );
	screen.end ( );
	gui::stage_end ( bench.on );

}

void tests::interface_run_frame ( world::world& game, world::schedule& plan, gui::stage& stage, const fonts::face& font, float x, float y, bool down ) {

	stage.pointer.x = x;
	stage.pointer.y = y;
	stage.pointer.inside = x >= 0.0f;
	stage.pointer.down = down;
	gui::stage_begin ( stage, &font, 1u, INTERFACE_TEST_WIDTH, INTERFACE_TEST_HEIGHT );
	world::schedule_run_phase ( plan, game, world::phase::FRAME, nullptr );
	gui::stage_end ( stage );

}

void tests::interface_stage_builds_every_widget ( check& report ) {

	interface_bench bench;

	if ( !report.expect ( interface_bench_start ( bench ), "the pixel font opens" ) )
		return;

	interface_bench_frame ( bench, -1.0f, -1.0f, false );

	const gui::context& ui = bench.on.ui;
	const gui::node* label = interface_find ( bench.on, gui::node_kind::TEXT, "Options" );
	const gui::node* play = interface_find ( bench.on, gui::node_kind::BUTTON, "Play" );
	const gui::node* box = interface_find ( bench.on, gui::node_kind::CHECK, nullptr );
	const gui::node* slider = interface_find ( bench.on, gui::node_kind::SLIDER, nullptr );
	const gui::node* field = interface_find ( bench.on, gui::node_kind::FIELD, nullptr );
	const gui::node* picture = interface_find ( bench.on, gui::node_kind::PICTURE, nullptr );
	const gui::node* bar = interface_find ( bench.on, gui::node_kind::PROGRESS, nullptr );

	if ( !report.expect ( label && play && box && slider && field && picture && bar && bench.on.safe_at >= 0 && ui.nodes [ bench.on.safe_at ].first >= 0, "a label, a button, a check, a slider, a field, a picture and a progress bar" ) )
		return;

	const gui::node& panel = ui.nodes [ ui.nodes [ bench.on.safe_at ].first ];

	report.expect ( panel.fill == gui::tone::PANEL && panel.width == 240.0f && panel.next == NODES_NONE && ui.nodes [ panel.last ].kind == gui::node_kind::PROGRESS, "one panel holds them, sized by the call after it ended, and the extra end left the root open" );
	report.expect ( ui.nodes [ 0 ].fill == gui::tone::NONE && ui.nodes [ 0 ].width == INTERFACE_BENCH_WIDTH && ui.nodes [ 0 ].height == INTERFACE_BENCH_HEIGHT, "the root covers the game and paints nothing" );
	report.expect ( play->height == bench.on.look.control_height && play->width > 32.0f && play->grow == 1.0f && play->words == "Play", "the button takes the style's height, its words, and the grow set after it" );
	report.expect ( picture->rooted && picture->width == 24.0f && picture->height == 24.0f && picture->words == "missing.png", "the picture comes from the game's folder at the size asked" );
	report.expect ( bar->amount == 0.25f && field->height == bench.on.look.control_height, "the bar keeps its amount and the field is a control's height" );

	bool whole = true;

	for ( const gui::node& one : ui.nodes )
		whole = whole && one.x == stock::round ( one.x ) && one.y == stock::round ( one.y ) && one.width == stock::round ( one.width ) && one.height == stock::round ( one.height );

	report.expect ( whole, "every node lands on whole pixels" );

	lathe::ui_item closing;
	lathe::ui_result got;

	closing.kind = lathe::ui_kind::END;
	report.expect ( !gui::stage_add ( bench.on, closing, got ) && !bench.screen.button ( "Late" ), "nothing is added between frames" );

}

void tests::interface_stage_clicks_checks_slides_and_types ( check& report ) {

	interface_bench bench;

	if ( !report.expect ( interface_bench_start ( bench ), "the pixel font opens" ) )
		return;

	interface_bench_frame ( bench, -1.0f, -1.0f, false );

	const gui::node* play = interface_find ( bench.on, gui::node_kind::BUTTON, "Play" );
	const gui::node* sound = interface_find ( bench.on, gui::node_kind::TEXT, "Sound" );
	const gui::node* slider = interface_find ( bench.on, gui::node_kind::SLIDER, nullptr );
	const gui::node* field = interface_find ( bench.on, gui::node_kind::FIELD, nullptr );

	if ( !report.expect ( play && sound && slider && field, "the menu lays out" ) )
		return;

	float play_x = play->x + play->width * 0.5f;
	float play_y = play->y + play->height * 0.5f;
	float sound_x = sound->x + sound->width * 0.5f;
	float sound_y = sound->y + sound->height * 0.5f;
	float slide_x = slider->x + SLIDER_THUMB * 0.5f + ( slider->width - SLIDER_THUMB ) * 0.75f;
	float slide_y = slider->y + slider->height * 0.5f;
	float field_x = field->x + field->width * 0.5f;
	float field_y = field->y + field->height * 0.5f;

	interface_bench_frame ( bench, play_x, play_y, false );
	interface_bench_frame ( bench, play_x, play_y, true );

	int32_t early = bench.clicks;

	interface_bench_frame ( bench, play_x, play_y, false );
	interface_bench_frame ( bench, play_x, play_y, false );
	report.expect ( early == 0 && bench.clicks == 1, "a button clicks once, when released over it" );

	stock::list < stock::text > pressed;

	gui::stage_take ( bench.on, pressed );
	report.expect ( pressed.count ( ) == 1 && pressed [ 0 ] == "play" && bench.on.pressed.empty ( ), "an action pressed twice in a frame is queued once, and taking the queue empties it" );

	interface_bench_frame ( bench, sound_x, sound_y, true );
	interface_bench_frame ( bench, sound_x, sound_y, false );
	interface_bench_frame ( bench, -1.0f, -1.0f, false );

	const gui::node* box = interface_find ( bench.on, gui::node_kind::CHECK, nullptr );

	report.expect ( bench.checked && bench.checks == 1 && box && box->selected, "clicking a check's words ticks it" );

	interface_bench_frame ( bench, slide_x, slide_y, false );
	interface_bench_frame ( bench, slide_x, slide_y, true );
	interface_bench_frame ( bench, slide_x, slide_y, false );
	report.expect ( bench.slides >= 1, "pressing on the slider moves it" );
	report.close ( bench.volume, 0.75, 0.02, "to where the pointer is" );

	interface_bench_frame ( bench, field_x, field_y, true );
	interface_bench_frame ( bench, field_x, field_y, false );
	bench.on.keys.typed = stock::text ( "abcdef\xC3\xA9" );
	interface_bench_frame ( bench, field_x, field_y, false );
	report.expect ( bench.typed == 0, "typing does not commit the field" );
	bench.on.keys.enter = true;
	interface_bench_frame ( bench, field_x, field_y, false );
	report.expect ( bench.typed == 1 && stock::equal ( bench.name, "abcdef" ), "Enter commits it into the game's buffer, cut short without splitting a letter" );

}

void tests::interface_menu_presses_an_action_for_one_tick ( check& report ) {

	interface_menu menu;

	if ( !interface_menu_start ( menu, report ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > pixels;
	bool drawn = interface_frame ( on, menu.job, -1.0f, -1.0f, false, pixels );
	const gui::node* resume = interface_find ( menu.play.stage, gui::node_kind::BUTTON, "Resume" );

	if ( !report.expect ( drawn && resume, "the menu draws with its buttons" ) ) {

		gpu::device_close ( on );

		return;

	}

	float x = resume->x + resume->width * 0.5f;
	float y = resume->y + resume->height * 0.5f;

	interface_frame ( on, menu.job, x, y, false, pixels );
	resume = interface_find ( menu.play.stage, gui::node_kind::BUTTON, "Resume" );

	bool hovered = resume && resume->hovered;

	interface_frame ( on, menu.job, x, y, true, pixels );

	bool early = menu.play.stage.pressed.empty ( );

	interface_frame ( on, menu.job, x, y, false, pixels );
	interface_frame ( on, menu.job, x, y, false, pixels );
	report.expect ( hovered && early, "the pointer hovers Resume, and pressing it presses nothing yet" );
	report.expect ( menu.play.stage.pressed.count ( ) == 1 && menu.play.stage.pressed [ 0 ] == "resume", "releasing over it presses resume once" );

	int32_t sampled = world::types_find ( menu.play.in->types, "input" );
	lathe::input seen;

	play::play_tick ( menu.play, nullptr );
	stock::bytes_copy ( &seen, world::resource_read ( *menu.play.in, sampled ), sizeof ( lathe::input ) );
	report.expect ( ( seen.pressed & 1u ) != 0 && ( seen.buttons & 1u ) != 0 && ( seen.pressed & 2u ) == 0 && menu.play.stage.pressed.empty ( ), "the next tick reads resume pressed, as input, and nothing else" );

	play::play_tick ( menu.play, nullptr );
	stock::bytes_copy ( &seen, world::resource_read ( *menu.play.in, sampled ), sizeof ( lathe::input ) );
	report.expect ( ( seen.pressed & 1u ) == 0 && ( seen.buttons & 1u ) == 0, "and the tick after it no longer" );

	interface_frame ( on, menu.job, -1.0f, -1.0f, false, pixels );
	gpu::device_close ( on );
	report.expect ( interface_find ( menu.play.stage, gui::node_kind::TEXT, "Tick 2" ) != nullptr, "the menu reads the world each frame: its label shows tick 2" );

}

void tests::interface_menu_draws_the_same_on_vulkan ( check& report ) {

	interface_menu menu;
	stock::list < uint8_t > hardware;
	stock::list < uint8_t > reference;

	if ( !interface_menu_start ( menu, report ) )
		return;

	gpu_session session;

	if ( !gpu_begin ( "interface_menu_draws_the_same_on_vulkan", report, session ) )
		return;

	bool drawn = interface_frame ( session.device, menu.job, -1.0f, -1.0f, false, hardware );

	gpu_end ( session );

	if ( !report.expect ( drawn, "the menu draws on Vulkan" ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	drawn = interface_frame ( on, menu.job, -1.0f, -1.0f, false, reference );
	gpu::device_close ( on );

	if ( !report.expect ( drawn && hardware.count ( ) == reference.count ( ), "and on the reference" ) )
		return;

	int32_t wrong = 0;
	int32_t first = -1;
	int32_t worst = 0;

	for ( int32_t i = 0; i < INTERFACE_TEST_WIDTH * INTERFACE_TEST_HEIGHT; i++ ) {

		int32_t miss = 0;

		for ( int32_t c = 0; c < 4; c++ )
			miss = stock::max ( miss, stock::abs ( static_cast < int32_t > ( hardware [ i * 4 + c ] ) - reference [ i * 4 + c ] ) );

		worst = stock::max ( worst, miss );

		if ( miss > 2 && wrong++ == 0 )
			first = i;

	}

	stock::writer line;

	line.add ( "the menu matches the hardware within two steps (worst " ).number ( worst );

	if ( first >= 0 )
		line.add ( ", first beyond at " ).number ( first % INTERFACE_TEST_WIDTH ).letter ( ',' ).number ( first / INTERFACE_TEST_WIDTH );

	line.letter ( ')' );
	report.same ( wrong, 0, line.get ( ) );

	const gui::node* resume = interface_find ( menu.play.stage, gui::node_kind::BUTTON, "Resume" );

	if ( !report.expect ( resume != nullptr, "the menu has its Resume button" ) )
		return;

	const float* control = gui::style_color ( menu.play.stage.look, gui::tone::CONTROL );
	const uint8_t* at = reference.data ( ) + ( static_cast < int64_t > ( resume->y + 2.0f ) * INTERFACE_TEST_WIDTH + static_cast < int64_t > ( resume->x + 2.0f ) ) * 4;
	bool shaded = true;

	for ( int32_t c = 0; c < 3; c++ )
		shaded = shaded && stock::abs ( static_cast < float > ( at [ c ] ) / 255.0f - control [ c ] ) < 0.03f;

	report.expect ( shaded, "the button is painted in the style's control tone over the game" );

}

void tests::interface_module_builds_a_menu ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "interface_module_builds_a_menu", tools, sdk, root ) )
		return;

	code::loaded_module loaded;
	code::build_request asked;
	code::build_result made;
	stock::text why;

	build_write ( root, "game.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::resource ( frame )]] menu_state { int32_t opened = 0; float volume = 0.5f; bool sound = true; };\n}\n" );
	build_write ( root, "game.cpp",
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( frame )]]\n"
		"void menu ( const lathe::tick& now, menu_state& state, lathe::ui screen ) {\n"
		"\tscreen.panel ( \"menu\" );\n"
		"\tscreen.label ( now.number > 0 ? \"Running\" : \"Paused\" );\n"
		"\tif ( screen.button ( \"Resume\" ) ) {\n"
		"\t\tstate.opened++;\n"
		"\t\tscreen.press ( \"resume\" );\n"
		"\t}\n"
		"\tscreen.check ( \"Sound\", state.sound );\n"
		"\tscreen.slider ( \"volume\", state.volume, 0.0f, 1.0f );\n"
		"\tscreen.end ( );\n"
		"}\n"
		"}\n" );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game.h" ) );
	asked.sources.push ( stock::path_join ( root, "game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;
	asked.debug_info = false;

	bool built = code::build_module ( tools, asked, made );
	bool opened = built && code::load_module ( made.library, 1, loaded, why );

	if ( !report.expect ( built && opened, why.empty ( ) ? "a module with a menu builds and loads" : why.get ( ) ) ) {

		stock::writer said;

		code::problems_write ( made.report, said );
		report.expect ( false, said.get ( ) );
		code::load_release ( loaded );
		os::folder_remove_tree ( root );

		return;

	}

	{

		world::world game;
		world::schedule plan;
		code::module_host host;
		gui::stage stage;
		code::live_screen screen;
		stock::list < uint8_t > bytes;
		fonts::face font;

		fonts::pixel_font_open ( bytes, font );
		world::world_start ( game );
		code::module_host_start ( host, game, plan );
		screen.stage = &stage;
		code::screen_output ( screen, host.output );

		bool registered = code::module_register ( host, loaded.entry, why ) && world::schedule_build ( plan );

		if ( report.expect ( registered, why.empty ( ) ? "the module registers" : why.get ( ) ) ) {

			interface_run_frame ( game, plan, stage, font, -1.0f, -1.0f, false );

			const gui::node* resume = interface_find ( stage, gui::node_kind::BUTTON, "Resume" );
			const gui::node* sound = interface_find ( stage, gui::node_kind::TEXT, "Sound" );

			if ( report.expect ( resume && sound && interface_find ( stage, gui::node_kind::TEXT, "Paused" ), "the frame system builds its menu" ) ) {

				float x = resume->x + resume->width * 0.5f;
				float y = resume->y + resume->height * 0.5f;
				float sound_x = sound->x + sound->width * 0.5f;
				float sound_y = sound->y + sound->height * 0.5f;

				interface_run_frame ( game, plan, stage, font, x, y, false );
				interface_run_frame ( game, plan, stage, font, x, y, true );
				interface_run_frame ( game, plan, stage, font, x, y, false );
				interface_run_frame ( game, plan, stage, font, sound_x, sound_y, true );
				interface_run_frame ( game, plan, stage, font, sound_x, sound_y, false );

				const uint8_t* kept = world::resource_read ( game, world::types_find ( game.types, "game::menu_state" ) );
				int32_t count = 0;
				bool on = true;

				if ( kept ) {

					stock::bytes_copy ( &count, kept, 4 );
					on = kept [ 8 ] != 0;

				}

				report.expect ( kept && count == 1 && stage.pressed.count ( ) == 1 && stage.pressed [ 0 ] == "resume", "clicking Resume counts once in frame state and presses resume" );
				report.expect ( kept && !on, "and the check writes the game's own field" );

			}

		}

		code::module_host_stop ( host );

	}

	code::load_release ( loaded );
	os::folder_remove_tree ( root );

}

void tests::interface_generator_keeps_it_to_frames ( check& report ) {

	code::model made;
	code::problems problems;

	report.expect ( generator_refuses ( generator_header ( ), "#include \"game.h\"\nnamespace game {\n[[lathe::system ( tick )]] void hud ( lathe::ui screen ) { }\n}\n", "builds an interface, so it runs in the frame or draw phase" ), "an interface built on the tick is refused" );

	bool built = generator_build ( generator_header ( ), "#include \"game.h\"\nnamespace game {\n[[lathe::system ( frame )]] void hud ( const score& points, lathe::ui screen ) { }\n[[lathe::system ( draw )]] void bars ( lathe::ui screen ) { }\n}\n", made, problems );

	report.expect ( built && problems.errors == 0 && made.systems.count ( ) == 2, "frame and draw systems may build one" );
	report.expect ( made.systems.count ( ) == 2 && made.systems [ 0 ].parameters.count ( ) == 2 && made.systems [ 0 ].parameters [ 1 ].kind == code::parameter_kind::UI, "and take it as lathe::ui" );

}

void tests::interface_layout_frame ( interface_bench& bench, float width, float height ) {

	const lathe::ui& screen = bench.screen;

	bench.on.pointer = gui::pointer_state ( );
	gui::stage_begin ( bench.on, &bench.font, 1u, width, height );
	screen.column ( "corner" );
	screen.size ( 100.0f, 40.0f );
	screen.anchor ( lathe::ui_anchor::BOTTOM_RIGHT, -16.0f, -16.0f );
	screen.end ( );
	screen.column ( "middle" );
	screen.size ( 200.0f, 100.0f );
	screen.anchor ( lathe::ui_anchor::CENTER );
	screen.end ( );
	screen.row ( "bar" );
	screen.size ( 0.0f, 48.0f );
	screen.anchor ( lathe::ui_anchor::TOP );
	screen.stretch ( true, false );
	screen.end ( );
	screen.panel ( "back" );
	screen.stretch ( true, true );
	screen.bleed ( );
	screen.end ( );
	screen.column ( "holder" );
	screen.size ( 400.0f, 0.0f );
	screen.columns ( "cells", 4 );

	for ( int32_t i = 0; i < 10; i++ ) {

		screen.column ( "cell", i );
		screen.end ( );

	}

	screen.end ( );
	screen.end ( );
	gui::stage_end ( bench.on );

}

int32_t tests::interface_child ( const gui::stage& on, int32_t parent, int32_t nth ) {

	int32_t at = parent >= 0 && parent < on.ui.nodes.count ( ) ? on.ui.nodes [ parent ].first : NODES_NONE;

	for ( int32_t i = 0; i < nth && at != NODES_NONE; i++ )
		at = on.ui.nodes [ at ].next;

	return at;

}

bool tests::interface_layout_found ( const gui::stage& on, int32_t* out ) {

	bool found = true;

	for ( int32_t i = 0; i < 5; i++ ) {

		out [ i ] = interface_child ( on, on.safe_at, i );
		found = found && out [ i ] != NODES_NONE;

	}

	out [ 5 ] = found ? interface_child ( on, out [ 4 ], 0 ) : NODES_NONE;

	return found && out [ 5 ] != NODES_NONE;

}

void tests::interface_layout_anchors_at_every_size ( check& report ) {

	interface_bench bench;
	const float sizes [ 5 ] [ 2 ] = { { 1280.0f, 720.0f }, { 1920.0f, 1080.0f }, { 800.0f, 600.0f }, { 720.0f, 1280.0f }, { 2560.0f, 1080.0f } };
	bool corners = true;
	bool centered = true;
	bool edges = true;
	bool whole = true;

	if ( !report.expect ( interface_bench_start ( bench ), "the pixel font opens" ) )
		return;

	for ( int32_t s = 0; s < 5; s++ ) {

		float w = sizes [ s ] [ 0 ];
		float h = sizes [ s ] [ 1 ];
		int32_t at [ 6 ] = { };

		interface_layout_frame ( bench, w, h );
		interface_layout_frame ( bench, w, h );

		if ( !report.expect ( interface_layout_found ( bench.on, at ), "the screen lays out" ) )
			return;

		const gui::context& ui = bench.on.ui;
		const gui::node& corner = ui.nodes [ at [ 0 ] ];
		const gui::node& middle = ui.nodes [ at [ 1 ] ];
		const gui::node& bar = ui.nodes [ at [ 2 ] ];
		const gui::node& back = ui.nodes [ at [ 3 ] ];

		corners = corners && corner.x == w - 116.0f && corner.y == h - 56.0f && corner.width == 100.0f && corner.height == 40.0f;
		centered = centered && middle.x == stock::round ( ( w - 200.0f ) * 0.5f ) && middle.y == stock::round ( ( h - 100.0f ) * 0.5f ) && middle.width == 200.0f;
		edges = edges && bar.x == 0.0f && bar.y == 0.0f && bar.width == w && bar.height == 48.0f && back.x == 0.0f && back.y == 0.0f && back.width == w && back.height == h;

		for ( const gui::node& one : ui.nodes )
			whole = whole && one.x == stock::round ( one.x ) && one.y == stock::round ( one.y ) && one.width == stock::round ( one.width ) && one.height == stock::round ( one.height );

	}

	report.expect ( corners, "a box anchored to the bottom right keeps its offset there at five sizes, landscape and portrait" );
	report.expect ( centered, "a centered box stays centered" );
	report.expect ( edges, "a stretched bar spans the top edge and a stretched panel fills the screen" );
	report.expect ( whole, "and everything lands on whole pixels" );

}

void tests::interface_layout_scales_from_a_reference_size ( check& report ) {

	interface_bench bench;
	int32_t at [ 6 ] = { };

	if ( !report.expect ( interface_bench_start ( bench ), "the pixel font opens" ) )
		return;

	bench.on.fit.reference_width = 1920.0f;
	bench.on.fit.reference_height = 1080.0f;
	bench.on.fit.match = 0.5f;
	bench.on.fit.safe = 0.05f;
	interface_layout_frame ( bench, 1920.0f, 1080.0f );

	if ( !report.expect ( interface_layout_found ( bench.on, at ), "the screen lays out" ) )
		return;

	const gui::context& ui = bench.on.ui;
	const float* safe = bench.on.safe_box;

	report.expect ( stock::abs ( bench.on.scale - 1.0f ) < 0.0001f && safe [ 0 ] == 96.0f && safe [ 1 ] == 54.0f && safe [ 2 ] == 1728.0f && safe [ 3 ] == 972.0f, "at the reference size nothing scales, and a 5% safe margin leaves 1728 by 972" );
	report.expect ( ui.nodes [ at [ 0 ] ].x == 1708.0f && ui.nodes [ at [ 0 ] ].y == 970.0f, "anchors hold to the safe area" );
	report.expect ( ui.nodes [ at [ 2 ] ].x == 96.0f && ui.nodes [ at [ 2 ] ].width == 1728.0f, "a stretched bar spans the safe width" );
	report.expect ( ui.nodes [ at [ 3 ] ].x == 0.0f && ui.nodes [ at [ 3 ] ].y == 0.0f && ui.nodes [ at [ 3 ] ].width == 1920.0f && ui.nodes [ at [ 3 ] ].height == 1080.0f, "and a bleeding panel reaches the screen's edges" );

	interface_layout_frame ( bench, 3840.0f, 2160.0f );
	interface_layout_found ( bench.on, at );
	report.expect ( stock::abs ( bench.on.scale - 2.0f ) < 0.0001f && bench.on.ui.nodes [ at [ 0 ] ].width == 200.0f && bench.on.ui.nodes [ at [ 0 ] ].height == 80.0f && bench.on.ui.nodes [ at [ 0 ] ].x == 3416.0f && bench.on.ui.nodes [ at [ 0 ] ].y == 1940.0f, "at twice the size, sizes and offsets double" );

	interface_layout_frame ( bench, 1280.0f, 720.0f );
	interface_layout_found ( bench.on, at );
	report.expect ( bench.on.ui.nodes [ at [ 0 ] ].width == 67.0f && bench.on.ui.nodes [ at [ 0 ] ].height == 27.0f && bench.on.ui.nodes [ at [ 0 ] ].x == 1138.0f && bench.on.ui.nodes [ at [ 0 ] ].y == 646.0f && bench.on.scaled.control_height == 21.0f, "at two thirds, sizes round to whole pixels" );

	interface_layout_frame ( bench, 1080.0f, 1920.0f );
	report.close ( bench.on.scale, 1.0, 0.0001, "a portrait screen matched halfway keeps the reference scale" );

	bench.on.fit.match = 0.0f;
	interface_layout_frame ( bench, 1080.0f, 1920.0f );
	report.expect ( bench.on.scale == 0.5625f && bench.on.scaled.control_height == 18.0f, "matched to the width it shrinks" );

	bench.on.fit.match = 1.0f;
	interface_layout_frame ( bench, 1080.0f, 1920.0f );
	report.expect ( bench.on.scaled.control_height == 57.0f, "matched to the height it grows" );

	bench.on.fit.match = 0.5f;
	bench.on.fit.safe = 0.0f;
	bench.on.fit.insets [ 1 ] = 44.0f;
	bench.on.fit.insets [ 3 ] = 34.0f;
	interface_layout_frame ( bench, 1080.0f, 1920.0f );
	report.expect ( safe [ 0 ] == 0.0f && safe [ 1 ] == 44.0f && safe [ 2 ] == 1080.0f && safe [ 3 ] == 1842.0f, "a phone's cutouts narrow the safe area on their own sides" );

}

void tests::interface_layout_grids_split_the_width ( check& report ) {

	interface_bench bench;
	int32_t at [ 6 ] = { };

	if ( !report.expect ( interface_bench_start ( bench ), "the pixel font opens" ) )
		return;

	interface_layout_frame ( bench, 1280.0f, 720.0f );
	interface_layout_frame ( bench, 1280.0f, 720.0f );

	if ( !report.expect ( interface_layout_found ( bench.on, at ), "the screen lays out" ) )
		return;

	const gui::context& ui = bench.on.ui;
	const gui::node& grid = ui.nodes [ at [ 5 ] ];
	int32_t first = interface_child ( bench.on, at [ 5 ], 0 );
	int32_t sixth = interface_child ( bench.on, at [ 5 ], 5 );
	int32_t last = interface_child ( bench.on, at [ 5 ], 9 );

	if ( !report.expect ( first != NODES_NONE && sixth != NODES_NONE && last != NODES_NONE, "ten cells" ) )
		return;

	report.expect ( grid.width == 400.0f && ui.nodes [ first ].width == 94.0f && ui.nodes [ first ].height == 94.0f, "four columns share 400 pixels after three gaps, in square cells" );
	report.expect ( ui.nodes [ sixth ].x == grid.x + 102.0f && ui.nodes [ sixth ].y == grid.y + 102.0f && ui.nodes [ last ].y == grid.y + 204.0f, "cells wrap row by row" );
	report.expect ( grid.height == 298.0f, "and the grid is as tall as its three rows" );

}

void tests::interface_tests ( suite& into ) {

	into.add ( "interface_stage_builds_every_widget", interface_stage_builds_every_widget );
	into.add ( "interface_stage_clicks_checks_slides_and_types", interface_stage_clicks_checks_slides_and_types );
	into.add ( "interface_menu_presses_an_action_for_one_tick", interface_menu_presses_an_action_for_one_tick );
	into.add ( "interface_menu_draws_the_same_on_vulkan", interface_menu_draws_the_same_on_vulkan );
	into.add ( "interface_module_builds_a_menu", interface_module_builds_a_menu );
	into.add ( "interface_generator_keeps_it_to_frames", interface_generator_keeps_it_to_frames );
	into.add ( "interface_layout_anchors_at_every_size", interface_layout_anchors_at_every_size );
	into.add ( "interface_layout_scales_from_a_reference_size", interface_layout_scales_from_a_reference_size );
	into.add ( "interface_layout_grids_split_the_width", interface_layout_grids_split_the_width );

}