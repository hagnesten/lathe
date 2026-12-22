#include "tests/forming_tests/forming_tests.h"
#include "tests/build_tests/build_tests.h"
#include "animation/skeletal/shelf/shelf.h"
#include "navigation/building/sources/sources.h"
#include "os/files/folders/folders.h"
#include "play/bodies/bodies.h"
#include "play/flattening/silhouettes/silhouettes.h"
#include "play/navigating/navigating.h"
#include "play/probing/probing.h"
#include "play/forming/forming.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"
#include "world/scenes/scenes.h"
#include "world/store/store.h"

tests::forming_bench::~forming_bench ( ) {

	play::forming_close ( );
	animation::shelf_close ( );
	os::folder_remove_tree ( root );

}

bool tests::forming_bench_start ( forming_bench& bench ) {

	if ( os::folder_temp_make ( "lathe-forming", bench.root ) != os::file_error::NONE )
		return false;

	animation::shelf_open ( bench.root );
	bodies_bench_start ( bench.bodies );
	forming_step_write ( bench.root, "step.obj", 1.0f );

	return true;

}

void tests::forming_step_write ( const stock::text& root, const char* name, float height ) {

	const float spots [ 8 ] [ 2 ] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 2.0f, 0.0f }, { 0.0f, height }, { 1.0f, height }, { 2.0f, height }, { 0.0f, 2.0f }, { 1.0f, 2.0f } };
	stock::writer out;

	for ( int32_t side = 0; side < 2; side++ )
		for ( const float* spot : spots )
			out.add ( "v " ).fixed ( spot [ 0 ], 2 ).letter ( ' ' ).fixed ( spot [ 1 ], 2 ).add ( side == 0 ? " 1\n" : " -1\n" );

	out.add ( "f 1 2 5 4\nf 2 3 6 5\nf 4 5 8 7\nf 12 13 10 9\nf 13 14 11 10\nf 15 16 13 12\n" );
	out.add ( "f 9 10 2 1\nf 10 11 3 2\nf 11 14 6 3\nf 14 13 5 6\nf 13 16 8 5\nf 16 15 7 8\nf 15 12 4 7\nf 12 9 1 4\n" );
	build_write ( root, name, out.get ( ) );

}

world::entity tests::forming_solid ( forming_bench& bench, double x, uint32_t shape, const char* model ) {

	world::world& game = bench.bodies.game;
	world::entity one = bodies_solid ( game, x, 0.0, 0.0, shape, false );

	world::world_add ( game, one, game.types.model_3d );
	forming_name_model ( game, one, game.types.model_3d, 0, model );

	return one;

}

void tests::forming_name_model ( world::world& game, world::entity one, int32_t type, int32_t offset, const char* path ) {

	world::store_handle handle;
	uint8_t* cell = world::world_write ( game, one, type );

	stock::bytes_copy ( &handle, cell + offset, 8 );
	world::store_text_set ( game.data, handle, path );
	stock::bytes_copy ( cell + offset, &handle, 8 );

}

void tests::forming_move_kind ( world::world& game, world::entity one, uint32_t kind, float up ) {

	lathe::rigid_body_3d body;

	body.kind = kind;
	body.velocity = { 0.0f, up, 0.0f };
	stock::bytes_copy ( world::world_add ( game, one, game.types.rigid_body_3d ), &body, sizeof ( body ) );

}

void tests::forming_near ( check& report, float got, float wanted, float within, const char* what ) {

	stock::writer line;

	line.add ( what ).add ( ", " ).fixed ( wanted, 4 ).add ( " and not " ).fixed ( got, 4 );
	report.expect ( stock::abs ( got - wanted ) <= within, line.get ( ) );

}

float tests::forming_drop ( world::world& game, double x, lathe::vector3* normal ) {

	lathe::probe ray;
	lathe::hit met;

	ray.from = { static_cast < float > ( x ), 5.0f, 0.0f };
	ray.direction = { 0.0f, -1.0f, 0.0f };
	ray.distance = 20.0f;

	if ( play::probing_run ( game, ray, &met, nullptr, 1 ) == 0 )
		return -1.0f;

	if ( normal )
		*normal = met.normal;

	return 5.0f - met.distance;

}

