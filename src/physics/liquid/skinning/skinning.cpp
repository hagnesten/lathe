#include "physics/liquid/skinning/skinning.h"
#include "stock/math/scalar/scalar.h"

void physics::skinning_build ( const stock::list < stock::vector3 >& drops, float spacing, skin& out ) {

	skin_field field;

	out = skin ( );
	field.cell = spacing * SKINNING_CELL;
	field.reach = spacing * SKINNING_REACH;
	field.radius = spacing * SKINNING_RADIUS;
	field.alone = spacing * SKINNING_ALONE;

	for ( stock::vector3 drop : drops )
		skinning_drop ( drop, field );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t b = 0; b < field.blocks.count ( ); b++ ) {

			uint64_t key = field.places.keys [ b ];

			for ( int32_t n = 0; n < SKINNING_NODES; n++ ) {

				const int32_t at [ 3 ] = {

					static_cast < int32_t > ( ( key >> 42 & 0x1FFFFF ) * SKINNING_SIDE ) - SKINNING_FAR * SKINNING_SIDE + n % SKINNING_SIDE,
					static_cast < int32_t > ( ( key >> 21 & 0x1FFFFF ) * SKINNING_SIDE ) - SKINNING_FAR * SKINNING_SIDE + n / SKINNING_SIDE % SKINNING_SIDE,
					static_cast < int32_t > ( ( key & 0x1FFFFF ) * SKINNING_SIDE ) - SKINNING_FAR * SKINNING_SIDE + n / ( SKINNING_SIDE * SKINNING_SIDE )

				};

				if ( pass == 0 )
					skinning_cell ( field, at, out );
				else
					skinning_sides ( field, at, out );

			}

		}

	}

}

uint64_t physics::skinning_key ( int32_t x, int32_t y, int32_t z ) {

	auto part = [ ] ( int32_t value ) {

		return static_cast < uint64_t > ( ( value >> 2 ) + SKINNING_FAR ) & 0x1FFFFF;

	};

	return part ( x ) << 42 | part ( y ) << 21 | part ( z );

}

int32_t physics::skinning_node ( int32_t x, int32_t y, int32_t z ) {

	return ( x & 3 ) + ( y & 3 ) * SKINNING_SIDE + ( z & 3 ) * SKINNING_SIDE * SKINNING_SIDE;

}

void physics::skinning_drop ( stock::vector3 drop, skin_field& into ) {

	const float middle [ 3 ] = { drop.x, drop.y, drop.z };
	int32_t from [ 3 ] = { };
	int32_t to [ 3 ] = { };
	uint64_t held = ~0ull;
	skin_block* block = nullptr;

	for ( int32_t i = 0; i < 3; i++ ) {

		from [ i ] = stock::ceil_to_int32 ( ( middle [ i ] - into.reach ) / into.cell );
		to [ i ] = stock::floor_to_int32 ( ( middle [ i ] + into.reach ) / into.cell );

	}

	for ( int32_t z = from [ 2 ]; z <= to [ 2 ]; z++ ) {

		for ( int32_t y = from [ 1 ]; y <= to [ 1 ]; y++ ) {

			for ( int32_t x = from [ 0 ]; x <= to [ 0 ]; x++ ) {

				stock::vector3 away = drop - stock::vector3 { static_cast < float > ( x ), static_cast < float > ( y ), static_cast < float > ( z ) } * into.cell;
				float room = 1.0f - stock::dot ( away, away ) / ( into.reach * into.reach );
				uint64_t key = skinning_key ( x, y, z );

				if ( !( room > 0.0f ) )
					continue;

				if ( key != held ) {

					int32_t at = into.places.index_of ( key );

					if ( at < 0 ) {

						at = into.places.add_new ( key, into.blocks.count ( ) );
						into.blocks.emplace ( );

					}

					block = &into.blocks [ at ];
					held = key;

				}

				int32_t node = skinning_node ( x, y, z );
				float weight = room * room * room;

				block->weights [ node ] += weight;
				block->sums [ node ] = block->sums [ node ] + away * weight;

			}

		}

	}

}

