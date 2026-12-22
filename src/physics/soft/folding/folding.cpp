#include "physics/soft/folding/folding.h"
#include "stock/math/scalar/scalar.h"

void physics::folding_gather ( const soft_form& form, const soft_rule& rule, const soft_state& of, float step, soft_run& run ) {

	fold_cells cells;
	float fastest = 0.0f;
	float longest = 0.0f;
	stock::vector3 mean;

	for ( stock::vector3 velocity : of.velocities )
		mean = mean + velocity / static_cast < float > ( of.velocities.count ( ) );

	for ( stock::vector3 velocity : of.velocities )
		fastest = stock::max ( fastest, stock::length ( velocity - mean ) );

	for ( const soft_link& link : form.links )
		longest = stock::max ( longest, stock::length ( of.points [ link.points [ 0 ] ] - of.points [ link.points [ 1 ] ] ) );

	float reach = rule.thickness + stock::min ( fastest * step * 2.0f, longest );

	cells.size = stock::max ( longest, reach );
	folding_sort ( of, cells );

	for ( int32_t f = 0; f < form.faces.count ( ); f++ ) {

		bounds box;

		for ( int32_t corner : form.faces [ f ].points )
			box = bounds_add ( box, of.points [ corner ] );

		box = bounds_grow ( box, reach );

		fold_cell least = folding_cell ( cells, box.least );
		fold_cell most = folding_cell ( cells, box.most );
		fold_cell cell;

		for ( cell.x = least.x; cell.x <= most.x; cell.x++ ) {

			for ( cell.y = least.y; cell.y <= most.y; cell.y++ ) {

				for ( cell.z = least.z; cell.z <= most.z; cell.z++ ) {

					int32_t slot = static_cast < int32_t > ( folding_slot ( cells, cell ) );

					for ( int32_t i = cells.firsts [ slot ]; i < cells.firsts [ slot + 1 ]; i++ )
						if ( folding_cell ( cells, of.points [ cells.points [ i ] ] ) == cell )
							folding_look ( form, rule, of, f, cells.points [ i ], reach, run );

				}

			}

		}

	}

}

void physics::folding_sort ( const soft_state& of, fold_cells& cells ) {

	int32_t count = of.points.count ( );
	int32_t room = 1;

	while ( room < count )
		room *= 2;

	cells.mask = static_cast < uint32_t > ( room - 1 );
	cells.firsts.resize ( room + 2 );
	cells.points.resize ( count );

	for ( stock::vector3 at : of.points )
		cells.firsts [ static_cast < int32_t > ( folding_slot ( cells, folding_cell ( cells, at ) ) ) + 2 ]++;

	for ( int32_t i = 2; i < cells.firsts.count ( ); i++ )
		cells.firsts [ i ] += cells.firsts [ i - 1 ];

	for ( int32_t i = 0; i < count; i++ )
		cells.points [ cells.firsts [ static_cast < int32_t > ( folding_slot ( cells, folding_cell ( cells, of.points [ i ] ) ) ) + 1 ]++ ] = i;

}

physics::fold_cell physics::folding_cell ( const fold_cells& cells, stock::vector3 at ) {

	return { stock::floor_to_int32 ( at.x / cells.size ), stock::floor_to_int32 ( at.y / cells.size ), stock::floor_to_int32 ( at.z / cells.size ) };

}

uint32_t physics::folding_slot ( const fold_cells& cells, const fold_cell& cell ) {

	uint32_t mixed = static_cast < uint32_t > ( cell.x ) * 0x1F35A7BDu + static_cast < uint32_t > ( cell.y ) * 0x7C4F2E93u + static_cast < uint32_t > ( cell.z ) * 0x3A9D51C7u;

	return ( mixed ^ mixed >> 15 ) & cells.mask;

}

void physics::folding_look ( const soft_form& form, const soft_rule& rule, const soft_state& of, int32_t face, int32_t point, float reach, soft_run& run ) {

	const int32_t* corners = form.faces [ face ].points;

	if ( point == corners [ 0 ] || point == corners [ 1 ] || point == corners [ 2 ] )
		return;

	auto far = [ & ] ( const stock::list < stock::vector3 >& points ) {

		return stock::length ( points [ point ] - folding_closest ( points [ corners [ 0 ] ], points [ corners [ 1 ] ], points [ corners [ 2 ] ], points [ point ] ).point );

	};

	if ( far ( of.points ) > reach || far ( form.rest ) < rule.thickness * FOLDING_ROOM )
		return;

	stock::vector3 a = of.points [ corners [ 0 ] ];
	stock::vector3 normal = stock::cross ( of.points [ corners [ 1 ] ] - a, of.points [ corners [ 2 ] ] - a );

	run.folds.push ( { point, face, stock::dot ( normal, of.points [ point ] - a ) < 0.0f ? -1.0f : 1.0f } );

}

