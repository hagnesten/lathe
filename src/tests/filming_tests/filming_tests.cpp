#include "tests/filming_tests/filming_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/needs_tests/needs_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/files/files.h"
#include "os/threading/address_wait/address_wait.h"
#include "play/picture/picture.h"
#include "program/doing/doing.h"
#include "program/editing/editing.h"
#include "sound/formats/wav/wav.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/lines/lines.h"

bool tests::filming_film ( const stock::text& folder, const char* name, int32_t frames, double rate, bool sound, check& report ) {

	films::reel_writer to;
	films::frame one;
	films::frame_shape shape;
	jobs::pool on;
	sound::clip tone;
	stock::list < uint8_t > heard;
	stock::list < uint8_t > rgba;
	stock::text why;
	uint32_t top = 0;
	uint32_t bottom = 0;

	shape.width = FILMING_TESTS_WIDTH;
	shape.height = FILMING_TESTS_HEIGHT;
	shape.chroma = films::frame_chroma::FULL;
	films::making_rate ( rate, top, bottom );

	bool fine = on.start ( 1 ) && films::frame_make ( one, shape ) && films::reel_start ( to, stock::path_join ( folder, name ), shape, top, bottom, false, why );

	rgba.fill ( shape.width * shape.height * 4, static_cast < uint8_t > ( 255 ) );

	for ( int32_t i = 0; i < frames && fine; i++ ) {

		for ( int32_t p = 0; p < shape.width * shape.height; p++ ) {

			rgba [ p * 4 ] = static_cast < uint8_t > ( 20 + i * 20 );
			rgba [ p * 4 + 1 ] = 40;
			rgba [ p * 4 + 2 ] = 40;

		}

		films::frame_from_rgba ( rgba.data ( ), one );
		fine = films::reel_add ( to, one, 90, on, why );

	}

	on.stop ( );

	if ( sound && tone.make ( 1, 48000, static_cast < int32_t > ( frames / rate * 48000.0 ) ) ) {

		for ( int32_t i = 0; i < tone.frames; i++ )
			tone.plane ( 0 ) [ i ] = stock::sin ( static_cast < float > ( i % 960 ) * 0.0654498f ) * 0.5f;

		sound::wav_write ( tone, sound::wav_kind::PCM_16, heard );

	}

	fine = fine && films::reel_finish ( to, heard, why );

	return report.expect ( fine, fine ? "a film is written" : why.get ( ) );

}

bool tests::filming_start ( filming_bench& bench, const char* scene, check& report, code::module_entry module ) {

	stock::list < code::module_entry > modules;
	stock::text why;

	if ( module )
		modules.push ( module );

	world::world_start ( bench.authored );

	bool fine = world::scene_read ( bench.authored, scene, stock::length ( scene ), why );

	if ( !report.expect ( fine, fine ? "the scene is read" : why.get ( ) ) )
		return false;

	bench.play.hearing.root = bench.folder.root;
	fine = play::play_start ( bench.play, bench.authored, modules );

	return report.expect ( fine, fine ? "it plays" : bench.play.problem.get ( ) );

}

bool tests::filming_cell ( filming_bench& bench, const char* name, lathe::film& out ) {

	world::world& in = *bench.play.in;

	for ( int32_t i = 0; i < in.entities.slots.count ( ); i++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( i ) );
		world::own_name held;

		if ( one.valid ( ) && world::cells_read ( in, one, in.types.name, held ) && stock::equal ( world::cells_text ( in, held.value ), name ) )
			return world::cells_read ( in, one, in.types.film, out );

	}

	return false;

}

bool tests::filming_set ( filming_bench& bench, const char* name, const lathe::film& cell ) {

	world::world& in = *bench.play.in;

	for ( int32_t i = 0; i < in.entities.slots.count ( ); i++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( i ) );
		world::own_name held;

		if ( !one.valid ( ) || !world::cells_read ( in, one, in.types.name, held ) || !stock::equal ( world::cells_text ( in, held.value ), name ) )
			continue;

		stock::bytes_copy ( world::world_write ( in, one, in.types.film ), &cell, sizeof ( cell ) );

		return true;

	}

	return false;

}

