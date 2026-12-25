#pragma once

#include "basics.h"
#include "assets.h"
#include "graphics.h"
#include "physics.h"
#include "registry.h"
#include "engine.h"
#include "math.h"
#include "links.h"

namespace lathe {

	struct rays {

		context* at = nullptr;

		bool cast_2d ( vector2 from, vector2 direction, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what;

			what.flat = true;
			what.from = { from.x, from.y, 0.0f };
			what.direction = { direction.x, direction.y, 0.0f };
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, &out, 1 ) > 0;

		}

		bool cast_3d ( vector3 from, vector3 direction, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			return cast_3d_seen_by ( entity ( ), from, direction, distance, out, layers, ignore );

		}

		bool cast_3d_seen_by ( entity seer, vector3 from, vector3 direction, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ), float moment = 0.0f ) const {

			probe what;

			what.from = from;
			what.direction = direction;
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;
			what.seer = seer;
			what.moment = moment;

			return find ( what, &out, 1 ) > 0;

		}

		int32_t find ( const probe& what, hit* hits, int32_t most ) const {

			return at->calls->probe_find ? at->calls->probe_find ( at, &what, hits, nullptr, most ) : 0;

		}

		int32_t through ( const probe& what, passage* passages, int32_t most ) const {

			return at->calls->probe_find ? at->calls->probe_find ( at, &what, nullptr, passages, most ) : 0;

		}

		void many ( const probe* list, int32_t count, hit* hits ) const {

			if ( at->calls->probe_many )
				at->calls->probe_many ( at, list, count, hits );

		}

		bool sweep_3d ( const collider_3d& shape, vector3 from, quaternion turn, vector3 direction, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what;

			what.kind = PROBE_SWEEP;
			what.shape = shape;
			what.from = from;
			what.turn = turn;
			what.direction = direction;
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, &out, 1 ) > 0;

		}

		bool sweep_2d ( const collider_2d& shape, vector2 from, float angle, vector2 direction, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what = probe_flat ( shape, from, angle );

			what.kind = PROBE_SWEEP;
			what.direction = { direction.x, direction.y, 0.0f };
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, &out, 1 ) > 0;

		}

		int32_t touching_3d ( const collider_3d& shape, vector3 from, quaternion turn, hit* hits, int32_t most, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what;

			what.kind = PROBE_TOUCHING;
			what.shape = shape;
			what.from = from;
			what.turn = turn;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, hits, most );

		}

		int32_t touching_2d ( const collider_2d& shape, vector2 from, float angle, hit* hits, int32_t most, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what = probe_flat ( shape, from, angle );

			what.kind = PROBE_TOUCHING;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, hits, most );

		}

		bool nearest_3d ( vector3 from, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what;

			what.kind = PROBE_NEAREST;
			what.from = from;
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, &out, 1 ) > 0;

		}

		bool nearest_2d ( vector2 from, float distance, hit& out, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what;

			what.kind = PROBE_NEAREST;
			what.flat = true;
			what.from = { from.x, from.y, 0.0f };
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;

			return find ( what, &out, 1 ) > 0;

		}

		bool water_3d ( vector3 from, float above, hit& out, uint32_t layers = 0xFFFFFFFFu ) const {

			probe what;

			what.kind = PROBE_WATER;
			what.from = from;
			what.distance = above;
			what.layers = layers;

			return find ( what, &out, 1 ) > 0;

		}

		bool water_2d ( vector2 from, float above, hit& out, uint32_t layers = 0xFFFFFFFFu ) const {

			probe what;

			what.kind = PROBE_WATER;
			what.flat = true;
			what.from = { from.x, from.y, 0.0f };
			what.distance = above;
			what.layers = layers;

			return find ( what, &out, 1 ) > 0;

		}

		int32_t through_3d ( vector3 from, vector3 direction, float distance, passage* passages, int32_t most, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ), entity seer = entity ( ), float moment = 0.0f ) const {

			probe what;

			what.kind = PROBE_THROUGH;
			what.from = from;
			what.direction = direction;
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;
			what.seer = seer;
			what.moment = moment;

			return through ( what, passages, most );

		}

		int32_t through_2d ( vector2 from, vector2 direction, float distance, passage* passages, int32_t most, uint32_t layers = 0xFFFFFFFFu, entity ignore = entity ( ) ) const {

			probe what;

			what.kind = PROBE_THROUGH;
			what.flat = true;
			what.from = { from.x, from.y, 0.0f };
			what.direction = { direction.x, direction.y, 0.0f };
			what.distance = distance;
			what.layers = layers;
			what.ignore = ignore;

			return through ( what, passages, most );

		}

		bool cast_parts ( vector3 from, vector3 direction, float distance, part_hit& out, entity ignore = entity ( ) ) const {

			part_ray made;

			made.ignore = ignore;
			made.from = from;
			made.direction = direction;
			made.distance = distance;

			return at->calls->ray_cast_parts && at->calls->ray_cast_parts ( at, &made, &out );

		}

		bool cast_parts_seen_by ( entity seer, vector3 from, vector3 direction, float distance, part_hit& out, float moment = 0.0f ) const {

			part_ray made;

			made.seer = seer;
			made.ignore = seer;
			made.from = from;
			made.direction = direction;
			made.distance = distance;
			made.moment = moment;
			made.seen = true;

			return at->calls->ray_cast_parts && at->calls->ray_cast_parts ( at, &made, &out );

		}

	};

	struct random_stream {

		uint64_t state = 0;
		uint64_t increment = 1;

		uint32_t next ( ) {

			uint64_t old = state;

			state = old * 6364136223846793005ull + increment;

			uint32_t shifted = static_cast < uint32_t > ( ( ( old >> 18 ) ^ old ) >> 27 );
			uint32_t turn = static_cast < uint32_t > ( old >> 59 );

			return ( shifted >> turn ) | ( shifted << ( ( 32u - turn ) & 31u ) );

		}

		uint32_t below ( uint32_t bound ) {

			if ( bound <= 1 )
				return 0;

			uint64_t wide = static_cast < uint64_t > ( next ( ) ) * bound;
			uint32_t floor = ( 0u - bound ) % bound;

			while ( static_cast < uint32_t > ( wide ) < floor )
				wide = static_cast < uint64_t > ( next ( ) ) * bound;

			return static_cast < uint32_t > ( wide >> 32 );

		}

		int32_t range ( int32_t least, int32_t most ) {

			if ( most <= least )
				return least;

			uint32_t span = static_cast < uint32_t > ( static_cast < int64_t > ( most ) - least + 1 );

			return span == 0 ? static_cast < int32_t > ( next ( ) ) : static_cast < int32_t > ( static_cast < int64_t > ( least ) + below ( span ) );

		}

		float unit ( ) {

			return static_cast < float > ( next ( ) >> 8 ) * ( 1.0f / 16777216.0f );

		}

		float between ( float least, float most ) {

			return least + ( most - least ) * unit ( );

		}

		bool chance ( float odds ) {

			return unit ( ) < odds;

		}

		vector2 in_circle ( float radius ) {

			vector2 at;

			do {

				at.x = between ( -1.0f, 1.0f );
				at.y = between ( -1.0f, 1.0f );

			} while ( at.x * at.x + at.y * at.y > 1.0f );

			at.x *= radius;
			at.y *= radius;

			return at;

		}

	};

	struct tiles {

		context* at = nullptr;

		uint32_t tile_at ( entity map, int32_t x, int32_t y ) const {

			return at->calls->tile_at ? at->calls->tile_at ( at, &map, x, y ) : 0u;

		}

		bool cell_of ( entity map, vector2 point, int32_t& x, int32_t& y ) const {

			const float from [ 2 ] = { point.x, point.y };
			int32_t cell [ 2 ] = { 0, 0 };

			if ( !at->calls->tile_cell || !at->calls->tile_cell ( at, &map, from, cell ) )
				return false;

			x = cell [ 0 ];
			y = cell [ 1 ];

			return true;

		}

		bool middle_of ( entity map, int32_t x, int32_t y, vector2& out ) const {

			float point [ 2 ] = { 0.0f, 0.0f };

			if ( !at->calls->tile_middle || !at->calls->tile_middle ( at, &map, x, y, point ) )
				return false;

			out = { point [ 0 ], point [ 1 ] };

			return true;

		}

	};

}