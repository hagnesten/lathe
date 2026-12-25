#include "tests/smoothing_tests/smoothing_tests.h"
#include "play/session/session.h"
#include "play/drawing/drawing.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"

void tests::smoothing_put ( world::world& in, world::entity one, double x, double y ) {

	lathe::position at;

	at.value.x = x;
	at.value.y = y;
	stock::bytes_copy ( world::world_has ( in, one, in.types.position ) ? world::world_write ( in, one, in.types.position ) : world::world_add ( in, one, in.types.position ), &at, sizeof ( lathe::position ) );

}

void tests::smoothing_mixes_place_turn_and_size ( check& report ) {

	world::placed_transform from;
	world::placed_transform to;
	float half = 0.70710678f;

	to.position.x = 10.0;
	to.rotation.y = half;
	to.rotation.w = half;
	to.scale = { 3.0f, 3.0f, 3.0f };

	world::placed_transform quarter = world::smoothing_mix ( from, to, 0.25f );
	world::placed_transform middle = world::smoothing_mix ( from, to, 0.5f );
	world::placed_transform end = world::smoothing_mix ( from, to, 1.0f );
	float turned = 2.0f * stock::atan2 ( middle.rotation.y, middle.rotation.w );

	report.close ( quarter.position.x, 2.5, 1.0e-9, "a quarter of the way between two ticks is a quarter of the way there" );
	report.close ( turned, 0.78539816, 1.0e-4, "halfway through a quarter turn is an eighth of a turn" );
	report.close ( middle.rotation.x * middle.rotation.x + middle.rotation.y * middle.rotation.y + middle.rotation.z * middle.rotation.z + middle.rotation.w * middle.rotation.w, 1.0, 1.0e-5, "and the turn stays a unit quaternion" );
	report.close ( middle.scale.x, 2.0, 1.0e-6, "sizes blend too" );
	report.expect ( end.position.x == 10.0 && end.scale.x == 3.0f, "at the end it is exactly the newest tick" );

}

void tests::smoothing_draws_between_the_last_two_ticks ( check& report ) {

	world::world game;
	world::smoothing smooth;

	world::world_start ( game );

	world::entity mover = world::world_create ( game );

	smoothing_put ( game, mover, 0.0, 0.0 );
	world::smoothing_capture ( smooth, game );
	smoothing_put ( game, mover, 10.0, 4.0 );

	world::entity late = world::world_create ( game );

	smoothing_put ( game, late, 7.0, 0.0 );
	report.expect ( world::smoothing_place ( game, mover ).position.x == 10.0, "with no smoothing set, a place is the newest tick's, as tick systems need" );

	game.smooth = &smooth;
	smooth.blend = 0.5f;
	report.close ( world::smoothing_place ( game, mover ).position.x, 5.0, 1.0e-9, "halfway to the next tick, it is drawn halfway between the last two" );
	report.close ( play::drawing_place ( game, mover ).position.y, 2.0, 1.0e-9, "and the engine's drawing uses the same place" );
	report.expect ( world::smoothing_place ( game, late ).position.x == 7.0, "an entity made since the tick before is drawn where it is" );

	smooth.blend = 1.0f;
	report.expect ( world::smoothing_place ( game, mover ).position.x == 10.0, "a blend of one draws the newest tick exactly" );

	smooth.blend = 0.5f;
	world::world_destroy ( game, mover );

	world::entity reused = world::world_create ( game );

	smoothing_put ( game, reused, 3.0, 0.0 );
	report.expect ( reused.index != mover.index || world::smoothing_place ( game, reused ).position.x == 3.0, "a new entity in an old one's slot is not blended with the old one" );
	game.smooth = nullptr;

}

