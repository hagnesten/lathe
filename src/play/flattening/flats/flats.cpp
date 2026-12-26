#include "play/flattening/flats/flats.h"
#include "play/framing/framing.h"
#include "play/drawing/drawing.h"
#include "play/tiling/tiling.h"
#include "graphics/slices/slices.h"
#include "gpu/formats/formats.h"
#include "world/queries/queries.h"
#include "world/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/matrices/matrices.h"

bool play::flats_read ( const world::world& in, world::entity one, lathe::flat_3d& out, stock::text& relief ) {

	const uint8_t* cell = in.types.flat_3d >= 0 ? world::world_read ( in, one, in.types.flat_3d ) : nullptr;
	world::store_handle handle;

	out = lathe::flat_3d ( );
	relief = stock::text ( );

	if ( !cell )
		return false;

	stock::bytes_copy ( &out, cell, TYPES_FLAT_3D_SIZE );
	stock::bytes_copy ( &handle, cell + 8, 8 );

	const char* named = world::store_text ( in.data, handle );

	relief = stock::text ( named ? named : "" );

	return true;

}

void play::flats_depth ( const world::world& in, world::entity one, const world::placed_transform& placed, graphics::mesh_item& item ) {

	const uint8_t* cell = in.types.depth_3d >= 0 ? world::world_read ( in, one, in.types.depth_3d ) : nullptr;
	world::store_handle handle;
	lathe::depth_3d deep;

	if ( !cell )
		return;

	stock::bytes_copy ( &deep, cell, TYPES_DEPTH_3D_SIZE );
	stock::bytes_copy ( &handle, cell, 8 );

	float scale = stock::abs ( placed.scale.z );

	item.depths = stock::name ( world::store_text ( in.data, handle ) );
	item.deep_near = deep.near * scale;
	item.deep_far = deep.far * scale;
	item.deep_thick = stock::max ( deep.thickness, 0.0f ) * scale;

}

void play::flats_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	if ( in.types.flat_3d < 0 )
		return;

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.flat_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::flat_3d flat;
			stock::text relief;

			if ( !framing_shown ( in, one, sees ) || !flats_read ( in, one, flat, relief ) )
				continue;

			world::placed_transform placed = drawing_place ( in, one );

			if ( in.types.sprite_2d >= 0 && world::world_has ( in, one, in.types.sprite_2d ) )
				flats_sprite ( in, one, placed, flat, relief, origin, out );

			if ( in.types.tile_map_2d >= 0 && world::world_has ( in, one, in.types.tile_map_2d ) )
				flats_tiles ( in, one, placed, flat, relief, origin, out );

		}

	}

}

void play::flats_sprite ( const world::world& in, world::entity one, const world::placed_transform& placed, const lathe::flat_3d& flat, const stock::text& relief, const stock::vector3d& origin, stock::list < graphics::mesh_item >& out ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.sprite_2d );
	world::store_handle handle;
	world::store_handle normals;
	graphics::mesh_item base;
	flat_card card;
	float size [ 2 ] = { 1.0f, 1.0f };
	float pivot [ 2 ] = { 0.5f, 0.5f };

	if ( !cell )
		return;

	stock::bytes_copy ( &handle, cell, 8 );
	stock::bytes_copy ( base.color, cell + 8, 16 );
	stock::bytes_copy ( size, cell + 24, 8 );
	stock::bytes_copy ( pivot, cell + 32, 8 );
	stock::bytes_copy ( &card.index, cell + 40, 4 );
	stock::bytes_copy ( &card.columns, cell + 44, 4 );
	stock::bytes_copy ( &card.rows, cell + 48, 4 );
	card.flip_x = cell [ 52 ] != 0;
	card.flip_y = cell [ 53 ] != 0;
	base.crisp = cell [ 54 ] == 0;
	stock::bytes_copy ( &normals, cell + 56, 8 );
	card.columns = stock::max ( card.columns, 1u );
	card.rows = stock::max ( card.rows, 1u );

	if ( card.index >= card.columns * card.rows )
		card.index = 0;

	card.wide = size [ 0 ];
	card.high = size [ 1 ];
	card.x = ( 0.5f - pivot [ 0 ] ) * size [ 0 ];
	card.y = ( 0.5f - pivot [ 1 ] ) * size [ 1 ];

	const char* picture = world::store_text ( in.data, handle );

	base.shape = graphics::solid::CARD;
	base.rough = 0.8f;
	base.cutout = stock::clamp ( flat.cutout, 0.0f, 1.0f );
	base.casts = flat.shadows;
	base.layers = drawing_layers ( in, one );
	base.bumps = stock::name ( world::store_text ( in.data, normals ) );
	flats_depth ( in, one, placed, base );
	gpu::format_srgb_light ( base.color, base.color );
	flats_layers ( placed, origin, card, flat, picture ? picture : "", relief, base, out );

}

