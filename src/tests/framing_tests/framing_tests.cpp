#include "tests/framing_tests/framing_tests.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/solids_tests/solids_tests.h"
#include "play/framing/framing.h"
#include "play/lineup/lineup.h"
#include "play/meeting/meeting.h"
#include "play/solids/solids.h"
#include "graphics/batches/batches.h"
#include "graphics/offscreen/offscreen.h"
#include "workshop/views/inspector/inspector.h"
#include "world/resources/resources.h"
#include "world/schedule/schedule.h"
#include "world/store/store.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

world::entity tests::framing_mesh ( world::world& in, uint32_t shape, double y, float size ) {

	const int32_t types [ 3 ] = { in.types.position, in.types.scale, in.types.mesh_3d };
	const float scale [ 3 ] = { size, shape == lathe::MESH_3D_PLANE ? 1.0f : size, size };
	world::entity made = world::world_create_with ( in, types, 3 );

	solids_place ( in, made, 0.0, y, 0.0 );
	stock::bytes_copy ( world::world_write ( in, made, in.types.scale ), scale, 12 );
	reinterpret_cast < lathe::mesh_3d* > ( world::world_write ( in, made, in.types.mesh_3d ) )->shape = shape;

	return made;

}

void tests::framing_put ( world::world& in, world::entity one, uint32_t layer ) {

	uint8_t* cell = world::world_has ( in, one, in.types.view_layer ) ? world::world_write ( in, one, in.types.view_layer ) : world::world_add ( in, one, in.types.view_layer );

	stock::bytes_copy ( cell, &layer, 4 );

}

int32_t tests::framing_picked ( const graphics::solid_batch& kept, uint32_t sees ) {

	graphics::solid_cut cut;
	graphics::solid_picks picks;
	const double origin [ 3 ] = { };

	cut.sees = sees;

	for ( float ( &plane ) [ 4 ] : cut.planes )
		plane [ 3 ] = 1.0f;

	graphics::batches_pick ( kept, origin, cut, picks );

	return picks.total;

}

void tests::framing_views_gather_only_their_layers ( check& report ) {

	const uint32_t marked = 1u << FRAMING_TEST_LAYER;
	world::world game;
	graphics::scene_keep kept;
	play::drawing_eye eye;
	world::store_handle path;

	world::world_start ( game );

	world::entity solid = framing_mesh ( game, lathe::MESH_3D_CUBE, 0.0, 1.0f );
	world::entity card = world::world_create ( game );
	world::entity body = world::world_create ( game );
	world::entity finished = framing_mesh ( game, lathe::MESH_3D_CUBE, 2.0, 1.0f );
	const world::entity all [ 4 ] = { solid, card, body, finished };

	world::world_add ( game, card, game.types.sprite_3d );
	world::store_text_set ( game.data, path, "body.glb" );
	stock::bytes_copy ( world::world_add ( game, body, game.types.model_3d ), &path, 8 );
	world::world_add ( game, finished, game.types.finish_3d );

	play::drawing_scene_view ( game, eye, 1.0f, kept );
	report.expect ( kept.view.items.count ( ) == 3 && framing_picked ( kept.standing, eye.sees ) == 1, "a view that sees every layer draws the mesh, the sprite, the model and the finished mesh" );

	eye.sees = marked;
	play::drawing_scene_view ( game, eye, 1.0f, kept );
	report.expect ( kept.view.items.empty ( ) && framing_picked ( kept.standing, eye.sees ) == 0, "one that sees layer 3 alone draws none of them while they are on layer 0" );

	for ( world::entity one : all )
		framing_put ( game, one, FRAMING_TEST_LAYER );

	play::drawing_scene_view ( game, eye, 1.0f, kept );
	report.expect ( kept.view.items.count ( ) == 3 && framing_picked ( kept.standing, eye.sees ) == 1 && kept.view.light.sees == marked, "and all four once they are on it" );

	eye.sees = ~marked;
	play::drawing_scene_view ( game, eye, 1.0f, kept );
	report.expect ( kept.view.items.empty ( ) && framing_picked ( kept.standing, eye.sees ) == 0, "while a view that leaves layer 3 out has lost them" );

	framing_put ( game, solid, 0 );
	report.expect ( play::solids_gather ( game, kept.standing ) == 1 && framing_picked ( kept.standing, eye.sees ) == 1, "a mesh whose layer alone changed is read again" );

	framing_put ( game, solid, FRAMING_LAYERS );
	report.same ( play::framing_layer ( game, solid ), 0u, "and a layer past the last counts as layer 0" );

}

void tests::framing_cameras_say_what_they_draw ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	lathe::camera_layers kept;

	world::world_start ( game );

	world::entity deep = world::world_create ( game );
	world::entity flat = world::world_create ( game );

	world::world_add ( game, deep, game.types.camera_3d );
	world::world_add ( game, flat, game.types.camera_2d );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.sees == LATHE_LAYERS_ALL && play::drawing_find_camera ( game, 1280.0f, 720.0f ).sees == LATHE_LAYERS_ALL, "a camera without camera_layers draws every layer" );

	kept.draws = 9;
	stock::bytes_copy ( world::world_add ( game, deep, game.types.camera_layers ), &kept, sizeof ( kept ) );
	kept.draws = 6;
	stock::bytes_copy ( world::world_add ( game, flat, game.types.camera_layers ), &kept, sizeof ( kept ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.sees == 9 && play::drawing_find_camera ( game, 1280.0f, 720.0f ).sees == 6, "with it, each camera has its own" );

}

