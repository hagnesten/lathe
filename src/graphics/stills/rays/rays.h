#pragma once

#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"

#define RAYS_LEAF 4
#define RAYS_BINS 12
#define RAYS_DEEP 72
#define RAYS_EVEN_DEPTH 40
#define RAYS_FAR 1000000.0f

namespace graphics {

	struct ray_triangle {

		int32_t corners [ 3 ] = { };
		int32_t surface = 0;

	};

	struct ray_box {

		stock::vector3 low = { RAYS_FAR, RAYS_FAR, RAYS_FAR };
		stock::vector3 high = { -RAYS_FAR, -RAYS_FAR, -RAYS_FAR };

		void hold ( stock::vector3 point );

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

		stock::list < ray_node > nodes;
		stock::list < int32_t > order;

	};

	struct ray_hit {

		int32_t triangle = -1;
		float away = RAYS_FAR;
		float u = 0.0f;
		float v = 0.0f;

	};

	float rays_axis ( stock::vector3 of, int32_t axis );

	int32_t rays_bin ( const ray_cut& cut, stock::vector3 middle );

	ray_cut rays_cut ( const stock::list < ray_box >& boxes, const stock::list < int32_t >& order, const ray_part& part );

	int32_t rays_split ( const stock::list < ray_box >& boxes, stock::list < int32_t >& order, const ray_part& part );

	void rays_build ( const stock::list < stock::vector3 >& points, const stock::list < ray_triangle >& triangles, ray_tree& out );

	bool rays_box ( const ray_box& box, stock::vector3 from, stock::vector3 inverse, float reach, float& near );

	bool rays_touch ( const stock::list < stock::vector3 >& points, const ray_triangle& one, stock::vector3 from, stock::vector3 way, ray_hit& hit );

	template < typename body >
	void rays_walk ( const ray_tree& tree, stock::vector3 from, stock::vector3 way, const float& reach, body meet ) {

		const stock::vector3 inverse = { 1.0f / way.x, 1.0f / way.y, 1.0f / way.z };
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