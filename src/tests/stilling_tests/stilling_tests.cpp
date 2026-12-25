#include "tests/stilling_tests/stilling_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/threading/threads/threads.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/journal/journal.h"
#include "workshop/stilling/stilling.h"
#include "workshop/views/game/game.h"

bool tests::stilling_fill ( graphics::canvas& paint, gpu::commands, void* given ) {

	workshop::shell& made = *static_cast < workshop::shell* > ( given );

	workshop::views_game_draw ( &made.tiles [ 0 ], paint, 0.0f, 0.0f, STILLING_TEST_WIDTH, STILLING_TEST_HEIGHT );

	return true;

}

bool tests::stilling_scene ( check& report, mixing_bench& made ) {

	if ( !mixing_bench_open ( report, made, nullptr ) )
		return false;

	workshop::document& doc = made.bench.doc;
	uint64_t camera = workshop::journal_create ( doc );
	uint64_t sky = workshop::journal_create ( doc );
	uint64_t ball = workshop::journal_create ( doc );

	workshop::journal_set ( doc, camera, "position.value", "0 0 4" );
	workshop::journal_add ( doc, camera, "camera_3d" );
	workshop::journal_add ( doc, sky, "sky_3d" );
	workshop::journal_add ( doc, ball, "mesh_3d" );
	workshop::journal_set ( doc, ball, "mesh_3d.shape", "1" );
	workshop::journal_set ( doc, ball, "scale.value", "2 2 2" );
	workshop::journal_set ( doc, ball, "mesh_3d.color", "0.9 0.1 0.1 1" );
	made.made.tiles [ 0 ] = { &made.made, nullptr };
	workshop::shell_act ( made.made, "play_start paused=true" );

	return report.expect ( made.made.play.playing, "a ball under a sky plays" );

}

void tests::stilling_starts_shows_and_saves ( check& report ) {

	mixing_bench made;
	gpu::device_options options;
	stock::text why;

	if ( !stilling_scene ( report, made ) )
		return;

	workshop::shell& shell = made.made;
	workshop::still_session& still = shell.still;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	int64_t until = os::clock_now ( ) + STILLING_TEST_PATIENCE;
	stock::list < uint8_t > pixels;

	options.backend = gpu::backend_kind::REFERENCE;
	options.overlays_off = true;

	gpu::device on = gpu::device_open ( options, why );

	workshop::shell_act ( shell, "still_save" );
	report.expect ( shell.status_wrong && shell.status.find ( "still_start" ) >= 0, "with no still there is nothing to save, and it says how to start one" );
	workshop::shell_act ( shell, "still_start width=192 samples=24 bounces=3" );

	if ( !report.expect ( gpu::device_valid ( on ) && still.on && still.width == 192, "still_start begins one" ) )
		return;

	bool drawn = true;
	int32_t first = -1;

	while ( drawn && !graphics::developing_done ( still.order ) && os::clock_now ( ) < until ) {

		drawn = graphics::offscreen_draw ( on, STILLING_TEST_WIDTH, STILLING_TEST_HEIGHT, clear, stilling_fill, &shell, pixels, why );
		first = first < 0 ? graphics::developing_gathered ( still.order ) : first;
		os::thread_yield ( );

	}

	drawn = drawn && graphics::offscreen_draw ( on, STILLING_TEST_WIDTH, STILLING_TEST_HEIGHT, clear, stilling_fill, &shell, pixels, why );

	const uint8_t* middle = pixels.empty ( ) ? nullptr : pixels.data ( ) + ( STILLING_TEST_HEIGHT / 2 * STILLING_TEST_WIDTH + STILLING_TEST_WIDTH / 2 ) * 4;

	report.expect ( drawn && first < 24 && graphics::developing_done ( still.order ), "the Game view draws on while the still gathers, until it has all it was asked for" );
	report.expect ( middle && middle [ 0 ] > 60 && middle [ 0 ] > middle [ 1 ] * 2 && still.height == 108, "it shows the red ball, worked out at the picture's own size" );

	stock::text path = stock::path_join ( made.folder, "still.png" );
	stock::list < uint8_t > bytes;
	image::picture saved;

	gpu::frame_begin ( on );
	workshop::shell_act ( shell, workshop::action_line ( "still_save" ).text ( "out", path ) );
	report.expect ( shell.later.count ( ) == 1 && !shell.status_wrong && !os::file_exists ( path ), "asked for inside a frame, the picture waits" );
	gpu::frame_end ( on );
	workshop::shell_act_later ( shell );

	bool read = os::file_load ( path, bytes ) == os::file_error::NONE && image::png_read ( bytes.data ( ), bytes.count ( ), saved ) == image::status::OK;
	float color [ 4 ] = { };

	if ( read )
		saved.read ( saved.width / 2, saved.height / 2, color );

	report.expect ( read && saved.width == 192 && saved.height == 108 && color [ 0 ] > color [ 1 ] * 2.0f, shell.status.get ( ) );
	workshop::shell_act ( shell, "still_stop" );
	workshop::stilling_drop ( still, on );
	report.expect ( !still.on && still.order.shots.empty ( ), "still_stop shows the game again" );
	gpu::device_close ( on );
	mixing_bench_close ( made );

}

void tests::stilling_ends_when_the_game_goes_on ( check& report ) {

	mixing_bench made;

	if ( !stilling_scene ( report, made ) )
		return;

	workshop::shell& shell = made.made;

	workshop::shell_act ( shell, "play_pause paused=false" );
	workshop::shell_act ( shell, "still_start" );
	report.expect ( shell.still.on && shell.play.paused, "a still pauses the game" );
	workshop::stilling_keep ( shell.still, shell.play );
	report.expect ( shell.still.on, "and stays while it is paused" );
	workshop::shell_act ( shell, "play_step ticks=1" );
	workshop::stilling_keep ( shell.still, shell.play );
	report.expect ( !shell.still.on, "a step of the game ends it" );
	workshop::shell_act ( shell, "still_start" );
	workshop::shell_act ( shell, "play_stop" );
	workshop::stilling_keep ( shell.still, shell.play );
	report.expect ( !shell.still.on, "and so does stopping" );
	mixing_bench_close ( made );

}

