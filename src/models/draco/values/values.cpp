#include "models/draco/values/values.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

bool models::draco_forecast::read ( draco_bytes& in ) {

	if ( way == DRACO_FACING )
		return parts == 2 && places && read_change ( in ) && change == DRACO_OCTAHEDRON && read_sides ( in, count );

	if ( way == DRACO_PARALLELOGRAMS ) {

		for ( stock::list < uint8_t >& crease : creases ) {

			int32_t wanted = in.count ( static_cast < int64_t > ( count ) * DRACO_PARALLELOGRAMS_MOST );

			if ( wanted == 0 )
				continue;

			if ( !read_sides ( in, wanted ) )
				return false;

			crease = stock::move ( sides );
			sides = stock::list < uint8_t > ( );

		}

	}

	if ( way == DRACO_UNWRAPPED ) {

		uint32_t wanted = in.word ( );
		uint8_t last = 1;

		if ( parts != 2 || !places || wanted > static_cast < uint32_t > ( count ) || !read_sides ( in, static_cast < int32_t > ( wanted ) ) )
			return false;

		for ( uint8_t& side : sides ) {

			last = side ? last : static_cast < uint8_t > ( 1 - last );
			side = last;

		}

	}

	return read_change ( in ) && ( way != DRACO_UNWRAPPED || change == DRACO_WRAP );

}

bool models::draco_forecast::read_change ( draco_bytes& in ) {

	least = static_cast < int32_t > ( in.word ( ) );
	most = static_cast < int32_t > ( in.word ( ) );

	if ( in.broken )
		return false;

	if ( change == DRACO_WRAP )
		return least <= most;

	if ( change != DRACO_OCTAHEDRON || parts != 2 || least < 3 || least >= 1 << 30 )
		return false;

	around = 1;

	while ( around < least )
		around = around * 2 + 1;

	center = ( around - 1 ) / 2;

	return true;

}

bool models::draco_forecast::read_sides ( draco_bytes& in, int32_t wanted ) {

	draco_flags flags;

	if ( !draco_flags_open ( in, flags ) )
		return false;

	sides.reserve ( wanted );

	for ( int32_t i = 0; i < wanted; i++ )
		sides.push ( flags.take ( ) ? 1 : 0 );

	return true;

}

bool models::draco_forecast::run ( ) {

	int32_t guess [ DRACO_PARTS_MOST ] = { };

	for ( int32_t at = 0; at < count; at++ ) {

		bool known = false;

		if ( way == DRACO_PARALLELOGRAM && at > 0 )
			known = slant ( at, order->corners [ at ], guess );

		if ( way == DRACO_PARALLELOGRAMS && at > 0 )
			known = slants ( at, guess );

		if ( way == DRACO_FACING ) {

			facing ( at, guess );
			known = true;

		}

		if ( way == DRACO_UNWRAPPED ) {

			if ( !unwrapped ( at, guess ) )
				return false;

			known = true;

		}

		for ( int32_t k = 0; !known && k < parts; k++ )
			guess [ k ] = at > 0 ? ( *values ) [ ( at - 1 ) * parts + k ] : 0;

		if ( change == DRACO_OCTAHEDRON )
			put_turned ( at, guess );
		else
			put ( at, guess );

	}

	for ( int32_t c = 0; c < DRACO_PARALLELOGRAMS_MOST; c++ )
		if ( crease_at [ c ] > creases [ c ].count ( ) )
			return false;

	return true;

}

void models::draco_forecast::put ( int32_t at, const int32_t* guess ) {

	int64_t span = static_cast < int64_t > ( most ) - least + 1;

	for ( int32_t k = 0; k < parts; k++ ) {

		int32_t& value = ( *values ) [ at * parts + k ];
		int64_t made = static_cast < int64_t > ( stock::clamp ( guess [ k ], least, most ) ) + value;

		value = static_cast < int32_t > ( made > most ? made - span : made < least ? made + span : made );

	}

}