void tests::forming_models_are_solid_where_they_are_drawn ( check& report ) {

	forming_bench bench;
	lathe::vector3 up;

	if ( !report.expect ( forming_bench_start ( bench ), "a folder with a step model is made" ) )
		return;

	world::world& game = bench.bodies.game;

	forming_solid ( bench, 0.0, lathe::COLLIDER_MODEL, "step.obj" );
	forming_near ( report, forming_drop ( game, 1.5, &up ), 1.0f, 1.0e-4f, "a ray down the low side of the step stops at one meter" );
	report.expect ( up.y > 0.9999f, "on a level surface" );
	forming_near ( report, forming_drop ( game, 0.5, nullptr ), 2.0f, 1.0e-4f, "and at two on the high side" );
	report.expect ( forming_drop ( game, 2.5, nullptr ) == -1.0f, "beside the model there is nothing" );

	world::entity named = bodies_solid ( game, 10.0, 0.0, 0.0, lathe::COLLIDER_MODEL, false );

	forming_name_model ( game, named, game.types.collider_3d, __builtin_offsetof ( lathe::collider_3d, model ), "step.obj" );
	forming_near ( report, forming_drop ( game, 11.5, nullptr ), 1.0f, 1.0e-4f, "a collider that names a model of its own needs no model_3d" );

	world::entity lost = forming_solid ( bench, 20.0, lathe::COLLIDER_MODEL, "missing.obj" );

	report.expect ( lost.valid ( ) && forming_drop ( game, 21.5, nullptr ) == -1.0f, "a file that is not there gives no collider" );

}

void tests::forming_wraps_span_the_notch ( check& report ) {

	forming_bench bench;
	lathe::vector3 slope;

	if ( !report.expect ( forming_bench_start ( bench ), "a folder with a step model is made" ) )
		return;

	forming_solid ( bench, 0.0, lathe::COLLIDER_WRAP, "step.obj" );
	forming_near ( report, forming_drop ( bench.bodies.game, 1.5, &slope ), 1.5f, 1.0e-4f, "the hull runs straight from one corner of the step to the other" );
	report.expect ( stock::abs ( slope.x - 0.70711f ) < 1.0e-4f && stock::abs ( slope.y - 0.70711f ) < 1.0e-4f, "at 45 degrees" );

}

void tests::forming_scales_and_mirrors_the_triangles ( check& report ) {

	forming_bench bench;
	lathe::collider_3d collider;

	if ( !report.expect ( forming_bench_start ( bench ), "a folder with a step model is made" ) )
		return;

	world::world& game = bench.bodies.game;
	world::entity step = forming_solid ( bench, 0.0, lathe::COLLIDER_MODEL, "step.obj" );

	bodies_size ( game, step, -2.0f, 1.5f, 1.0f );
	forming_near ( report, forming_drop ( game, -3.0, nullptr ), 1.5f, 1.0e-4f, "mirrored and twice as wide, the low side is three meters to the left and half as high again" );
	forming_near ( report, forming_drop ( game, -1.0, nullptr ), 3.0f, 1.0e-4f, "and the high side one" );
	stock::bytes_copy ( &collider, world::world_read ( game, step, game.types.collider_3d ), sizeof ( collider ) );
	collider.center = { 0.0f, 1.0f, 0.0f };
	stock::bytes_copy ( world::world_write ( game, step, game.types.collider_3d ), &collider, sizeof ( collider ) );
	forming_near ( report, forming_drop ( game, -3.0, nullptr ), 3.0f, 1.0e-4f, "the collider's center moves it, scaled with the entity" );

}

