#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/dynamics/space/space.h"
#include "physics/dynamics/zones/zones.h"
#include "physics/liquid/flowing/flowing.h"
#include "physics/soft/forms/forms.h"
#include "physics/soft/folding/folding.h"
#include "physics/soft/softness/softness.h"

#define MINGLING_ROOM 2.0f
#define MINGLING_LIGHTEST FRAMES_HUGE
#define MINGLING_LIGHTEST_HELD 4.0f
#define MINGLING_HOLDS 12
#define MINGLING_BACK 0.1f

namespace physics {

	struct soft_mate {

		const soft_form* form = nullptr;
		const soft_rule* rule = nullptr;
		const stock::list < soft_pin >* pins = nullptr;
		soft_state* state = nullptr;
		soft_run* run = nullptr;
		const flow_rule* flow = nullptr;
		flow_run* flowing = nullptr;
		bounds box;

	};

	struct mingle_skin {

		stock::list < soft_spot > spots;
		stock::list < soft_face > faces;
		stock::list < int32_t > sides;
		int32_t first = 0;
		soft_state touches;

	};

	struct mingle_edge {

		int32_t ends [ 2 ] = { };
		int32_t side = 0;

	};

	struct mingle_hold {

		int32_t point = 0;
		float share = 0.0f;

	};

	struct mingle_grip {

		mingle_hold holds [ MINGLING_HOLDS ];
		int32_t count = 0;

	};

	struct mingle_near {

		float far = FRAMES_HUGE;
		int32_t which = -1;
		bool behind = false;

	};

	struct mingle_meeting {

		int32_t one = 0;
		int32_t other = 0;
		stock::vector3 shift;
		float thickness = 0.0f;
		float friction = 0.0f;
		float reach = 0.0f;
		float push_most = 0.0f;
		stock::list < fold_spot > spots;

	};

	bool mingling_meets ( const space_settings& settings, const soft_mate& a, const soft_mate& b );

	float mingling_lightest ( const soft_mate& of );

	float mingling_room ( const soft_mate& of );

	void mingling_solve ( const space& in, const stock::list < zone >& zones, const stock::list < soft_mate >& mates, float step, jobs::pool* workers );

	void mingling_wrap ( const soft_mate& of, mingle_skin& out );

	void mingling_join ( mingle_skin& of );

	stock::vector3 mingling_way ( const mingle_skin& of, int32_t face, const fold_near& near, auto&& at ) {

		auto across = [ & ] ( int32_t which ) {

			const int32_t* corners = of.faces [ which ].points;
			stock::vector3 a = at ( corners [ 0 ] );

			return stock::normalize ( stock::cross ( at ( corners [ 1 ] ) - a, at ( corners [ 2 ] ) - a ) );

		};

		stock::vector3 way = across ( face );

		for ( int32_t c = 0; c < 3; c++ ) {

			if ( near.shares [ ( c + 2 ) % 3 ] > 0.0f )
				continue;

			if ( of.sides.empty ( ) || of.sides [ face * 3 + c ] < 0 )
				return { };

			way = way + across ( of.sides [ face * 3 + c ] );

		}

		return way;

	}

	float mingling_farthest ( const bounds& of, stock::vector3 from );

	void mingling_gather ( const soft_mate& one, const mingle_skin& points, const soft_mate& other, const mingle_skin& faces, float step, mingle_meeting& out );

	void mingling_part ( const stock::list < soft_mate >& mates, const stock::list < mingle_skin >& skins, const mingle_meeting& meeting );

	stock::vector3 mingling_at ( const soft_spot& of, const stock::list < soft_point >& points );

	void mingling_return ( const stock::list < soft_mate >& mates, const stock::list < mingle_skin >& skins, const mingle_meeting& meeting );

	void mingling_grip ( const soft_spot& of, float share, mingle_grip& out );

	float mingling_light ( const mingle_grip& of, const stock::list < soft_point >& points );

	void mingling_push ( const mingle_grip& of, stock::vector3 change, stock::list < soft_point >& points );

}