void tests::filming_ticks ( filming_bench& bench, int32_t count, int64_t rest ) {

	stock::atomic < uint32_t > still;

	for ( int32_t i = 0; i < count; i++ ) {

		play::play_tick ( bench.play, nullptr );
		os::address_wait ( still, 0u, rest );

	}

}

int32_t tests::filming_frame ( filming_bench& bench, check& report ) {

	stock::list < uint8_t > pixels;
	stock::text why;
	bool drawn = play::play_picture ( bench.play, FILMING_TESTS_WIDTH, FILMING_TESTS_HEIGHT, pixels, why );

	if ( !report.expect ( drawn, drawn ? "it is drawn" : why.get ( ) ) )
		return -1;

	const uint8_t* middle = pixels.data ( ) + ( FILMING_TESTS_HEIGHT / 2 * FILMING_TESTS_WIDTH + FILMING_TESTS_WIDTH / 2 ) * 4;

	return middle [ 0 ] < middle [ 1 ] / 4 ? -1 : ( middle [ 0 ] - 20 + 10 ) / 20;

}

void tests::filming_time_is_kept ( check& report ) {

	lathe::film one;

	for ( int32_t i = 0; i < 60; i++ )
		play::screening_step ( one, 1.0 / 60.0, 2.0 );

	report.expect ( stock::abs ( one.time - 1.0 ) < 1.0e-9 && one.length == 2.0 && !one.ended, "a second of ticks is a second of film" );
	one.speed = 0.5f;

	for ( int32_t i = 0; i < 119; i++ )
		play::screening_step ( one, 1.0 / 60.0, 2.0 );

	report.expect ( one.playing && !one.ended && one.time < 2.0, "at half the speed it takes twice as long" );
	play::screening_step ( one, 1.0 / 60.0, 2.0 );
	play::screening_step ( one, 1.0 / 60.0, 2.0 );
	report.expect ( !one.playing && one.ended && one.time == 2.0, "it stops at its end and says so" );
	one.time = 0.5;
	one.playing = true;
	one.loop = true;
	one.speed = 1.0f;
	play::screening_step ( one, 1.75, 2.0 );
	report.expect ( one.playing && !one.ended && stock::abs ( one.time - 0.25 ) < 1.0e-9, "or goes on from its start" );
	one.time = -3.0;
	one.playing = false;
	play::screening_step ( one, 1.0, 2.0 );
	report.expect ( one.time == 0.0, "a time before its start is its start" );
	play::screening_step ( one, 1.0, 0.0 );
	one.playing = true;
	play::screening_step ( one, 1.0, 0.0 );
	report.expect ( one.playing && one.time == 0.0, "a film that cannot be read waits" );

}

void tests::filming_shows_the_frame_of_the_moment ( check& report ) {

	filming_bench bench;
	lathe::film cell;
	const char* scene = "lathe scene 1\n@1 entity\n@1 name.value \"screen\"\n@1 position.value 0 0 0\n@1 sprite_2d.picture \"wall\"\n@1 sprite_2d.size 40 30\n@1 sprite_2d.color 1 1 1 1\n@1 film.file \"shot.film\"\n@1 film.screen \"wall\"\n";

	if ( !films_bench_start ( bench.folder, report ) || !filming_film ( bench.folder.root, "shot.film", 10, 10.0, false, report ) || !filming_start ( bench, scene, report ) )
		return;

	report.same ( filming_frame ( bench, report ), 0, "the first frame is shown before a tick" );

	for ( int32_t i = 0; i < 27; i++ )
		play::play_tick ( bench.play, nullptr );

	report.expect ( filming_cell ( bench, "screen", cell ) && stock::abs ( cell.time - 0.45 ) < 0.0001 && stock::abs ( cell.length - 1.0 ) < 0.0001, stock::writer ( ).add ( "after 27 ticks it is at " ).fixed ( cell.time, 4 ).add ( " of " ).fixed ( cell.length, 4 ).take ( ).get ( ) );
	report.same ( filming_frame ( bench, report ), 4, "and shows the frame of that moment" );
	cell.time = 0.85;
	cell.playing = false;
	filming_set ( bench, "screen", cell );
	report.same ( filming_frame ( bench, report ), 8, "moving its time shows that frame, also while it waits" );
	cell.time = 0.15;
	filming_set ( bench, "screen", cell );
	report.same ( filming_frame ( bench, report ), 1, "and going back shows an earlier one" );
	report.same ( filming_frame ( bench, report ), 1, "which stays in the next picture" );

	stock::text why;
	int64_t now = bench.play.ticks;

	cell.playing = true;
	filming_set ( bench, "screen", cell );

	for ( int32_t i = 0; i < 90; i++ )
		play::play_tick ( bench.play, nullptr );

	report.expect ( filming_cell ( bench, "screen", cell ) && cell.ended && !cell.playing, "it ends" );
	report.same ( filming_frame ( bench, report ), 9, "on its last frame" );
	report.expect ( play::play_rewind ( bench.play, now - 1, why ) && filming_cell ( bench, "screen", cell ) && !cell.ended && stock::abs ( cell.time - 26.0 / 60.0 ) < 0.0001, "and going back in time takes the film along" );

}