void tests::stilling_show ( workshop::shell& made, float width ) {

	gui::pointer_state away;

	workshop::shell_show ( made, workshop::dock_view::GAME );

	for ( int32_t i = 0; i < 3; i++ )
		workshop::shell_frame ( made, width, 1080.0f, away );

}

void tests::stilling_bar_is_even ( check& report ) {

	mixing_bench made;

	if ( !stilling_scene ( report, made ) )
		return;

	workshop::shell& shell = made.made;

	stilling_show ( shell, 1920.0f );
	report.expect ( shell_node ( shell, gui::node_kind::SELECTABLE, "Still" ) != nullptr, "the Game view offers a still while the game plays" );
	shell_frame_at ( shell, nullptr, false );
	shell_frame_at ( shell, nullptr, false );
	shell_click ( shell, gui::node_kind::SELECTABLE, "Still" );
	report.expect ( shell.still.on && shell.log.back ( ).starts ( "still_start" ), "clicking it starts one, through still_start" );

	const float widths [ 2 ] = { 1920.0f, 1100.0f };

	for ( float width : widths ) {

		stilling_show ( shell, width );

		const gui::node* wide = shell_node ( shell, gui::node_kind::CHOICE, "1920 wide" );
		const gui::node* many = shell_node ( shell, gui::node_kind::CHOICE, "256 samples" );
		const gui::node* save = shell_node ( shell, gui::node_kind::BUTTON, "Save" );
		const gui::node* shape = shell_node ( shell, gui::node_kind::CHOICE, "Project window" );

		if ( !report.expect ( wide && many && save && shape, stock::writer ( ).add ( "its bar has the width, the samples and a button to save, under the shape: " ).number ( wide ? 1 : 0 ).number ( many ? 1 : 0 ).number ( save ? 1 : 0 ).number ( shape ? 1 : 0 ).get ( ) ) )
			return;

		const gui::node* turned = shell_node ( shell, gui::node_kind::SELECTABLE, "Still" );

		if ( report.expect ( turned != nullptr, "the switch is there too" ) )
			report.expect ( turned->x + turned->width <= shell.ui.nodes [ save->parent ].x + shell.ui.nodes [ save->parent ].width - shell.look.space + 0.51f && turned->y + turned->height <= save->y,stock::writer ( ).add ( "above the choices and inside the view: it ends at " ).fixed ( turned->x + turned->width, 1 ).add ( " of " ).fixed ( shell.ui.nodes [ save->parent ].x + shell.ui.nodes [ save->parent ].width, 1 ).add ( ", and the shape is at " ).fixed ( shape->x, 1 ).add ( " with " ).fixed ( shape->width, 1 ).get ( ) );

		const gui::node* rate = shell_node ( shell, gui::node_kind::CHOICE, "Unlimited" );

		if ( report.expect ( rate != nullptr, "the frame rate stays in the bar" ) )
			report.expect ( rate->x + rate->width <= shell.ui.nodes [ rate->parent ].x + shell.ui.nodes [ rate->parent ].width - shell.look.space + 0.51f, stock::writer ( ).add ( "at " ).fixed ( width, 0 ).add ( " wide the frame rate ends at " ).fixed ( rate->x + rate->width, 1 ).add ( " in a bar that ends at " ).fixed ( shell.ui.nodes [ rate->parent ].x + shell.ui.nodes [ rate->parent ].width, 1 ).get ( ) );

		float middle = wide->y + wide->height * 0.5f;

		report.expect ( wide->height == many->height && wide->height == shape->height && stock::abs ( many->y + many->height * 0.5f - middle ) < 0.51f && stock::abs ( save->y + save->height * 0.5f - middle ) < 0.51f, stock::writer ( ).add ( "at " ).fixed ( width, 0 ).add ( " wide they are as high as the bar above and stand on one line" ).get ( ) );
		report.expect ( save->x >= many->x + many->width && save->x + save->width <= shell.ui.nodes [ save->parent ].x + shell.ui.nodes [ save->parent ].width - shell.look.space + 0.51f, stock::writer ( ).add ( "nothing runs over the end: the button ends at " ).fixed ( save->x + save->width, 1 ).add ( " in a bar that ends at " ).fixed ( shell.ui.nodes [ save->parent ].x + shell.ui.nodes [ save->parent ].width, 1 ).add ( ", and starts at " ).fixed ( save->x, 1 ).add ( " after samples end at " ).fixed ( many->x + many->width, 1 ).get ( ) );

	}

	shell_frame_at ( shell, nullptr, false );
	shell_frame_at ( shell, nullptr, false );
	shell_click ( shell, gui::node_kind::SELECTABLE, "Still" );
	stilling_show ( shell, 1920.0f );
	report.expect ( !shell.still.on && !shell_node ( shell, gui::node_kind::BUTTON, "Save" ), "clicking again closes it, and its bar goes" );
	mixing_bench_close ( made );

}

void tests::stilling_tests ( suite& into ) {

	into.add ( "stilling_starts_shows_and_saves", stilling_starts_shows_and_saves );
	into.add ( "stilling_ends_when_the_game_goes_on", stilling_ends_when_the_game_goes_on );
	into.add ( "stilling_bar_is_even", stilling_bar_is_even );

}