void models::draco_forecast::put_turned ( int32_t at, const int32_t* guess ) {

	int32_t* value = values->data ( ) + at * 2;
	int32_t s = stock::clamp ( guess [ 0 ], 0, center * 2 ) - center;
	int32_t t = stock::clamp ( guess [ 1 ], 0, center * 2 ) - center;
	bool inside = stock::abs ( s ) + stock::abs ( t ) <= center;

	if ( !inside )
		draco_fold ( s, t, center );

	bool settled = ( s == 0 && t == 0 ) || ( s < 0 && t <= 0 );
	int32_t turns = s == 0 ? ( t == 0 ? 0 : t > 0 ? 3 : 1 ) : s > 0 ? ( t >= 0 ? 2 : 1 ) : t <= 0 ? 0 : 3;

	if ( !settled )
		draco_spin ( s, t, turns );

	int64_t made [ 2 ] = { static_cast < int64_t > ( s ) + value [ 0 ], static_cast < int64_t > ( t ) + value [ 1 ] };

	for ( int64_t& one : made )
		one = stock::clamp ( one > center ? one - around : one < -center ? one + around : one, -static_cast < int64_t > ( center ), static_cast < int64_t > ( center ) );

	s = static_cast < int32_t > ( made [ 0 ] );
	t = static_cast < int32_t > ( made [ 1 ] );

	if ( !settled )
		draco_spin ( s, t, ( 4 - turns ) % 4 );

	if ( !inside )
		draco_fold ( s, t, center );

	value [ 0 ] = s + center;
	value [ 1 ] = t + center;

}

void models::draco_fold ( int32_t& s, int32_t& t, int32_t center ) {

	bool plus = s >= 0 && t >= 0;
	bool minus = !plus && s <= 0 && t <= 0;
	int32_t side_s = plus ? 1 : minus ? -1 : s > 0 ? 1 : -1;
	int32_t side_t = plus ? 1 : minus ? -1 : t > 0 ? 1 : -1;
	int32_t corner_s = side_s * center;
	int32_t corner_t = side_t * center;
	int32_t from_s = s * 2 - corner_s;
	int32_t from_t = t * 2 - corner_t;
	bool same = side_s * side_t >= 0;

	s = ( ( same ? -from_t : from_t ) + corner_s ) / 2;
	t = ( ( same ? -from_s : from_s ) + corner_t ) / 2;

}

void models::draco_spin ( int32_t& s, int32_t& t, int32_t times ) {

	int32_t from_s = s;
	int32_t from_t = t;

	if ( times == 1 ) {

		s = from_t;
		t = -from_s;

	} else if ( times == 2 ) {

		s = -from_s;
		t = -from_t;

	} else if ( times == 3 ) {

		s = -from_t;
		t = from_s;

	}

}

int32_t models::draco_forecast::value ( int32_t corner ) const {

	return order->value_of [ order->table->vertex_of [ corner ] ];

}

bool models::draco_forecast::slant ( int32_t at, int32_t corner, int32_t* guess ) const {

	int32_t other = order->made->across ( *order->table, corner );

	if ( other < 0 )
		return false;

	int32_t far = value ( other );
	int32_t next = value ( draco_next ( other ) );
	int32_t previous = value ( draco_previous ( other ) );

	if ( far < 0 || far >= at || next < 0 || next >= at || previous < 0 || previous >= at )
		return false;

	for ( int32_t k = 0; k < parts; k++ )
		guess [ k ] = static_cast < int32_t > ( static_cast < uint32_t > ( ( *values ) [ next * parts + k ] ) + static_cast < uint32_t > ( ( *values ) [ previous * parts + k ] ) - static_cast < uint32_t > ( ( *values ) [ far * parts + k ] ) );

	return true;

}

bool models::draco_forecast::slants ( int32_t at, int32_t* guess ) {

	int32_t found [ DRACO_PARALLELOGRAMS_MOST ] [ DRACO_PARTS_MOST ] = { };
	int64_t sums [ DRACO_PARTS_MOST ] = { };
	int32_t start = order->corners [ at ];
	int32_t count_found = 0;
	int32_t used = 0;
	bool leftward = true;

	for ( int32_t corner = start; corner >= 0; ) {

		if ( slant ( at, corner, found [ count_found ] ) && ++count_found == DRACO_PARALLELOGRAMS_MOST )
			break;

		corner = leftward ? order->made->swing_left ( *order->table, corner ) : order->made->swing_right ( *order->table, corner );

		if ( corner == start )
			break;

		if ( corner < 0 && leftward ) {

			leftward = false;
			corner = order->made->swing_right ( *order->table, start );

		}

	}

	for ( int32_t i = 0; i < count_found; i++ ) {

		int32_t place = crease_at [ count_found - 1 ]++;

		if ( place >= creases [ count_found - 1 ].count ( ) || creases [ count_found - 1 ] [ place ] )
			continue;

		used++;

		for ( int32_t k = 0; k < parts; k++ )
			sums [ k ] += found [ i ] [ k ];

	}

	for ( int32_t k = 0; used > 0 && k < parts; k++ )
		guess [ k ] = static_cast < int32_t > ( sums [ k ] / used );

	return used > 0;

}

