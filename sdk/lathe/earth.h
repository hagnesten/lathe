#pragma once

#include "basics.h"
#include "vectors.h"

#define LATHE_EARTH_RADIUS 6378137.0
#define LATHE_EARTH_SQUASH 0.0066943799901413165
#define LATHE_EARTH_DEGREE 0.017453292519943295

namespace lathe {

	struct earth_spot {

		double latitude = 0.0;
		double longitude = 0.0;
		double height = 0.0;

	};

	struct earth_place {

		double latitude = 0.0;
		double longitude = 0.0;
		double height = 0.0;
		float north = 0.0f;
		bool spare [ 4 ] = { };

	};

	struct earth_turn {

		double sine = 0.0;
		double cosine = 1.0;

	};

	struct earth_axes {

		vector3d middle;
		vector3d east;
		vector3d north;
		vector3d up;

	};

	inline earth_turn earth_turn_of ( double degrees ) {

		double turns = degrees / 90.0;
		int64_t quarter = static_cast < int64_t > ( turns < 0.0 ? turns - 0.5 : turns + 0.5 );
		double x = ( degrees - static_cast < double > ( quarter ) * 90.0 ) * LATHE_EARTH_DEGREE;
		double square = x * x;
		double sine = x;
		double cosine = 1.0;
		double odd = x;
		double even = 1.0;

		for ( int32_t i = 1; i < 10; i++ ) {

			even *= -square / static_cast < double > ( ( 2 * i - 1 ) * ( 2 * i ) );
			odd *= -square / static_cast < double > ( ( 2 * i ) * ( 2 * i + 1 ) );
			cosine += even;
			sine += odd;

		}

		int64_t side = ( quarter % 4 + 4 ) % 4;

		return side == 0 ? earth_turn { sine, cosine } : side == 1 ? earth_turn { cosine, -sine } : side == 2 ? earth_turn { -sine, -cosine } : earth_turn { -cosine, sine };

	}

	inline double earth_angle ( double y, double x ) {

		double far = __builtin_sqrt ( x * x + y * y );

		if ( far <= 0.0 )
			return 0.0;

		double wide = x < 0.0 ? -x : x;
		double tall = y < 0.0 ? -y : y;
		double degrees = tall > wide ? 90.0 - 45.0 * wide / tall : 45.0 * tall / wide;

		degrees = x < 0.0 ? 180.0 - degrees : degrees;
		degrees = y < 0.0 ? -degrees : degrees;

		for ( int32_t i = 0; i < 3; i++ ) {

			earth_turn turn = earth_turn_of ( degrees );

			degrees += ( y * turn.cosine - x * turn.sine ) / far / LATHE_EARTH_DEGREE;

		}

		return degrees;

	}

	inline vector3d earth_middle ( const earth_spot& from ) {

		earth_turn up = earth_turn_of ( from.latitude );
		earth_turn around = earth_turn_of ( from.longitude );
		double round = LATHE_EARTH_RADIUS / __builtin_sqrt ( 1.0 - LATHE_EARTH_SQUASH * up.sine * up.sine );

		return { ( round + from.height ) * up.cosine * around.cosine, ( round + from.height ) * up.cosine * around.sine, ( round * ( 1.0 - LATHE_EARTH_SQUASH ) + from.height ) * up.sine };

	}

	inline earth_axes earth_axes_of ( const earth_place& from ) {

		earth_turn up = earth_turn_of ( from.latitude );
		earth_turn around = earth_turn_of ( from.longitude );
		earth_turn aside = earth_turn_of ( from.north );
		vector3d east = { -around.sine, around.cosine, 0.0 };
		vector3d north = { -up.sine * around.cosine, -up.sine * around.sine, up.cosine };
		earth_axes made;

		made.middle = earth_middle ( { from.latitude, from.longitude, from.height } );
		made.up = { up.cosine * around.cosine, up.cosine * around.sine, up.sine };
		made.east = east * aside.cosine - north * aside.sine;
		made.north = east * aside.sine + north * aside.cosine;

		return made;

	}

	inline vector3d earth_to_scene ( const earth_place& level, vector3d origin, const earth_spot& spot ) {

		earth_axes axes = earth_axes_of ( level );
		vector3d away = earth_middle ( spot ) - axes.middle;

		return { origin.x + away.dot ( axes.east ), origin.y + away.dot ( axes.up ), origin.z - away.dot ( axes.north ) };

	}

	inline earth_spot earth_from_scene ( const earth_place& level, vector3d origin, vector3d place ) {

		earth_axes axes = earth_axes_of ( level );
		vector3d away = place - origin;
		vector3d at = axes.middle + axes.east * away.x + axes.up * away.y - axes.north * away.z;
		double flat = __builtin_sqrt ( at.x * at.x + at.y * at.y );
		earth_spot made;

		made.longitude = earth_angle ( at.y, at.x );
		made.latitude = earth_angle ( at.z, flat * ( 1.0 - LATHE_EARTH_SQUASH ) );

		for ( int32_t i = 0; i < 5; i++ ) {

			double sine = earth_turn_of ( made.latitude ).sine;
			double round = LATHE_EARTH_RADIUS / __builtin_sqrt ( 1.0 - LATHE_EARTH_SQUASH * sine * sine );

			made.latitude = earth_angle ( at.z + LATHE_EARTH_SQUASH * round * sine, flat );

		}

		earth_turn up = earth_turn_of ( made.latitude );

		made.height = flat * up.cosine + at.z * up.sine - LATHE_EARTH_RADIUS * __builtin_sqrt ( 1.0 - LATHE_EARTH_SQUASH * up.sine * up.sine );

		return made;

	}

}