void tests::forming_balls_rest_in_the_notch_and_ride_it ( check& report ) {

	forming_bench bench;

	if ( !report.expect ( forming_bench_start ( bench ), "a folder with a step model is made" ) )
		return;

	world::world& game = bench.bodies.game;
	world::entity step = forming_solid ( bench, 0.0, lathe::COLLIDER_MODEL, "step.obj" );
	world::entity ball = bodies_solid ( game, 1.5, 3.0, 0.0, lathe::COLLIDER_SPHERE, true );

	bodies_size ( game, ball, 0.8f, 0.8f, 0.8f );
	bodies_run ( bench.bodies, 120 );
	forming_near ( report, static_cast < float > ( bodies_where ( game, ball ).y ), 1.4f, 0.01f, "a ball of 0.4 m comes to rest in the notch, its middle at 1.4 m" );
	forming_move_kind ( game, step, lathe::BODY_KINEMATIC, 0.5f );
	bodies_run ( bench.bodies, 60 );
	forming_near ( report, static_cast < float > ( bodies_where ( game, step ).y ), 0.5f, 0.001f, "moved by its own velocity the step rises half a meter in a second" );
	forming_near ( report, static_cast < float > ( bodies_where ( game, ball ).y ), 1.9f, 0.02f, "and carries the ball" );
	forming_near ( report, forming_drop ( game, 0.5, nullptr ), 2.5f, 0.001f, "a kinematic model keeps its triangles" );

}

void tests::forming_falling_models_use_their_hull ( check& report ) {

	forming_bench bench;

	if ( !report.expect ( forming_bench_start ( bench ), "a folder with a step model is made" ) )
		return;

	world::world& game = bench.bodies.game;
	world::entity step = forming_solid ( bench, 0.0, lathe::COLLIDER_MODEL, "step.obj" );

	bodies_size ( game, bodies_solid ( game, 0.0, -1.5, 0.0, lathe::COLLIDER_BOX, false ), 20.0f, 1.0f, 20.0f );
	forming_move_kind ( game, step, lathe::BODY_DYNAMIC, 0.0f );
	forming_near ( report, forming_drop ( game, 1.5, nullptr ), 1.5f, 1.0e-3f, "given a dynamic body the model is wrapped in its hull" );
	bodies_run ( bench.bodies, 120 );
	forming_near ( report, static_cast < float > ( bodies_where ( game, step ).y ), -1.0f, 0.01f, "falls a meter and lies on the floor" );
	forming_near ( report, static_cast < float > ( bodies_where ( game, step ).x ), 0.0f, 0.02f, "without tipping or sliding" );

}

void tests::forming_falling_pieces_keep_their_notch ( check& report ) {

	forming_bench bench;
	play::forming_form form;

	if ( !report.expect ( forming_bench_start ( bench ), "a folder with a step model is made" ) )
		return;

	world::world& game = bench.bodies.game;
	world::entity step = forming_solid ( bench, 0.0, lathe::COLLIDER_PIECES, "step.obj" );

	bodies_size ( game, bodies_solid ( game, 0.0, -1.5, 0.0, lathe::COLLIDER_BOX, false ), 20.0f, 1.0f, 20.0f );
	forming_move_kind ( game, step, lathe::BODY_DYNAMIC, 0.0f );
	forming_near ( report, forming_drop ( game, 1.5, nullptr ), 1.0f, 1.0e-3f, "a step in pieces is a meter high where it steps down" );
	forming_near ( report, forming_drop ( game, 0.5, nullptr ), 2.0f, 1.0e-3f, "and two meters where it does not" );

	world::entity ball = bodies_solid ( game, 1.5, 1.6, 0.0, lathe::COLLIDER_SPHERE, true );
	lathe::collider_3d round;

	round.shape = lathe::COLLIDER_SPHERE;
	round.radius = 0.4f;
	stock::bytes_copy ( world::world_write ( game, ball, game.types.collider_3d ), &round, sizeof ( round ) );
	bodies_run ( bench.bodies, 180 );
	forming_near ( report, static_cast < float > ( bodies_where ( game, step ).y ), -1.0f, 0.01f, "it falls a meter and lies on the floor" );
	forming_near ( report, static_cast < float > ( bodies_where ( game, ball ).y ), 0.4f, 0.02f, "with a ball of 0.4 m lying in its notch" );

	report.expect ( play::forming_find ( "step.obj", { -3.0f, 1.0f, 0.5f }, { play::forming_kind::PIECES, { } }, form ), "a mirrored and stretched step is split as well" );
	report.same ( form.solids.count ( ), 2, "in the same two pieces" );
	forming_near ( report, form.solids [ 0 ].volume + form.solids [ 1 ].volume, 9.0f, 1.0e-3f, "of six cubic meters times one and a half" );

}

