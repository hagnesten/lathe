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
#include "play/interface/interface.h"
#include "input/maps/maps.h"
#include "workshop/actions/actions.h"
#include "world/resources/resources.h"
#include "os/files/files/files.h"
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

bool tests::interface_bench_style ( lathe::context* at, const char* name ) {

	return gui::stage_style ( *static_cast < gui::stage* > ( at->self ), name );

}

const char* tests::interface_bench_case ( lathe::context* at, const char* words, bool capitals ) {

	return gui::stage_case ( *static_cast < gui::stage* > ( at->self ), words, capitals );

}

int32_t tests::interface_bench_order ( lathe::context* at, const char* a, const char* b ) {

	return gui::stage_order ( *static_cast < gui::stage* > ( at->self ), a, b );

}

bool tests::interface_bench_start ( interface_bench& bench ) {

	bench.calls.ui_add = interface_bench_add;
	bench.calls.ui_set = interface_bench_set;
	bench.calls.ui_press = interface_bench_press;
	bench.calls.ui_style = interface_bench_style;
	bench.calls.ui_stack = interface_bench_stack;
	bench.calls.ui_say = interface_bench_say;
	bench.calls.ui_language = interface_bench_language;
	bench.calls.ui_case = interface_bench_case;
	bench.calls.ui_order = interface_bench_order;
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

void tests::interface_words_frame ( interface_bench& bench ) {

	gui::stage_begin ( bench.on, &bench.font, 1u, 1280.0f, 720.0f );
	bench.screen.column ( "menu" );
	bench.screen.gap ( 12.0f );
	bench.screen.anchor ( lathe::ui_anchor::TOP_LEFT, 40.0f, 30.0f );
	bench.screen.label ( "Harbor" );
	bench.screen.label ( "Title" );
	bench.screen.style ( "title" );
	bench.screen.button ( "Sail" );
	bench.screen.style ( "wide" );
	bench.screen.end ( );
	gui::stage_end ( bench.on );

}

void tests::interface_text_grows_for_the_player ( check& report ) {

	const char* text = "lathe style 1\nsize text 20\nsize control 32\nclass title\n\ttext 30\nclass wide\n\theight 40\n";
	interface_bench bench;
	gui::sheet made;
	stock::text why;
	bool fine = interface_bench_start ( bench ) && gui::sheet_read ( text, stock::length ( text ), made, why );

	if ( !report.expect ( fine, why.get ( ) ) )
		return;

	gui::stage_use_sheet ( bench.on, made );
	interface_words_frame ( bench );

	const gui::node* plain = interface_find ( bench.on, gui::node_kind::TEXT, "Harbor" );
	const gui::node* title = interface_find ( bench.on, gui::node_kind::TEXT, "Title" );
	const gui::node* sail = interface_find ( bench.on, gui::node_kind::BUTTON, "Sail" );

	if ( !report.expect ( plain && title && sail, "the menu has its texts and its button" ) )
		return;

	float gap = sail->y - title->y - title->height;
	float left = plain->x;
	float top = plain->y;

	report.expect ( plain->text_size == 20.0f && title->text_size == 30.0f && sail->height == 40.0f, "at first everything has the size of the style sheet" );

	bench.screen.text_size ( 1.5f );
	interface_words_frame ( bench );
	plain = interface_find ( bench.on, gui::node_kind::TEXT, "Harbor" );
	title = interface_find ( bench.on, gui::node_kind::TEXT, "Title" );
	sail = interface_find ( bench.on, gui::node_kind::BUTTON, "Sail" );
	report.expect ( plain->text_size == 30.0f && title->text_size == 45.0f, "half as large again, every text grows, one with a size of its own too" );
	report.expect ( sail->height == 60.0f && bench.on.scaled.control_height == 48.0f, "and buttons and fields grow with their words" );
	report.expect ( sail->y - title->y - title->height == gap && plain->x == left && plain->y == top, "while gaps and pinned places stay" );

	bench.screen.text_size ( 0.75f );
	interface_words_frame ( bench );
	sail = interface_find ( bench.on, gui::node_kind::BUTTON, "Sail" );
	report.expect ( sail->text_size == 15.0f && sail->height == 40.0f, "smaller words leave the buttons as large as they were" );

	bench.screen.text_size ( 90.0f );
	interface_words_frame ( bench );
	report.expect ( bench.on.words == STAGE_WORDS_MOST, "three times is the most" );
	bench.screen.text_size ( __builtin_nanf ( "" ) );
	interface_words_frame ( bench );
	report.expect ( bench.on.words == STAGE_WORDS_MOST, "and what is no number changes nothing" );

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

const char* tests::interface_sheet_text ( ) {

	return
		"lathe style 1\n"
		"# the game's look\n"
		"screen 1920 1080\n"
		"match 0.25\n"
		"safe 0.05\n"
		"insets 0 10 0 20\n"
		"tone panel 0.1 0.1 0.12 0.9\n"
		"tone accent 0.9 0.5 0.1\n"
		"size text 18\n"
		"size control 40\n"
		"wrap on\n"
		"navigate pad_move\n"
		"repeat 0.3 0.1\n"
		"blocks play\n"
		"\n"
		"class button\n"
		"\tfill control\n"
		"\tink text\n"
		"\toutline border 1\n"
		"\tradius 6\n"
		"\tpadding 12\n"
		"\theight 44\n"
		"\thover fill accent\n"
		"\tpressed fill 0.5 0.3 0.1\n"
		"\tfocused outline accent 2\n"
		"\tdisabled fill 0.2 0.2 0.2\n"
		"\tdisabled ink text_dim\n"
		"class title\n"
		"\ttext 32\n"
		"\tink accent\n";

}

bool tests::interface_refuses ( const char* letters, const char* says ) {

	gui::sheet made;
	stock::text why;

	return !gui::sheet_read ( letters, stock::length ( letters ), made, why ) && why.find ( says ) >= 0;

}

bool tests::interface_bench_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	gui::stage_paint ( static_cast < interface_bench* > ( given )->on, paint );

	return true;

}

void tests::interface_styled_frame ( interface_bench& bench, float x, float y, bool down ) {

	const lathe::ui& screen = bench.screen;

	bench.on.pointer.x = x;
	bench.on.pointer.y = y;
	bench.on.pointer.inside = x >= 0.0f;
	bench.on.pointer.down = down;
	gui::stage_begin ( bench.on, &bench.font, 1u, INTERFACE_BENCH_WIDTH, INTERFACE_BENCH_HEIGHT );
	screen.column ( "menu" );
	screen.label ( "Title" );
	screen.style ( "title" );

	if ( screen.button ( "Play" ) )
		bench.clicks++;

	screen.enabled ( false );

	if ( screen.button ( "Off" ) )
		bench.clicks += 100;

	screen.enabled ( true );
	screen.end ( );
	gui::stage_end ( bench.on );

}

bool tests::interface_near ( const stock::list < uint8_t >& pixels, int32_t width, float x, float y, const float* want ) {

	const uint8_t* at = pixels.data ( ) + ( static_cast < int64_t > ( y ) * width + static_cast < int64_t > ( x ) ) * 4;
	bool close = true;

	for ( int32_t c = 0; c < 3; c++ )
		close = close && stock::abs ( static_cast < float > ( at [ c ] ) / 255.0f - want [ c ] ) < 0.03f;

	return close;

}

void tests::interface_styles_read_and_refuse_with_lines ( check& report ) {

	const char* text = interface_sheet_text ( );
	gui::sheet made;
	stock::text why;

	if ( !report.expect ( gui::sheet_read ( text, stock::length ( text ), made, why ), why.empty ( ) ? "a style sheet reads" : why.get ( ) ) )
		return;

	const float* panel = gui::style_color ( made.look, gui::tone::PANEL );

	report.expect ( made.fit.reference_width == 1920.0f && made.fit.reference_height == 1080.0f && made.fit.match == 0.25f && made.fit.safe == 0.05f && made.fit.insets [ 1 ] == 10.0f && made.fit.insets [ 3 ] == 20.0f, "the screen's reference size, match, safe margin and insets" );
	report.expect ( panel [ 0 ] == 0.1f && panel [ 3 ] == 0.9f && made.look.text == 18.0f && made.look.control_height == 40.0f, "tones and sizes" );
	report.expect ( made.steer.wrap && made.steer.navigate == "pad_move" && made.steer.confirm == "ui_confirm" && made.steer.delay == 0.3f && made.steer.every == 0.1f && made.steer.blocks == "play", "focus settings, with the defaults kept for those not named" );
	report.expect ( interface_refuses ( "lathe style 1\nwrap maybe\n", "line 2: wrap takes on or off" ), "wrap that is neither on nor off" );

	int32_t button = gui::skin_find ( made.skins, "button" );
	int32_t title = gui::skin_find ( made.skins, "title" );

	if ( !report.expect ( made.skins.count ( ) == 2 && button >= 0 && title >= 0, "two classes" ) )
		return;

	const gui::skin& one = made.skins [ button ];

	report.expect ( one.states [ SKINS_REST ].colors [ SKINS_FILL ].tone == static_cast < int32_t > ( gui::tone::CONTROL ) && one.states [ SKINS_REST ].lined && one.states [ SKINS_REST ].line == 1.0f, "a class's fill names a tone and its outline has a width" );
	report.expect ( one.radius == 6.0f && one.padding == 12.0f && one.height == 44.0f && one.text < 0.0f, "its radius, padding and height, and no text size of its own" );
	report.expect ( one.states [ SKINS_HOVER ].colors [ SKINS_FILL ].tone == static_cast < int32_t > ( gui::tone::ACCENT ) && one.states [ SKINS_PRESSED ].colors [ SKINS_FILL ].rgba [ 0 ] == 0.5f && one.states [ SKINS_PRESSED ].colors [ SKINS_FILL ].rgba [ 3 ] == 1.0f, "hover and pressed fills, a tone and three numbers" );
	report.expect ( one.states [ SKINS_FOCUSED ].lined && one.states [ SKINS_FOCUSED ].line == 2.0f && one.states [ SKINS_DISABLED ].colors [ SKINS_INK ].tone == static_cast < int32_t > ( gui::tone::TEXT_DIM ), "a focused outline's width and a disabled ink" );

	report.expect ( interface_refuses ( "lathe style 2\n", "line 1: a style sheet starts with lathe style 1" ), "another version is refused" );
	report.expect ( interface_refuses ( "lathe style 1\n\n# brick\ntone brick 1 0 0\n", "line 4: brick is not a tone" ), "an unknown tone, at its own line past blanks and notes" );
	report.expect ( interface_refuses ( "lathe style 1\nclass button\nfill 1 0\n", "line 3: a color is a tone's name, or three or four numbers" ), "a color of two numbers" );
	report.expect ( interface_refuses ( "lathe style 1\nclass button\nfill 1 0 0 1.5\n", "line 3: the numbers of a color go from 0 to 1" ), "a color number past 1" );
	report.expect ( interface_refuses ( "lathe style 1\nfill control\n", "line 2: fill is not a style setting" ), "a class setting before any class" );
	report.expect ( interface_refuses ( "lathe style 1\nclass a\nclass a\n", "line 3: the class a is named twice" ), "a class named twice" );
	report.expect ( interface_refuses ( "lathe style 1\nsize text 0\n", "line 2: a number of size goes from" ), "a text size of 0" );
	report.expect ( interface_refuses ( "lathe style 1\nmatch 2\n", "line 2: a number of match goes from" ), "a match past 1" );
	report.expect ( interface_refuses ( "lathe style 1\nclass b\nfont missing\n", "line 3: the font missing is not declared above" ), "a font that was never declared" );
	report.expect ( interface_refuses ( "lathe style 1\nfont a \"a.ttf\"\nfont a \"b.ttf\"\n", "line 3: the font a is named twice" ), "a font named twice" );
	report.expect ( interface_refuses ( "lathe style 1\nclass b\nhover radius 4\n", "line 3: hover changes fill, ink, outline or accent" ), "a state that changes a size" );
	report.expect ( interface_refuses ( "lathe style 1\nclass b\nwobble 3\n", "line 3: wobble is not a class setting" ), "an unknown class setting" );
	report.expect ( interface_refuses ( "lathe style 1\nclass b\nink text 2\n", "line 3: ink takes one color" ), "a color with something after it" );
	report.expect ( interface_refuses ( "lathe style 1\nsafe\n", "line 2: safe takes one number" ), "a setting without its number" );

}

void tests::interface_styles_dress_widgets_and_states ( check& report ) {

	interface_bench bench;
	const char* text = interface_sheet_text ( );
	gui::sheet made;
	stock::text why;

	if ( !report.expect ( interface_bench_start ( bench ) && gui::sheet_read ( text, stock::length ( text ), made, why ), "the font opens and the sheet reads" ) )
		return;

	made.fit = gui::stage_fit ( );
	gui::stage_use_sheet ( bench.on, made );
	interface_styled_frame ( bench, -1.0f, -1.0f, false );

	const gui::node* title = interface_find ( bench.on, gui::node_kind::TEXT, "Title" );
	const gui::node* play = interface_find ( bench.on, gui::node_kind::BUTTON, "Play" );
	const gui::node* off = interface_find ( bench.on, gui::node_kind::BUTTON, "Off" );

	if ( !report.expect ( title && play && off, "the menu lays out" ) )
		return;

	report.expect ( play->height == 44.0f && play->padding == 12.0f && play->radius == 6.0f && play->text_size == 18.0f && play->skin >= 0, "the button class sets its height, padding and radius, and the sheet's text size holds" );
	report.expect ( title->text_size == 32.0f && title->skin == gui::skin_find ( bench.on.styled.skins, "title" ), "style names a class for the label just added" );
	report.expect ( off->disabled && !play->disabled, "only the button between enabled ( false ) and enabled ( true ) is disabled" );

	float play_x = play->x + play->width * 0.5f;
	float play_y = play->y + play->height * 0.5f;
	float off_x = off->x + off->width * 0.5f;
	float off_y = off->y + off->height * 0.5f;
	float edge_x = play->x + 4.0f;
	float off_edge = off->x + 4.0f;

	interface_styled_frame ( bench, off_x, off_y, false );
	interface_styled_frame ( bench, off_x, off_y, true );
	interface_styled_frame ( bench, off_x, off_y, false );
	report.same ( bench.clicks, 0, "a disabled button does not click" );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > resting;
	stock::list < uint8_t > hovered;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	interface_styled_frame ( bench, -1.0f, -1.0f, false );

	bool drawn = graphics::offscreen_draw ( on, INTERFACE_BENCH_WIDTH, INTERFACE_BENCH_HEIGHT, clear, interface_bench_fill, &bench, resting, why );

	interface_styled_frame ( bench, play_x, play_y, false );
	drawn = drawn && graphics::offscreen_draw ( on, INTERFACE_BENCH_WIDTH, INTERFACE_BENCH_HEIGHT, clear, interface_bench_fill, &bench, hovered, why );
	gpu::device_close ( on );

	if ( !report.expect ( drawn, drawn ? "the styled menu draws" : why.get ( ) ) )
		return;

	const float disabled [ 3 ] = { 0.2f, 0.2f, 0.2f };

	report.expect ( interface_near ( resting, INTERFACE_BENCH_WIDTH, edge_x, play_y, gui::style_color ( bench.on.look, gui::tone::CONTROL ) ), "at rest the button is filled with the control tone" );
	report.expect ( interface_near ( hovered, INTERFACE_BENCH_WIDTH, edge_x, play_y, gui::style_color ( bench.on.look, gui::tone::ACCENT ) ), "hovered, with the sheet's accent" );
	report.expect ( interface_near ( resting, INTERFACE_BENCH_WIDTH, off_edge, off_y, disabled ), "and the disabled one with its disabled fill" );

}

void tests::interface_styles_reload_when_the_file_changes ( check& report ) {

	interface_bench bench;
	stock::text root;
	stock::list < uint8_t > font;

	if ( !report.expect ( interface_bench_start ( bench ) && fonts::pixel_font_bytes ( font ), "the pixel font is made" ) )
		return;

	if ( !report.expect ( os::folder_temp_make ( "lathe-interface", root ) == os::file_error::NONE, "a test folder is made" ) )
		return;

	const char* first = "lathe style 1\nfont pixel \"fonts/pixel.ttf\"\nclass button\nheight 40\nfont pixel\n";
	const char* second = "lathe style 1\nfont pixel \"fonts/pixel.ttf\"\nclass button\nheight 48\nfont pixel\nink accent\n";
	const char* broken = "lathe style 1\nclass button\nheight -3\n";
	stock::text sheet = stock::path_join ( root, "game.style" );

	build_write ( root, "fonts/placeholder.txt", "" );
	os::file_save ( stock::path_join ( root, "fonts/pixel.ttf" ), font );
	build_write ( root, "game.style", first );
	play::interface_style_load ( bench.on, root, stock::text ( "game.style" ) );

	uint32_t first_face = bench.on.fonts [ 0 ].id;

	report.expect ( bench.on.sheet_problem.empty ( ) && bench.on.styled.skins.count ( ) == 1 && bench.on.fonts [ 0 ].open && first_face >= STAGE_FACE_FIRST, bench.on.sheet_problem.empty ( ) ? "the sheet and its font load from the game's folder" : bench.on.sheet_problem.get ( ) );
	interface_styled_frame ( bench, -1.0f, -1.0f, false );

	const gui::node* play = interface_find ( bench.on, gui::node_kind::BUTTON, "Play" );

	report.expect ( play && play->height == 40.0f && play->font == &bench.on.fonts [ 0 ].face && play->face == first_face, "the button takes the class's height and its font" );

	int64_t now = bench.on.sheet_checked + INTERFACE_POLL + 1;

	report.expect ( !play::interface_style_poll ( bench.on, now ), "an unchanged sheet is not read again" );
	build_write ( root, "game.style", second );
	report.expect ( !play::interface_style_poll ( bench.on, now + 1 ), "a change is looked for only every so often" );
	report.expect ( play::interface_style_poll ( bench.on, now + INTERFACE_POLL + 2 ), "then the changed sheet is read again" );
	interface_styled_frame ( bench, -1.0f, -1.0f, false );
	play = interface_find ( bench.on, gui::node_kind::BUTTON, "Play" );
	report.expect ( play && play->height == 48.0f && bench.on.fonts [ 0 ].id != first_face, "and the button follows it, its font under a new face" );

	uint32_t second_face = bench.on.fonts [ 0 ].id;

	build_write ( root, "fonts/pixel.ttf", "half a font" );
	report.expect ( !play::interface_style_poll ( bench.on, now + INTERFACE_POLL * 3 ) && bench.on.fonts [ 0 ].id == second_face && !bench.on.sheet_problem.empty ( ), "a font caught half written keeps the one before" );
	font.push ( 0 );
	os::file_save ( stock::path_join ( root, "fonts/pixel.ttf" ), font );
	report.expect ( play::interface_style_poll ( bench.on, now + INTERFACE_POLL * 5 ) && bench.on.fonts [ 0 ].id != second_face && bench.on.sheet_problem.empty ( ), "and a changed font is read again with the sheet untouched" );
	build_write ( root, "game.style", broken );
	report.expect ( !play::interface_style_poll ( bench.on, now + INTERFACE_POLL * 7 ), "a broken sheet does not load" );
	report.expect ( bench.on.sheet_problem.starts ( "game.style, line 3:" ), bench.on.sheet_problem.get ( ) );
	interface_styled_frame ( bench, -1.0f, -1.0f, false );
	play = interface_find ( bench.on, gui::node_kind::BUTTON, "Play" );
	report.expect ( play && play->height == 48.0f, "and the last good one stays" );
	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE, "the test folder is removed" );

}

