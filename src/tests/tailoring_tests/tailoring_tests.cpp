#include "tests/tailoring_tests/tailoring_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "physics/soft/filling/filling.h"
#include "physics/soft/squeezing/squeezing.h"
#include "play/draping/draping.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::tailoring_make ( const char* steps, physics::soft_form& of ) {

	stock::list < physics::tailor_step > read;
	stock::text why;
	bool fine = physics::tailoring_read ( steps, read, why );

	physics::tailoring_apply ( read, of );
	physics::weaving_finish ( physics::fabric ( ), true, of );

	return fine;

}

lathe::text tests::tailoring_text ( world::world& game, const char* letters ) {

	world::store_handle handle;
	lathe::text made;

	if ( !letters [ 0 ] )
		return made;

	world::store_text_set ( game.data, handle, letters );
	world::cells_hold ( made, handle );

	return made;

}

int32_t tests::tailoring_count ( const physics::soft_form& of, physics::soft_held held ) {

	int32_t count = 0;

	for ( const physics::soft_treat& one : of.treats )
		count += one.held == held ? 1 : 0;

	return count;

}

double tests::tailoring_mass ( const physics::soft_form& of ) {

	double mass = 0.0;

	for ( float light : of.light )
		mass += light > 0.0f ? 1.0 / static_cast < double > ( light ) : 0.0;

	return mass;

}

void tests::tailoring_steps_are_read_and_written ( check& report ) {

	const char* all = "hold from=0,0.9,0 rim; free facing=0,1,0; firm amount=3 to=1,0.5,1 fade=0.25; bend amount=0.5; weigh amount=2; strong amount=0.1; cut from=0.4,0.4,0 to=0.6,0.6,1; finer amount=2";
	const char* wrong [ ] = { "from=0,0,0", "hold from=1,0", "firm amount=0", "weigh amount=2x", "hold from=0.5,0,0 to=0.4,1,1", "hold fade=2", "finer amount=9", "hold hold" };
	stock::list < physics::tailor_step > steps;
	stock::text why;

	if ( !report.expect ( physics::tailoring_read ( all, steps, why ), why.get ( ) ) )
		return;

	report.same ( steps.count ( ), 8, "every kind of step is read" );
	report.expect ( stock::equal ( physics::tailoring_write ( steps ).get ( ), all ), physics::tailoring_write ( steps ).get ( ) );
	report.expect ( physics::tailoring_suits ( steps, true, true, why ), "all of them suit cloth cut from a model" );
	report.expect ( !physics::tailoring_suits ( steps, true, false, why ), "a sheet is not made finer" );
	report.expect ( !physics::tailoring_suits ( steps, false, true, why ), "and a soft body is not bent or cut" );
	report.expect ( physics::tailoring_read ( "", steps, why ) && steps.empty ( ), "no steps are fine" );

	for ( const char* one : wrong ) {

		why = stock::text ( );
		report.expect ( !physics::tailoring_read ( one, steps, why ) && !why.empty ( ), one );

	}

}

