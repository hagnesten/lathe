#include "play/watering/watering.h"
#include "gpu/formats/formats.h"
#include "play/drawing/drawing.h"
#include "play/framing/framing.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"

bool play::watering_covers ( const lathe::water_3d& of, const stock::vector3d& place, double x, double z ) {

	if ( !( of.size.x > 0.0f && of.size.y > 0.0f ) )
		return true;

	return stock::abs ( x - place.x ) <= static_cast < double > ( of.size.x ) * 0.5 && stock::abs ( z - place.z ) <= static_cast < double > ( of.size.y ) * 0.5;

}

double play::watering_rest ( double value, double size ) {

	return value - stock::floor ( value / size ) * size;

}

void play::watering_fog ( const lathe::water_3d& of, graphics::mesh_light& light ) {

	float tint [ 4 ];

	gpu::format_srgb_light ( &of.color.x, tint );
	graphics::fog_state& out = light.fog;
	float lit = light.sky_intensity * WATERING_SKY + stock::max ( light.sun_color [ 0 ], stock::max ( light.sun_color [ 1 ], light.sun_color [ 2 ] ) ) * WATERING_SUN;

	out = graphics::fog_state ( );

	for ( int32_t c = 0; c < 3; c++ )
		out.color [ c ] = tint [ c ] * lit;

	out.density = WATERING_DIM / stock::clamp ( of.clear, 0.05f, 1000.0f );
	out.most = 1.0f;

}

void play::watering_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, uint64_t game, graphics::scene_view& out ) {

	world::query_walk walk;
	world::query_chunk chunk;
	double seconds = drawing_seconds ( in, 0.0 );

	while ( in.types.water_3d >= 0 && world::query_each ( in, in.types.water_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			uint64_t key = stock::hash_bytes ( &game, sizeof ( game ), world::scene_key ( in, one ) );
			graphics::water_item water;
			graphics::mesh_item item;

			if ( !framing_shown ( in, one, sees ) || !world::cells_read ( in, one, in.types.water_3d, water.settings ) )
				continue;

			stock::vector3d place = drawing_place ( in, one ).position;
			stock::vector3d from = { stock::floor ( origin.x / WATERING_SNAP ) * WATERING_SNAP, place.y, stock::floor ( origin.z / WATERING_SNAP ) * WATERING_SNAP };
			lathe::water_spot top = lathe::water_at ( lathe::water_make ( water.settings ), origin.x, origin.z, seconds );
			bool under = watering_covers ( water.settings, place, origin.x, origin.z ) && origin.y < place.y + static_cast < double > ( top.moved.y );

			water.look = stock::name ( stock::writer ( ).add ( WATERS_LOOK ).hex ( key, 16 ).take ( ) );
			water.place [ 0 ] = static_cast < float > ( place.x );
			water.place [ 1 ] = static_cast < float > ( place.z );
			item.file = stock::name ( WATERS_GRID );
			item.material = water.look;
			item.metal = 1.0f;
			item.rough = 1.0f;
			item.casts = false;
			item.model [ 12 ] = static_cast < float > ( from.x - origin.x );
			item.model [ 13 ] = static_cast < float > ( from.y - origin.y );
			item.model [ 14 ] = static_cast < float > ( from.z - origin.z );
			item.own [ 0 ] = static_cast < float > ( watering_rest ( from.x, LATHE_WATER_TILE ) );
			item.own [ 1 ] = static_cast < float > ( watering_rest ( from.z, LATHE_WATER_TILE ) );
			item.own [ 2 ] = static_cast < float > ( watering_rest ( seconds, LATHE_WATER_TURNS ) );
			item.own [ 3 ] = under ? 1.0f : 0.0f;

			if ( under )
				watering_fog ( water.settings, out.light );

			out.waters.push ( water );
			out.items.push ( stock::move ( item ) );

		}

	}

}