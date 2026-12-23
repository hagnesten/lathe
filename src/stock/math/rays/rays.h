#pragma once

#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"

#define RAYS_LEAF 4
#define RAYS_BINS 12
#define RAYS_DEEP 72
#define RAYS_EVEN_DEPTH 40
#define RAYS_FAR 1000000.0f

namespace stock {

	struct ray_triangle {

		int32_t corners [ 3 ] = { };
		int32_t surface = 0;

	};

	struct ray_box {

		vector3 low = { RAYS_FAR, RAYS_FAR, RAYS_FAR };
		vector3 high = { -RAYS_FAR, -RAYS_FAR, -RAYS_FAR };

		void hold ( vector3 point );

		void hold ( const ray_box& other );

		float area ( ) const;

	};

	struct ray_node {

		ray_box box;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct ray_part {

		int32_t node = 0;
		int32_t first = 0;
		int32_t count = 0;
		int32_t depth = 0;

	};

	struct ray_cut {

		int32_t axis = -1;
		int32_t bin = 0;
		float low = 0.0f;
		float wide = 0.0f;
		float cost = 0.0f;

	};

	struct ray_tree {

		list < ray_node > nodes;
		list < int32_t > order;

	};

	struct ray_hit {

		int32_t triangle = -1;
		float near = 0.0f;
		float away = RAYS_FAR;
		float u = 0.0f;
		float v = 0.0f;

	};

	float rays_axis ( vector3 of, int32_t axis );

	int32_t rays_bin ( const ray_cut& cut, vector3 middle );

	ray_cut rays_cut ( const list < ray_box >& boxes, const list < int32_t >& order, const ray_part& part );

	int32_t rays_split ( const list < ray_box >& boxes, list < int32_t >& order, const ray_part& part );

	void rays_build ( const list < vector3 >& points, const list < ray_triangle >& triangles, ray_tree& out );

	bool rays_box ( const ray_box& box, vector3 from, vector3 inverse, float reach, float& near );

	bool rays_touch ( const list < vector3 >& points, const ray_triangle& one, vector3 from, vector3 way, ray_hit& hit );

	template < typename body >
	void rays_walk ( const ray_tree& tree, vector3 from, vector3 way, const float& reach, body meet ) {

		const vector3 inverse = { 1.0f / way.x, 1.0f / way.y, 1.0f / way.z };
		int32_t waiting [ RAYS_DEEP ];
		float nears [ RAYS_DEEP ];
		int32_t count = 0;

		if ( tree.nodes.empty ( ) || !rays_box ( tree.nodes [ 0 ].box, from, inverse, reach, nears [ 0 ] ) )
			return;

		waiting [ count++ ] = 0;

		while ( count > 0 ) {

			const ray_node& node = tree.nodes [ waiting [ --count ] ];

			if ( nears [ count ] > reach )
				continue;

			if ( node.count > 0 ) {

				for ( int32_t i = 0; i < node.count; i++ )
					if ( meet ( tree.order [ node.first + i ] ) )
						return;

				continue;

			}

			float left = 0.0f;
			float right = 0.0f;
			bool in_left = rays_box ( tree.nodes [ node.first ].box, from, inverse, reach, left );
			bool in_right = rays_box ( tree.nodes [ node.first + 1 ].box, from, inverse, reach, right );
			int32_t nearer = left <= right ? 0 : 1;

			for ( int32_t side = 1; side >= 0; side-- ) {

				int32_t which = side == 0 ? nearer : 1 - nearer;

				if ( which == 0 ? !in_left : !in_right )
					continue;

				nears [ count ] = which == 0 ? left : right;
				waiting [ count++ ] = node.first + which;

			}

		}

	}

}