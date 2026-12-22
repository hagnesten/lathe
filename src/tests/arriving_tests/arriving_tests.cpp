#include "tests/arriving_tests/arriving_tests.h"
#include "tests/gestures_tests/gestures_tests.h"
#include "tests/variants_tests/variants_tests.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constexpr const char* const tests::arriving_lunge = "{ \"name\": \"Lunge\", \"blend_in\": 0, \"blend_out\": 0, \"root_motion\": true, \"sections\": [ { \"name\": \"All\", \"clip\": \"Walk\", \"arrive\": [ 0.1, 0.5 ] } ] }";

stock::vector3d tests::arriving_place ( const animator_stage& stage ) {

	stock::vector3d place;

	world::cells_read ( stage.game, stage.hero, stage.game.types.position, place );

	return place;

}

stock::vector3 tests::arriving_faces ( const animator_stage& stage ) {

	stock::quaternion turn;

	world::cells_read ( stage.game, stage.hero, stage.game.types.rotation, turn );

	return stock::rotate ( turn, { 0.0f, 0.0f, 1.0f } );

}

void tests::arriving_begin ( animator_stage& stage, const lathe::arrive_3d& to ) {

	world::cells_put ( stage.game, stage.hero, stage.game.types.arrive_3d, to );
	gestures_begin ( stage, "Lunge", "" );

}

void tests::gestures_arrive_at_a_place ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, gestures_machine ( arriving_lunge ).get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	lathe::arrive_3d to;

	to.place = { 1.5f, 0.4f, 2.0f };
	arriving_begin ( stage, to );
	animator_ticks ( stage, 6 );

	stock::vector3d early = arriving_place ( stage );

	report.expect ( stock::abs ( early.x ) < 0.0001 && stock::abs ( early.z - 0.14 ) < 0.001, "before the arrival opens the clip alone moves the character" );

	double farthest = 0.0;
	stock::vector3d last = early;

	for ( int32_t tick = 0; tick < 24; tick++ ) {

		animator_ticks ( stage, 1 );

		stock::vector3d now = arriving_place ( stage );
		double apart = static_cast < double > ( stock::length ( stock::vector3 { static_cast < float > ( now.x - last.x ), static_cast < float > ( now.y - last.y ), static_cast < float > ( now.z - last.z ) } ) );

		farthest = stock::max ( farthest, apart );
		last = now;

	}

	stock::vector3 faces = arriving_faces ( stage );

	report.expect ( stock::abs ( last.x - 1.5 ) < 0.001 && stock::abs ( last.y - 0.4 ) < 0.001 && stock::abs ( last.z - 2.0 ) < 0.001, stock::writer ( ).add ( "at 0.5 s of its clip it stands at 1.5, 0.4, 2: " ).fixed ( last.x, 4 ).add ( ", " ).fixed ( last.y, 4 ).add ( ", " ).fixed ( last.z, 4 ).get ( ) );
	report.expect ( farthest < 0.2, stock::writer ( ).add ( "without a jump on the way, " ).fixed ( farthest, 3 ).add ( " m in the longest tick" ).get ( ) );
	report.expect ( faces.x > 0.5f && faces.z > 0.4f && stock::abs ( faces.y ) < 0.0001f, "turned toward it" );
	animator_ticks ( stage, 6 );

	stock::vector3d after = arriving_place ( stage );

	report.expect ( stock::abs ( stock::length ( stock::vector3 { static_cast < float > ( after.x - last.x ), 0.0f, static_cast < float > ( after.z - last.z ) } ) - 0.14f ) < 0.001f, "then the clip moves it on, 0.14 m in 0.1 s, the way it faces" );
	animator_stage_close ( stage );

}