float physics::skinning_value ( const skin_field& in, int32_t x, int32_t y, int32_t z ) {

	int32_t at = in.places.index_of ( skinning_key ( x, y, z ) );
	int32_t node = skinning_node ( x, y, z );

	if ( at < 0 || !( in.blocks [ at ].weights [ node ] > 0.0f ) )
		return in.radius - in.reach;

	float weight = in.blocks [ at ].weights [ node ];

	return in.radius + in.alone * stock::max ( 1.0f - weight / SKINNING_CROWD, 0.0f ) - stock::length ( in.blocks [ at ].sums [ node ] ) / weight;

}

void physics::skinning_cell ( skin_field& in, const int32_t* at, skin& out ) {

	float values [ 8 ] = { };
	int32_t inside = 0;
	int32_t crossed = 0;
	stock::vector3 middle;
	stock::vector3 slope;

	for ( int32_t corner = 0; corner < 8; corner++ ) {

		values [ corner ] = skinning_value ( in, at [ 0 ] + ( corner & 1 ), at [ 1 ] + ( corner >> 1 & 1 ), at [ 2 ] + ( corner >> 2 ) );
		inside += values [ corner ] > 0.0f ? 1 : 0;

	}

	int32_t& point = in.blocks [ in.places.index_of ( skinning_key ( at [ 0 ], at [ 1 ], at [ 2 ] ) ) ].points [ skinning_node ( at [ 0 ], at [ 1 ], at [ 2 ] ) ];

	point = -1;

	if ( inside == 0 || inside == 8 )
		return;

	for ( int32_t corner = 0; corner < 8; corner++ ) {

		for ( int32_t axis = 0; axis < 3; axis++ ) {

			int32_t other = corner | 1 << axis;

			if ( other == corner )
				continue;

			float change = values [ other ] - values [ corner ];
			float share = values [ corner ] / ( values [ corner ] - values [ other ] );
			float place [ 3 ] = { static_cast < float > ( corner & 1 ), static_cast < float > ( corner >> 1 & 1 ), static_cast < float > ( corner >> 2 ) };

			slope = slope - stock::vector3 { axis == 0 ? change : 0.0f, axis == 1 ? change : 0.0f, axis == 2 ? change : 0.0f };

			if ( ( values [ corner ] > 0.0f ) == ( values [ other ] > 0.0f ) )
				continue;

			place [ axis ] = share;
			middle = middle + stock::vector3 { place [ 0 ], place [ 1 ], place [ 2 ] };
			crossed++;

		}

	}

	point = out.points.count ( );
	out.points.push ( ( stock::vector3 { static_cast < float > ( at [ 0 ] ), static_cast < float > ( at [ 1 ] ), static_cast < float > ( at [ 2 ] ) } + middle / static_cast < float > ( crossed ) ) * in.cell );
	out.normals.push ( stock::normalize ( slope ) );

}

void physics::skinning_sides ( const skin_field& in, const int32_t* at, skin& out ) {

	bool inside = skinning_value ( in, at [ 0 ], at [ 1 ], at [ 2 ] ) > 0.0f;

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		int32_t next [ 3 ] = { at [ 0 ], at [ 1 ], at [ 2 ] };
		int32_t cells [ 4 ] = { };
		bool whole = true;

		next [ axis ]++;

		if ( ( skinning_value ( in, next [ 0 ], next [ 1 ], next [ 2 ] ) > 0.0f ) == inside )
			continue;

		for ( int32_t k = 0; k < 4; k++ ) {

			int32_t cell [ 3 ] = { at [ 0 ], at [ 1 ], at [ 2 ] };

			cell [ ( axis + 1 ) % 3 ] -= k == 1 || k == 2 ? 1 : 0;
			cell [ ( axis + 2 ) % 3 ] -= k >= 2 ? 1 : 0;

			int32_t block = in.places.index_of ( skinning_key ( cell [ 0 ], cell [ 1 ], cell [ 2 ] ) );

			cells [ k ] = block < 0 ? -1 : in.blocks [ block ].points [ skinning_node ( cell [ 0 ], cell [ 1 ], cell [ 2 ] ) ];
			whole = whole && cells [ k ] >= 0;

		}

		const int32_t order [ 6 ] = { 0, 1, 2, 0, 2, 3 };

		for ( int32_t k = 0; k < 6 && whole; k++ )
			out.corners.push ( cells [ order [ inside ? k : 5 - k ] ] );

	}

}