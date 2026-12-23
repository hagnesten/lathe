#include "play/trailing/trailing.h"
#include "play/characters/characters.h"
#include "play/drawing/drawing.h"
#include "play/framing/framing.h"
#include "gpu/formats/formats.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/links/smoothing/smoothing.h"
#include "world/queries/queries.h"
#include "world/store/store.h"

void play::trailing_step ( const lathe::trail_3d& of, const stock::vector3d& place, double now, stock::list < trail_point >& points ) {

	double oldest = now - static_cast < double > ( stock::max ( of.seconds, 0.0f ) );
	int32_t gone = 0;

	while ( gone < points.count ( ) && points [ gone ].laid <= oldest && ( gone + 1 == points.count ( ) || points [ gone + 1 ].laid <= oldest ) )
		gone++;

	gone = stock::max ( gone, points.count ( ) + 1 - TRAILING_POINTS_MOST );

	for ( int32_t i = gone; i < points.count ( ); i++ )
		points [ i - gone ] = points [ i ];

	points.resize ( points.count ( ) - gone );

	bool laying = !points.empty ( ) && !points.back ( ).ends;

	if ( !of.on && !laying )
		return;

	double moved = laying ? stock::length ( place - points.back ( ).place ) : 0.0;
	bool jumped = moved > TRAILING_JUMP;

	if ( jumped )
		points.back ( ).ends = 1;

	if ( laying && of.on && !jumped && moved < static_cast < double > ( stock::max ( of.step, 0.01f ) ) )
		return;

	trail_point made;

	made.place = place;
	made.laid = now;
	made.starts = laying && !jumped ? 0 : 1;
	made.ends = of.on ? 0 : 1;
	points.push ( made );

}

void play::trailing_tick ( world::world& in ) {

	double now = drawing_seconds ( in, 0.0 );
	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( in, in.types.trail_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::trail_3d trail;
			stock::list < trail_point > points;
			stock::list < uint8_t > bytes;

			world::cells_read ( in, one, in.types.trail_3d, trail );
			trailing_read ( in, trail, points );
			trailing_step ( trail, world::transforms_world ( in, one ).position, now, points );
			bytes.resize ( points.count ( ) * static_cast < int32_t > ( sizeof ( trail_point ) ) );
			stock::bytes_copy ( bytes.data ( ), points.data ( ), bytes.count ( ) );
			characters_buffer_set ( in, one, in.types.trail_3d, __builtin_offsetof ( lathe::trail_3d, state ), bytes );

		}

	}

}

void play::trailing_read ( const world::world& in, const lathe::trail_3d& of, stock::list < trail_point >& out ) {

	world::store_handle handle = world::cells_handle ( of.state );
	int32_t size = world::store_size ( in.data, handle );

	out.clear ( );

	if ( size <= 0 || size % static_cast < int32_t > ( sizeof ( trail_point ) ) != 0 )
		return;

	out.resize ( size / static_cast < int32_t > ( sizeof ( trail_point ) ) );
	stock::bytes_copy ( out.data ( ), world::store_bytes ( in.data, handle ), size );

}

void play::trailing_edge ( const lathe::trail_3d& of, const stock::vector3& at, const stock::vector3& way, float age, graphics::ribbon_point ( &out ) [ 2 ] ) {

	stock::vector3 across = stock::cross ( way, at );
	float long_ago = stock::saturate ( age );
	float reach = stock::length ( across );
	float half = stock::max ( stock::lerp ( of.width, of.end_width, long_ago ), 0.0f ) * 0.5f;

	across = reach > 1.0e-6f ? across * ( half / reach ) : stock::vector3 ( );

	const float* start = &of.color.x;
	const float* end = &of.end_color.x;

	for ( int32_t side = 0; side < 2; side++ ) {

		stock::vector3 place = side == 0 ? at - across : at + across;

		stock::bytes_copy ( out [ side ].place, &place, 12 );
		out [ side ].uv [ 0 ] = long_ago;
		out [ side ].uv [ 1 ] = static_cast < float > ( side );

		for ( int32_t c = 0; c < 4; c++ )
			out [ side ].color [ c ] = stock::lerp ( start [ c ], end [ c ], long_ago );

	}

}

