#include "graphics/stays/stays.h"
#include "graphics/holes/holes.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shadows/shadows.h"
#include "gpu/frames/frames.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void graphics::stays_end ( mesh_drawer& drawer ) {

	if ( gpu::device_valid ( drawer.on ) ) {

		gpu::buffer_destroy ( drawer.on, drawer.stays.rings.data );
		gpu::buffer_destroy ( drawer.on, drawer.stays.lamps.data );

	}

	drawer.stays = stay_state ( );

}

int64_t graphics::stays_since ( const stay_rows& in, uint64_t key ) {

	int32_t size = in.rows.count ( );

	if ( size == 0 )
		return -1;

	for ( int32_t at = static_cast < int32_t > ( key & static_cast < uint64_t > ( size - 1 ) ); in.rows [ at ].key != 0; at = ( at + 1 ) & ( size - 1 ) )
		if ( in.rows [ at ].key == key )
			return in.rows [ at ].since;

	return -1;

}

void graphics::stays_put ( stay_rows& in, uint64_t key, int64_t since ) {

	if ( in.count * 2 >= in.rows.count ( ) ) {

		stay_rows wider;

		wider.rows.fill ( stock::max ( in.rows.count ( ) * 2, 64 ), stay_row ( ) );

		for ( const stay_row& one : in.rows )
			if ( one.key != 0 )
				stays_put ( wider, one.key, one.since );

		in = stock::move ( wider );

	}

	int32_t size = in.rows.count ( );
	int32_t at = static_cast < int32_t > ( key & static_cast < uint64_t > ( size - 1 ) );

	while ( in.rows [ at ].key != 0 && in.rows [ at ].key != key )
		at = ( at + 1 ) & ( size - 1 );

	in.count += in.rows [ at ].key == 0 ? 1 : 0;
	in.rows [ at ].key = key;
	in.rows [ at ].since = since;

}

void graphics::stays_turn ( mesh_drawer& drawer ) {

	stay_state& state = drawer.stays;

	if ( state.turn == drawer.turn )
		return;

	state.turn = drawer.turn;
	stock::swap ( state.last, state.now );
	state.now.rows.fill ( state.last.rows.count ( ), stay_row ( ) );
	state.now.count = 0;

}

uint64_t graphics::stays_place ( const mesh_drawer& drawer, const double* place, uint64_t look, int64_t& since ) {

	const stay_state& state = drawer.stays;
	double steps [ 3 ];
	double others [ 3 ];
	uint64_t plain = 0;

	for ( int32_t c = 0; c < 3; c++ ) {

		double at = place [ c ] * MESH_LAMP_PLACE_STEPS + 0.5;

		steps [ c ] = stock::floor ( at );

		double part = at - steps [ c ];

		others [ c ] = part < STAYS_BAND ? steps [ c ] - 1.0 : part > 1.0 - STAYS_BAND ? steps [ c ] + 1.0 : steps [ c ];

	}

	for ( int32_t way = 0; way < 8; way++ ) {

		double tried [ 3 ];
		bool again = false;

		for ( int32_t c = 0; c < 3; c++ ) {

			bool other = ( way >> c & 1 ) != 0;

			again = again || ( other && others [ c ] == steps [ c ] );
			tried [ c ] = other ? others [ c ] : steps [ c ];

		}

		if ( again )
			continue;

		uint64_t key = stock::hash_bytes ( tried, sizeof ( tried ), look ) | 1ull;

		plain = way == 0 ? key : plain;
		since = stays_since ( state.last, key );

		if ( since < 0 )
			since = stays_since ( state.now, key );

		if ( since >= 0 )
			return key;

	}

	since = state.turn;

	return plain;

}