void tests::gestures_follow_a_moving_target_and_stop_short ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, gestures_machine ( arriving_lunge ).get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	world::entity target = world::world_create ( stage.game );
	stock::vector3d place = { 2.0, 0.0, 1.0 };
	stock::quaternion turned = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, -stock::half_pi_float );
	lathe::arrive_3d to;

	world::cells_put ( stage.game, target, stage.game.types.position, place );
	world::cells_put ( stage.game, target, stage.game.types.rotation, turned );
	to.target = world::cells_entity ( target );
	to.gap = 0.6f;
	arriving_begin ( stage, to );

	for ( int32_t tick = 0; tick < 30; tick++ ) {

		animator_ticks ( stage, 1 );
		place.z += 0.02;
		world::cells_put ( stage.game, target, stage.game.types.position, place );

	}

	stock::vector3d now = arriving_place ( stage );
	stock::vector3 left = { static_cast < float > ( place.x - now.x ), 0.0f, static_cast < float > ( place.z - 0.02 - now.z ) };
	stock::vector3 faces = arriving_faces ( stage );

	report.expect ( stock::abs ( stock::length ( left ) - 0.6f ) < 0.001f, stock::writer ( ).add ( "it ends 0.6 m from a target that moved 0.6 m meanwhile: " ).fixed ( static_cast < double > ( stock::length ( left ) ), 4 ).get ( ) );
	report.expect ( stock::dot ( faces, stock::normalize ( left ) ) > 0.999f, "and faces it" );
	animator_stage_close ( stage );

	if ( !animator_stage_open ( report, stage, gestures_machine ( arriving_lunge ).get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	to = lathe::arrive_3d ( );
	target = world::world_create ( stage.game );
	place = { 0.0, 0.0, 3.0 };
	world::cells_put ( stage.game, target, stage.game.types.position, place );
	world::cells_put ( stage.game, target, stage.game.types.rotation, turned );
	to.target = world::cells_entity ( target );
	to.place = { 0.0f, 0.0f, 1.0f };
	to.turn = lathe::ARRIVE_3D_MATCH;
	arriving_begin ( stage, to );
	animator_ticks ( stage, 30 );
	now = arriving_place ( stage );
	faces = arriving_faces ( stage );
	report.expect ( stock::abs ( now.x + 1.0 ) < 0.001 && stock::abs ( now.z - 3.0 ) < 0.001 && faces.x < -0.999f, "a meter ahead of a target turned to -X is beside it, and matching turns the character the same way" );
	animator_stage_close ( stage );

}

void tests::gestures_turn_on_their_way_without_circling ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, gestures_machine ( arriving_lunge ).get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	lathe::arrive_3d to;
	double widest = 0.0;

	to.place = { 1.0f, 0.0f, 0.0f };
	to.gap = 0.3f;
	arriving_begin ( stage, to );

	for ( int32_t tick = 0; tick < 30; tick++ ) {

		animator_ticks ( stage, 1 );
		widest = stock::max ( widest, stock::abs ( arriving_place ( stage ).z ) );

	}

	stock::vector3d now = arriving_place ( stage );
	stock::vector3 left = { static_cast < float > ( 1.0 - now.x ), 0.0f, static_cast < float > ( -now.z ) };

	report.expect ( stock::abs ( stock::length ( left ) - 0.3f ) < 0.001f && left.x > 0.27f, stock::writer ( ).add ( "a character a quarter turn from its target stops on the near side of it, at " ).fixed ( now.x, 3 ).add ( ", " ).fixed ( now.z, 3 ).get ( ) );
	report.expect ( widest < 0.25, stock::writer ( ).add ( "and strays no more than " ).fixed ( widest, 3 ).add ( " m to the side while it turns" ).get ( ) );
	animator_stage_close ( stage );

}