bool play::trailing_draw ( const lathe::trail_3d& of, stock::list < trail_point >& points, double now, const stock::vector3d& origin, stock::list < graphics::ribbon_point >& ribbons, graphics::mesh_item& out ) {

	float seconds = stock::max ( of.seconds, 0.001f );
	stock::vector3 low = { 1.0e9f, 1.0e9f, 1.0e9f };
	stock::vector3 high = low * -1.0f;
	graphics::ribbon_point edges [ 2 ] [ 2 ];

	out.ribbon_first = ribbons.count ( );

	for ( int32_t i = 0; i + 1 < points.count ( ); i++ ) {

		double part = stock::clamp ( ( now - static_cast < double > ( seconds ) - points [ i ].laid ) / stock::max ( points [ i + 1 ].laid - points [ i ].laid, 0.000001 ), 0.0, 1.0 );

		if ( part > 0.0 ) {

			points [ i ].place = points [ i ].place + ( points [ i + 1 ].place - points [ i ].place ) * part;
			points [ i ].laid += ( points [ i + 1 ].laid - points [ i ].laid ) * part;

		}

	}

	for ( int32_t i = 0; i < points.count ( ); i++ ) {

		const trail_point& before = points [ i > 0 && !points [ i ].starts ? i - 1 : i ];
		const trail_point& after = points [ i + 1 < points.count ( ) && !points [ i + 1 ].starts ? i + 1 : i ];
		stock::vector3d at = points [ i ].place - origin;
		stock::vector3d way = after.place - before.place;

		trailing_edge ( of, { static_cast < float > ( at.x ), static_cast < float > ( at.y ), static_cast < float > ( at.z ) }, { static_cast < float > ( way.x ), static_cast < float > ( way.y ), static_cast < float > ( way.z ) }, static_cast < float > ( now - points [ i ].laid ) / seconds, edges [ 1 ] );

		if ( i > 0 && !points [ i ].starts )
			graphics::ribbons_across ( ribbons, edges [ 0 ], edges [ 1 ] );

		for ( int32_t side = 0; side < 2; side++ ) {

			stock::vector3 place = { edges [ 1 ] [ side ].place [ 0 ], edges [ 1 ] [ side ].place [ 1 ], edges [ 1 ] [ side ].place [ 2 ] };

			low = stock::min ( low, place );
			high = stock::max ( high, place );
			edges [ 0 ] [ side ] = edges [ 1 ] [ side ];

		}

	}

	out.ribbon_count = ribbons.count ( ) - out.ribbon_first;
	out.blend = of.add ? MESH_BLEND_ADD : MESH_BLEND_ALPHA;
	out.casts = false;

	stock::vector3 middle = ( low + high ) * 0.5f;
	stock::vector3 size = high - low;

	out.model [ 0 ] = size.x;
	out.model [ 5 ] = size.y;
	out.model [ 10 ] = size.z;
	stock::bytes_copy ( out.model + 12, &middle, 12 );

	return out.ribbon_count > 0;

}

void play::trailing_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::ribbon_point >& ribbons, stock::list < graphics::mesh_item >& out ) {

	lathe::tick clock;
	world::query_walk walk;
	world::query_chunk chunk;
	double now = drawing_seconds ( in, 0.0 );

	if ( in.smooth && world::cells_resource ( in, in.types.tick, clock ) )
		now -= clock.step * ( 1.0 - static_cast < double > ( stock::saturate ( in.smooth->blend ) ) );

	while ( world::query_each ( in, in.types.trail_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			lathe::trail_3d trail;
			stock::list < trail_point > points;
			graphics::mesh_item item;

			world::cells_read ( in, one, in.types.trail_3d, trail );
			trailing_read ( in, trail, points );

			while ( !points.empty ( ) && points.back ( ).laid > now )
				points.pop ( );

			if ( points.empty ( ) || !framing_shown ( in, one, sees ) )
				continue;

			if ( !points.back ( ).ends ) {

				trail_point head;

				head.place = drawing_place ( in, one ).position;
				head.laid = now;

				if ( stock::length ( head.place - points.back ( ).place ) <= TRAILING_JUMP )
					points.push ( head );

			}

			float* colors [ 2 ] = { &trail.color.x, &trail.end_color.x };

			for ( float* color : colors ) {

				gpu::format_srgb_light ( color, color );

				for ( int32_t c = 0; c < 3; c++ )
					color [ c ] *= stock::max ( trail.bright, 0.0f );

			}

			item.picture = stock::name ( world::cells_text ( in, trail.picture ) );
			item.order = drawing_order ( in, one );

			if ( trailing_draw ( trail, points, now, origin, ribbons, item ) )
				out.push ( stock::move ( item ) );

		}

	}

}