void tests::forming_changed_files_and_paths_are_followed ( check& report ) {

	forming_bench bench;

	if ( !report.expect ( forming_bench_start ( bench ), "a folder with a step model is made" ) )
		return;

	world::world& game = bench.bodies.game;
	world::entity step = forming_solid ( bench, 0.0, lathe::COLLIDER_MODEL, "step.obj" );

	forming_step_write ( bench.root, "tall.obj", 1.75f );
	forming_near ( report, forming_drop ( game, 1.5, nullptr ), 1.0f, 1.0e-4f, "the first file has a step of one meter" );
	forming_name_model ( game, step, game.types.model_3d, 0, "tall.obj" );
	forming_near ( report, forming_drop ( game, 1.5, nullptr ), 1.75f, 1.0e-4f, "naming another file changes the collider" );
	forming_step_write ( bench.root, "tall.obj", 1.25f );
	forming_near ( report, forming_drop ( game, 1.5, nullptr ), 1.75f, 1.0e-4f, "a file written again is read once it is reported" );
	play::forming_forget ( "tall.obj" );
	forming_near ( report, forming_drop ( game, 1.5, nullptr ), 1.25f, 1.0e-4f, "and then the collider follows it" );

}

void tests::forming_outlines_only_real_edges ( check& report ) {

	forming_bench bench;
	stock::list < stock::vector3d > lines;

	if ( !report.expect ( forming_bench_start ( bench ), "a folder with a step model is made" ) )
		return;

	world::entity step = forming_solid ( bench, 0.0, lathe::COLLIDER_MODEL, "step.obj" );

	report.expect ( play::bodies_collider_lines ( bench.bodies.game, step, lines ), "a model collider has an outline" );
	report.same ( lines.count ( ), 22 * 2, "of the step's eighteen edges, four of them in two halves, without the lines between flat triangles" );

}

void tests::forming_reaches_navigation_and_flat_views ( check& report ) {

	forming_bench bench;
	play::navigating_inputs inputs;
	navigation::source_set sources;
	play::flat_shapes flat;
	stock::list < stock::vector3 > triangles;
	float costs [ SOURCES_AREAS ] = { };
	float area = 0.0f;

	if ( !report.expect ( forming_bench_start ( bench ), "a folder with a step model is made" ) )
		return;

	world::world& game = bench.bodies.game;

	inputs.solids.push ( forming_solid ( bench, 0.0, lathe::COLLIDER_MODEL, "step.obj" ) );
	play::navigating_sources ( game, inputs, sources, costs );

	if ( report.same ( sources.solids.count ( ), 1, "navigation takes the model as one solid" ) )
		navigation::sources_triangles ( sources, sources.solids [ 0 ], triangles );

	report.same ( triangles.count ( ), 28 * 3, "made of its 28 triangles" );
	play::silhouettes_project ( game, play::silhouettes_view ( 0.0f ), 0xFFFFFFFFu, false, flat );

	for ( const play::flat_outline& one : flat.outlines )
		area += stock::abs ( stock::polygon_area ( flat.points.data ( ) + one.first, one.count ) );

	forming_near ( report, area, 6.0f, 1.0e-3f, "seen from the side its front and back cover three square meters each, and the notch stays open" );

}

