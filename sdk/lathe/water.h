#pragma once

#include "basics.h"
#include "placement.h"
#include "graphics.h"

#define LATHE_WATER_WAVES 24
#define LATHE_WATER_TILE 4096.0
#define LATHE_WATER_TURNS 4096.0

namespace lathe {

	struct water_wave {

		float across = 0.0f;
		float along = 0.0f;
		float rises = 0.0f;
		float turns = 0.0f;

	};

	struct water_waves {

		water_wave rows [ LATHE_WATER_WAVES ];
		float sharp = 0.0f;

	};

	struct water_spot {

		vector3 moved;
		vector3 facing = { 0.0f, 1.0f, 0.0f };

	};

	inline double water_wrap ( double turns ) {

		double whole = static_cast < double > ( static_cast < int64_t > ( turns ) );

		return turns - whole - ( turns < whole ? -1.0 : 0.0 );

	}

	inline float water_sine ( double turns ) {

		float at = static_cast < float > ( water_wrap ( turns ) );
		float side = at > 0.5f ? -1.0f : 1.0f;

		at = at > 0.5f ? at - 0.5f : at;
		at = ( at > 0.25f ? 0.5f - at : at ) * 6.2831853f;

		float square = at * at;

		return side * at * ( 1.0f - square * ( 0.16666667f - square * ( 0.0083333310f - square * ( 0.00019840874f - square * 0.0000027525562f ) ) ) );

	}

	inline float water_chance ( uint32_t seed, uint32_t step ) {

		uint32_t mixed = ( seed * 747796405u + step * 2891336453u ) ^ 277803737u;

		mixed = ( mixed ^ ( mixed >> 15 ) ) * 2246822519u;
		mixed = ( mixed ^ ( mixed >> 13 ) ) * 3266489917u;

		return static_cast < float > ( ( mixed ^ ( mixed >> 16 ) ) >> 8 ) / 16777216.0f;

	}

	inline float water_whole ( float value ) {

		return static_cast < float > ( static_cast < int32_t > ( value < 0.0f ? value - 0.5f : value + 0.5f ) );

	}

	inline water_waves water_make ( const water_3d& from ) {

		water_waves out;
		float length = from.length > 0.5f ? ( from.length < 600.0f ? from.length : 600.0f ) : 0.5f;
		float height = from.height > 0.0f ? ( from.height < 60.0f ? from.height : 60.0f ) : 0.0f;
		float speed = from.speed > 0.0f ? ( from.speed < 4.0f ? from.speed : 4.0f ) : 0.0f;
		float spread = from.spread > 0.0f ? ( from.spread < 1.0f ? from.spread : 1.0f ) : 0.0f;
		float steep = from.steep > 0.0f ? ( from.steep < 1.0f ? from.steep : 1.0f ) : 0.0f;
		float square = 0.0f;
		float folds = 0.0f;
		float wide = length * 1.5f;

		for ( uint32_t i = 0; i < LATHE_WATER_WAVES; i++ ) {

			water_wave& one = out.rows [ i ];
			float stray = water_chance ( from.seed, i * 3 ) + water_chance ( from.seed, i * 3 + 1 ) - 1.0f;
			double way = static_cast < double > ( from.direction ) / 360.0 + static_cast < double > ( stray * spread * 0.5f );
			float long_one = wide * ( 0.92f + 0.16f * water_chance ( from.seed, i * 3 + 2 ) );
			float many = static_cast < float > ( LATHE_WATER_TILE ) / long_one;

			one.across = water_whole ( many * water_sine ( way + 0.25 ) );
			one.along = water_whole ( many * water_sine ( way ) );

			if ( one.across == 0.0f && one.along == 0.0f )
				one.across = 1.0f;

			float steps = __builtin_sqrtf ( one.across * one.across + one.along * one.along );
			float real = static_cast < float > ( LATHE_WATER_TILE ) / steps;
			float share = real / length;

			one.rises = real * __builtin_sqrtf ( share ) / ( 1.0f + share * share * share );
			one.turns = water_whole ( static_cast < float > ( LATHE_WATER_TURNS ) * __builtin_sqrtf ( 1.5613f / real ) * speed );
			square += one.rises * one.rises;
			wide *= 0.842f;

		}

		float scale = height * 0.35355339f / __builtin_sqrtf ( square );

		for ( water_wave& one : out.rows ) {

			one.rises *= scale;
			folds += one.rises * __builtin_sqrtf ( one.across * one.across + one.along * one.along ) * 6.2831853f / static_cast < float > ( LATHE_WATER_TILE );

		}

		out.sharp = folds > steep ? steep / folds : 1.0f;
		out.sharp = steep > 0.0f ? out.sharp : 0.0f;

		return out;

	}

	inline water_spot water_shift ( const water_waves& of, double x, double z, double seconds ) {

		water_spot out;
		float over = 0.0f;
		float down = 0.0f;
		float fold = 0.0f;

		for ( const water_wave& one : of.rows ) {

			double turns = ( x * static_cast < double > ( one.across ) + z * static_cast < double > ( one.along ) ) / LATHE_WATER_TILE - seconds * static_cast < double > ( one.turns ) / LATHE_WATER_TURNS;
			float steps = __builtin_sqrtf ( one.across * one.across + one.along * one.along );
			float slope = one.rises * 6.2831853f / static_cast < float > ( LATHE_WATER_TILE );
			float sine = water_sine ( turns );
			float cosine = water_sine ( turns + 0.25 );

			out.moved.x -= one.across / steps * of.sharp * one.rises * sine;
			out.moved.y += one.rises * cosine;
			out.moved.z -= one.along / steps * of.sharp * one.rises * sine;
			over += one.across * slope * sine;
			down += one.along * slope * sine;
			fold += steps * of.sharp * slope * cosine;

		}

		float up = 1.0f - fold;
		float size = __builtin_sqrtf ( over * over + down * down + up * up );

		if ( size > 0.0f )
			out.facing = { over / size, up / size, down / size };

		return out;

	}

	inline water_spot water_at ( const water_waves& of, double x, double z, double seconds ) {

		water_spot out;
		double from_x = x;
		double from_z = z;

		for ( int32_t i = 0; i < 4; i++ ) {

			out = water_shift ( of, from_x, from_z, seconds );
			from_x = x - static_cast < double > ( out.moved.x );
			from_z = z - static_cast < double > ( out.moved.z );

		}

		return out;

	}

	inline float water_height ( const water_3d& of, double x, double z, double seconds ) {

		return water_at ( water_make ( of ), x, z, seconds ).moved.y;

	}

}