int32_t tests::interface_bench_stack ( lathe::context* at, lathe::ui_verb verb, const char* name ) {

	return gui::stage_stack ( *static_cast < gui::stage* > ( at->self ), verb, name );

}

void tests::interface_grid_frame ( interface_bench& bench, float x, float y, bool down ) {

	const lathe::ui& screen = bench.screen;

	bench.on.pointer.x = x;
	bench.on.pointer.y = y;
	bench.on.pointer.inside = x >= 0.0f;
	bench.on.pointer.down = down;
	gui::stage_begin ( bench.on, &bench.font, 1u, INTERFACE_BENCH_WIDTH, INTERFACE_BENCH_HEIGHT );
	screen.column ( "holder" );
	screen.size ( 300.0f, 0.0f );
	screen.columns ( "keys", 3, 40.0f );

	for ( int32_t i = 0; i < 9; i++ )
		if ( screen.button ( "Key", i ) )
			bench.picked = i;

	screen.end ( );
	screen.end ( );
	gui::stage_end ( bench.on );

}

void tests::interface_key ( interface_bench& bench, int32_t which ) {

	gui::keyboard_state& keys = bench.on.keys;

	keys = gui::keyboard_state ( );
	keys.left = which == 0;
	keys.right = which == 1;
	keys.up = which == 2;
	keys.down = which == 3;
	keys.tab = which == 4 || which == 5;
	keys.chord = stock::text ( which == 5 ? "Shift+Tab" : "" );
	keys.enter = which == 6;
	keys.escape = which == 7;

}