void play::flats_tiles ( const world::world& in, world::entity one, const world::placed_transform& placed, const lathe::flat_3d& flat, const stock::text& relief, const stock::vector3d& origin, stock::list < graphics::mesh_item >& out ) {

	tiling_map map;

	if ( !tiling_read ( in, one, map ) || !map.cells )
		return;

	graphics::mesh_item base;
	int32_t across = static_cast < int32_t > ( stock::min ( map.width, map.stored_width ) );
	int32_t down = static_cast < int32_t > ( stock::min ( map.height, map.stored_height ) );
	uint32_t kinds = map.columns * map.rows;
	const tilework_rules* rules = tiling_rules ( map );
	double seconds = rules ? drawing_seconds ( in, 0.0 ) : 0.0;
	int32_t made = 0;

	gpu::format_srgb_light ( map.color, base.color );
	base.shape = graphics::solid::CARD;
	base.rough = 0.8f;
	base.cutout = stock::clamp ( flat.cutout, 0.0f, 1.0f );
	base.casts = flat.shadows;
	base.layers = drawing_layers ( in, one );
	base.crisp = !map.smooth;
	flats_depth ( in, one, placed, base );

	for ( int32_t y = 0; y < down; y++ ) {

		for ( int32_t x = 0; x < across && made < FLATS_CARDS_MOST; x++ ) {

			uint32_t tile = tiling_at ( map, x, y );

			if ( tile == 0 || tile > kinds || tiling_stood_for ( map, rules, tile ) )
				continue;

			flat_card card;
			double mx = 0.0;
			double my = 0.0;

			tiling_middle ( map, x, y, mx, my );
			tiling_turn ( tiling_flip_at ( map, x, y ), card.flip_x, card.flip_y, card.quarter );
			card.x = static_cast < float > ( mx );
			card.y = static_cast < float > ( my ) + ( map.art [ 1 ] - map.cell [ 1 ] ) * 0.5f;
			card.wide = map.art [ 0 ];
			card.high = map.art [ 1 ];
			card.index = ( ( rules ? tilework_shown ( *rules, tile, seconds ) : tile ) - 1 ) % kinds;
			card.columns = map.columns;
			card.rows = map.rows;
			flats_layers ( placed, origin, card, flat, map.picture ? map.picture : "", relief, base, out );

			if ( flat.thickness > 0.0f && base.depths.empty ( ) ) {

				graphics::mesh_item side = base;
				const char* picture = map.picture ? map.picture : "";

				side.picture = flats_cut ( card, stock::name ( picture ) );

				for ( int32_t c = 0; c < 3; c++ )
					side.color [ c ] *= gpu::format_srgb_decode ( FLATS_INNER_SHADE );

				flats_edges ( placed, origin, card, flat.thickness, side, out );

			}

			made++;

		}

	}

}

void play::flats_card ( const world::placed_transform& placed, const stock::vector3d& origin, const flat_card& card, float offset, graphics::mesh_item& item ) {

	const float cosines [ 4 ] = { 1.0f, 0.0f, -1.0f, 0.0f };
	const float sines [ 4 ] = { 0.0f, 1.0f, 0.0f, -1.0f };
	int32_t turn = ( 4 - card.quarter ) % 4;
	stock::vector3 across = stock::rotate ( placed.rotation, { 1.0f, 0.0f, 0.0f } );
	stock::vector3 upward = stock::rotate ( placed.rotation, { 0.0f, 1.0f, 0.0f } );
	stock::vector3 front = stock::rotate ( placed.rotation, { 0.0f, 0.0f, 1.0f } );
	stock::vector3 side = across * cosines [ turn ] + upward * sines [ turn ];
	stock::vector3 rise = upward * cosines [ turn ] - across * sines [ turn ];
	float wide = card.wide * placed.scale.x * ( card.flip_x ? -1.0f : 1.0f );
	float high = card.high * placed.scale.y * ( card.flip_y ? -1.0f : 1.0f );
	stock::vector3 shift = across * ( card.x * placed.scale.x ) + upward * ( card.y * placed.scale.y ) + front * offset;
	stock::matrix4 model;

	model.columns [ 0 ] = { side.x * wide, side.y * wide, side.z * wide, 0.0f };
	model.columns [ 1 ] = { rise.x * high, rise.y * high, rise.z * high, 0.0f };
	model.columns [ 2 ] = { front.x, front.y, front.z, 0.0f };
	model.columns [ 3 ] = { static_cast < float > ( placed.position.x - origin.x ) + shift.x, static_cast < float > ( placed.position.y - origin.y ) + shift.y, static_cast < float > ( placed.position.z - origin.z ) + shift.z, 1.0f };
	stock::bytes_copy ( item.model, &model, 64 );

}