void tests::filming_shows_on_solid_things ( check& report ) {

	filming_bench bench;
	stock::list < uint8_t > pixels [ 2 ];
	stock::text why;
	const char* scene = "lathe scene 1\n@1 entity\n@1 name.value \"screen\"\n@1 position.value 0 -2 0\n@1 sprite_3d.picture \"shot.film\"\n@1 sprite_3d.size 6 4\n@1 film.file \"shot.film\"\n@1 film.playing false\n@2 entity\n@2 name.value \"eye\"\n@2 position.value 0 0 3\n@2 camera_3d.field_y 50\n@3 entity\n@3 name.value \"sun\"\n@3 position.value 0 2 3\n@3 light_3d.kind 0\n";

	if ( !films_bench_start ( bench.folder, report ) || !filming_film ( bench.folder.root, "shot.film", 10, 10.0, false, report ) || !filming_start ( bench, scene, report ) )
		return;

	lathe::film cell;
	int32_t reds [ 2 ] = { };

	filming_cell ( bench, "screen", cell );

	for ( int32_t i = 0; i < 2; i++ ) {

		cell.time = i == 0 ? 0.05 : 0.95;
		filming_set ( bench, "screen", cell );

		bool drawn = play::play_picture ( bench.play, FILMING_TESTS_WIDTH, FILMING_TESTS_HEIGHT, pixels [ i ], why );

		if ( !report.expect ( drawn, drawn ? "it is drawn" : why.get ( ) ) )
			return;

		reds [ i ] = pixels [ i ] [ ( FILMING_TESTS_HEIGHT / 2 * FILMING_TESTS_WIDTH + FILMING_TESTS_WIDTH / 2 ) * 4 ];

	}

	report.expect ( reds [ 1 ] > reds [ 0 ] + 20, stock::writer ( ).add ( "a card in 3D shows the frame of the moment, from " ).number ( reds [ 0 ] ).add ( " red to " ).number ( reds [ 1 ] ).take ( ).get ( ) );

}

bool tests::filming_wall_fill ( graphics::canvas& paint, gpu::commands, void* given ) {

	filming_wall& wall = *static_cast < filming_wall* > ( given );
	world::query_walk walk;
	world::query_chunk chunk;

	paint.content_root = wall.root;
	paint.pictures.patient = true;

	while ( world::query_each ( *wall.game->in, wall.game->in->types.film, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::film cell;

			world::cells_read ( *wall.game->in, chunk.ids [ r ], wall.game->in->types.film, cell );
			cell.time = wall.drawn < FILMING_TESTS_TURNS - 1 ? 0.05 : 0.95;
			world::cells_write ( *wall.game->in, chunk.ids [ r ], wall.game->in->types.film, cell );

		}

	}

	wall.drawn++;
	play::play_draw ( *wall.game->in, wall.game->plan, wall.game->host, wall.screen, paint, 0.0f, 0.0f, FILMING_TESTS_WIDTH, FILMING_TESTS_HEIGHT, play::play_shown_time ( *wall.game ), &wall.game->smooth );

	return true;

}