int32_t tests::interface_navigated ( const gui::stage& on ) {

	int32_t count = 0;

	for ( const gui::node& one : on.ui.nodes ) {

		if ( one.kind != gui::node_kind::BUTTON )
			continue;

		if ( one.navigated )
			return count;

		count++;

	}

	return -1;

}

void tests::interface_screen_frame ( interface_bench& bench, float x, float y, bool down ) {

	const lathe::ui& screen = bench.screen;

	bench.on.pointer.x = x;
	bench.on.pointer.y = y;
	bench.on.pointer.inside = x >= 0.0f;
	bench.on.pointer.down = down;
	gui::stage_begin ( bench.on, &bench.font, 1u, INTERFACE_BENCH_WIDTH, INTERFACE_BENCH_HEIGHT );

	if ( screen.button ( "Map" ) )
		bench.clicks++;

	if ( screen.screen ( "pause" ) ) {

		screen.column ( "pause menu" );
		screen.anchor ( lathe::ui_anchor::CENTER );

		if ( screen.button ( "Resume" ) )
			bench.picked = 1;

		if ( screen.button ( "Options" ) )
			bench.picked = 2;

		screen.end ( );
		screen.end ( );

	}

	gui::stage_end ( bench.on );

}

void tests::interface_focus_moves_through_a_grid_by_keys ( check& report ) {

	interface_bench bench;
	const int32_t keys [ 11 ] = { 1, 1, 3, 0, 0, 0, 2, 2, 4, 5, 6 };
	int32_t seen [ 11 ] = { };

	if ( !report.expect ( interface_bench_start ( bench ), "the pixel font opens" ) )
		return;

	interface_grid_frame ( bench, -1.0f, -1.0f, false );
	report.same ( interface_navigated ( bench.on ), -1, "nothing shows focus before a key is pressed" );

	for ( int32_t i = 0; i < 11; i++ ) {

		bench.on.styled.steer.wrap = i >= 5;
		interface_key ( bench, keys [ i ] );
		interface_grid_frame ( bench, -1.0f, -1.0f, false );
		seen [ i ] = interface_navigated ( bench.on );

	}

	report.expect ( seen [ 0 ] == 0, "the first key shows focus on the first button without moving it" );
	report.expect ( seen [ 1 ] == 1 && seen [ 2 ] == 4 && seen [ 3 ] == 3, "the arrows move it to the next button in their direction" );
	report.expect ( seen [ 4 ] == 3, "at an edge it stops when wrapping is off" );
	report.expect ( seen [ 5 ] == 5 && seen [ 6 ] == 2 && seen [ 7 ] == 8, "and wraps to the far side of its row or column when it is on" );
	report.expect ( seen [ 8 ] == 0 && seen [ 9 ] == 8, "Tab and Shift+Tab go through the buttons in order, wrapping too" );
	report.expect ( seen [ 10 ] == 8 && bench.picked == 8, "Enter clicks the focused button" );

	const gui::node* first = interface_find ( bench.on, gui::node_kind::BUTTON, "Key" );

	if ( !report.expect ( first != nullptr, "the grid has its buttons" ) )
		return;

	float x = first->x + first->width * 0.5f;
	float y = first->y + first->height * 0.5f;

	interface_grid_frame ( bench, x, y, false );
	interface_grid_frame ( bench, x, y, false );
	first = interface_find ( bench.on, gui::node_kind::BUTTON, "Key" );
	report.expect ( interface_navigated ( bench.on ) == -1 && !bench.on.steering && first && first->hovered, "moving the mouse hands over to the pointer: focus hides and hover comes back" );

}

