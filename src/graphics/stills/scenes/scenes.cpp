#include "graphics/stills/scenes/scenes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void graphics::scenes_begin ( still_scene& scene, const mesh_light& light, const float* view_projection ) {

	scene.points.clear ( );
	scene.normals.clear ( );
	scene.triangles.clear ( );
	scene.surfaces.clear ( );
	scene.light = light;
	stock::bytes_copy ( &scene.lens, view_projection, sizeof ( scene.lens ) );

	if ( scene.solids.points.empty ( ) )
		solids_build ( scene.solids );

}

void graphics::scenes_solid ( still_scene& scene, solid shape, const stock::matrix4& place, const still_surface& surface ) {

	const solid_range& range = scene.solids.ranges [ 0 ] [ static_cast < int32_t > ( shape ) ];
	stock::matrix3 facing;

	if ( !stock::normal_matrix ( place, facing ) )
		return;

	for ( int32_t i = 0; i < range.index_count; i++ ) {

		const solid_point& from = scene.solids.points [ static_cast < int32_t > ( scene.solids.indices [ range.first_index + i ] ) ];

		scene.points.push ( stock::transform_point ( place, { from.position [ 0 ], from.position [ 1 ], from.position [ 2 ] } ) );
		scene.normals.push ( stock::normalize ( facing * stock::vector3 { from.normal [ 0 ], from.normal [ 1 ], from.normal [ 2 ] } ) );

		if ( i % 3 == 2 )
			scene.triangles.push ( { { scene.points.count ( ) - 3, scene.points.count ( ) - 2, scene.points.count ( ) - 1 }, scene.surfaces.count ( ) } );

	}

	scene.surfaces.push ( surface );

}

void graphics::scenes_item ( still_scene& scene, const mesh_item& item ) {

	stock::matrix4 place;
	still_surface surface;

	stock::bytes_copy ( &place, item.model, sizeof ( place ) );
	surface.color = { item.color [ 0 ], item.color [ 1 ], item.color [ 2 ] };
	surface.glow = { item.glow [ 0 ], item.glow [ 1 ], item.glow [ 2 ] };
	surface.metal = item.metal;
	surface.rough = item.rough;
	surface.layers = item.layers;
	surface.casts = item.casts;
	scenes_solid ( scene, item.shape, place, surface );

}

void graphics::scenes_batch ( still_scene& scene, const solid_batch& batch ) {

	for ( int32_t b = 0; b < batch.used; b++ ) {

		const solid_block& block = batch.blocks [ b ];

		for ( int32_t i = 0; i < block.spots.count ( ); i++ ) {

			const solid_spot& spot = block.spots [ i ];
			const solid_look& look = block.looks [ i ];
			stock::matrix3 turn;
			still_surface surface;

			stock::bytes_copy ( &turn, look.turn, sizeof ( turn ) );
			surface.color = { look.color [ 0 ], look.color [ 1 ], look.color [ 2 ] };
			surface.metal = look.metal;
			surface.rough = look.rough;
			surface.layers = look.layers;

			stock::vector3 place = {
				static_cast < float > ( spot.place [ 0 ] - scene.light.origin [ 0 ] ),
				static_cast < float > ( spot.place [ 1 ] - scene.light.origin [ 1 ] ),
				static_cast < float > ( spot.place [ 2 ] - scene.light.origin [ 2 ] )
			};

			scenes_solid ( scene, spot.shape, stock::translation ( place ) * stock::widen ( turn ), surface );

		}

	}

}

bool graphics::scenes_end ( still_scene& scene ) {

	rays_build ( scene.points, scene.triangles, scene.tree );

	return stock::invert ( scene.lens, scene.lens );

}