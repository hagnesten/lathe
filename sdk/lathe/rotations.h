#pragma once

#include "vectors.h"

namespace lathe {

	inline float vector2::angle ( ) const {

		return atan2 ( y, x );

	}

	inline float vector2::angle ( vector2 other ) const {

		return atan2 ( cross ( other ), dot ( other ) );

	}

	inline vector2 vector2::rotated ( float turn ) const {

		float sine = sin ( turn );
		float cosine = cos ( turn );

		return { x * cosine - y * sine, x * sine + y * cosine };

	}

	inline float vector3::angle ( vector3 other ) const {

		return atan2 ( cross ( other ).length ( ), dot ( other ) );

	}

	inline quaternion quaternion_around ( vector3 axis, float turn ) {

		vector3 along = axis.normalized ( ) * sin ( turn * 0.5f );

		return along == vector3 ( ) ? quaternion ( ) : quaternion { along.x, along.y, along.z, cos ( turn * 0.5f ) };

	}

	inline quaternion quaternion_between ( vector3 from, vector3 to ) {

		vector3 a = from.normalized ( );
		vector3 b = to.normalized ( );

		if ( a == vector3 ( ) || b == vector3 ( ) )
			return { };

		float level = a.dot ( b );

		if ( level < -0.999999f ) {

			vector3 side = a.cross ( abs ( a.x ) < 0.9f ? vector3 { 1.0f, 0.0f, 0.0f } : vector3 { 0.0f, 1.0f, 0.0f } ).normalized ( );

			return { side.x, side.y, side.z, 0.0f };

		}

		vector3 axis = a.cross ( b );

		return quaternion { axis.x, axis.y, axis.z, 1.0f + level }.normalized ( );

	}

	inline quaternion quaternion_facing ( vector3 forward, vector3 up = { 0.0f, 1.0f, 0.0f } ) {

		vector3 ahead = forward.normalized ( );

		if ( ahead == vector3 ( ) )
			return { };

		vector3 side = ahead.cross ( up );

		if ( side.length_squared ( ) < 0.000001f * up.length_squared ( ) || up == vector3 ( ) )
			side = ahead.cross ( abs ( ahead.x ) < 0.9f ? vector3 { 1.0f, 0.0f, 0.0f } : vector3 { 0.0f, 0.0f, 1.0f } );

		side = side.normalized ( );

		vector3 above = side.cross ( ahead );
		quaternion first = quaternion_between ( { 0.0f, 0.0f, -1.0f }, ahead );
		vector3 reached = first.up ( );
		float roll = atan2 ( reached.cross ( above ).dot ( ahead ), reached.dot ( above ) );

		return ( quaternion_around ( ahead, roll ) * first ).normalized ( );

	}

	inline float quaternion::angle ( quaternion other ) const {

		quaternion way = conjugate ( ) * other;

		return 2.0f * atan2 ( vector3 { way.x, way.y, way.z }.length ( ), abs ( way.w ) );

	}

	inline quaternion quaternion::slerp ( quaternion to, float amount ) const {

		float level = dot ( to );

		if ( level < 0.0f ) {

			to = { -to.x, -to.y, -to.z, -to.w };
			level = -level;

		}

		float first = 1.0f - amount;
		float second = amount;

		if ( level < 0.9995f ) {

			float height = sqrt ( 1.0f - level * level );
			float whole = atan2 ( height, level );

			first = sin ( first * whole ) / height;
			second = sin ( second * whole ) / height;

		}

		return quaternion { x * first + to.x * second, y * first + to.y * second, z * first + to.z * second, w * first + to.w * second }.normalized ( );

	}

	inline quaternion quaternion::toward ( quaternion to, float step ) const {

		float whole = angle ( to );

		return whole <= step || whole == 0.0f ? to : slerp ( to, step / whole );

	}

}