bool tests::filming_wall_reds ( filming_bench& bench, gpu::device on, int32_t* reds, check& report ) {

	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	stock::text why;

	for ( int32_t i = 0; i < 2; i++ ) {

		filming_wall wall;
		stock::list < uint8_t > pixels;

		wall.game = &bench.play;
		wall.root = bench.folder.root;

		bool drawn = graphics::offscreen_draw ( on, FILMING_TESTS_WIDTH, FILMING_TESTS_HEIGHT, clear, filming_wall_fill, &wall, pixels, why, FILMING_TESTS_TURNS - 1 + i );

		if ( !report.expect ( drawn, drawn ? "it is drawn" : why.get ( ) ) )
			return false;

		reds [ i ] = pixels [ ( FILMING_TESTS_HEIGHT / 2 * FILMING_TESTS_WIDTH + FILMING_TESTS_WIDTH / 2 ) * 4 ];

	}

	return true;

}

void tests::filming_moves_on_in_a_second_canvas ( check& report ) {

	filming_bench bench;
	int32_t reds [ 2 ] = { };
	const char* scene = "lathe scene 1\n@1 entity\n@1 name.value \"screen\"\n@1 position.value 0 -2 0\n@1 sprite_3d.picture \"shot.film\"\n@1 sprite_3d.size 6 4\n@1 film.file \"shot.film\"\n@1 film.playing false\n@2 entity\n@2 name.value \"eye\"\n@2 position.value 0 0 3\n@2 camera_3d.field_y 50\n@3 entity\n@3 name.value \"sun\"\n@3 position.value 0 2 3\n@3 light_3d.kind 0\n";
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	if ( films_bench_start ( bench.folder, report ) && filming_film ( bench.folder.root, "shot.film", 10, 10.0, false, report ) && filming_start ( bench, scene, report ) && filming_wall_reds ( bench, on, reds, report ) )
		report.expect ( reds [ 1 ] > reds [ 0 ] + 20, stock::writer ( ).add ( "a game drawn a second time elsewhere still moves its film on, from " ).number ( reds [ 0 ] ).add ( " red to " ).number ( reds [ 1 ] ).take ( ).get ( ) );

	gpu::device_close ( on );

}

void tests::filming_shows_on_materials ( check& report ) {

	const char* materials [ 2 ] = { "lathe material 1\npicture \"shot.film\"\nrough 1\n", "lathe material 1\ncolor 0 0 0 1\nglow 1 1 1 1\nglow_picture \"wall\"\nrough 1\n" };
	const char* screens [ 2 ] = { "", "@1 film.screen \"wall\"\n" };
	const char* kinds [ 2 ] = { "picture", "glow, by the name of its screen," };
	gpu::device on = reference_device_open ( report );

	for ( int32_t k = 0; k < 2 && gpu::device_valid ( on ); k++ ) {

		filming_bench bench;
		int32_t reds [ 2 ] = { };
		stock::text scene = stock::writer ( ).add ( "lathe scene 1\n@1 entity\n@1 name.value \"screen\"\n@1 position.value 0 0 0\n@1 scale.value 6 6 0.1\n@1 mesh_3d.shape 0\n@1 mesh_3d.color 1 1 1 1\n@1 material_3d.file \"wall.material\"\n@1 film.file \"shot.film\"\n@1 film.playing false\n" ).add ( screens [ k ] ).add ( "@2 entity\n@2 name.value \"eye\"\n@2 position.value 0 0 3\n@2 camera_3d.field_y 50\n@3 entity\n@3 name.value \"sun\"\n@3 position.value 0 2 3\n@3 light_3d.kind 0\n" ).take ( );

		if ( !films_bench_start ( bench.folder, report ) || !filming_film ( bench.folder.root, "shot.film", 10, 10.0, false, report ) )
			break;

		build_write ( bench.folder.root, "wall.material", materials [ k ] );

		if ( !filming_start ( bench, scene.get ( ), report ) )
			break;

		if ( !filming_wall_reds ( bench, on, reds, report ) )
			break;

		report.expect ( reds [ 1 ] > reds [ 0 ] + 20, stock::writer ( ).add ( "a material with the film as its " ).add ( kinds [ k ] ).add ( " still shows the frame of the moment after " ).number ( FILMING_TESTS_TURNS ).add ( " pictures, from " ).number ( reds [ 0 ] ).add ( " red to " ).number ( reds [ 1 ] ).take ( ).get ( ) );

	}

	gpu::device_close ( on );

}

