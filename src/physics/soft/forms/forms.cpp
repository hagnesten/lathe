#include "physics/soft/forms/forms.h"
#include "stock/containers/sorting/sorting.h"

void physics::forms_chain ( const soft_form& of, stock::list < link_chain >& out ) {

	stock::list < int32_t > firsts;
	stock::list < int32_t > beside;
	stock::list < uint8_t > used;
	stock::list < int32_t > passed;

	out.clear ( );
	firsts.resize ( of.rest.count ( ) + 2 );
	beside.resize ( of.links.count ( ) * 2 );
	used.resize ( of.links.count ( ) );
	passed.resize ( of.rest.count ( ) );

	for ( const soft_link& link : of.links )
		for ( int32_t point : link.points )
			firsts [ point + 2 ]++;

	for ( int32_t i = 2; i < firsts.count ( ); i++ )
		firsts [ i ] += firsts [ i - 1 ];

	for ( int32_t i = 0; i < of.links.count ( ); i++ )
		for ( int32_t point : of.links [ i ].points )
			beside [ firsts [ point + 1 ]++ ] = i;

	for ( int32_t i = 0; i < of.links.count ( ); i++ ) {

		if ( used [ i ] )
			continue;

		link_chain halves [ 2 ];
		link_chain& made = out.emplace ( );

		used [ i ] = 1;

		for ( int32_t point : of.links [ i ].points )
			passed [ point ] = out.count ( );

		for ( int32_t side = 0; side < 2; side++ ) {

			int32_t from = of.links [ i ].points [ 1 - side ];
			int32_t at = of.links [ i ].points [ side ];

			while ( at >= 0 ) {

				stock::vector3 way = stock::normalize ( of.rest [ at ] - of.rest [ from ] );
				float straightest = FORMS_STRAIGHT;
				int32_t next = -1;

				for ( int32_t k = firsts [ at ]; k < firsts [ at + 1 ]; k++ ) {

					const soft_link& link = of.links [ beside [ k ] ];
					int32_t other = link.points [ link.points [ 0 ] == at ? 1 : 0 ];

					if ( used [ beside [ k ] ] || passed [ other ] == out.count ( ) )
						continue;

					float straight = stock::dot ( way, stock::normalize ( of.rest [ other ] - of.rest [ at ] ) );

					if ( straight <= straightest )
						continue;

					straightest = straight;
					next = beside [ k ];

				}

				from = at;
				at = -1;

				if ( next < 0 )
					break;

				at = of.links [ next ].points [ of.links [ next ].points [ 0 ] == from ? 1 : 0 ];
				used [ next ] = 1;
				passed [ at ] = out.count ( );
				halves [ side ].links.push ( next );
				halves [ side ].points.push ( at );

			}

		}

		for ( int32_t k = halves [ 0 ].links.count ( ) - 1; k >= 0; k-- ) {

			made.points.push ( halves [ 0 ].points [ k ] );
			made.links.push ( halves [ 0 ].links [ k ] );

		}

		made.points.add ( of.links [ i ].points, 2 );
		made.links.push ( i );
		made.points.add ( halves [ 1 ].points.data ( ), halves [ 1 ].points.count ( ) );
		made.links.add ( halves [ 1 ].links.data ( ), halves [ 1 ].links.count ( ) );

	}

	stock::sort_stable ( out, [ ] ( const link_chain& a, const link_chain& b ) {

		return a.links.count ( ) > b.links.count ( );

	} );

}

void physics::forms_pack_links ( soft_form& of ) {

	stock::list < link_chain > chains;
	stock::list < int32_t > left;
	stock::list < int32_t > later;
	stock::list < int32_t > used;
	int32_t nowhere = of.rest.count ( );

	forms_chain ( of, chains );
	of.link_rows.clear ( );
	of.chain_rows.clear ( );
	used.resize ( nowhere );

	for ( int32_t i = 0; i < chains.count ( ); i++ )
		left.push ( i );

	for ( int32_t round = 1; !left.empty ( ); round++ ) {

		int32_t lane = WIDE_LANES;

		later.clear ( );

		for ( int32_t i : left ) {

			const link_chain& one = chains [ i ];
			bool free = true;

			for ( int32_t point : one.points )
				free = free && used [ point ] != round;

			if ( !free ) {

				later.push ( i );

				continue;

			}

			if ( lane == WIDE_LANES ) {

				of.chain_rows.push ( { of.link_rows.count ( ), one.links.count ( ) } );
				lane = 0;

				for ( int32_t k = 0; k < one.links.count ( ); k++ ) {

					link_lanes& made = of.link_rows.emplace ( );

					made.give = stock::wide_all ( 1.0f );

					for ( auto& ends : made.points )
						for ( int32_t& point : ends )
							point = nowhere;

				}

			}

			for ( int32_t point : one.points )
				used [ point ] = round;

			for ( int32_t k = 0; k < one.links.count ( ); k++ ) {

				link_lanes& made = of.link_rows [ of.chain_rows.back ( ).first + k ];

				made.points [ 0 ] [ lane ] = one.points [ k ];
				made.points [ 1 ] [ lane ] = one.points [ k + 1 ];
				made.rest [ lane ] = of.links [ one.links [ k ] ].rest;
				made.give [ lane ] = of.links [ one.links [ k ] ].give;

			}

			lane++;

		}

		stock::swap ( left, later );

	}

}

void physics::forms_pack_folds ( const stock::list < soft_fold >& folds, soft_form& of ) {

	forms_pack < soft_fold, fold_lanes, 4 > ( folds, of.rest.count ( ), of.fold_rows, [ ] ( const soft_fold& one, int32_t lane, fold_lanes& made ) {

		for ( int32_t c = 0; c < 4; c++ )
			made.shares [ c ] [ lane ] = one.shares [ c ];

		made.rest [ lane ] = one.rest;
		made.give [ lane ] = one.give;

	} );

}

float physics::forms_treat ( const soft_form& of, const int32_t* points, int32_t count, float soft_treat::* which ) {

	float sum = 0.0f;

	if ( of.treats.empty ( ) )
		return 1.0f;

	for ( int32_t i = 0; i < count; i++ )
		sum += of.treats [ points [ i ] ].*which;

	return sum / static_cast < float > ( count );

}

stock::vector3 physics::forms_spot ( const soft_spot& of, const stock::list < stock::vector3 >& points ) {

	stock::vector3 at;

	for ( int32_t c = 0; c < 4; c++ )
		at = at + points [ of.points [ c ] ] * of.shares [ c ];

	return at;

}