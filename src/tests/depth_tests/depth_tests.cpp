#include "tests/depth_tests/depth_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/actions/actions.h"
#include "code/reflect/model/model.h"
#include "world/store/store.h"
#include "world/scenes/scenes.h"
#include "os/files/folders/folders.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/bytes/bytes.h"

bool tests::depth_scene ( check& report, flats_scene& scene, stock::vector3d eye, stock::vector3 look, stock::vector3 sun ) {

	if ( !flats_folder ( report, scene.root ) )
		return false;

	world::world& game = scene.game;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	world::entity light = world::world_create ( game );
	lathe::camera_3d lens;
	lathe::light_3d shines;

	lens.field_y = 50.0f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), &eye, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	flats_aim ( game, camera, look );
	stock::bytes_copy ( world::world_add ( game, light, game.types.light_3d ), &shines, sizeof ( shines ) );
	flats_aim ( game, light, sun );

	return true;

}

world::entity tests::depth_card ( world::world& game, double z, const char* picture, const char* normals, const char* depths, const lathe::depth_3d& deep, bool flip ) {

	world::entity one = world::world_create ( game );
	const double at [ 3 ] = { 0.0, 0.0, z };
	lathe::sprite_2d look;
	lathe::flat_3d flat;
	world::store_handle handles [ 3 ];

	world::store_text_set ( game.data, handles [ 0 ], picture );
	world::store_text_set ( game.data, handles [ 1 ], normals );
	stock::bytes_copy ( &look.picture, &handles [ 0 ], 8 );
	stock::bytes_copy ( &look.normals, &handles [ 1 ], 8 );
	look.size = { 4.0f, 2.0f };
	look.pivot = { 0.5f, 0.0f };
	look.flip_x = flip;
	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.sprite_2d ), &look, sizeof ( look ) );
	stock::bytes_copy ( world::world_add ( game, one, game.types.flat_3d ), &flat, sizeof ( flat ) );

	if ( !depths [ 0 ] )
		return one;

	lathe::depth_3d placed = deep;

	world::store_text_set ( game.data, handles [ 2 ], depths );
	stock::bytes_copy ( &placed.picture, &handles [ 2 ], 8 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.depth_3d ), &placed, sizeof ( placed ) );

	return one;

}

void tests::depth_type_matches_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::depth_3d made;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const world::type_record* record = world::types_at ( game.types, game.types.depth_3d );
	int32_t found = code::model_find_type ( mirror, stock::text ( "lathe::depth_3d" ), stock::text ( ) );
	bool same = record && record->size == static_cast < int32_t > ( sizeof ( made ) ) && record->fields.count ( ) == 4 && found >= 0 && mirror.types [ found ].fields.count ( ) == 4;

	for ( int32_t f = 0; same && f < 4; f++ )
		same = mirror.types [ found ].fields [ f ].name == record->fields [ f ].name;

	report.expect ( same, "depth_3d has the SDK's size, and the same fields for the inspector and for game code's generator" );
	report.expect ( same && stock::bytes_equal ( record->defaults.data ( ) + 8, &made.near, 12 ), "and the SDK's defaults" );

}

