#include "tests/readout_tests/readout_tests.h"
#include "tests/enclosing_tests/enclosing_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "play/bodies/bodies.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "workshop/gauging/gauging.h"
#include "workshop/shell/shell.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/math/positions/positions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

play::readout_body tests::readout_row ( const play::readout& of, world::entity one ) {

	for ( const play::readout_body& row : of.bodies )
		if ( row.one == one )
			return row;

	return play::readout_body ( );

}

float tests::readout_between ( const play::readout& of, world::entity a, world::entity b ) {

	for ( const play::readout_contact& row : of.contacts )
		if ( ( row.a == a && row.b == b ) || ( row.a == b && row.b == a ) )
			return row.force;

	return -1.0f;

}

bool tests::readout_same ( const play::readout& a, const play::readout& b ) {

	bool same = a.bodies.count ( ) == b.bodies.count ( ) && a.contacts.count ( ) == b.contacts.count ( ) && a.awake == b.awake && a.islands == b.islands;

	for ( const play::readout_body& row : a.bodies ) {

		play::readout_body other = readout_row ( b, row.one );

		same = same && other.speed == row.speed && other.force == row.force && other.touching == row.touching && other.asleep == row.asleep;

	}

	for ( const play::readout_contact& row : a.contacts )
		same = same && readout_between ( b, row.a, row.b ) == row.force;

	return same;

}

void tests::readout_weighs_a_stack ( check& report ) {

	bodies_bench bench;
	play::readout found;

	bodies_bench_start ( bench );

	world::entity floor = bodies_solid ( bench.game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false );
	world::entity crates [ 3 ];

	bodies_size ( bench.game, floor, 10.0f, 1.0f, 10.0f );

	for ( int32_t i = 0; i < 3; i++ )
		crates [ i ] = bodies_solid ( bench.game, 0.0, 0.5 + i, 0.0, TYPES_COLLIDER_BOX, true );

	bodies_run ( bench, 180 );
	play::readout_take ( bench.game, BODIES_STEP, found );

	float weight = readout_row ( found, crates [ 0 ] ).mass * 9.81f;

	report.close ( readout_row ( found, crates [ 0 ] ).mass, 1.0, 1e-6, "a crate is 1 kg" );
	report.close ( readout_between ( found, floor, crates [ 0 ] ), 3.0f * weight, 0.3, "the floor carries three crates, 29.4 N" );
	report.close ( readout_between ( found, crates [ 0 ], crates [ 1 ] ), 2.0f * weight, 0.2, "the lowest carries two" );
	report.close ( readout_between ( found, crates [ 1 ], crates [ 2 ] ), weight, 0.1, "and the middle one carries one" );
	report.close ( readout_row ( found, crates [ 0 ] ).force, 5.0f * weight, 0.5, "the lowest crate is pressed on from both sides" );
	report.expect ( readout_row ( found, crates [ 0 ] ).touching == 2 && readout_row ( found, crates [ 2 ] ).touching == 1, "and touches two bodies, the top one only one" );
	report.expect ( found.asleep == 3 && found.awake == 0 && found.still == 1 && found.pairs == 3, "all three sleep on one still body and are three pairs" );

}