void tests::filming_shows_in_stills_of_the_editor ( check& report ) {

	films_bench folder;
	program::doing_state state;
	program::editing_picture picture;
	stock::writer out;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > pixels;
	stock::text why;
	fonts::face font;

	if ( !films_bench_start ( folder, report ) || !filming_film ( folder.root, "shot.film", 10, 10.0, false, report ) )
		return;

	build_write ( folder.root, "bench.lathe", "lathe project 1\nname \"Bench\"\nscene \"bench.scene\"\nmodule \"module\"\n" );
	build_write ( folder.root, "wall.material", "lathe material 1\ncolor 0 0 0 1\nglow 1 1 1 1\nglow_picture \"wall\"\nrough 1\n" );
	build_write ( folder.root, "bench.scene", "lathe scene 1\n@1 entity\n@1 position.value 0 0 0\n@1 scale.value 6 6 0.1\n@1 mesh_3d.shape 0\n@1 mesh_3d.color 1 1 1 1\n@1 material_3d.file \"wall.material\"\n@1 film.file \"shot.film\"\n@1 film.screen \"wall\"\n@1 film.playing false\n@1 film.time 0.95\n@2 entity\n@2 position.value 0 0 3\n@2 camera_3d.field_y 50\n" );

	workshop::shell* made = stock::create < workshop::shell > ( stock::memory_tag::TESTS );
	bool opened = workshop::project_open ( stock::path_join ( folder.root, "bench.lathe" ), state.opened, why ) && program::doing_open ( state, stock::path_join ( folder.root, "bench.scene" ).get ( ), nullptr, "editor", out, "filming-test" );
	gpu::device on = reference_device_open ( report );

	if ( report.expect ( opened, opened ? "a game opens in the editor" : why.empty ( ) ? out.get ( ) : why.get ( ) ) && gpu::device_valid ( on ) ) {

		int32_t shown = 0;

		state.at.game = &state.opened;
		fonts::pixel_font_open ( bytes, font );
		workshop::shell_start ( *made, state.at.doc, state.registry, state.at, &font, true );
		workshop::shell_act ( *made, "view_show view=game" );
		workshop::shell_act ( *made, "play_start paused=true" );
		report.expect ( made->play.playing, made->status.get ( ) );
		program::editing_settle_frames ( *made, FILMING_TESTS_WINDOW, FILMING_TESTS_WINDOW );
		picture.made = made;

		bool drawn = graphics::offscreen_draw ( on, FILMING_TESTS_WINDOW, FILMING_TESTS_WINDOW, nullptr, program::editing_fill, &picture, pixels, why );

		report.expect ( drawn, drawn ? "the editor is drawn" : why.get ( ) );

		for ( int32_t i = 0; i < pixels.count ( ); i += 4 )
			shown += pixels [ i ] > pixels [ i + 1 ] + 60 && pixels [ i ] > pixels [ i + 2 ] + 60 ? 1 : 0;

		report.expect ( shown > FILMING_TESTS_SEEN, stock::writer ( ).add ( "the first picture of the Game view shows the film on the wall, over " ).number ( shown ).add ( " pixels" ).take ( ).get ( ) );
		workshop::shell_act ( *made, "play_stop" );

	}

	gpu::device_close ( on );
	stock::destroy ( made );
	program::doing_close ( state );

}

void tests::filming_menu_glue ( lathe::context& at ) {

	lathe::ui screen;

	screen.at = &at;
	screen.picture ( "wall", static_cast < float > ( FILMING_TESTS_WIDTH ), static_cast < float > ( FILMING_TESTS_HEIGHT ) );

}

int32_t tests::filming_menu_entry ( lathe::registry* into ) {

	lathe::system_info menu;

	menu.name = "filming_menu";
	menu.when = lathe::phase::FRAME;
	menu.run = filming_menu_glue;

	return into->calls->system_add ( into, &menu ) >= 0 ? 0 : 1;

}

