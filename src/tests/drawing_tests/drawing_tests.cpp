#include "tests/drawing_tests/drawing_tests.h"
#include "play/session/session.h"
#include "world/resources/resources.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/formats/lines/lines.h"

void tests::drawing_record ( void* given, const lathe::shape& one ) {

	static_cast < drawing_seen* > ( given )->shapes.push ( one );

}

world::entity tests::drawing_entity ( world::world& game, double x, double y, double z ) {

	world::entity one = world::world_create ( game );
	double at [ 3 ] = { x, y, z };

	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );

	return one;

}

bool tests::drawing_near ( float a, float b ) {

	return stock::abs ( a - b ) < 0.01f;

}

void tests::drawing_places_shapes_in_the_view ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen seen;
	lathe::view facts;
	lathe::shape_2d red;
	lathe::shape_2d round;
	lathe::camera_2d lens;
	const float twice [ 3 ] = { 2.0f, 2.0f, 1.0f };
	const float quarter = 1.5707963f;

	world::world_start ( game );
	output.given = &seen;
	output.shape = drawing_record;
	play::drawing_add ( plan, &output );
	play::drawing_add ( plan, &output );
	report.expect ( plan.systems.count ( ) == 1 && world::schedule_build ( plan ), "the shape drawing is one engine system, added once" );

	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.shapes.empty ( ), "a world without shapes draws nothing" );

	red.color = { 1.0f, 0.0f, 0.0f, 1.0f };
	round.kind = lathe::SHAPE_2D_CIRCLE;

	world::entity box = drawing_entity ( game, 0.0, 0.0, 0.0 );
	world::entity holder = drawing_entity ( game, 0.0, 0.0, 0.0 );
	world::entity ball = drawing_entity ( game, 1.0, 0.0, -1.0 );

	stock::bytes_copy ( world::world_add ( game, box, game.types.shape_2d ), &red, sizeof ( lathe::shape_2d ) );
	stock::bytes_copy ( world::world_add ( game, holder, game.types.rotation_2d ), &quarter, 4 );
	stock::bytes_copy ( world::world_add ( game, holder, game.types.scale ), twice, 12 );
	stock::bytes_copy ( world::world_add ( game, ball, game.types.shape_2d ), &round, sizeof ( lathe::shape_2d ) );
	world::hierarchy_set_parent ( game, ball, holder, 0 );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	if ( !report.expect ( seen.shapes.count ( ) == 2, "every entity with a shape is drawn" ) )
		return;

	const lathe::shape& first = seen.shapes [ 0 ];
	const lathe::shape& second = seen.shapes [ 1 ];

	report.expect ( first.kind == lathe::shape_kind::ELLIPSE && second.kind == lathe::shape_kind::BOX, "the deeper one first, then the nearer" );
	report.expect ( drawing_near ( second.center [ 0 ], 100.0f ) && drawing_near ( second.center [ 1 ], 50.0f ) && drawing_near ( second.size [ 0 ], 10.0f ) && second.color [ 0 ] == 1.0f && second.color [ 1 ] == 0.0f, "with no camera, the origin is the view's middle and ten units fill its height" );
	report.expect ( drawing_near ( first.center [ 0 ], 100.0f ) && drawing_near ( first.center [ 1 ], 30.0f ) && drawing_near ( first.size [ 0 ], 20.0f ) && drawing_near ( first.angle, -quarter ), "a child is turned, scaled and moved by its parent" );

	world::entity eye = drawing_entity ( game, 2.0, 0.0, 0.0 );

	lens.height = 20.0f;
	stock::bytes_copy ( world::world_add ( game, eye, game.types.camera_2d ), &lens, sizeof ( lathe::camera_2d ) );
	seen.shapes.clear ( );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );
	report.expect ( seen.shapes.count ( ) == 2 && drawing_near ( seen.shapes [ 1 ].center [ 0 ], 90.0f ) && drawing_near ( seen.shapes [ 1 ].size [ 0 ], 5.0f ), "a camera centers the view on itself and shows its height in units" );

	world::world authored;
	play::play_state play;
	stock::list < code::module_entry > none;

	world::world_start ( authored );
	world::world_create ( authored );
	report.expect ( play::play_start ( play, authored, none ) && world::schedule_find ( play.plan, DRAWING_SYSTEM ) >= 0 && play.plan.built, "every play world, the editor's and a shipped game's, draws its shapes" );

}

void tests::drawing_types_match_the_sdk ( check& report ) {

	world::world game;
	stock::lines_writer out;
	lathe::shape_2d look;

	world::world_start ( game );

	const world::type_record* shape = world::types_at ( game.types, game.types.shape_2d );
	const world::type_record* camera = world::types_at ( game.types, game.types.camera_2d );

	report.expect ( shape && camera && shape->size == static_cast < int32_t > ( sizeof ( lathe::shape_2d ) ) && camera->size == static_cast < int32_t > ( sizeof ( lathe::camera_2d ) ), "shape_2d and camera_2d have the SDK's layout" );
	report.expect ( shape && shape->defaults.count ( ) == 20 && stock::bytes_equal ( shape->defaults.data ( ), &look, 20 ), "and its defaults: a white box" );

	world::entity one = world::world_create ( game );

	look.color = { 1.0f, 0.5f, 0.0f, 1.0f };
	stock::bytes_copy ( world::world_add ( game, one, game.types.shape_2d ), &look, sizeof ( lathe::shape_2d ) );
	world::scene_write_entity ( game, one, out );

	stock::text written ( out.out.get ( ), out.out.size ( ) );

	report.expect ( written.find ( "shape_2d.color 1.0 0.5 0.0 1.0" ) >= 0, written.get ( ) );

}

void tests::drawing_tests ( suite& into ) {

	into.add ( "drawing_places_shapes_in_the_view", drawing_places_shapes_in_the_view );
	into.add ( "drawing_types_match_the_sdk", drawing_types_match_the_sdk );

}