void tests::interface_focus_follows_the_pad_and_hands_over ( check& report ) {

	interface_bench bench;
	input::action_map map;
	input::action_player player;
	input::device_frame frame;
	stock::text why;
	const char* text = "lathe actions 1\naction ui_move stick\naction ui_confirm button\naction ui_back button\nbind ui_move buttons dpad_left dpad_right dpad_up dpad_down\nbind ui_confirm pad south\nbind ui_back pad east\n";
	const double moments [ 6 ] = { 1.0, 1.2, 1.41, 1.45, 1.54, 1.6 };
	const int32_t wanted [ 6 ] = { 0, 0, 1, 1, 2, 2 };
	bool followed = true;

	if ( !report.expect ( interface_bench_start ( bench ) && input::maps_read ( text, stock::length ( text ), map, why ), why.empty ( ) ? "the font opens and the action file reads" : why.get ( ) ) )
		return;

	input::actions_start ( map, player );
	frame.connected [ 0 ] = true;
	interface_grid_frame ( bench, -1.0f, -1.0f, false );

	for ( int32_t i = 0; i < 6; i++ ) {

		frame.pads [ 0 ].buttons = i < 5 ? os::pad_bit ( os::pad_button::DPAD_RIGHT ) : 0u;
		play::interface_steer ( bench.on, map, player, frame, moments [ i ] );
		interface_grid_frame ( bench, -1.0f, -1.0f, false );
		followed = followed && interface_navigated ( bench.on ) == wanted [ i ];

	}

	report.expect ( followed, "the d-pad shows focus, then a held direction repeats after its delay and at its rate" );

	frame.pads [ 0 ].buttons = os::pad_bit ( os::pad_button::SOUTH );
	play::interface_steer ( bench.on, map, player, frame, 1.7 );
	interface_grid_frame ( bench, -1.0f, -1.0f, false );

	int32_t first = bench.picked;

	bench.picked = -1;
	play::interface_steer ( bench.on, map, player, frame, 1.8 );
	interface_grid_frame ( bench, -1.0f, -1.0f, false );
	report.expect ( first == 2 && bench.picked == -1, "the confirm action clicks the focused button once, not while it is held" );

	const gui::node* key = interface_find ( bench.on, gui::node_kind::BUTTON, "Key" );

	if ( !report.expect ( key != nullptr, "the grid has its buttons" ) )
		return;

	interface_grid_frame ( bench, key->x + 5.0f, key->y + 5.0f, false );
	report.expect ( !bench.on.steering && interface_navigated ( bench.on ) == -1, "the mouse moving takes over from the pad" );

	frame.pads [ 0 ].buttons = os::pad_bit ( os::pad_button::DPAD_DOWN );
	play::interface_steer ( bench.on, map, player, frame, 2.0 );
	interface_grid_frame ( bench, key->x + 5.0f, key->y + 5.0f, false );
	report.same ( interface_navigated ( bench.on ), 2, "and the pad takes it back where focus was, showing it before moving it" );

}