void tests::smoothing_play_keeps_the_tick_before ( check& report ) {

	world::world authored;
	play::play_state play;
	stock::list < code::module_entry > none;
	lathe::rigid_body_3d body;
	lathe::collider_3d shape;

	world::world_start ( authored );

	world::entity ball = world::world_create ( authored );

	shape.shape = lathe::COLLIDER_SPHERE;
	smoothing_put ( authored, ball, 0.0, 10.0 );
	stock::bytes_copy ( world::world_add ( authored, ball, authored.types.rigid_body_3d ), &body, sizeof ( lathe::rigid_body_3d ) );
	stock::bytes_copy ( world::world_add ( authored, ball, authored.types.collider_3d ), &shape, sizeof ( lathe::collider_3d ) );
	play.time.rate = 10;

	if ( !report.expect ( play::play_start ( play, authored, none ), "play starts at 10 ticks a second" ) )
		return;

	for ( int32_t i = 0; i < 3; i++ )
		play::play_tick ( play, nullptr );

	double now = play::drawing_place ( *play.in, ball ).position.y;

	play.in->smooth = &play.smooth;
	play.smooth.blend = 0.0f;

	double before = play::drawing_place ( *play.in, ball ).position.y;

	play.smooth.blend = 0.5f;

	double middle = play::drawing_place ( *play.in, ball ).position.y;

	play.in->smooth = nullptr;
	report.expect ( before > now, "play keeps where the falling ball was at the tick before" );
	report.close ( middle, ( before + now ) * 0.5, 1.0e-9, "so a frame halfway between ticks draws it halfway down" );

}

void tests::smoothing_a_turned_view_keeps_gliding ( check& report ) {

	world::world game;
	world::smoothing smooth;
	stock::list < world::entity > none;
	stock::list < world::entity > turned;
	lathe::rotation left;

	world::world_start ( game );

	world::entity walker = world::world_create ( game );
	world::entity view = world::world_create ( game );
	world::entity held = world::world_create ( game );

	smoothing_put ( game, walker, 0.0, 0.0 );
	smoothing_put ( game, view, 0.0, 1.6 );
	smoothing_put ( game, held, 1.0, 0.0 );

	if ( !world::world_has ( game, view, game.types.rotation ) )
		world::world_add ( game, view, game.types.rotation );

	bool ready = world::cells_write ( game, view, game.types.rotation, left ) && world::hierarchy_set_parent ( game, view, walker, 0 ) && world::hierarchy_set_parent ( game, held, view, 0 );

	if ( !report.expect ( ready, "a walker carries a view, and the view holds something" ) )
		return;

	world::smoothing_capture ( smooth, game );
	smoothing_put ( game, walker, 4.0, 0.0 );

	stock::quaternion quarter = stock::axis_angle ( stock::vector3 { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f );

	left.value = { quarter.x, quarter.y, quarter.z, quarter.w };
	world::cells_write ( game, view, game.types.rotation, left );
	turned.push ( view );
	world::smoothing_exact ( smooth, none, turned );
	game.smooth = &smooth;
	smooth.blend = 0.25f;

	world::placed_transform eye = world::smoothing_place ( game, view );
	world::placed_transform hand = world::smoothing_place ( game, held );

	report.close ( eye.position.x, 1.0, 1.0e-6, "a view that turned ahead of the tick still glides with the walker that carries it" );
	report.close ( eye.position.y, 1.6, 1.0e-6, "at its own height" );
	report.close ( 2.0f * stock::atan2 ( eye.rotation.y, eye.rotation.w ), LATHE_PI * 0.5, 1.0e-4, "and shows its whole turn at once" );
	report.close ( hand.position.x, 1.0, 1.0e-5, "what the view holds turns around it" );
	report.close ( hand.position.z, -1.0, 1.0e-5, "and stays an arm's length away" );
	report.close ( world::smoothing_place ( game, walker ).position.x, 1.0, 1.0e-9, "while the walker is drawn between its ticks as before" );
	world::smoothing_exact ( smooth, turned, none );
	report.close ( world::smoothing_place ( game, view ).position.x, 4.0, 1.0e-9, "a view that also moved is drawn where it is" );
	game.smooth = nullptr;

}

void tests::smoothing_tests ( suite& into ) {

	into.add ( "smoothing_mixes_place_turn_and_size", smoothing_mixes_place_turn_and_size );
	into.add ( "smoothing_draws_between_the_last_two_ticks", smoothing_draws_between_the_last_two_ticks );
	into.add ( "smoothing_play_keeps_the_tick_before", smoothing_play_keeps_the_tick_before );
	into.add ( "smoothing_a_turned_view_keeps_gliding", smoothing_a_turned_view_keeps_gliding );

}