void tests::depth_sorts_each_pixel_of_a_card ( check& report ) {

	const uint8_t red [ 8 ] = { 230, 30, 25, 255, 230, 30, 25, 255 };
	const uint8_t steps [ 8 ] = { 0, 0, 0, 255, 255, 255, 255, 255 };
	const float green [ 3 ] = { 0.1f, 0.8f, 0.2f };
	const char* views [ 2 ] = { "in perspective", "straight on" };

	for ( int32_t v = 0; v < 2; v++ ) {

		flats_scene scene;

		if ( !depth_scene ( report, scene, { 0.0, 1.0, 7.0 }, { 0.0f, 0.0f, -1.0f }, { 0.2f, -0.4f, -1.0f } ) )
			return;

		world::world& game = scene.game;
		lathe::depth_3d deep;
		stock::list < uint8_t > pixels;

		flats_picture ( scene.root, "red.png", 2, 1, red );
		flats_picture ( scene.root, "steps.png", 2, 1, steps );
		deep.far = 2.0f;
		depth_card ( game, 1.0, "red.png", "", "steps.png", deep, false );
		flats_solid ( game, -1.0, 0.6, 0.0, 0.6f, lathe::MESH_3D_CUBE, green );
		flats_solid ( game, 1.0, 0.6, 0.0, 0.6f, lathe::MESH_3D_CUBE, green );
		flats_solid ( game, 1.0, 1.5, -1.6, 0.6f, lathe::MESH_3D_CUBE, green );

		if ( v == 1 ) {

			world::entity level = world::world_create ( game );
			lathe::flatten_3d straight;

			straight.height = 6.0f;
			stock::bytes_copy ( world::world_add ( game, level, game.types.flatten_3d ), &straight, sizeof ( straight ) );

		}

		if ( flats_draw ( report, scene, pixels ) ) {

			const uint8_t* near = flats_at ( scene, pixels, -1.0, 0.6, 0.3 );
			const uint8_t* far = flats_at ( scene, pixels, 1.0, 0.6, 0.3 );
			const uint8_t* behind = flats_at ( scene, pixels, 1.0, 1.5, -1.3 );
			stock::writer line;

			line.add ( views [ v ] ).add ( ", a cube a meter behind a card hides behind its near pixels, red " ).number ( near [ 0 ] ).letter ( '/' ).number ( near [ 1 ] ).add ( ", shows before its far ones, green " ).number ( far [ 1 ] ).letter ( '/' ).number ( far [ 0 ] ).add ( ", and one behind those is hidden, red " ).number ( behind [ 0 ] ).letter ( '/' ).number ( behind [ 1 ] );
			report.expect ( near [ 0 ] > near [ 1 ] + 40 && far [ 1 ] > far [ 0 ] + 40 && behind [ 0 ] > behind [ 1 ] + 40, line.get ( ) );

		}

		os::folder_remove_tree ( scene.root );

	}

}

void tests::depth_casts_the_shadow_of_its_shape ( check& report ) {

	const uint8_t red [ 4 ] = { 230, 30, 25, 255 };
	const uint8_t black [ 4 ] = { 0, 0, 0, 255 };
	const float gray [ 3 ] = { 0.6f, 0.6f, 0.6f };
	const float thicknesses [ 2 ] = { 0.1f, 1.0f };

	for ( int32_t t = 0; t < 2; t++ ) {

		flats_scene scene;

		if ( !depth_scene ( report, scene, { 7.0, 4.0, 0.5 }, { -6.0f, -4.0f, 0.0f }, { 0.0f, -1.0f, 0.0f } ) )
			return;

		world::world& game = scene.game;
		lathe::depth_3d deep;
		stock::list < uint8_t > pixels;

		flats_picture ( scene.root, "red.png", 1, 1, red );
		flats_picture ( scene.root, "black.png", 1, 1, black );
		deep.near = -1.0f;
		deep.thickness = thicknesses [ t ];
		depth_card ( game, 0.0, "red.png", "", "black.png", deep, false );
		flats_solid ( game, 0.0, 0.0, 0.0, 20.0f, lathe::MESH_3D_PLANE, gray );

		if ( flats_draw ( report, scene, pixels ) ) {

			int32_t open = flats_at ( scene, pixels, 1.8, 0.0, 1.4 ) [ 1 ];
			int32_t front = flats_at ( scene, pixels, 1.8, 0.0, 0.95 ) [ 1 ];
			int32_t middle = flats_at ( scene, pixels, 1.8, 0.0, 0.5 ) [ 1 ];
			stock::writer line;

			line.add ( "with the sun overhead, art a meter before its card and " ).real ( thicknesses [ t ] ).add ( " m thick shades the ground under itself, " ).number ( front ).add ( " against " ).number ( open ).add ( ", and halfway back to the card " ).number ( middle );
			report.expect ( front + 40 < open && ( t == 1 ? middle + 40 < open : middle + 10 > open ), line.get ( ) );

		}

		os::folder_remove_tree ( scene.root );

	}

}