void tests::interface_screens_stack_and_take_input ( check& report ) {

	interface_bench bench;

	if ( !report.expect ( interface_bench_start ( bench ), "the pixel font opens" ) )
		return;

	interface_screen_frame ( bench, -1.0f, -1.0f, false );

	const gui::node* map = interface_find ( bench.on, gui::node_kind::BUTTON, "Map" );

	if ( !report.expect ( map && !interface_find ( bench.on, gui::node_kind::BUTTON, "Resume" ), "the heads-up display shows and the closed screen does not" ) )
		return;

	float map_x = map->x + map->width * 0.5f;
	float map_y = map->y + map->height * 0.5f;

	interface_screen_frame ( bench, map_x, map_y, false );
	interface_screen_frame ( bench, map_x, map_y, true );
	interface_screen_frame ( bench, map_x, map_y, false );
	report.same ( bench.clicks, 1, "the map button clicks while no screen is open" );

	bench.screen.push ( "pause" );
	report.expect ( bench.screen.top ( "pause" ) && bench.screen.depth ( ) == 1, "pushing a screen puts it on top" );
	interface_screen_frame ( bench, -1.0f, -1.0f, false );

	const gui::node* resume = interface_find ( bench.on, gui::node_kind::BUTTON, "Resume" );

	if ( !report.expect ( resume != nullptr, "the open screen shows its buttons" ) )
		return;

	float resume_x = resume->x + resume->width * 0.5f;
	float resume_y = resume->y + resume->height * 0.5f;

	interface_screen_frame ( bench, map_x, map_y, false );
	interface_screen_frame ( bench, map_x, map_y, true );
	interface_screen_frame ( bench, map_x, map_y, false );
	report.same ( bench.clicks, 1, "the heads-up display under the screen takes no clicks" );

	interface_screen_frame ( bench, resume_x, resume_y, false );
	interface_screen_frame ( bench, resume_x, resume_y, true );
	interface_screen_frame ( bench, resume_x, resume_y, false );
	report.same ( bench.picked, 1, "the screen on top does" );

	int32_t steps [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		interface_key ( bench, 4 );
		interface_screen_frame ( bench, resume_x, resume_y, false );
		steps [ i ] = interface_navigated ( bench.on );

	}

	report.expect ( steps [ 0 ] == 1 && steps [ 1 ] == 2 && steps [ 2 ] == 2, "Tab stays among the screen's own buttons" );

	interface_key ( bench, 7 );
	interface_screen_frame ( bench, resume_x, resume_y, false );
	report.expect ( bench.on.backed && bench.screen.depth ( ) == 0 && !interface_find ( bench.on, gui::node_kind::BUTTON, "Resume" ), "Escape is back: it closes the screen" );

	interface_screen_frame ( bench, map_x, map_y, false );
	interface_screen_frame ( bench, map_x, map_y, true );
	interface_screen_frame ( bench, map_x, map_y, false );
	report.same ( bench.clicks, 2, "and the heads-up display takes clicks again" );

	interface_menu menu;

	if ( !interface_menu_start ( menu, report ) )
		return;

	int32_t game = input::actions_context_find ( menu.play.controls, "game" );

	if ( !report.expect ( game >= 0, "the action file's actions sit in the game context" ) )
		return;

	gui::stage_stack ( menu.play.stage, lathe::ui_verb::PUSH, "pause" );
	play::play_tick ( menu.play, nullptr );

	bool blocked = menu.play.player.blocked == game;

	gui::stage_stack ( menu.play.stage, lathe::ui_verb::POP, nullptr );
	play::play_tick ( menu.play, nullptr );
	report.expect ( blocked && menu.play.player.blocked == ACTIONS_NONE, "while a screen is open the game's own actions are off, and they come back when it closes" );

}