void models::draco_forecast::place ( int32_t corner, int64_t* out ) const {

	int32_t at = ( *places->value_at ) [ order->made->point_of [ corner ] ];

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = ( *places->values ) [ at * 3 + k ];

}

bool models::draco_forecast::unwrapped ( int32_t at, int32_t* guess ) {

	int32_t corner = order->corners [ at ];
	int32_t next = value ( draco_next ( corner ) );
	int32_t previous = value ( draco_previous ( corner ) );
	bool has_next = next >= 0 && next < at;
	bool has_previous = previous >= 0 && previous < at;
	const int32_t* from = values->data ( );

	if ( has_next && has_previous ) {

		int64_t a [ 2 ] = { from [ next * 2 ], from [ next * 2 + 1 ] };
		int64_t b [ 2 ] = { from [ previous * 2 ], from [ previous * 2 + 1 ] };
		int64_t tip [ 3 ] = { };
		int64_t start [ 3 ] = { };
		int64_t stop [ 3 ] = { };
		uint64_t long_way = 0;
		uint64_t along = 0;
		uint64_t off = 0;

		if ( a [ 0 ] == b [ 0 ] && a [ 1 ] == b [ 1 ] ) {

			guess [ 0 ] = static_cast < int32_t > ( b [ 0 ] );
			guess [ 1 ] = static_cast < int32_t > ( b [ 1 ] );

			return true;

		}

		place ( corner, tip );
		place ( draco_next ( corner ), start );
		place ( draco_previous ( corner ), stop );

		for ( int32_t k = 0; k < 3; k++ ) {

			uint64_t side = static_cast < uint64_t > ( stop [ k ] - start [ k ] );

			long_way += side * side;
			along += static_cast < uint64_t > ( tip [ k ] - start [ k ] ) * side;

		}

		int64_t whole = static_cast < int64_t > ( long_way );

		if ( whole > 0 ) {

			int64_t turned [ 2 ] = { b [ 1 ] - a [ 1 ], a [ 0 ] - b [ 0 ] };

			for ( int32_t k = 0; k < 3; k++ ) {

				int64_t share = static_cast < int64_t > ( static_cast < uint64_t > ( stop [ k ] - start [ k ] ) * along ) / whole;
				uint64_t apart = static_cast < uint64_t > ( tip [ k ] - start [ k ] ) - static_cast < uint64_t > ( share );

				off += apart * apart;

			}

			if ( sides.empty ( ) )
				return false;

			uint64_t high = draco_root ( off * long_way );
			bool side = sides.back ( ) != 0;

			sides.pop ( );

			for ( int32_t k = 0; k < 2; k++ ) {

				uint64_t flat = static_cast < uint64_t > ( b [ k ] - a [ k ] ) * along + static_cast < uint64_t > ( a [ k ] ) * long_way;
				uint64_t rise = static_cast < uint64_t > ( turned [ k ] ) * high;

				guess [ k ] = static_cast < int32_t > ( static_cast < int64_t > ( side ? flat + rise : flat - rise ) / whole );

			}

			return true;

		}

	}

	int32_t source = has_next ? next : at - 1;

	guess [ 0 ] = source >= 0 ? from [ source * 2 ] : 0;
	guess [ 1 ] = source >= 0 ? from [ source * 2 + 1 ] : 0;

	return true;

}