void play::flats_edges ( const world::placed_transform& placed, const stock::vector3d& origin, const flat_card& card, float thickness, const graphics::mesh_item& base, stock::list < graphics::mesh_item >& out ) {

	stock::vector3 across = stock::rotate ( placed.rotation, { 1.0f, 0.0f, 0.0f } );
	stock::vector3 upward = stock::rotate ( placed.rotation, { 0.0f, 1.0f, 0.0f } );
	stock::vector3 front = stock::rotate ( placed.rotation, { 0.0f, 0.0f, 1.0f } );
	float wide = card.wide * stock::abs ( placed.scale.x );
	float high = card.high * stock::abs ( placed.scale.y );
	stock::vector3 middle = across * ( card.x * placed.scale.x ) + upward * ( card.y * placed.scale.y );

	for ( int32_t s = 0; s < 4; s++ ) {

		bool level = s >= 2;
		float sign = ( s % 2 ) == 0 ? -1.0f : 1.0f;
		stock::vector3 facing = level ? upward * sign : across * sign;
		stock::vector3 along = level ? across * wide : upward * high;
		stock::vector3 shift = middle + facing * ( ( level ? high : wide ) * 0.5f );
		graphics::mesh_item item = base;
		stock::matrix4 model;

		model.columns [ 0 ] = { front.x * thickness, front.y * thickness, front.z * thickness, 0.0f };
		model.columns [ 1 ] = { along.x, along.y, along.z, 0.0f };
		model.columns [ 2 ] = { facing.x, facing.y, facing.z, 0.0f };
		model.columns [ 3 ] = { static_cast < float > ( placed.position.x - origin.x ) + shift.x, static_cast < float > ( placed.position.y - origin.y ) + shift.y, static_cast < float > ( placed.position.z - origin.z ) + shift.z, 1.0f };
		stock::bytes_copy ( item.model, &model, 64 );
		out.push ( item );

	}

}

stock::name play::flats_cut ( const flat_card& card, stock::name whole ) {

	if ( whole.empty ( ) || card.columns * card.rows < 2 )
		return whole;

	return stock::name ( graphics::slices_name ( whole.get ( ), card.index, card.columns, card.rows, 0, 1, nullptr ) );

}

void play::flats_layers ( const world::placed_transform& placed, const stock::vector3d& origin, const flat_card& card, const lathe::flat_3d& flat, const char* picture, const stock::text& relief, const graphics::mesh_item& base, stock::list < graphics::mesh_item >& out ) {

	bool thick = flat.thickness > 0.0f && base.depths.empty ( );
	bool raised = thick && !relief.empty ( ) && picture [ 0 ];
	uint32_t count = raised || thick ? stock::clamp ( flat.layers, 2u, FLATS_LAYERS_MOST ) : 1u;

	for ( uint32_t k = 0; k < count; k++ ) {

		graphics::mesh_item item = base;
		float along = count > 1 ? static_cast < float > ( k ) / static_cast < float > ( count - 1 ) : 0.5f;
		float shade = 1.0f;
		bool carved = raised && k > 0;

		item.picture = carved ? stock::name ( graphics::slices_name ( picture, card.index, card.columns, card.rows, k, count, relief.get ( ) ) ) : flats_cut ( card, stock::name ( picture ) );
		item.bumps = flats_cut ( card, base.bumps );
		item.depths = flats_cut ( card, base.depths );

		if ( raised )
			shade = 0.7f + 0.3f * along;
		else if ( k > 0 && k + 1 < count )
			shade = FLATS_INNER_SHADE;

		for ( int32_t c = 0; c < 3; c++ )
			item.color [ c ] *= gpu::format_srgb_decode ( shade );

		flats_card ( placed, origin, card, count > 1 ? flat.thickness * ( along - 0.5f ) : 0.0f, item );
		out.push ( item );

	}

}