void tests::gestures_arrive_under_a_turned_parent ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, gestures_machine ( arriving_lunge ).get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	world::entity ship = world::world_create ( stage.game );
	lathe::arrive_3d to;

	world::cells_put ( stage.game, ship, stage.game.types.position, stock::vector3d { 10.0, 2.0, -4.0 } );
	world::cells_put ( stage.game, ship, stage.game.types.rotation, stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, 0.9f ) );
	world::hierarchy_set_parent ( stage.game, stage.hero, ship, 0 );
	to.place = { 11.0f, 2.0f, -2.5f };
	arriving_begin ( stage, to );
	animator_ticks ( stage, 30 );

	world::placed_transform now = world::transforms_world ( stage.game, stage.hero );

	report.expect ( stock::abs ( now.position.x - 11.0 ) < 0.001 && stock::abs ( now.position.y - 2.0 ) < 0.001 && stock::abs ( now.position.z + 2.5 ) < 0.001, stock::writer ( ).add ( "on a ship turned 0.9 it arrives at the place in the world: " ).fixed ( now.position.x, 4 ).add ( ", " ).fixed ( now.position.y, 4 ).add ( ", " ).fixed ( now.position.z, 4 ).get ( ) );
	animator_stage_close ( stage );

}

void tests::arrivals_are_kept_in_files_and_edited ( check& report ) {

	animation::machine made;
	stock::text why;
	stock::text written;
	stock::text wrong = gestures_machine ( "{ \"name\": \"A\", \"sections\": [ { \"name\": \"S\", \"clip\": \"Walk\", \"to\": 0.4, \"arrive\": [ 0.1, 0.5 ] } ] }" );
	stock::text right = gestures_machine ( arriving_lunge );

	report.expect ( !animation::machines_read ( wrong.get ( ), wrong.size ( ), made, why ) && why.find ( "not a stretch of it" ) >= 0, why.get ( ) );
	made = animation::machine ( );
	animation::machines_read ( right.get ( ), right.size ( ), made, why );
	animation::machines_write ( made, written );
	made = animation::machine ( );
	report.expect ( animation::machines_read ( written.get ( ), written.size ( ), made, why ) && made.gestures [ 0 ].sections [ 0 ].arrive_from == 0.1f && made.gestures [ 0 ].sections [ 0 ].arrive_to == 0.5f, "an arrival is written and read back" );

	figures_bench bench;

	if ( !figures_bench_open ( report, bench ) ) {

		figures_bench_close ( bench );

		return;

	}

	variants_file ( bench.root, "hero.machine", variants_base );
	figures_act ( bench, "machine_gesture_add path=hero.machine name=Lunge clip=Walk root_motion=true" );
	report.expect ( !figures_act ( bench, "machine_section_set path=hero.machine gesture=Lunge section=Walk arrive_from=0.2" ).fine, "a start without an end is refused" );
	report.expect ( figures_act ( bench, "machine_section_set path=hero.machine gesture=Lunge section=Walk arrive_from=0.2 arrive_to=0.6" ).fine, "both are set" );
	figures_act ( bench, "machine_section_set path=hero.machine gesture=Lunge section=Walk to=0.5" );

	const animation::machine* kept = variants_kept ( "hero.machine" );

	report.expect ( kept && kept->gestures [ 0 ].sections [ 0 ].arrive_from == 0.2f && kept->gestures [ 0 ].sections [ 0 ].arrive_to == 0.5f, "ending the section sooner brings the arrival with it" );
	figures_act ( bench, "machine_section_set path=hero.machine gesture=Lunge section=Walk arrive_to=0" );
	kept = variants_kept ( "hero.machine" );
	report.expect ( kept && kept->gestures [ 0 ].sections [ 0 ].arrive_from == 0.0f && kept->gestures [ 0 ].sections [ 0 ].arrive_to == 0.0f, "0 takes it away" );
	figures_bench_close ( bench );

}

void tests::arriving_tests ( suite& into ) {

	into.add ( "gestures_arrive_at_a_place", gestures_arrive_at_a_place );
	into.add ( "gestures_follow_a_moving_target_and_stop_short", gestures_follow_a_moving_target_and_stop_short );
	into.add ( "gestures_turn_on_their_way_without_circling", gestures_turn_on_their_way_without_circling );
	into.add ( "gestures_arrive_under_a_turned_parent", gestures_arrive_under_a_turned_parent );
	into.add ( "arrivals_are_kept_in_files_and_edited", arrivals_are_kept_in_files_and_edited );

}