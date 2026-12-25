#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/wide/wide.h"
#include "physics/geometry/frames/frames.h"

#define FORMS_POINTS_MOST 65536
#define FORMS_STRAIGHT 0.7f

namespace physics {

	struct soft_point {

		stock::vector3 at;
		float light = 0.0f;

	};

	struct soft_link {

		int32_t points [ 2 ] = { };
		float rest = 0.0f;
		float give = 0.0f;
		float firm = 0.0f;
		float strong = 1.0f;

	};

	enum class soft_held : uint32_t {

		AS_SET = 0,
		HELD = 1,
		FREED = 2

	};

	struct soft_treat {

		float firm = 1.0f;
		float bend = 1.0f;
		float heavy = 1.0f;
		float strong = 1.0f;
		soft_held held = soft_held::AS_SET;

	};

	struct soft_fold {

		int32_t points [ 4 ] = { };
		float shares [ 4 ] = { };
		float rest = 0.0f;
		float give = 0.0f;

	};

	struct soft_cell {

		int32_t points [ 4 ] = { };
		stock::vector3 back [ 3 ];
		float volume = 0.0f;

	};

	struct soft_face {

		int32_t points [ 3 ] = { };

	};

	struct soft_spot {

		int32_t points [ 4 ] = { };
		float shares [ 4 ] = { 1.0f, 0.0f, 0.0f, 0.0f };

	};

	struct link_lanes {

		int32_t points [ 2 ] [ WIDE_LANES ] = { };
		stock::wide_float rest = { };
		stock::wide_float give = { };

	};

	struct link_chain {

		stock::list < int32_t > points;
		stock::list < int32_t > links;

	};

	struct chain_lanes {

		int32_t first = 0;
		int32_t count = 0;

	};

	struct fold_lanes {

		int32_t points [ 4 ] [ WIDE_LANES ] = { };
		stock::wide_float shares [ 4 ] = { };
		stock::wide_float rest = { };
		stock::wide_float give = { };

	};

	struct cell_lanes {

		int32_t points [ 4 ] [ WIDE_LANES ] = { };
		stock::wide_vector3 back [ 3 ];
		stock::wide_float shape_give = { };
		stock::wide_float volume_give = { };

	};

	struct soft_look {

		stock::list < soft_spot > spots;
		stock::list < int32_t > welds;
		stock::list < stock::vector2 > pictures;
		stock::list < int32_t > corners;

	};

	struct soft_lock {

		int32_t strands [ 3 ] = { };
		float shares [ 3 ] = { };
		stock::vector3 aside;

	};

	struct soft_hair {

		int32_t points = 0;
		float width = 0.0f;
		stock::vector3 ball;
		stock::list < float > holds;
		stock::list < fold_lanes > bends;
		stock::list < soft_lock > locks;

	};

	struct soft_form {

		stock::list < stock::vector3 > rest;
		stock::list < float > light;
		stock::list < soft_face > faces;
		stock::list < soft_link > links;
		stock::list < link_lanes > link_rows;
		stock::list < chain_lanes > chain_rows;
		stock::list < fold_lanes > fold_rows;
		stock::list < soft_cell > cells;
		stock::list < cell_lanes > cell_rows;
		stock::list < soft_spot > touches;
		stock::list < soft_treat > treats;
		bool anchored = false;
		soft_look look;
		soft_hair hair;

	};

	template < typename kind, typename lanes, int32_t corners >
	void forms_pack ( const stock::list < kind >& from, int32_t points, stock::list < lanes >& out, auto&& fill ) {

		stock::list < int32_t > left;
		stock::list < int32_t > later;
		stock::list < int32_t > used;

		out.clear ( );
		used.resize ( points );

		for ( int32_t& one : used )
			one = -1;

		for ( int32_t i = 0; i < from.count ( ); i++ )
			left.push ( i );

		for ( int32_t round = 0; !left.empty ( ); round++ ) {

			int32_t lane = WIDE_LANES;

			later.clear ( );

			for ( int32_t i : left ) {

				const kind& one = from [ i ];
				bool free = true;

				for ( int32_t point : one.points )
					free = free && used [ point ] != round;

				if ( !free ) {

					later.push ( i );

					continue;

				}

				if ( lane == WIDE_LANES ) {

					lanes& made = out.emplace ( );

					for ( int32_t c = 0; c < corners; c++ )
						for ( int32_t& point : made.points [ c ] )
							point = points;

					lane = 0;

				}

				for ( int32_t c = 0; c < corners; c++ ) {

					used [ one.points [ c ] ] = round;
					out.back ( ).points [ c ] [ lane ] = one.points [ c ];

				}

				fill ( one, lane++, out.back ( ) );

			}

			stock::swap ( left, later );

		}

	}

	void forms_chain ( const soft_form& of, stock::list < link_chain >& out );

	void forms_pack_links ( soft_form& of );

	void forms_pack_folds ( const stock::list < soft_fold >& folds, soft_form& of );

	stock::vector3 forms_spot ( const soft_spot& of, const stock::list < stock::vector3 >& points );

	float forms_treat ( const soft_form& of, const int32_t* points, int32_t count, float soft_treat::* which );

	inline stock::wide_float forms_take ( const soft_point* points, const int32_t* which, stock::wide_vector3& at ) {

		stock::wide_float light = stock::wide_load ( &points [ which [ 3 ] ].at.x );

		at.x = stock::wide_load ( &points [ which [ 0 ] ].at.x );
		at.y = stock::wide_load ( &points [ which [ 1 ] ].at.x );
		at.z = stock::wide_load ( &points [ which [ 2 ] ].at.x );
		stock::wide_turn ( at.x, at.y, at.z, light );

		return light;

	}

	inline void forms_give ( soft_point* points, const int32_t* which, stock::wide_vector3 at, stock::wide_float light ) {

		stock::wide_turn ( at.x, at.y, at.z, light );
		stock::wide_store ( &points [ which [ 0 ] ].at.x, at.x );
		stock::wide_store ( &points [ which [ 1 ] ].at.x, at.y );
		stock::wide_store ( &points [ which [ 2 ] ].at.x, at.z );
		stock::wide_store ( &points [ which [ 3 ] ].at.x, light );

	}

}