void tests::forming_editor_fits_models ( check& report ) {

	forming_bench bench;
	world::scene_set scenes;
	workshop::action_registry registry;
	workshop::document doc;
	workshop::action_context at;
	stock::text why;

	if ( !report.expect ( forming_bench_start ( bench ), "a folder with a step model is made" ) )
		return;

	world::world& game = bench.bodies.game;
	uint32_t scene = world::scenes_open ( scenes, "memory" );

	at.doc = &doc;
	workshop::actions_builtin ( registry );
	workshop::journal_open ( doc, "memory", game, scenes, scene );

	auto run = [ & ] ( const char* line ) {

		return workshop::actions_command ( registry, at, line );

	};

	auto shape_of = [ & ] ( const char* id ) {

		lathe::collider_3d collider;

		stock::bytes_copy ( &collider, world::world_read ( game, workshop::journal_entity ( doc, workshop::actions_id ( id ) ), game.types.collider_3d ), sizeof ( collider ) );

		return collider.shape;

	};

	stock::text step = run ( "entity_create_3d kind=cube" ).value;

	run ( stock::writer ( ).add ( "field_set id=" ).add ( step ).add ( " field=model_3d.path values=\"\\\"step.obj\\\"\"" ).get ( ) );

	workshop::action_result still = run ( stock::writer ( ).add ( "body_add kind=static id=" ).add ( step ).get ( ) );

	if ( report.expect ( still.fine, still.message.get ( ) ) )
		report.same ( shape_of ( step.get ( ) ), lathe::COLLIDER_MODEL, "a static model gets its own triangles" );

	workshop::action_result loose = run ( stock::writer ( ).add ( "body_add kind=dynamic id=" ).add ( step ).get ( ) );

	if ( report.expect ( loose.fine, loose.message.get ( ) ) )
		report.same ( shape_of ( step.get ( ) ), lathe::COLLIDER_WRAP, "and a moving one the hull around it" );

	workshop::action_result split = run ( stock::writer ( ).add ( "body_add kind=dynamic pieces=true id=" ).add ( step ).get ( ) );

	if ( report.expect ( split.fine, split.message.get ( ) ) )
		report.same ( shape_of ( step.get ( ) ), lathe::COLLIDER_PIECES, "or its pieces when asked" );

	stock::text cube = run ( "entity_create_3d kind=cube" ).value;

	report.expect ( !run ( stock::writer ( ).add ( "body_add pieces=true id=" ).add ( cube ).get ( ) ).fine, "a cube without a model has no pieces" );
	run ( stock::writer ( ).add ( "field_set id=" ).add ( step ).add ( " field=model_3d.path values=\"\\\"missing.obj\\\"\"" ).get ( ) );

	workshop::action_result lost = run ( stock::writer ( ).add ( "body_add kind=static id=" ).add ( step ).get ( ) );

	report.expect ( !lost.fine && lost.message.find ( "missing.obj" ) >= 0, "a model that cannot be read is refused by name" );

}

void tests::forming_wrap_keeps_few_corners ( check& report ) {

	stock::list < stock::vector3 > points;
	physics::hull made;
	stock::text why;

	for ( int32_t i = 0; i < 8000; i++ ) {

		float lift = 1.0f - 2.0f * ( static_cast < float > ( i ) + 0.5f ) / 8000.0f;
		float turn = 2.3999632f * static_cast < float > ( i );
		float wide = stock::sqrt ( 1.0f - lift * lift );

		points.push ( { stock::cos ( turn ) * wide, lift, stock::sin ( turn ) * wide } );

	}

	if ( !report.expect ( physics::hulls_wrap ( points.data ( ), points.count ( ), made, why ), why.get ( ) ) )
		return;

	report.expect ( made.points.count ( ) <= HULLS_WRAP_CORNERS && physics::hulls_check ( made, why ), "eight thousand points round a ball are wrapped in a sound hull of at most 48 corners" );
	report.expect ( made.volume > 0.85f * 4.18879f && made.volume < 4.18879f, "which holds over 85 percent of the ball" );

}

void tests::forming_tests ( suite& into ) {
	into.add ( "forming_models_are_solid_where_they_are_drawn", forming_models_are_solid_where_they_are_drawn );
	into.add ( "forming_wraps_span_the_notch", forming_wraps_span_the_notch );
	into.add ( "forming_scales_and_mirrors_the_triangles", forming_scales_and_mirrors_the_triangles );
	into.add ( "forming_balls_rest_in_the_notch_and_ride_it", forming_balls_rest_in_the_notch_and_ride_it );
	into.add ( "forming_falling_models_use_their_hull", forming_falling_models_use_their_hull );
	into.add ( "forming_falling_pieces_keep_their_notch", forming_falling_pieces_keep_their_notch );
	into.add ( "forming_changed_files_and_paths_are_followed", forming_changed_files_and_paths_are_followed );
	into.add ( "forming_outlines_only_real_edges", forming_outlines_only_real_edges );
	into.add ( "forming_reaches_navigation_and_flat_views", forming_reaches_navigation_and_flat_views );
	into.add ( "forming_editor_fits_models", forming_editor_fits_models );
	into.add ( "forming_wrap_keeps_few_corners", forming_wrap_keeps_few_corners );

}