void tests::depth_slope_leaves_itself_lit ( check& report ) {

	flats_scene scene;

	if ( !depth_scene ( report, scene, { 0.0, 1.0, 6.0 }, { 0.0f, 0.0f, -1.0f }, { 0.2f, -0.5f, -1.0f } ) )
		return;

	uint8_t white [ 32 ] = { };
	uint8_t slope [ 32 ] = { };
	lathe::depth_3d deep;
	stock::list < uint8_t > pixels;

	for ( int32_t y = 0; y < 8; y++ ) {

		for ( int32_t c = 0; c < 4; c++ ) {

			white [ y * 4 + c ] = c < 3 ? 200 : 255;
			slope [ y * 4 + c ] = c < 3 ? static_cast < uint8_t > ( 252 - y * 36 ) : 255;

		}

	}

	flats_picture ( scene.root, "white.png", 1, 8, white );
	flats_picture ( scene.root, "slope.png", 1, 8, slope );
	deep.far = 1.5f;
	depth_card ( scene.game, 0.0, "white.png", "", "slope.png", deep, false );

	if ( flats_draw ( report, scene, pixels ) ) {

		int32_t bright = 0;
		int32_t dark = 255;

		for ( int32_t y = 0; y < 24; y++ ) {

			int32_t seen = flats_at ( scene, pixels, 0.0, ( static_cast < double > ( y ) + 0.5 ) / 12.0, 0.0 ) [ 1 ];

			bright = stock::max ( bright, seen );
			dark = stock::min ( dark, seen );

		}

		report.expect ( dark > 60 && bright - dark < 12, stock::writer ( ).add ( "art leaning back in steps does not shade itself, " ).number ( dark ).add ( " to " ).number ( bright ).get ( ) );

	}

	os::folder_remove_tree ( scene.root );

}

void tests::depth_normals_turn_with_the_art ( check& report ) {

	const uint8_t white [ 16 ] = { 200, 200, 200, 255, 200, 200, 200, 255, 200, 200, 200, 255, 200, 200, 200, 255 };
	const uint8_t facing [ 16 ] = { 13, 128, 183, 255, 243, 128, 183, 255, 128, 243, 183, 255, 128, 13, 183, 255 };
	const bool lit [ 2 ] [ 4 ] = { { true, false, true, false }, { true, false, false, true } };

	for ( int32_t flip = 0; flip < 2; flip++ ) {

		flats_scene scene;

		if ( !depth_scene ( report, scene, { 0.0, 1.0, 6.0 }, { 0.0f, 0.0f, -1.0f }, { 0.6f, -0.6f, -0.5f } ) )
			return;

		stock::list < uint8_t > pixels;

		flats_picture ( scene.root, "white.png", 2, 2, white );
		flats_picture ( scene.root, "facing.png", 2, 2, facing );
		depth_card ( scene.game, 0.0, "white.png", "facing.png", "", lathe::depth_3d ( ), flip == 1 );

		if ( flats_draw ( report, scene, pixels ) ) {

			int32_t seen [ 4 ] = { };
			int32_t bright = 0;
			int32_t dark = 255;
			stock::writer line;

			line.add ( flip == 1 ? "flipped, the parts facing left and up have moved: " : "the parts facing left and up take light from the upper left: " );

			for ( int32_t q = 0; q < 4; q++ ) {

				seen [ q ] = flats_at ( scene, pixels, q % 2 == 0 ? -1.0 : 1.0, q < 2 ? 1.5 : 0.5, 0.0 ) [ 1 ];
				line.number ( seen [ q ] ).letter ( ' ' );

				if ( !lit [ flip ] [ q ] )
					bright = stock::max ( bright, seen [ q ] );
				else
					dark = stock::min ( dark, seen [ q ] );

			}

			report.expect ( dark > bright + 40, line.get ( ) );

		}

		os::folder_remove_tree ( scene.root );

	}

}