const char* tests::interface_bench_say ( lathe::context* at, const char* key, const lathe::ui_argument* given, int32_t given_count, bool counted, int64_t amount ) {

	return gui::stage_say ( *static_cast < gui::stage* > ( at->self ), key, given, given_count, counted, amount );

}

const char* tests::interface_bench_language ( lathe::context* at, const char* wanted ) {

	return gui::stage_language ( *static_cast < gui::stage* > ( at->self ), wanted );

}

const char* tests::interface_english ( ) {

	return
		"lathe strings 1\n"
		"language en \"English\"\n"
		"string menu.resume \"Resume\"\n"
		"string menu.quit \"Quit\"\n"
		"string score \"Score: {0}\"\n"
		"string pair \"{0} and {1}\"\n"
		"string braces \"{{0}} is {0}\"\n"
		"plural lives one \"{0} life\" other \"{0} lives\"\n";

}

const char* tests::interface_french ( ) {

	return
		"lathe strings 1\n"
		"# the French table\n"
		"language fr \"Fran\xC3\xA7" "ais\"\n"
		"string menu.resume \"Reprendre\"\n"
		"string score \"Score : {0}\"\n"
		"plural lives one \"{0} vie\" other \"{0} vies\"\n";

}

bool tests::interface_table ( const char* letters, gui::language_table& out ) {

	stock::text why;

	return gui::strings_read ( letters, stock::length ( letters ), out, why );

}

bool tests::interface_strings_refuse ( const char* letters, const char* says ) {

	gui::language_table made;
	stock::text why;

	return !gui::strings_read ( letters, stock::length ( letters ), made, why ) && why.find ( says ) >= 0;

}