void models::draco_forecast::facing ( int32_t at, int32_t* guess ) const {

	int32_t start = order->corners [ at ];
	int64_t middle [ 3 ] = { };
	uint64_t sums [ 3 ] = { };
	int64_t normal [ 3 ] = { };
	bool leftward = true;

	place ( start, middle );

	for ( int32_t corner = start; corner >= 0; ) {

		int64_t next [ 3 ] = { };
		int64_t previous [ 3 ] = { };

		place ( draco_next ( corner ), next );
		place ( draco_previous ( corner ), previous );

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t i = ( k + 1 ) % 3;
			int32_t j = ( k + 2 ) % 3;

			sums [ k ] += static_cast < uint64_t > ( next [ i ] - middle [ i ] ) * static_cast < uint64_t > ( previous [ j ] - middle [ j ] ) - static_cast < uint64_t > ( next [ j ] - middle [ j ] ) * static_cast < uint64_t > ( previous [ i ] - middle [ i ] );

		}

		corner = leftward ? order->made->swing_left ( *order->table, corner ) : order->made->swing_right ( *order->table, corner );

		if ( leftward && corner < 0 ) {

			leftward = false;
			corner = order->made->swing_right ( *order->table, start );

		} else if ( corner == start ) {

			break;

		}

	}

	for ( int32_t k = 0; k < 3; k++ )
		normal [ k ] = static_cast < int64_t > ( sums [ k ] );

	uint64_t size = 0;

	for ( int64_t part : normal )
		size += part < 0 ? 0 - static_cast < uint64_t > ( part ) : static_cast < uint64_t > ( part );

	int64_t much = static_cast < int64_t > ( size / static_cast < uint64_t > ( DRACO_AREA_MOST ) );

	for ( int64_t& part : normal )
		part = static_cast < int64_t > ( size ) > DRACO_AREA_MOST && much > 0 ? part / much : part;

	int64_t whole = stock::abs ( normal [ 0 ] ) + stock::abs ( normal [ 1 ] ) + stock::abs ( normal [ 2 ] );

	if ( whole <= 0 || whole > DRACO_AREA_MOST * 4 ) {

		normal [ 0 ] = center;
		normal [ 1 ] = 0;
		normal [ 2 ] = 0;

	} else {

		normal [ 0 ] = normal [ 0 ] * center / whole;
		normal [ 1 ] = normal [ 1 ] * center / whole;

		int64_t rest = center - stock::abs ( normal [ 0 ] ) - stock::abs ( normal [ 1 ] );

		normal [ 2 ] = normal [ 2 ] >= 0 ? rest : -rest;

	}

	if ( sides [ at ] )
		for ( int64_t& part : normal )
			part = -part;

	int64_t edge = static_cast < int64_t > ( center ) * 2;
	int64_t s = normal [ 1 ] + center;
	int64_t t = normal [ 2 ] + center;

	if ( normal [ 0 ] < 0 ) {

		s = normal [ 1 ] < 0 ? stock::abs ( normal [ 2 ] ) : edge - stock::abs ( normal [ 2 ] );
		t = normal [ 2 ] < 0 ? stock::abs ( normal [ 1 ] ) : edge - stock::abs ( normal [ 1 ] );

	}

	if ( ( s == 0 && ( t == 0 || t == edge ) ) || ( s == edge && t == 0 ) ) {

		s = edge;
		t = edge;

	} else if ( ( s == 0 && t > center ) || ( s == edge && t < center ) ) {

		t = edge - t;

	} else if ( ( t == edge && s < center ) || ( t == 0 && s > center ) ) {

		s = edge - s;

	}

	guess [ 0 ] = static_cast < int32_t > ( s );
	guess [ 1 ] = static_cast < int32_t > ( t );

}

uint32_t models::draco_root ( uint64_t value ) {

	uint64_t root = 0;

	for ( uint64_t bit = uint64_t { 1 } << 31; bit != 0; bit >>= 1 )
		if ( ( root + bit ) * ( root + bit ) <= value )
			root += bit;

	return static_cast < uint32_t > ( root );

}

void models::draco_facing_of ( int32_t s, int32_t t, int32_t bits, float* out ) {

	float most = static_cast < float > ( ( int64_t { 1 } << bits ) - 2 );
	float y = static_cast < float > ( s ) * 2.0f / most - 1.0f;
	float z = static_cast < float > ( t ) * 2.0f / most - 1.0f;
	float x = 1.0f - stock::abs ( y ) - stock::abs ( z );
	float under = stock::max ( -x, 0.0f );

	y += y < 0.0f ? under : -under;
	z += z < 0.0f ? under : -under;

	float size = stock::sqrt ( x * x + y * y + z * z );

	out [ 0 ] = size > 0.0f ? x / size : 0.0f;
	out [ 1 ] = size > 0.0f ? y / size : 0.0f;
	out [ 2 ] = size > 0.0f ? z / size : 0.0f;

}