void tests::filming_shows_in_the_interface ( check& report ) {

	filming_bench bench;
	lathe::film cell;
	const char* scene = "lathe scene 1\n@1 entity\n@1 name.value \"screen\"\n@1 film.file \"shot.film\"\n@1 film.screen \"wall\"\n@1 film.playing false\n";

	if ( !films_bench_start ( bench.folder, report ) || !filming_film ( bench.folder.root, "shot.film", 10, 10.0, false, report ) || !filming_start ( bench, scene, report, filming_menu_entry ) || !filming_cell ( bench, "screen", cell ) )
		return;

	const int32_t frames [ 3 ] = { 0, 7, 3 };

	for ( int32_t frame : frames ) {

		cell.time = frame * 0.1 + 0.05;
		filming_set ( bench, "screen", cell );
		report.same ( filming_frame ( bench, report ), frame, "an interface picture that names the screen shows the frame of the moment" );

	}

}

bool tests::filming_pair_fill ( graphics::canvas& paint, gpu::commands, void* given ) {

	filming_pair& pair = *static_cast < filming_pair* > ( given );

	paint.content_root = pair.root;
	paint.pictures.patient = true;

	for ( int32_t i = 0; i < 2; i++ ) {

		play::play_state& game = *pair.games [ i ];
		float left = static_cast < float > ( i * FILMING_TESTS_WIDTH );

		graphics::canvas_clip_push ( paint, left, 0.0f, FILMING_TESTS_WIDTH, FILMING_TESTS_HEIGHT );
		play::play_draw ( *game.in, game.plan, game.host, pair.screens [ i ], paint, left, 0.0f, FILMING_TESTS_WIDTH, FILMING_TESTS_HEIGHT, play::play_shown_time ( game ), &game.smooth );
		graphics::canvas_clip_pop ( paint );

	}

	pair.owners = paint.pictures.owners.count ( );

	return true;

}

void tests::filming_two_games_show_their_own_frames ( check& report ) {

	const char* flat = "lathe scene 1\n@1 entity\n@1 name.value \"screen\"\n@1 position.value 0 0 0\n@1 sprite_2d.picture \"shot.film\"\n@1 sprite_2d.size 40 30\n@1 sprite_2d.color 1 1 1 1\n@1 film.file \"shot.film\"\n@1 film.playing false\n";
	const char* solid = "@1 film.file \"shot.film\"\n@1 film.playing false\n@2 entity\n@2 name.value \"eye\"\n@2 position.value 0 0 3\n@2 camera_3d.field_y 50\n@3 entity\n@3 name.value \"sun\"\n@3 position.value 0 2 3\n@3 light_3d.kind 0\n";
	const char* wall = "lathe scene 1\n@1 entity\n@1 name.value \"screen\"\n@1 position.value 0 0 0\n@1 scale.value 6 6 0.1\n@1 mesh_3d.shape 0\n@1 mesh_3d.color 1 1 1 1\n@1 film.screen \"wall\"\n";
	const char* starts [ FILMING_TESTS_SCREENS ] = { flat, "lathe scene 1\n@1 entity\n@1 name.value \"screen\"\n@1 position.value 0 -2 0\n@1 sprite_3d.picture \"shot.film\"\n@1 sprite_3d.size 6 4\n", wall, wall, wall };
	const char* looks [ FILMING_TESTS_SCREENS ] = { "", "", "@1 material_3d.file \"glow.material\"\n", "@1 material_3d.file \"glow.material\"\n@1 values_3d.name_1 \"rough\"\n@1 values_3d.value_1 0.7 0 0 0\n", "@1 material_3d.file \"code.material\"\n" };
	const char* kinds [ FILMING_TESTS_SCREENS ] = { "flat screen", "card", "material", "material with a value of the entity's own", "material with code" };
	gpu::device on = reference_device_open ( report );

	for ( int32_t s = 0; s < FILMING_TESTS_SCREENS && gpu::device_valid ( on ); s++ ) {

		stock::text scene = stock::writer ( ).add ( starts [ s ] ).add ( looks [ s ] ).add ( s > 0 ? solid : "" ).take ( );
		filming_bench first;
		filming_bench second;
		filming_bench* benches [ 2 ] = { &first, &second };
		filming_pair pair;
		stock::list < uint8_t > pixels;
		stock::text why;
		lathe::film cell;
		const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		int32_t reds [ 2 ] = { };

		if ( !films_bench_start ( first.folder, report ) || !filming_film ( first.folder.root, "shot.film", 10, 10.0, false, report ) )
			break;

		build_write ( first.folder.root, "glow.material", "lathe material 1\ncolor 0 0 0 1\nglow 1 1 1 1\nglow_picture \"wall\"\nrough 1\n" );
		build_write ( first.folder.root, "code.material", "lathe material 1\ncolor 0 0 0 1\ncode \"code.shade\"\nset shown \"wall\"\n" );
		build_write ( first.folder.root, "code.shade", "[material] texture2d shown;\n\nsurface paint ( surface made, surface_place at ) {\n\tmade.glow = sample ( shown, mesh_picture_filter, at.uv ).rgb;\n\treturn made;\n}\n" );
		second.folder.root = first.folder.root;
		pair.root = first.folder.root;

		for ( int32_t i = 0; i < 2; i++ ) {

			if ( !filming_start ( *benches [ i ], scene.get ( ), report ) || !filming_cell ( *benches [ i ], "screen", cell ) )
				return gpu::device_close ( on );

			cell.time = i == 0 ? 0.05 : 0.95;
			filming_set ( *benches [ i ], "screen", cell );
			pair.games [ i ] = &benches [ i ]->play;

		}

		second.folder.root = stock::text ( );

		bool drawn = graphics::offscreen_draw ( on, FILMING_TESTS_WIDTH * 2, FILMING_TESTS_HEIGHT, clear, filming_pair_fill, &pair, pixels, why );

		if ( !report.expect ( drawn, drawn ? "two games are drawn in one window" : why.get ( ) ) )
			break;

		for ( int32_t i = 0; i < 2; i++ )
			reds [ i ] = pixels [ ( FILMING_TESTS_HEIGHT / 2 * FILMING_TESTS_WIDTH * 2 + FILMING_TESTS_WIDTH / 2 + i * FILMING_TESTS_WIDTH ) * 4 ];

		report.same ( pair.owners, 2, "each game has its own pictures" );
		report.expect ( reds [ 1 ] > reds [ 0 ] + 20, stock::writer ( ).add ( "the same film on a " ).add ( kinds [ s ] ).add ( " shows each game's own moment, " ).number ( reds [ 0 ] ).add ( " and " ).number ( reds [ 1 ] ).add ( " red" ).take ( ).get ( ) );

	}

	gpu::device_close ( on );

}

