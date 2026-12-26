#include "play/solids/solids.h"
#include "play/framing/framing.h"
#include "play/drawing/drawing.h"
#include "play/singling/singling.h"
#include "play/handing/handing.h"
#include "play/staying/staying.h"
#include "world/cells/cells.h"
#include "world/links/smoothing/smoothing.h"
#include "sdk/lathe/lathe.h"
#include "gpu/formats/formats.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"

int32_t play::solids_gather ( world::world& in, graphics::solid_batch& kept ) {

	int32_t before = kept.used;

	kept.used = 0;

	if ( in.types.mesh_3d < 0 )
		return 0;

	world::query_walk walk;
	world::query_chunk chunk;
	solids_parents parents = solids_parents_read ( in );
	int32_t filled = 0;

	while ( world::query_each ( in, in.types.mesh_3d, walk, chunk ) ) {

		const world::table& rows = in.tables [ chunk.table_index ];

		if ( world::table_column_of ( rows, in.types.model_3d ) != TABLE_NO_COLUMN || singling_apart ( in, rows ) || handing_apart ( in, rows ) )
			continue;

		const world::table_chunk& place = rows.chunks [ chunk.chunk ];
		bool child = world::table_column_of ( rows, in.types.parent ) != TABLE_NO_COLUMN;
		bool flat = world::table_column_of ( rows, in.types.position_2d ) != TABLE_NO_COLUMN || world::table_column_of ( rows, in.types.rotation_2d ) != TABLE_NO_COLUMN || world::table_column_of ( rows, in.types.scale_2d ) != TABLE_NO_COLUMN;
		int32_t material = world::table_column_of ( rows, in.types.material_3d );
		int32_t lit = world::table_column_of ( rows, in.types.lit_3d );
		int32_t layered = world::table_column_of ( rows, in.types.view_layer );
		int32_t order = world::table_column_of ( rows, in.types.order_3d );
		uint32_t stamp = place.edits [ world::table_column_of ( rows, in.types.mesh_3d ) ];
		bool recent = false;

		if ( material != TABLE_NO_COLUMN )
			stamp += place.edits [ material ];

		if ( lit != TABLE_NO_COLUMN )
			stamp += place.edits [ lit ];

		if ( layered != TABLE_NO_COLUMN )
			stamp += place.edits [ layered ];

		if ( order != TABLE_NO_COLUMN )
			stamp += place.edits [ order ];

		if ( child && world::table_column_of ( rows, in.types.still ) != TABLE_NO_COLUMN ) {

			solids_placed ( in, rows, place, stamp, recent );
			staying_above ( in, rows, chunk.chunk, stamp, recent );

		} else if ( child ) {

			stamp += parents.stamp;
			recent = parents.recent;

		} else {

			solids_placed ( in, rows, place, stamp, recent );

		}

		if ( kept.used == kept.blocks.count ( ) )
			kept.blocks.push ( graphics::solid_block ( ) );

		graphics::solid_block& block = kept.blocks [ kept.used++ ];
		bool moving = in.smooth && recent;

		if ( !in.shown && !moving && !block.moving && block.source == place.serial && block.stamp == stamp )
			continue;

		solids_fill ( in, chunk, !child && !flat, kept, block );
		block.source = in.shown ? 0 : place.serial;
		block.stamp = stamp;
		block.change = graphics::batches_change ( );
		block.room = rows.capacity;
		block.moving = moving;
		filled++;

	}

	if ( filled > 0 || kept.used != before )
		graphics::batches_lay ( kept );

	return filled;

}

void play::solids_placed ( const world::world& in, const world::table& rows, const world::table_chunk& place, uint32_t& stamp, bool& recent ) {

	const int32_t types [ 7 ] = { in.types.position, in.types.rotation, in.types.scale, in.types.position_2d, in.types.rotation_2d, in.types.scale_2d, in.types.parent };

	for ( int32_t type : types ) {

		int32_t column = world::table_column_of ( rows, type );

		if ( column == TABLE_NO_COLUMN )
			continue;

		stamp += place.edits [ column ];
		recent = recent || place.written [ column ] + 1 >= in.tick;

	}

}

play::solids_parents play::solids_parents_read ( const world::world& in ) {

	solids_parents made;

	for ( const world::table& rows : in.tables )
		for ( const world::table_chunk& place : rows.chunks )
			solids_placed ( in, rows, place, made.stamp, made.recent );

	return made;

}

world::placed_transform play::solids_place ( const world::world& in, const world::table& rows, const world::query_chunk& chunk, int32_t row ) {

	world::placed_transform made;
	int32_t position = world::table_column_of ( rows, in.types.position );
	int32_t rotation = world::table_column_of ( rows, in.types.rotation );
	int32_t scale = world::table_column_of ( rows, in.types.scale );
	world::entity one = chunk.ids [ row ];

	if ( position != TABLE_NO_COLUMN )
		stock::bytes_copy ( &made.position, world::table_cell ( rows, chunk.chunk, row, position ), 24 );

	if ( rotation != TABLE_NO_COLUMN ) {

		stock::bytes_copy ( &made.rotation, world::table_cell ( rows, chunk.chunk, row, rotation ), 16 );
		made.rotation = stock::normalize ( made.rotation );

	}

	if ( scale != TABLE_NO_COLUMN )
		stock::bytes_copy ( &made.scale, world::table_cell ( rows, chunk.chunk, row, scale ), 12 );

	return in.smooth ? world::smoothing_from ( in, one, made ) : made;

}