void tests::interface_strings_read_refuse_and_count ( check& report ) {

	gui::language_table english;
	gui::language_table french;

	if ( !report.expect ( interface_table ( interface_english ( ), english ) && interface_table ( interface_french ( ), french ), "an English and a French table read" ) )
		return;

	int32_t lives = gui::strings_find ( english, "lives" );

	report.expect ( english.code == "en" && english.name == "English" && english.strings.count ( ) == 6 && french.name == "Fran\xC3\xA7" "ais" && gui::plurals_form ( french.rule, 0 ) == PLURALS_ONE, "each names its language, and French counts 0 as one" );
	report.expect ( lives >= 0 && english.strings [ lives ].counted && english.strings [ lives ].forms [ PLURALS_ONE ] == "{0} life" && gui::strings_find ( english, "nowhere" ) == STRINGS_NONE, "a plural keeps its forms and keys are found by search" );

	report.expect ( interface_strings_refuse ( "lathe strings 2\n", "line 1: a string table starts with lathe strings 1" ), "another version is refused" );
	report.expect ( interface_strings_refuse ( "lathe strings 1\nstring a \"A\"\n", "names its language" ), "a table that never names its language" );
	report.expect ( interface_strings_refuse ( "lathe strings 1\nlanguage en \"English\"\nstring a \"A\"\nstring a \"B\"\n", "line 4: the key a is given twice" ), "a key given twice, at its line" );
	report.expect ( interface_strings_refuse ( "lathe strings 1\nlanguage en \"English\"\nplural lives one \"{0} life\"\n", "line 3: a plural needs its other form" ), "a plural without its other form" );
	report.expect ( interface_strings_refuse ( "lathe strings 1\nlanguage en \"English\"\nplural lives some \"x\" other \"y\"\n", "line 3: the forms of a plural are zero, one, two, few, many and other" ), "an unknown plural form" );
	report.expect ( interface_strings_refuse ( "lathe strings 1\nlanguage en \"English\"\nstring a\n", "line 3: string takes a key and its text in quotes" ), "a string without its text" );
	report.expect ( interface_strings_refuse ( "lathe strings 1\nlanguage en \"English\"\ntitle a \"A\"\n", "line 3: title is not a line of a string table" ), "an unknown line" );

	const int64_t counts [ 8 ] = { 0, 1, 2, 5, 11, 21, 22, 112 };
	const int32_t russian [ 8 ] = { PLURALS_MANY, PLURALS_ONE, PLURALS_FEW, PLURALS_MANY, PLURALS_MANY, PLURALS_ONE, PLURALS_FEW, PLURALS_MANY };
	const int32_t polish [ 8 ] = { PLURALS_MANY, PLURALS_ONE, PLURALS_FEW, PLURALS_MANY, PLURALS_MANY, PLURALS_MANY, PLURALS_FEW, PLURALS_MANY };
	const int32_t arabic [ 8 ] = { PLURALS_ZERO, PLURALS_ONE, PLURALS_TWO, PLURALS_FEW, PLURALS_MANY, PLURALS_MANY, PLURALS_MANY, PLURALS_MANY };
	bool ruled = true;

	for ( int32_t i = 0; i < 8; i++ ) {

		ruled = ruled && gui::plurals_form ( gui::plurals_rule ( "ru" ), counts [ i ] ) == russian [ i ];
		ruled = ruled && gui::plurals_form ( gui::plurals_rule ( "pl" ), counts [ i ] ) == polish [ i ];
		ruled = ruled && gui::plurals_form ( gui::plurals_rule ( "ar-EG" ), counts [ i ] ) == arabic [ i ];

	}

	report.expect ( ruled, "Russian, Polish and Arabic pick one, few, many and their other forms by the CLDR rules" );
	report.expect ( gui::plurals_form ( gui::plurals_rule ( "en-US" ), 1 ) == PLURALS_ONE && gui::plurals_form ( gui::plurals_rule ( "en" ), 0 ) == PLURALS_OTHER && gui::plurals_form ( gui::plurals_rule ( "ja" ), 1 ) == PLURALS_OTHER && gui::plurals_form ( gui::plurals_rule ( "cs" ), 3 ) == PLURALS_FEW && gui::plurals_form ( gui::plurals_rule ( "pt-PT" ), 0 ) == PLURALS_OTHER && gui::plurals_form ( gui::plurals_rule ( "pt" ), 0 ) == PLURALS_ONE && gui::plurals_form ( gui::plurals_rule ( "pt-BR" ), 0 ) == PLURALS_ONE, "English, Japanese, Czech and both Portugueses too" );
	report.expect ( gui::plurals_form ( gui::plurals_rule ( "arabic" ), 0 ) == PLURALS_OTHER, "a code is matched whole, not as the start of a longer word" );

}

void tests::interface_strings_say_fall_back_and_list_missing ( check& report ) {

	gui::stage on;
	gui::language_table english;
	gui::language_table french;

	if ( !report.expect ( interface_table ( interface_english ( ), english ) && interface_table ( interface_french ( ), french ), "the tables read" ) )
		return;

	on.languages.tables.push ( stock::move ( english ) );
	on.languages.tables.push ( stock::move ( french ) );
	on.languages.fallback = 0;
	report.expect ( stock::equal ( gui::stage_language ( on, "fr" ), "fr" ) && !gui::strings_pick ( on.languages, "de" ) && on.languages.current == 1, "French is picked; a language with no table is not" );

	const lathe::ui_argument score [ 1 ] = { lathe::ui_argument ( 1200 ) };
	const lathe::ui_argument names [ 2 ] = { lathe::ui_argument ( "Ada" ), lathe::ui_argument ( "Lin" ) };
	const lathe::ui_argument seven [ 1 ] = { lathe::ui_argument ( 7 ) };
	const lathe::ui_argument half [ 1 ] = { lathe::ui_argument ( 2.5 ) };
	const lathe::ui_argument none [ 1 ] = { lathe::ui_argument ( 0 ) };
	const lathe::ui_argument single [ 1 ] = { lathe::ui_argument ( 1 ) };

	report.expect ( stock::equal ( gui::stage_say ( on, "menu.resume", nullptr, 0, false, 0 ), "Reprendre" ), "a key says its text in the language picked" );
	report.expect ( stock::equal ( gui::stage_say ( on, "score", score, 1, false, 0 ), "Score : 1200" ), "an argument fills its place" );
	report.expect ( stock::equal ( gui::stage_say ( on, "lives", none, 1, true, 0 ), "0 vie" ) && stock::equal ( gui::stage_say ( on, "lives", single, 1, true, 1 ), "1 vie" ) && stock::equal ( gui::stage_say ( on, "lives", seven, 1, true, 7 ), "7 vies" ), "a plural picks its form by the count, by the language's own rule" );
	report.expect ( stock::equal ( gui::stage_say ( on, "menu.quit", nullptr, 0, false, 0 ), "Quit" ), "a key the language lacks falls back to the project's language" );
	report.expect ( stock::equal ( gui::stage_say ( on, "nothing.here", nullptr, 0, false, 0 ), "nothing.here" ), "and a key no table has says itself" );

	gui::stage_say ( on, "menu.quit", nullptr, 0, false, 0 );
	report.expect ( on.languages.missing.count ( ) == 2 && on.languages.missing [ 0 ] == "menu.quit" && on.languages.missing [ 1 ] == "nothing.here", "both are listed as missing, once each" );

	gui::stage_language ( on, "en" );
	report.expect ( stock::equal ( gui::stage_say ( on, "lives", single, 1, true, 1 ), "1 life" ) && stock::equal ( gui::stage_say ( on, "lives", none, 1, true, 0 ), "0 lives" ), "English counts 0 as other" );
	report.expect ( stock::equal ( gui::stage_say ( on, "pair", names, 2, false, 0 ), "Ada and Lin" ) && stock::equal ( gui::stage_say ( on, "braces", seven, 1, false, 0 ), "{0} is 7" ), "words fill places, and doubled braces are braces" );
	report.expect ( stock::text ( gui::stage_say ( on, "score", half, 1, false, 0 ) ).find ( "2.5" ) >= 0 && stock::equal ( gui::stage_say ( on, "pair", names, 1, false, 0 ), "Ada and " ), "a fraction keeps its digits, and a place with no argument stays empty" );

}