void tests::filming_sound_stays_with_the_picture ( check& report ) {

	filming_bench bench;
	lathe::film cell;
	const char* scene = "lathe scene 1\n@1 entity\n@1 name.value \"screen\"\n@1 position.value 0 0 0\n@1 film.file \"shot.film\"\n";

	if ( !films_bench_start ( bench.folder, report ) || !filming_film ( bench.folder.root, "shot.film", 40, 10.0, true, report ) || !filming_start ( bench, scene, report ) )
		return;

	play::hearing_state& hearing = bench.play.hearing;
	play::screening_state& films = bench.play.films;

	filming_ticks ( bench, 30, 2000000ll );

	if ( !report.expect ( films.voices.count ( ) == 1 && films.voices [ 0 ].track, films.problem.empty ( ) ? "its sound plays" : films.problem.get ( ) ) )
		return;

	double at = static_cast < double > ( hearing.mixer.position ( films.voices [ 0 ].track->voice ) ) / 48000.0;

	filming_cell ( bench, "screen", cell );
	report.expect ( stock::abs ( at - cell.time ) < SCREENING_DRIFT, stock::writer ( ).add ( "at " ).fixed ( at, 3 ).add ( " s while the picture is at " ).fixed ( cell.time, 3 ).take ( ).get ( ) );
	cell.time = 3.0;
	filming_set ( bench, "screen", cell );

	filming_ticks ( bench, 20, 16000000ll );

	at = static_cast < double > ( hearing.mixer.position ( films.voices [ 0 ].track->voice ) ) / 48000.0;
	filming_cell ( bench, "screen", cell );
	report.expect ( stock::abs ( at - cell.time ) < SCREENING_DRIFT && films.seeks == 1, stock::writer ( ).add ( "after a jump at " ).fixed ( at, 3 ).add ( " s while the picture is at " ).fixed ( cell.time, 3 ).add ( ", " ).number ( films.seeks ).add ( " moves" ).take ( ).get ( ) );
	cell.playing = false;
	filming_set ( bench, "screen", cell );

	for ( int32_t i = 0; i < 10; i++ )
		play::play_tick ( bench.play, nullptr );

	double still = static_cast < double > ( hearing.mixer.position ( films.voices [ 0 ].track->voice ) ) / 48000.0;

	for ( int32_t i = 0; i < 10; i++ )
		play::play_tick ( bench.play, nullptr );

	report.expect ( static_cast < double > ( hearing.mixer.position ( films.voices [ 0 ].track->voice ) ) / 48000.0 == still, "it waits when the picture waits" );
	cell.playing = true;
	filming_set ( bench, "screen", cell );

	for ( int32_t i = 0; i < 90; i++ )
		play::play_tick ( bench.play, nullptr );

	filming_cell ( bench, "screen", cell );
	report.expect ( cell.ended && films.voices.count ( ) == 1 && !films.voices [ 0 ].track, "and ends with it" );

}