physics::fold_near physics::folding_closest ( stock::vector3 a, stock::vector3 b, stock::vector3 c, stock::vector3 point ) {

	fold_near made;
	stock::vector3 ab = b - a;
	stock::vector3 ac = c - a;
	stock::vector3 ap = point - a;
	stock::vector3 normal = stock::cross ( ab, ac );
	float area = stock::dot ( normal, normal );
	float nearest = FRAMES_HUGE;

	if ( area > 0.0f ) {

		float at_b = stock::dot ( stock::cross ( ap, ac ), normal ) / area;
		float at_c = stock::dot ( stock::cross ( ab, ap ), normal ) / area;

		if ( at_b >= 0.0f && at_c >= 0.0f && at_b + at_c <= 1.0f ) {

			made.shares [ 0 ] = 1.0f - at_b - at_c;
			made.shares [ 1 ] = at_b;
			made.shares [ 2 ] = at_c;
			made.point = a + ab * at_b + ac * at_c;

			return made;

		}

	}

	auto along = [ & ] ( stock::vector3 from, stock::vector3 to, int32_t first, int32_t second ) {

		float share = 0.0f;
		stock::vector3 near = frames_closest_on_segment ( point, from, to, share );
		float far = stock::length ( point - near );

		if ( far >= nearest )
			return;

		nearest = far;
		made = fold_near ( );
		made.point = near;
		made.shares [ first ] = 1.0f - share;
		made.shares [ second ] = share;

	};

	along ( a, b, 0, 1 );
	along ( b, c, 1, 2 );
	along ( c, a, 2, 0 );

	return made;

}

void physics::folding_part ( const soft_form& form, const soft_rule& rule, soft_run& run ) {

	for ( const fold_spot& spot : run.folds ) {

		const int32_t* corners = form.faces [ spot.face ].points;
		soft_point& point = run.points [ spot.point ];
		soft_point* held [ 3 ] = { &run.points [ corners [ 0 ] ], &run.points [ corners [ 1 ] ], &run.points [ corners [ 2 ] ] };
		fold_near near = folding_closest ( held [ 0 ]->at, held [ 1 ]->at, held [ 2 ]->at, point.at );
		stock::vector3 across = stock::cross ( held [ 1 ]->at - held [ 0 ]->at, held [ 2 ]->at - held [ 0 ]->at ) * spot.side;
		stock::vector3 away = point.at - near.point;
		float far = stock::length ( away );
		float light = point.light;

		for ( int32_t c = 0; c < 3; c++ )
			light += held [ c ]->light * near.shares [ c ] * near.shares [ c ];

		if ( !( light > 0.0f ) || !( stock::length ( across ) > FRAMES_TINY ) )
			continue;

		bool beside = near.shares [ 0 ] <= 0.0f || near.shares [ 1 ] <= 0.0f || near.shares [ 2 ] <= 0.0f;
		bool above = far > FRAMES_TINY && ( beside || stock::dot ( away, across ) > 0.0f );
		stock::vector3 way = above ? away / far : stock::normalize ( across );

		if ( above && far >= rule.thickness )
			continue;

		float deep = above ? rule.thickness - far : rule.thickness;
		stock::vector3 slid = point.at - run.start [ spot.point ].at;

		for ( int32_t c = 0; c < 3; c++ )
			slid = slid - ( held [ c ]->at - run.start [ corners [ c ] ].at ) * near.shares [ c ];

		slid = slid - way * stock::dot ( slid, way );

		stock::vector3 change = ( way * deep - slid * stock::min ( rule.friction * deep / stock::max ( stock::length ( slid ), FRAMES_TINY ), 1.0f ) ) / light;

		point.at = point.at + change * point.light;

		for ( int32_t c = 0; c < 3; c++ )
			held [ c ]->at = held [ c ]->at - change * ( held [ c ]->light * near.shares [ c ] );

	}

}