void tests::tailoring_steps_change_parts_of_a_sheet ( check& report ) {

	physics::soft_form plain;
	physics::soft_form made;

	physics::weaving_sheet ( { 1.0f, 1.0f }, 10, 10, physics::fabric ( ), plain );
	made = plain;
	report.expect ( tailoring_make ( "hold from=0,1,0; free from=0.25,1,0 to=0.75,1,1", made ), "the steps are read" );
	report.same ( tailoring_count ( made, physics::soft_held::HELD ), 6, "the top edge is held but for its middle" );
	report.same ( tailoring_count ( made, physics::soft_held::FREED ), 5, "which hangs free" );
	report.close ( tailoring_mass ( made ), 0.2, 1.0e-6, "and it weighs what it did" );

	made = plain;
	tailoring_make ( "weigh amount=3 to=1,0.5,1", made );
	report.close ( tailoring_mass ( made ), 0.2 * ( 0.45 + 0.55 * 3.0 ), 1.0e-5, "its lower half is three times as heavy" );

	made = plain;
	tailoring_make ( "firm amount=3 to=0,1,1 fade=1", made );

	float before = 0.0f;
	bool even = true;

	for ( int32_t column = 0; column <= 10; column++ ) {

		float now = made.treats [ column ].firm;

		even = even && ( column == 0 ? now == 3.0f : stock::abs ( before - now - 0.2f ) < 0.0001f );
		before = now;

	}

	report.expect ( even, "a fade lets a step go evenly" );
	report.close ( made.links [ 0 ].firm / plain.links [ 0 ].firm, 2.9, 0.001, "and a link takes the middle of its ends" );

	made = plain;
	tailoring_make ( "cut from=0.4,0.4,0 to=0.6,0.6,1", made );
	report.same ( plain.faces.count ( ) - made.faces.count ( ), 8, "a cut takes the four cells between its points out" );
	report.same ( made.look.corners.count ( ), made.faces.count ( ) * 3, "of what is drawn too" );
	report.close ( tailoring_mass ( made ), 0.2 * 0.96, 1.0e-6, "with their weight" );
	tailoring_make ( "hold rim", made );
	report.same ( tailoring_count ( made, physics::soft_held::HELD ), 40 + 8, "the rim runs around the hole too" );

}

void tests::tailoring_steps_run_again_on_another_model ( check& report ) {

	const char* steps = "hold from=0,0.95,0; weigh amount=2 to=1,0.5,1";
	const int32_t cells [ 3 ] = { 8, 20, 40 };

	for ( int32_t across : cells ) {

		physics::soft_form form;
		float size = static_cast < float > ( across ) * 0.1f;

		physics::weaving_sheet ( { size, size * 2.0f }, across, across, physics::fabric ( ), form );
		tailoring_make ( steps, form );
		report.same ( tailoring_count ( form, physics::soft_held::HELD ), ( across + 1 ) * ( across / 20 + 1 ), "the same steps hold the top of a sheet of any size" );
		report.expect ( tailoring_mass ( form ) > static_cast < double > ( size * size ) * 2.0 * 0.2 * 1.45, "and make its lower half heavier" );

	}

}