void graphics::stays_casters ( mesh_drawer& drawer, const mesh_light& light, mesh_item* items, int32_t count, const solid_batch* standing ) {

	stay_state& state = drawer.stays;

	stays_turn ( drawer );
	state.casters.clear ( );
	state.told [ 0 ] = 0;
	state.told [ 1 ] = 0;

	const ground_state* ground = grounds_turn ( drawer, standing );
	bool stands = ground && ground->settled;
	bool moves = ground && ground->movers.count ( ) + ground->swayers.count ( ) > 0;

	for ( int32_t i = 0; i < count; i++ ) {

		mesh_item& item = items [ i ];

		item.caster = -1;

		if ( !item.casts || materials_blend ( drawer, item ) != MESH_BLEND_OPAQUE )
			continue;

		const material_slot* look = materials_find ( drawer, item.material );
		stay_caster made;
		double place [ 3 ];
		int64_t since = 0;

		for ( int32_t c = 0; c < 3; c++ )
			place [ c ] = light.origin [ c ] + item.model [ 12 + c ];

		made.layers = item.layers;
		made.sway = look ? wind_reach ( drawer.wind, *look ) : 0.0f;
		made.radius = shelves_reach ( drawer, item, made.middle ) + made.sway + shifting_reach ( drawer, item.material );
		made.key = stays_place ( drawer, place, stock::hash_bytes ( item.model, 48, shadows_look_key ( item ) + shifting_key ( drawer, item ) + holes_item_key ( drawer, item ) ), since );
		made.settled = state.turn - since >= STAYS_SETTLED;
		stands = stands || made.settled;
		moves = moves || !made.settled || made.sway > 0.0f;
		stays_put ( state.now, made.key, since );
		item.caster = state.casters.count ( );
		state.casters.push ( made );

	}

	state.mixed = stands && moves;

}

graphics::stay_sum graphics::stays_sort ( mesh_drawer& drawer, const solid_cut& cut, uint32_t casters, float texel, float least ) {

	stay_sum sum;
	uint64_t blowing = wind_key ( drawer.wind );

	for ( stay_caster& one : drawer.stays.casters ) {

		bool blows = one.sway > texel;

		one.moves = !one.settled || blows;
		one.small = one.radius < least;

		if ( one.small || ( one.layers & casters ) == 0 || !batches_seen ( cut, one.middle, one.radius ) )
			continue;

		if ( one.moves ) {

			sum.moving += blows ? stock::hash_bytes ( &blowing, 8, one.key ) : one.key;
			sum.movers++;

		} else {

			sum.still += one.key;

		}

	}

	return sum;

}

bool graphics::stays_casts ( const mesh_drawer& drawer, const mesh_item& item ) {

	const stay_state& state = drawer.stays;

	if ( !item.casts || item.caster < 0 || item.caster >= state.casters.count ( ) )
		return item.casts && state.part == stay_part::WHOLE;

	const stay_caster& one = state.casters [ item.caster ];

	return !one.small && ( state.part == stay_part::WHOLE || one.moves == ( state.part == stay_part::MOVING ) );

}

bool graphics::stays_ready ( mesh_drawer& drawer, stay_layer& layer, int32_t side, int32_t high ) {

	if ( !drawer.rules.wants ( cull_rule::STAYS ) )
		return false;

	if ( layer.side == side && layer.high == high )
		return true;

	if ( !drawer.stays.mixed || layer.refused == side * high )
		return false;

	gpu::buffer_desc desc;

	gpu::buffer_destroy ( drawer.on, layer.data );
	desc.size = static_cast < int64_t > ( side ) * ( high * 2 + 1 ) * 4;
	desc.uses = GPU_BUFFER_COPY_SOURCE | GPU_BUFFER_COPY_TARGET;
	desc.name = "still shadows";
	layer.data = gpu::buffer_make ( drawer.on, desc );
	layer.side = layer.data.value ? side : 0;
	layer.high = high;
	layer.refused = layer.data.value ? 0 : side * high;

	return layer.side != 0;

}

bool graphics::stays_copy ( gpu::commands list, const shadow_tile& tile, bool back ) {

	gpu::texture_copy region;

	region.buffer_offset = ( static_cast < int64_t > ( tile.top ) * tile.layer->side + tile.left ) * 4;
	region.row_pixels = tile.layer->side;
	region.x = tile.left;
	region.y = tile.top;
	region.width = tile.size;
	region.height = tile.size;

	bool fine = back ? gpu::copy_to_texture ( list, tile.layer->data, tile.color, region ) : gpu::copy_to_buffer ( list, tile.color, tile.layer->data, region );

	region.buffer_offset += static_cast < int64_t > ( tile.layer->side ) * tile.layer->high * 4;
	region.part = gpu::texture_part::DEPTH;

	return fine && ( back ? gpu::copy_to_texture ( list, tile.layer->data, tile.depth, region ) : gpu::copy_to_buffer ( list, tile.depth, tile.layer->data, region ) );

}

bool graphics::stays_wanted ( const shadow_tile& tile, const shadow_kept& held ) {

	return tile.layer && ( held.still == tile.still || ( tile.movers > 0 && held.still_asked == tile.still ) );

}