void play::solids_material ( const world::world& in, const lathe::material_3d& from, graphics::solid_batch& kept, graphics::solid_spot& spot, graphics::solid_look& look ) {

	const char* file = world::cells_text ( in, from.file );

	if ( !file [ 0 ] )
		return;

	spot.material = static_cast < int16_t > ( graphics::batches_material ( kept, stock::name ( file ) ) );
	look.metal = 1.0f;
	look.rough = 1.0f;
	stock::bytes_copy ( look.own, &from.own, 16 );

}

void play::solids_fill ( const world::world& in, const world::query_chunk& chunk, bool plain, graphics::solid_batch& kept, graphics::solid_block& out ) {

	const world::table& rows = in.tables [ chunk.table_index ];
	const lathe::mesh_3d* meshes = reinterpret_cast < const lathe::mesh_3d* > ( world::table_cell ( rows, chunk.chunk, 0, world::table_column_of ( rows, in.types.mesh_3d ) ) );
	int32_t material = world::table_column_of ( rows, in.types.material_3d );
	int32_t lit = world::table_column_of ( rows, in.types.lit_3d );
	int32_t order = world::table_column_of ( rows, in.types.order_3d );
	float shown [ 4 ] = { };
	float light [ 4 ] = { };

	out.spots.clear ( );
	out.looks.clear ( );
	out.spots.reserve ( rows.capacity );
	out.looks.reserve ( rows.capacity );

	for ( int32_t r = 0; r < chunk.count; r++ ) {

		if ( !world::world_shown ( in, chunk.ids [ r ] ) )
			continue;

		world::placed_transform placed = plain ? solids_place ( in, rows, chunk, r ) : world::smoothing_place ( in, chunk.ids [ r ] );
		stock::matrix3 turned = stock::rotation_matrix ( placed.rotation );
		graphics::solid_spot spot;
		graphics::solid_look look;
		const float scale [ 3 ] = { placed.scale.x, placed.scale.y, placed.scale.z };

		spot.place [ 0 ] = placed.position.x;
		spot.place [ 1 ] = placed.position.y;
		spot.place [ 2 ] = placed.position.z;
		spot.radius = stock::length ( placed.scale ) * 0.5f;
		spot.shape = drawing_shape ( meshes [ r ].shape );
		spot.layer = static_cast < uint8_t > ( framing_layer ( in, chunk.ids [ r ] ) );

		for ( int32_t c = 0; c < 3; c++ ) {

			stock::vector3 side = turned.columns [ c ] * scale [ c ];

			stock::bytes_copy ( look.turn + c * 3, &side, 12 );

		}

		if ( !stock::bytes_equal ( shown, &meshes [ r ].color, 16 ) ) {

			stock::bytes_copy ( shown, &meshes [ r ].color, 16 );
			gpu::format_srgb_light ( shown, light );

		}

		stock::bytes_copy ( look.color, light, 16 );
		look.metal = meshes [ r ].metal;
		look.rough = meshes [ r ].rough;

		if ( lit != TABLE_NO_COLUMN )
			look.layers = reinterpret_cast < const lathe::lit_3d* > ( world::table_cell ( rows, chunk.chunk, r, lit ) )->layers;

		if ( order != TABLE_NO_COLUMN )
			look.order = reinterpret_cast < const lathe::order_3d* > ( world::table_cell ( rows, chunk.chunk, r, order ) )->order;

		if ( material != TABLE_NO_COLUMN )
			solids_material ( in, *reinterpret_cast < const lathe::material_3d* > ( world::table_cell ( rows, chunk.chunk, r, material ) ), kept, spot, look );

		out.spots.push ( spot );
		out.looks.push ( look );

	}

}

lathe::collider_3d play::solids_collider ( uint32_t shape ) {

	lathe::collider_3d made;

	if ( shape == lathe::MESH_3D_SPHERE ) {

		made.shape = lathe::COLLIDER_SPHERE;

	} else if ( shape == lathe::MESH_3D_PLANE ) {

		made.size = { 1.0f, SOLIDS_PLANE_THICKNESS, 1.0f };
		made.center = { 0.0f, -SOLIDS_PLANE_THICKNESS * 0.5f, 0.0f };

	} else if ( shape == lathe::MESH_3D_CYLINDER ) {

		made.shape = lathe::COLLIDER_CYLINDER;

	} else if ( shape == lathe::MESH_3D_CONE ) {

		made.shape = lathe::COLLIDER_CONE;

	} else if ( shape == lathe::MESH_3D_CAPSULE ) {

		made.shape = lathe::COLLIDER_CAPSULE;
		made.radius = SOLIDS_CAPSULE_RADIUS;

	} else if ( shape == lathe::MESH_3D_TORUS ) {

		made.shape = lathe::COLLIDER_CYLINDER;
		made.height = SOLIDS_TORUS_TUBE * 2.0f;

	} else if ( shape == lathe::MESH_3D_CARD ) {

		made.size = { 1.0f, 1.0f, SOLIDS_PLANE_THICKNESS };

	}

	return made;

}