void tests::framing_flat_cameras_follow_layers_as_they_change ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen seen;
	play::lineup_state lined;
	lathe::view facts;
	lathe::camera_layers kept;

	world::world_start ( game );
	output.given = &seen;
	output.shape = drawing_record;
	output.picture = drawing_picture_record;
	output.lineup = &lined;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 320;
	facts.height = 180;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( facts ) );

	world::entity eye = drawing_entity ( game, 0.0, 0.0, 0.0 );
	world::entity ground = drawing_entity ( game, 0.0, 0.0, 0.0 );
	world::entity marker = drawing_entity ( game, 1.0, 0.0, 0.0 );

	world::world_add ( game, eye, game.types.camera_2d );
	world::world_add ( game, ground, game.types.shape_2d );
	world::world_add ( game, marker, game.types.shape_2d );
	framing_put ( game, marker, FRAMING_TEST_LAYER );

	auto drawn = [ & ] ( ) {

		seen.shapes.clear ( );
		game.tick++;
		world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

		return seen.shapes.count ( );

	};

	report.same ( drawn ( ), 2, "a 2D camera draws both shapes" );

	kept.draws = 1;
	stock::bytes_copy ( world::world_add ( game, eye, game.types.camera_layers ), &kept, sizeof ( kept ) );
	report.same ( drawn ( ), 1, "with layer 0 alone it leaves the marker out" );

	framing_put ( game, marker, 0 );
	report.same ( drawn ( ), 2, "a marker moved to layer 0 comes in with the next frame" );

	framing_put ( game, marker, FRAMING_TEST_LAYER );
	report.same ( drawn ( ), 1, "and goes again when it moves back" );

	kept.draws = 1u << FRAMING_TEST_LAYER;
	stock::bytes_copy ( world::world_write ( game, eye, game.types.camera_layers ), &kept, sizeof ( kept ) );
	report.expect ( drawn ( ) == 1 && drawing_near ( seen.shapes [ 0 ].center [ 0 ], 178.0f ), "a camera set to the marker's layer draws the marker alone" );

}

void tests::framing_unseen_things_leave_no_shadow ( check& report ) {

	world::world game;
	graphics::solid_batch kept;
	graphics::scene_view views [ 3 ];
	stock::list < uint8_t > pixels [ 3 ];
	stock::matrix4 look = stock::look_at ( { 0.0f, 8.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;
	int64_t triangles = 0;

	world::world_start ( game );
	framing_mesh ( game, lathe::MESH_3D_PLANE, 0.0, 20.0f );

	world::entity block = framing_mesh ( game, lathe::MESH_3D_CUBE, 2.0, 1.5f );

	framing_put ( game, block, FRAMING_TEST_LAYER );

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( i == 2 )
			world::world_destroy ( game, block );

		play::solids_gather ( game, kept );
		stock::bytes_copy ( views [ i ].view_projection, &both, 64 );
		views [ i ].eye [ 1 ] = 8.0f;
		views [ i ].standing = &kept;
		views [ i ].light.sun_shadows = true;
		views [ i ].light.ring_size = MESH_RING_SIZE_LEAST;
		views [ i ].light.sun [ 0 ] = 0.6f;
		views [ i ].light.sees = i == 1 ? 1u : LATHE_LAYERS_ALL;

		if ( !solids_draw ( report, views [ i ], pixels [ i ], triangles ) )
			return;

	}

	int32_t shown = 0;
	int32_t left = 0;

	for ( int32_t i = 0; i < pixels [ 0 ].count ( ); i++ ) {

		shown += pixels [ 0 ] [ i ] != pixels [ 2 ] [ i ] ? 1 : 0;
		left += pixels [ 1 ] [ i ] != pixels [ 2 ] [ i ] ? 1 : 0;

	}

	stock::writer said;

	said.add ( "the block and its shadow change " ).number ( shown ).add ( " values of the picture where it is seen; where its layer is left out " ).number ( left ).add ( " differ from a world without it" );
	report.expect ( shown > 400 && left == 0, said.get ( ) );

}

bool tests::framing_lamp_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	framing_case& from = *static_cast < framing_case* > ( given );

	from.draws [ from.frame ] = paint.meshes.shadow_draws;
	from.view.light.sees = from.sees [ from.frame < FRAMING_TEST_TURN ? 0 : 1 ];
	from.frame++;

	return graphics::canvas_scene ( paint, from.view, 0.0f, 0.0f, FRAMING_TEST_SIZE, FRAMING_TEST_SIZE );

}

