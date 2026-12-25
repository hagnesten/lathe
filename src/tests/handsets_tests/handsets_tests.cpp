#include "tests/handsets_tests/handsets_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/handsets/handsets.h"
#include "workshop/views/game/game.h"
#include "play/quality/quality.h"
#include "gui/game/stage/stage.h"
#include "stock/math/scalar/scalar.h"

void tests::handsets_shape_the_game_view ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;
	float fit [ 4 ] = { };

	shell_bench_start ( bench );
	shell_bench_open ( bench );

	report.expect ( workshop::actions_command ( registry, at, "game_device device=phone" ).fine && workshop::handsets_of ( made.handset ).width == 1080, "game_device picks a device" );
	report.expect ( made.handset.touch && made.handset.tier == 1, "a phone comes with touch and medium quality" );

	workshop::views_game_fit ( made, 0.0f, 0.0f, 1600.0f, 1000.0f, fit );
	report.close ( static_cast < double > ( fit [ 2 ] / fit [ 3 ] ), 1080.0 / 2340.0, 0.002, "the picture keeps the shape of the phone's screen" );
	report.expect ( fit [ 1 ] > 0.0f && fit [ 1 ] + fit [ 3 ] < 1000.0f && stock::abs ( fit [ 0 ] * 2.0f + fit [ 2 ] - 1600.0f ) <= 1.0f, "centered, with room for its body above and below" );

	report.expect ( workshop::actions_command ( registry, at, "game_device touch=off quality=low" ).fine && made.handset.device == 1 && !made.handset.touch && made.handset.tier == 0, "touch and quality change on their own" );
	report.expect ( !workshop::actions_command ( registry, at, "game_device device=toaster" ).fine && made.handset.device == 1, "a device not offered is refused" );

	workshop::shell_show ( made, workshop::dock_view::GAME );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::CHOICE, "Phone, upright" ) != nullptr && shell_node ( made, gui::node_kind::CHOICE, "Low quality" ) != nullptr, "the Game view's bar shows the device and its quality" );
	report.expect ( shell_node ( made, gui::node_kind::CHOICE, "Project window" ) == nullptr, "and leaves the aspect to the device" );
	shell_click ( made, gui::node_kind::SELECTABLE, "Touch" );
	report.expect ( made.handset.touch && made.log.back ( ).starts ( "game_device touch=on" ), "clicking Touch turns the mouse into a finger, through game_device" );

	workshop::actions_command ( registry, at, "game_device device=none" );
	report.expect ( !made.handset.touch && workshop::handsets_quality ( made.handset ) == -1, "no device gives the mouse and the scene's quality back" );

}

void tests::handsets_keep_the_interface_clear_of_their_edges ( check& report ) {

	fonts::face font;
	gui::stage on;

	on.device_insets [ 1 ] = 110.0f;
	on.device_insets [ 3 ] = 70.0f;
	gui::stage_begin ( on, &font, 1u, 1080.0f, 2340.0f );
	gui::stage_end ( on );
	report.expect ( on.safe_box [ 1 ] >= 110.0f && on.safe_box [ 1 ] + on.safe_box [ 3 ] <= 2270.0f, "the safe area stays below the camera and above the bottom bar" );

	on.device_insets [ 1 ] = on.device_insets [ 3 ] = 0.0f;
	on.fit.insets [ 1 ] = 150.0f;
	gui::stage_begin ( on, &font, 1u, 1080.0f, 2340.0f );
	gui::stage_end ( on );
	report.expect ( on.safe_box [ 1 ] >= 150.0f, "insets the game's style asks for still count" );

	for ( const workshop::handset& one : workshop::handsets_known )
		report.expect ( one.insets [ 0 ] + one.insets [ 2 ] <= static_cast < float > ( one.width ) * 0.25f && one.insets [ 1 ] + one.insets [ 3 ] <= static_cast < float > ( one.height ) * 0.25f, one.title );

}

void tests::handsets_turn_the_mouse_into_a_finger ( check& report ) {

	workshop::handset_state of;
	os::event got;

	got.kind = os::event_kind::MOUSE_DOWN;
	got.button = os::mouse_button::LEFT;
	got.x = 40;
	got.y = 90;
	report.expect ( !workshop::handsets_finger ( of, got ) && got.kind == os::event_kind::MOUSE_DOWN, "without touch the mouse stays a mouse" );

	of.touch = true;
	report.expect ( workshop::handsets_finger ( of, got ) && got.kind == os::event_kind::CONTACT_DOWN && got.touch.down && got.touch.x == 40.0f && got.touch.y == 90.0f, "with touch a press lands a finger" );

	got.kind = os::event_kind::MOUSE_MOVED;
	got.x = 60;
	report.expect ( workshop::handsets_finger ( of, got ) && got.kind == os::event_kind::CONTACT_MOVED && got.touch.x == 60.0f, "which slides with the mouse" );

	of.touch = false;
	got.kind = os::event_kind::MOUSE_UP;
	report.expect ( workshop::handsets_finger ( of, got ) && got.kind == os::event_kind::CONTACT_UP && !got.touch.down, "and lifts with the button, even when touch was turned off meanwhile" );

	of.touch = true;
	got.kind = os::event_kind::MOUSE_MOVED;
	report.expect ( !workshop::handsets_finger ( of, got ), "a mouse that only passes over touches nothing" );

	got.kind = os::event_kind::MOUSE_DOWN;
	got.button = os::mouse_button::RIGHT;
	report.expect ( !workshop::handsets_finger ( of, got ), "nor does another button" );

}

void tests::handsets_draw_at_their_quality ( check& report ) {

	shell_bench bench;
	workshop::handset_state of;

	shell_bench_start ( bench );
	shell_bench_open ( bench );

	world::world& in = *bench.doc.in;

	report.same ( static_cast < int32_t > ( play::quality_find ( in ).level ), static_cast < int32_t > ( lathe::QUALITY_3D_HIGH ), "a scene without settings draws at high quality" );
	of.tier = 0;
	in.quality_shown = workshop::handsets_quality ( of );

	lathe::quality_3d low = play::quality_find ( in );

	report.expect ( low.level == lathe::QUALITY_3D_LOW && low.scale < 1.0f && !low.mirrors, "a small phone draws it at low quality" );
	of.tier = HANDSETS_TIER_OWN;
	in.quality_shown = workshop::handsets_quality ( of );
	report.expect ( play::quality_find ( in ).level == lathe::QUALITY_3D_HIGH, "and the scene's own quality comes back" );

}

void tests::handsets_tests ( suite& into ) {

	into.add ( "handsets_shape_the_game_view", handsets_shape_the_game_view );
	into.add ( "handsets_keep_the_interface_clear_of_their_edges", handsets_keep_the_interface_clear_of_their_edges );
	into.add ( "handsets_turn_the_mouse_into_a_finger", handsets_turn_the_mouse_into_a_finger );
	into.add ( "handsets_draw_at_their_quality", handsets_draw_at_their_quality );

}