void tests::tailoring_makes_models_finer ( check& report ) {

	const stock::vector2 square [ 4 ] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
	const int32_t halves [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	stock::list < stock::vector3 > points;
	stock::list < stock::vector2 > pictures;
	stock::list < int32_t > corners;
	physics::soft_form form;
	stock::text why;
	bool matched = true;
	double area = 0.0;

	for ( stock::vector2 corner : square ) {

		points.push ( { corner.x, corner.y, 0.0f } );
		pictures.push ( stock::vector2 ( corner ) );

	}

	corners.add ( halves, 6 );
	physics::tailoring_split ( points, pictures, corners );
	physics::tailoring_split ( points, pictures, corners );
	report.same ( corners.count ( ), 2 * 16 * 3, "each time makes four triangles of one" );

	for ( int32_t i = 0; i < points.count ( ); i++ )
		matched = matched && points [ i ].x == pictures [ i ].x && points [ i ].y == pictures [ i ].y;

	report.expect ( matched, "and the picture stays where it was" );

	if ( !report.expect ( physics::weaving_model ( points.data ( ), pictures.data ( ), points.count ( ), corners.data ( ), corners.count ( ) / 3, physics::fabric ( ), form, why ), why.get ( ) ) )
		return;

	for ( const physics::soft_face& face : form.faces )
		area += static_cast < double > ( physics::weaving_area ( form, face ) );

	report.same ( form.rest.count ( ), 25, "the new points of neighbors are one" );
	report.close ( area, 1.0, 1.0e-5, "and it covers what it covered" );

}

void tests::tailoring_holds_and_tears_where_the_steps_say ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::cloth_3d how;
	stock::list < play::drape > all;

	bodies_bench_start ( bench.bodies );
	how.size = { 1.0f, 2.0f };
	how.columns = 8;
	how.rows = 16;
	how.hold = lathe::CLOTH_TOP;
	how.steps = tailoring_text ( game, "free from=0,1,0; hold from=0,1,0 to=0,1,1; hold from=1,1,0" );

	world::entity sheet = draping_add ( game, { 0.0, 4.0, 0.0 }, how );

	how.strength = 2000.0f;
	how.stretch = 0.02f;
	how.hold = lathe::CLOTH_LOOSE;
	how.steps = tailoring_text ( game, "hold from=0,1,0; strong amount=0.05 from=0,0.45,0 to=1,0.55,1; weigh amount=400 to=1,0.1,1" );

	world::entity torn = draping_add ( game, { 5.0, 4.0, 0.0 }, how );

	bodies_run ( bench.bodies, 60 );

	stock::list < stock::vector3 > points = draping_points ( game, sheet );
	float low = 10.0f;
	float high = 0.0f;

	report.close ( points [ 0 ].y, 5.0, 0.0001, "one corner is held" );
	report.close ( points [ 8 ].y, 5.0, 0.0001, "and the other" );
	report.expect ( points [ 4 ].y < 4.999f, stock::writer ( ).add ( "and the edge between them hangs free, " ).fixed ( ( 5.0 - static_cast < double > ( points [ 4 ].y ) ) * 1000.0, 1 ).add ( " mm lower" ).get ( ) );
	play::draping_read ( game, all );

	if ( !report.expect ( all.count ( ) == 2 && all [ 0 ].rips.splits.empty ( ) && all [ 1 ].rips.splits.count ( ) > 0, stock::writer ( ).add ( "it stays whole, and the weight at the foot of another tears that one: " ).number ( all.count ( ) ? all [ 0 ].rips.splits.count ( ) : -1 ).add ( " and " ).number ( all.count ( ) > 1 ? all [ 1 ].rips.splits.count ( ) : -1 ).add ( " tears" ).get ( ) ) )
		return;

	points = draping_points ( game, torn );

	for ( int32_t i = 0; i < 9; i++ )
		report.close ( points [ i ].y, 5.0, 0.0001, "what a step holds stays held once the cloth is torn" );

	for ( int32_t from : all [ 1 ].rips.splits ) {

		float row = static_cast < float > ( from / 9 ) / 16.0f;

		low = stock::min ( low, row );
		high = stock::max ( high, row );

	}

	report.expect ( low >= 0.37f && high <= 0.63f, stock::writer ( ).add ( "across the seam that is weaker, between " ).fixed ( static_cast < double > ( low ), 2 ).add ( " and " ).fixed ( static_cast < double > ( high ), 2 ).add ( " of the way down" ).get ( ) );

}