void tests::framing_lamp_shadows_follow_layers ( check& report ) {

	const uint32_t sees [ 3 ] [ 2 ] = { { 1u, LATHE_LAYERS_ALL }, { LATHE_LAYERS_ALL, 1u }, { LATHE_LAYERS_ALL, LATHE_LAYERS_ALL } };
	world::world game;
	graphics::solid_batch kept;
	framing_case cases [ 3 ];
	stock::list < uint8_t > pixels [ 3 ];
	stock::matrix4 look = stock::look_at ( { 0.0f, 8.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;
	graphics::mesh_lamp lamp;
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on );

	world::world_start ( game );
	framing_mesh ( game, lathe::MESH_3D_PLANE, 0.0, 20.0f );

	world::entity block = framing_mesh ( game, lathe::MESH_3D_CUBE, 2.0, 1.0f );

	framing_put ( game, block, FRAMING_TEST_LAYER );
	lamp.kind = MESH_LAMP_SPOT;
	lamp.shadows = true;
	lamp.range = 20.0f;
	lamp.position [ 0 ] = -3.0f;
	lamp.position [ 1 ] = 6.0f;
	lamp.toward [ 0 ] = 0.6f;
	lamp.toward [ 1 ] = -0.8f;
	lamp.toward [ 2 ] = 0.0f;
	lamp.key = 1;

	for ( int32_t i = 0; drawn && i < 3; i++ ) {

		framing_case& one = cases [ i ];
		stock::text why;

		if ( i == 2 )
			world::world_destroy ( game, block );

		play::solids_gather ( game, kept );
		stock::bytes_copy ( one.view.view_projection, &both, 64 );
		one.view.eye [ 1 ] = 8.0f;
		one.view.standing = &kept;
		one.view.light.lamps.push ( lamp );

		for ( int32_t c = 0; c < 3; c++ )
			one.view.light.sun_color [ c ] = 0.0f;

		stock::bytes_copy ( one.sees, sees [ i ], sizeof ( one.sees ) );
		drawn = graphics::offscreen_draw ( on, FRAMING_TEST_SIZE, FRAMING_TEST_SIZE, nullptr, framing_lamp_fill, &one, pixels [ i ], why, FRAMING_TEST_FRAMES );
		report.expect ( drawn, why.get ( ) );

	}

	gpu::device_close ( on );

	if ( !drawn )
		return;

	int32_t shown = 0;
	int32_t left = 0;

	for ( int32_t i = 0; i < pixels [ 0 ].count ( ); i++ ) {

		shown += pixels [ 0 ] [ i ] != pixels [ 2 ] [ i ] ? 1 : 0;
		left += pixels [ 1 ] [ i ] != pixels [ 2 ] [ i ] ? 1 : 0;

	}

	stock::writer said;

	said.add ( "a block and its shadow in a lamp's light change " ).number ( shown ).add ( " values once the camera draws its layer; once it no longer does, " ).number ( left ).add ( " differ from a world without it" );
	report.expect ( shown > 400 && left == 0, said.get ( ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		const int32_t* draws = cases [ i ].draws;
		stock::writer counted;

		counted.add ( i < 2 ? "the lamp's shadow is drawn once, and once more when the layers change:" : "with the same layers all along it is drawn once:" );

		for ( int32_t f = 0; f < FRAMING_TEST_FRAMES; f++ )
			counted.letter ( ' ' ).number ( draws [ f ] );

		report.expect ( draws [ 1 ] == 1 && draws [ FRAMING_TEST_TURN ] == 1 && draws [ FRAMING_TEST_FRAMES - 1 ] == ( i < 2 ? 2 : 1 ), counted.get ( ) );

	}

}

void tests::framing_masks_name_what_they_leave_out ( check& report ) {

	play::meeting_rules layers;
	world::field_record field;

	layers.names [ 2 ] = stock::text ( "roofs" );
	field.layers = world::field_layers::MANY;

	report.expect ( workshop::views_inspector_layers_shown ( layers, field, stock::text ( "4294967291" ) ) == "All but roofs", "a mask without one layer says which" );
	report.expect ( workshop::views_inspector_layers_shown ( layers, field, stock::text ( "4" ) ) == "roofs" && workshop::views_inspector_layers_shown ( layers, field, stock::text ( "4294967295" ) ) == "All layers", "with it alone it gives its name, and with all of them says so" );
	report.expect ( workshop::views_inspector_layers_shown ( layers, field, stock::text ( "7" ) ) == "3 of 32 layers", "and otherwise it counts them" );

}

void tests::framing_tests ( suite& into ) {

	into.add ( "framing_views_gather_only_their_layers", framing_views_gather_only_their_layers );
	into.add ( "framing_cameras_say_what_they_draw", framing_cameras_say_what_they_draw );
	into.add ( "framing_flat_cameras_follow_layers_as_they_change", framing_flat_cameras_follow_layers_as_they_change );
	into.add ( "framing_unseen_things_leave_no_shadow", framing_unseen_things_leave_no_shadow );
	into.add ( "framing_lamp_shadows_follow_layers", framing_lamp_shadows_follow_layers );
	into.add ( "framing_masks_name_what_they_leave_out", framing_masks_name_what_they_leave_out );

}