void tests::depth_smooth_off_keeps_hard_pixels ( check& report ) {

	const uint8_t halves [ 8 ] = { 230, 0, 0, 255, 0, 0, 230, 255 };
	int32_t blue [ 2 ] = { };

	for ( int32_t smooth = 0; smooth < 2; smooth++ ) {

		flats_scene scene;

		if ( !depth_scene ( report, scene, { 0.0, 1.0, 6.0 }, { 0.0f, 0.0f, -1.0f }, { 0.0f, -0.4f, -1.0f } ) )
			return;

		world::world& game = scene.game;
		world::entity one = world::world_create ( game );
		const double at [ 3 ] = { 0.0, 0.0, 0.0 };
		lathe::sprite_3d card;
		world::store_handle named;
		stock::list < uint8_t > pixels;

		flats_picture ( scene.root, "halves.png", 2, 1, halves );
		world::store_text_set ( game.data, named, "halves.png" );
		stock::bytes_copy ( &card.picture, &named, 8 );
		card.size = { 4.0f, 2.0f };
		card.smooth = smooth == 1;
		stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
		stock::bytes_copy ( world::world_add ( game, one, game.types.sprite_3d ), &card, sizeof ( card ) );

		if ( flats_draw ( report, scene, pixels ) )
			blue [ smooth ] = flats_at ( scene, pixels, -0.3, 1.0, 0.0 ) [ 2 ] - flats_at ( scene, pixels, -1.0, 1.0, 0.0 ) [ 2 ];

		os::folder_remove_tree ( scene.root );

	}

	report.expect ( blue [ 0 ] >= -2 && blue [ 0 ] <= 2 && blue [ 1 ] > 30, stock::writer ( ).add ( "30 cm from the edge of a red pixel the blue one beside it adds " ).number ( blue [ 0 ] ).add ( " with smooth off and " ).number ( blue [ 1 ] ).add ( " with it on" ).get ( ) );

}

void tests::depth_action_gives_art_depth ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	uint64_t hero = workshop::journal_create ( bench.doc );
	stock::text line ( stock::writer ( ).add ( "depth_make path=art/hero_depth.png near=-0.25 far=0.75 thickness=0.1 id=@" ).natural ( hero ).get ( ) );

	workshop::journal_add ( bench.doc, hero, "sprite_2d" );
	report.expect ( !workshop::actions_command ( registry, at, line.get ( ) ).fine, "depth_make refuses a sprite that is only drawn in 2D" );
	workshop::journal_add ( bench.doc, hero, "flat_3d" );

	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, line.get ( ) );
	world::entity one = world::scenes_find ( bench.game, hero );
	lathe::depth_3d deep;

	if ( !report.expect ( made.fine && bench.doc.at == steps + 1 && world::world_has ( bench.game, one, bench.game.types.depth_3d ), made.fine ? "depth_make gives a flat a depth_3d as one step" : made.message.get ( ) ) )
		return;

	stock::bytes_copy ( &deep, world::world_read ( bench.game, one, bench.game.types.depth_3d ), sizeof ( deep ) );
	report.expect ( deep.near == -0.25f && deep.far == 0.75f && deep.thickness == 0.1f && journal_text ( bench ).find ( "depth_3d.picture \"art/hero_depth.png\"" ) >= 0, "with the picture, range and thickness it was given" );

}

void tests::depth_tests ( suite& into ) {

	into.add ( "depth_type_matches_the_sdk", depth_type_matches_the_sdk );
	into.add ( "depth_sorts_each_pixel_of_a_card", depth_sorts_each_pixel_of_a_card );
	into.add ( "depth_casts_the_shadow_of_its_shape", depth_casts_the_shadow_of_its_shape );
	into.add ( "depth_slope_leaves_itself_lit", depth_slope_leaves_itself_lit );
	into.add ( "depth_normals_turn_with_the_art", depth_normals_turn_with_the_art );
	into.add ( "depth_smooth_off_keeps_hard_pixels", depth_smooth_off_keeps_hard_pixels );
	into.add ( "depth_action_gives_art_depth", depth_action_gives_art_depth );

}