void tests::readout_groups_what_leans_together ( check& report ) {

	bodies_bench bench;
	play::readout found;

	bodies_bench_start ( bench );
	bodies_size ( bench.game, bodies_solid ( bench.game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 20.0f, 1.0f, 20.0f );

	world::entity low = bodies_solid ( bench.game, 0.0, 0.5, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity high = bodies_solid ( bench.game, 0.0, 1.5, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity alone = bodies_solid ( bench.game, 5.0, 0.5, 0.0, TYPES_COLLIDER_BOX, true );

	bodies_run ( bench, 10 );
	play::readout_take ( bench.game, BODIES_STEP, found );
	report.same ( found.islands, 2, "a stack and a crate beside it are two groups, though one floor carries both" );
	report.expect ( readout_row ( found, low ).island == readout_row ( found, high ).island && readout_row ( found, low ).island != readout_row ( found, alone ).island, "the two of the stack in one" );

}

void tests::readout_tells_the_load_of_a_joint ( check& report ) {

	bodies_bench bench;
	play::readout found;
	lathe::joint_3d link;

	bodies_bench_start ( bench );

	world::entity lamp = bodies_solid ( bench.game, 0.0, 2.0, 0.0, TYPES_COLLIDER_BOX, true );

	link.kind = lathe::JOINT_BALL;
	link.anchor = { 0.0f, 1.0f, 0.0f };
	link.strength = 20.0f;
	world::cells_put ( bench.game, lamp, bench.game.types.joint_3d, link );
	bodies_run ( bench, 60 );
	play::readout_take ( bench.game, BODIES_STEP, found );

	if ( !report.expect ( found.joints.count ( ) == 1, "the joint is listed" ) )
		return;

	report.close ( found.joints [ 0 ].force, 9.81, 0.05, "it holds the lamp's weight" );
	report.close ( found.joints [ 0 ].used, 0.4905, 0.003, "which is 49 % of what it bears" );

}

void tests::readout_reads_an_earlier_tick_as_it_was ( check& report ) {

	bodies_bench bench;
	world::snapshot then;
	play::readout before;
	play::readout later;
	play::readout again;

	bodies_scene ( bench );
	bodies_run ( bench, 45 );
	world::snapshot_take ( bench.game, then );
	play::readout_take ( bench.game, BODIES_STEP, before );
	bodies_run ( bench, 60 );
	play::readout_take ( bench.game, BODIES_STEP, later );
	world::snapshot_restore ( bench.game, then );
	play::readout_take ( bench.game, BODIES_STEP, again );
	report.expect ( before.contacts.count ( ) > 2 && !readout_same ( before, later ), "a second later the scene stands otherwise" );
	report.expect ( readout_same ( before, again ), "back at the earlier tick every force, speed and group is what it was" );

}

void tests::readout_leaves_the_game_as_it_is ( check& report ) {

	bodies_bench watched;
	bodies_bench plain;
	play::readout found;
	stock::list < play::readout_line > lines;

	bodies_scene ( watched );
	bodies_scene ( plain );

	for ( int32_t i = 0; i < 90; i++ ) {

		bodies_run ( watched, 1 );
		play::readout_take ( watched.game, BODIES_STEP, found );
		play::readout_lines ( watched.game, i % 2 == 0, BODIES_STEP, ~0u, lines );

	}

	bodies_run ( plain, 90 );
	report.expect ( world::snapshot_hash ( watched.game ) == world::snapshot_hash ( plain.game ), "a game read and drawn after every tick ends in the same bits as one left alone" );

}

void tests::readout_places_what_is_in_an_enclosure ( check& report ) {

	bodies_bench bench;
	play::readout found;
	lathe::enclosure what;

	bodies_bench_start ( bench );
	what.gravity_from = lathe::ENCLOSURE_OWN;

	world::entity ship = enclosing_make ( bench, what, 100.0, 20.0, 0.0 );
	world::entity deck = enclosing_solid ( bench, ship, 0.0, 0.0, 0.0, TYPES_COLLIDER_BOX, false );
	world::entity crate = enclosing_solid ( bench, ship, 0.0, 1.0, 0.0, TYPES_COLLIDER_BOX, true );

	enclosing_put ( bench, ship, { 100.0, 20.0, 0.0 }, stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, stock::pi_float * 0.5f ) );
	bodies_run ( bench, 30 );
	play::readout_take ( bench.game, BODIES_STEP, found );

	stock::vector3d center = readout_row ( found, crate ).center;

	report.expect ( stock::abs ( center.x - 99.0 ) < 0.02 && stock::abs ( center.y - 20.0 ) < 0.02, "on a ship lying on its side a crate a meter over the deck is a meter beside it" );
	report.close ( readout_between ( found, deck, crate ), 9.81, 0.1, "and presses on the deck with its weight" );

	for ( const play::readout_contact& one : found.contacts )
		report.expect ( stock::abs ( one.point.x - 99.5 ) < 0.02 && stock::abs ( stock::abs ( one.normal.x ) - 1.0f ) < 0.001f, "where they touch and which way are given in the world as well" );

}

void tests::readout_draws_forces_and_speeds_to_scale ( check& report ) {

	bodies_bench bench;
	stock::list < play::readout_line > lines;

	report.close ( play::readout_length ( 1.0f ), 0.1, 1e-6, "1 N is drawn 10 cm long" );
	report.close ( play::readout_length ( 1023.0f ), 1.0, 1e-5, "1023 N a meter" );
	bodies_bench_start ( bench );

	world::entity ball = bodies_solid ( bench.game, 0.0, 50.0, 0.0, TYPES_COLLIDER_SPHERE, true );
	lathe::rigid_body_3d moving;

	moving.velocity = { 8.0f, 0.0f, 0.0f };
	moving.gravity_scale = 0.0f;
	moving.linear_damping = 0.0f;
	world::cells_put ( bench.game, ball, bench.game.types.rigid_body_3d, moving );
	bodies_run ( bench, 1 );
	play::readout_lines ( bench.game, false, BODIES_STEP, READOUT_SPEEDS, lines );

	if ( report.expect ( lines.count ( ) == 5, "a speed is an arrow of five lines" ) ) {

		report.close ( lines [ 0 ].to.x - lines [ 0 ].from.x, 0.8, 1e-4, "8 m/s reach 80 cm, where the ball is a tenth of a second later" );
		report.expect ( lines [ 0 ].color == play::readout_speed, "in the color of speeds" );

	}

	play::readout_lines ( bench.game, false, BODIES_STEP, READOUT_BOXES, lines );
	report.same ( lines.count ( ), 12, "a box has twelve edges" );
	play::readout_lines ( bench.game, false, BODIES_STEP, READOUT_SHAPES, lines );
	report.expect ( !lines.empty ( ) && lines [ 0 ].color == play::readout_awake, "an awake body is drawn in green" );
	play::readout_lines ( bench.game, false, BODIES_STEP, 0u, lines );
	report.expect ( lines.empty ( ), "and nothing is drawn unless asked for" );

}

void tests::readout_actions_show_draw_and_read ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t crate = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, crate, "name.value", "\"Crate\"" );
	workshop::journal_set ( bench.doc, crate, "position.value", "0 3 0" );
	workshop::journal_add ( bench.doc, crate, "collider_3d" );
	workshop::journal_add ( bench.doc, crate, "rigid_body_3d" );

	workshop::action_result read = workshop::actions_command ( registry, at, "physics_read" );

	report.expect ( read.fine && read.value.find ( " Crate\",\"state\":\"awake\"" ) > 0 && read.message.starts ( "1 awake, 0 asleep in 1 group" ), read.value.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, "physics_show" ).fine, "without a window there is no Physics view" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	report.expect ( workshop::actions_command ( registry, at, "physics_show page=contacts order=depth" ).fine && made.gauging.page == workshop::gauging_page::CONTACTS && made.gauging.order == workshop::gauging_order::DEPTH && made.gauging.down && workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::PHYSICS ) ), "physics_show opens the view on a page and a column" );
	report.expect ( workshop::actions_command ( registry, at, "physics_draw what=contacts" ).fine && workshop::actions_command ( registry, at, "physics_draw what=speeds" ).fine && made.gauging.drawn == ( READOUT_CONTACTS | READOUT_SPEEDS ), "parts are drawn one by one" );
	report.expect ( workshop::actions_command ( registry, at, "physics_draw what=contacts shown=false" ).fine && made.gauging.drawn == READOUT_SPEEDS, "and taken away again" );
	report.expect ( !workshop::actions_command ( registry, at, "physics_draw what=ghosts" ).fine, "a part there is not is refused" );

}

void tests::readout_tests ( suite& into ) {

	into.add ( "readout_weighs_a_stack", readout_weighs_a_stack );
	into.add ( "readout_groups_what_leans_together", readout_groups_what_leans_together );
	into.add ( "readout_tells_the_load_of_a_joint", readout_tells_the_load_of_a_joint );
	into.add ( "readout_reads_an_earlier_tick_as_it_was", readout_reads_an_earlier_tick_as_it_was );
	into.add ( "readout_leaves_the_game_as_it_is", readout_leaves_the_game_as_it_is );
	into.add ( "readout_places_what_is_in_an_enclosure", readout_places_what_is_in_an_enclosure );
	into.add ( "readout_draws_forces_and_speeds_to_scale", readout_draws_forces_and_speeds_to_scale );
	into.add ( "readout_actions_show_draw_and_read", readout_actions_show_draw_and_read );

}