void tests::interface_strings_load_from_the_game_and_switch ( check& report ) {

	interface_bench bench;
	stock::text root;

	if ( !report.expect ( interface_bench_start ( bench ) && os::folder_temp_make ( "lathe-interface", root ) == os::file_error::NONE, "the font opens and a test folder is made" ) )
		return;

	build_write ( root, "strings/en.strings", interface_english ( ) );
	build_write ( root, "strings/fr.strings", interface_french ( ) );
	build_write ( root, "strings/broken.strings", "lathe strings 1\nstring a\n" );
	build_write ( root, "strings/notes.txt", "not a table" );
	play::interface_strings_load ( bench.on, root, stock::text ( "strings" ), stock::text ( "en" ) );

	const gui::language_set& set = bench.on.languages;

	report.expect ( set.tables.count ( ) == 2 && set.tables [ set.fallback ].code == "en" && set.current == set.fallback, "the game's tables load, in the project's language first" );
	report.expect ( bench.on.strings_problem.starts ( "broken.strings, line 2:" ), bench.on.strings_problem.get ( ) );

	const lathe::ui& screen = bench.screen;
	uint64_t ids [ 2 ] = { };
	bool french = false;

	for ( int32_t i = 0; i < 2; i++ ) {

		gui::stage_begin ( bench.on, &bench.font, 1u, INTERFACE_BENCH_WIDTH, INTERFACE_BENCH_HEIGHT );
		screen.label ( screen.plural ( "lives", 2 ), 0, "lives" );
		gui::stage_end ( bench.on );

		const gui::node* said = interface_find ( bench.on, gui::node_kind::TEXT, i == 0 ? "2 lives" : "2 vies" );

		ids [ i ] = said ? said->id : 0;

		if ( i == 0 )
			french = stock::equal ( screen.language ( "fr" ), "fr" );

	}

	report.expect ( ids [ 0 ] != 0 && french && ids [ 1 ] == ids [ 0 ], "game code switches the language and the label follows, keeping its id by its key" );
	report.same ( stock::text ( screen.capitals ( "\xC3\xA9t\xC3\xA9" ) ), "\xC3\x89T\xC3\x89", "game code writes a text in capitals" );
	report.same ( stock::text ( screen.small_letters ( "\xC3\x89T\xC3\x89" ) ), "\xC3\xA9t\xC3\xA9", "and in small letters" );
	report.expect ( screen.order ( "\xC3\xA9t\xC3\xA9", "zone" ) < 0 && screen.order ( "zone", "\xC3\xA9t\xC3\xA9" ) > 0 && screen.order ( "zone", "zone" ) == 0, "and sorts words as the language does" );

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	play::play_state play;

	workshop::actions_builtin ( registry );
	game.folder = root;
	game.language = stock::text ( "en" );
	game.strings = stock::text ( "strings" );
	at.game = &game;
	at.play = &play;

	workshop::action_result switched = workshop::actions_command ( registry, at, "game_language language=fr" );
	workshop::action_result refused = workshop::actions_command ( registry, at, "game_language language=de" );

	report.expect ( switched.fine && switched.message == "the game speaks Fran\xC3\xA7" "ais (fr)" && play.stage.languages.current == gui::strings_table ( play.stage.languages, "fr" ), "the game_language action switches it from the editor, MCP or the console" );
	report.expect ( !refused.fine && refused.message.find ( "it has en, fr" ) >= 0, refused.message.get ( ) );
	os::file_remove ( stock::path_join ( root, "strings/broken.strings" ) );
	report.expect ( play::interface_strings_poll ( play.stage, 1 ) && play.stage.strings_problem.empty ( ) && play.stage.languages.tables [ play.stage.languages.current ].code == "fr", "a table that changed on disk is read again, and the game goes on in the language it was switched to" );
	report.expect ( !play::interface_strings_poll ( play.stage, INTERFACE_POLL * 2 ), "with nothing changed, nothing is read" );
	build_write ( root, "strings/fr.strings", "lathe strings 1\nstr" );
	report.expect ( !play::interface_strings_poll ( play.stage, INTERFACE_POLL * 4 ) && play.stage.languages.tables.count ( ) == 2 && play.stage.strings_problem.starts ( "fr.strings" ), "a table caught half written keeps the ones before" );
	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE, "the test folder is removed" );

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
	into.add ( "interface_text_grows_for_the_player", interface_text_grows_for_the_player );
	into.add ( "interface_layout_grids_split_the_width", interface_layout_grids_split_the_width );
	into.add ( "interface_styles_read_and_refuse_with_lines", interface_styles_read_and_refuse_with_lines );
	into.add ( "interface_styles_dress_widgets_and_states", interface_styles_dress_widgets_and_states );
	into.add ( "interface_styles_reload_when_the_file_changes", interface_styles_reload_when_the_file_changes );
	into.add ( "interface_focus_moves_through_a_grid_by_keys", interface_focus_moves_through_a_grid_by_keys );
	into.add ( "interface_focus_follows_the_pad_and_hands_over", interface_focus_follows_the_pad_and_hands_over );
	into.add ( "interface_screens_stack_and_take_input", interface_screens_stack_and_take_input );
	into.add ( "interface_strings_read_refuse_and_count", interface_strings_read_refuse_and_count );
	into.add ( "interface_strings_say_fall_back_and_list_missing", interface_strings_say_fall_back_and_list_missing );
	into.add ( "interface_strings_load_from_the_game_and_switch", interface_strings_load_from_the_game_and_switch );

}