void tests::tailoring_firms_a_part_of_a_soft_body ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;

	auto beam_end = [ ] ( const world::world& in, world::entity one, bool left ) {

		stock::list < stock::vector3 > points = draping_points ( in, one );
		stock::vector3 best = points [ 0 ];

		for ( stock::vector3 point : points )
			if ( left ? point.x < best.x : point.x > best.x )
				best = point;

		return best;

	};

	double heights [ 2 ] = { };
	const char* steps [ 2 ] = { "", "firm amount=20" };

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );

	for ( int32_t i = 0; i < 2; i++ ) {

		world::entity one = world::world_create ( game );
		stock::vector3d at = { i * 3.0, 0.52, 0.0 };
		lathe::soft_body_3d how;

		how.shape = lathe::SOFT_BOX;
		how.cells = 4;
		how.mass = 50.0f;
		how.stiffness = 4.0f;
		how.damping = 4.0f;
		how.steps = tailoring_text ( game, steps [ i ] );
		surfaces_give ( game, one, game.types.position, &at, sizeof ( at ) );
		surfaces_give ( game, one, game.types.soft_body_3d, &how, sizeof ( how ) );

	}

	bodies_run ( bench.bodies, 180 );

	stock::list < play::drape > all;

	play::draping_read ( game, all );

	if ( !report.same ( all.count ( ), 2, "both are there" ) )
		return;

	for ( int32_t i = 0; i < 2; i++ )
		for ( stock::vector3 point : all [ i ].state.points )
			heights [ i ] = stock::max ( heights [ i ], static_cast < double > ( point.y + all [ i ].state.from.y ) );

	report.expect ( heights [ 0 ] < 0.96 && heights [ 1 ] > heights [ 0 ] + 0.02, stock::writer ( ).add ( "a firmer one stands " ).fixed ( heights [ 1 ], 3 ).add ( " m high and a soft one " ).fixed ( heights [ 0 ], 3 ).get ( ) );

	stock::vector3d shelf = { 6.0, 3.0, 0.0 };
	stock::vector3d stayed;
	lathe::soft_body_3d arm;
	world::entity beam = world::world_create ( game );

	arm.shape = lathe::SOFT_BOX;
	arm.size = { 2.0f, 0.4f, 0.4f };
	arm.cells = 10;
	arm.mass = 20.0f;
	arm.stiffness = 60.0f;
	arm.damping = 3.0f;
	arm.steps = tailoring_text ( game, "hold to=0,1,1" );
	surfaces_give ( game, beam, game.types.position, &shelf, sizeof ( shelf ) );
	surfaces_give ( game, beam, game.types.soft_body_3d, &arm, sizeof ( arm ) );
	bodies_run ( bench.bodies, 180 );
	stock::bytes_copy ( &stayed, world::world_read ( game, beam, game.types.position ), sizeof ( stayed ) );
	report.expect ( stayed == shelf, "a beam held at one end stays with its entity" );
	report.close ( beam_end ( game, beam, true ).x, 5.0, 0.001, "the held end where it was" );

	double sag = 3.0 - beam_end ( game, beam, false ).y;

	report.expect ( sag > 0.03 && sag < 1.0, stock::writer ( ).add ( "and the loose end hangs " ).fixed ( sag, 3 ).add ( " m lower" ).get ( ) );
	shelf.y = 3.5;
	surfaces_give ( game, beam, game.types.position, &shelf, sizeof ( shelf ) );
	bodies_run ( bench.bodies, 180 );
	report.close ( 3.5 - beam_end ( game, beam, false ).y, sag, 0.02, "moving the entity takes it along" );

	physics::fill_surface surface;
	physics::soft_form form;
	physics::jelly inside;
	stock::list < physics::tailor_step > read;
	stock::text why;

	inside.mass = 10.0f;
	physics::filling_box ( { 1.0f, 1.0f, 1.0f }, 4, surface );
	physics::filling_body ( surface, inside, form, why );
	physics::tailoring_read ( "weigh amount=5 to=1,0.5,1; hold from=0,1,0", read, why );
	physics::tailoring_apply ( read, form );
	physics::filling_weigh ( inside.mass, form );

	int32_t top = 0;

	for ( stock::vector3 point : form.rest )
		top += point.y > 0.499f ? 1 : 0;

	report.expect ( top >= 25 && tailoring_count ( form, physics::soft_held::HELD ) == top, stock::writer ( ).add ( "its top is held, all " ).number ( top ).add ( " points" ).get ( ) );
	report.expect ( tailoring_mass ( form ) > 30.0 && tailoring_mass ( form ) < 40.0, stock::writer ( ).add ( "and its lower half five times as heavy: " ).fixed ( tailoring_mass ( form ), 2 ).add ( " kg" ).get ( ) );

}

void tests::tailoring_tests ( suite& into ) {

	into.add ( "tailoring_steps_are_read_and_written", tailoring_steps_are_read_and_written );
	into.add ( "tailoring_steps_change_parts_of_a_sheet", tailoring_steps_change_parts_of_a_sheet );
	into.add ( "tailoring_steps_run_again_on_another_model", tailoring_steps_run_again_on_another_model );
	into.add ( "tailoring_makes_models_finer", tailoring_makes_models_finer );
	into.add ( "tailoring_holds_and_tears_where_the_steps_say", tailoring_holds_and_tears_where_the_steps_say );
	into.add ( "tailoring_firms_a_part_of_a_soft_body", tailoring_firms_a_part_of_a_soft_body );

}