void tests::filming_actions_make_and_place ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text why;

	bool made_it = needs_make ( bench, report ) && workshop::project_open ( bench.project_file, opened, why );

	if ( !report.expect ( made_it, made_it ? "a project is open" : why.get ( ) ) )
		return;

	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;
	films_plain ( stock::path_join ( bench.game, "art/ball.y4m" ), 64, 32, 5, "420jpeg" );

	workshop::action_result made = workshop::actions_command ( registry, at, "film_convert path=art/ball.y4m quality=70" );

	report.expect ( made.fine && made.message.starts ( "Made ball.film: 64x32, 0.2 s" ), made.message.get ( ) );

	workshop::action_result facts = workshop::actions_command ( registry, at, "film_facts path=art/ball.film" );

	report.expect ( facts.fine && facts.value.find ( "frames\t5\nrate\t29.970\n" ) > 0, facts.fine ? facts.value.get ( ) : facts.message.get ( ) );

	workshop::action_result placed = workshop::actions_command ( registry, at, "entity_place path=art/ball.film x=2 space=3d" );
	stock::text written = journal_text ( scene );

	report.expect ( placed.fine && written.find ( "film.file \"art/ball.film\"" ) > 0 && written.find ( "sprite_3d.picture \"art/ball.film\"" ) > 0 && written.find ( "sprite_3d.size 2.0 1.0" ) > 0, placed.fine ? written.get ( ) : placed.message.get ( ) );

	workshop::action_result same = workshop::actions_command ( registry, at, "film_convert path=art/ball.film" );

	report.expect ( !same.fine && same.message.starts ( "a film cannot be written over" ), same.message.get ( ) );

	workshop::action_result none = workshop::actions_command ( registry, at, "film_convert path=art/hero.png" );

	report.expect ( !none.fine && none.message.find ( "name the first of a numbered row" ) > 0, none.message.get ( ) );

	workshop::action_result away = workshop::actions_command ( registry, at, "film_convert path=http://127.0.0.1:1/main.m3u8" );

	report.expect ( !away.fine && away.message.starts ( "name the .film file to write" ), away.message.get ( ) );

}

void tests::filming_tests ( suite& into ) {

	into.add ( "filming_time_is_kept", filming_time_is_kept );
	into.add ( "filming_shows_the_frame_of_the_moment", filming_shows_the_frame_of_the_moment );
	into.add ( "filming_shows_on_solid_things", filming_shows_on_solid_things );
	into.add ( "filming_moves_on_in_a_second_canvas", filming_moves_on_in_a_second_canvas );
	into.add ( "filming_shows_on_materials", filming_shows_on_materials );
	into.add ( "filming_shows_in_stills_of_the_editor", filming_shows_in_stills_of_the_editor );
	into.add ( "filming_shows_in_the_interface", filming_shows_in_the_interface );
	into.add ( "filming_two_games_show_their_own_frames", filming_two_games_show_their_own_frames );
	into.add ( "filming_sound_stays_with_the_picture", filming_sound_stays_with_the_picture );
	into.add ( "filming_actions_make_and_place", filming_actions_make_and_place );

}