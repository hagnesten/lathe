#include "models/thinning/thinning.h"
#include "models/fitting/fitting.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"

void models::thin_error::add ( const thin_error& other ) {

	for ( int32_t i = 0; i < 6; i++ )
		squares [ i ] += other.squares [ i ];

	for ( int32_t i = 0; i < 3; i++ )
		slopes [ i ] += other.slopes [ i ];

	rest += other.rest;

}

void models::thin_error::plane ( const double* normal, double distance, double weight ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		squares [ i ] += normal [ i ] * normal [ i ] * weight;
		slopes [ i ] += normal [ i ] * distance * weight;

	}

	squares [ 3 ] += normal [ 0 ] * normal [ 1 ] * weight;
	squares [ 4 ] += normal [ 0 ] * normal [ 2 ] * weight;
	squares [ 5 ] += normal [ 1 ] * normal [ 2 ] * weight;
	rest += distance * distance * weight;

}

double models::thin_error::at ( const double* point ) const {

	double total = rest;

	for ( int32_t i = 0; i < 3; i++ )
		total += squares [ i ] * point [ i ] * point [ i ] + 2.0 * slopes [ i ] * point [ i ];

	return total + 2.0 * ( squares [ 3 ] * point [ 0 ] * point [ 1 ] + squares [ 4 ] * point [ 0 ] * point [ 2 ] + squares [ 5 ] * point [ 1 ] * point [ 2 ] );

}

void models::thin_traits::add ( const thin_traits& other ) {

	error.add ( other.error );
	weight += other.weight;

	for ( int32_t t = 0; t < THINNING_TRAITS; t++ )
		for ( int32_t i = 0; i < 4; i++ )
			slopes [ t ] [ i ] += other.slopes [ t ] [ i ];

}

double models::thin_traits::at ( const double* point, const double* traits ) const {

	double total = error.at ( point );

	for ( int32_t t = 0; t < THINNING_TRAITS; t++ ) {

		double reached = slopes [ t ] [ 0 ] * point [ 0 ] + slopes [ t ] [ 1 ] * point [ 1 ] + slopes [ t ] [ 2 ] * point [ 2 ] + slopes [ t ] [ 3 ];

		total += traits [ t ] * ( traits [ t ] * weight - 2.0 * reached );

	}

	return total;

}

bool models::thinning_apply ( model& made, float share ) {

	thinning state;

	if ( share >= 1.0f || made.parts.empty ( ) || made.indices.empty ( ) || made.indices.count ( ) % 3 != 0 )
		return false;

	thinning_begin ( state, made );

	int32_t all = state.count;
	int32_t wanted = stock::max ( 1, static_cast < int32_t > ( static_cast < double > ( all ) * share + 0.5 ) );

	for ( int32_t pass = 0; pass < THINNING_PASSES && state.count > wanted; pass++ )
		if ( thinning_pass ( state, made, wanted ) == 0 )
			break;

	if ( state.count == all )
		return false;

	thinning_around ( state );
	thinning_kinds ( state );
	thinning_settle ( state, made );
	thinning_keep ( made, state.indices );

	return true;

}

void models::thinning_keep ( model& made, const stock::list < uint32_t >& indices ) {

	stock::list < uint32_t > kept;
	stock::list < bool > used;
	stock::list < int32_t > sources;
	stock::list < int32_t > starts;

	used.fill ( made.vertices.count ( ), false );

	for ( model_part& part : made.parts ) {

		int32_t first = kept.count ( );

		for ( int32_t i = part.first_index; i + 2 < part.first_index + part.index_count; i += 3 ) {

			if ( indices [ i ] == indices [ i + 1 ] || indices [ i ] == indices [ i + 2 ] || indices [ i + 1 ] == indices [ i + 2 ] )
				continue;

			for ( int32_t k = 0; k < 3; k++ ) {

				kept.push ( indices [ i + k ] );
				used [ static_cast < int32_t > ( indices [ i + k ] ) ] = true;

			}

		}

		part.first_index = first;
		part.index_count = kept.count ( ) - first;

	}

	for ( int32_t v = 0; v < made.vertices.count ( ); v++ ) {

		starts.push ( sources.count ( ) );

		if ( used [ v ] )
			sources.push ( v );

	}

	starts.push ( sources.count ( ) );

	for ( uint32_t& one : kept )
		one = static_cast < uint32_t > ( starts [ static_cast < int32_t > ( one ) ] );

	fitting_spread ( made, sources, starts );
	made.indices = stock::move ( kept );

}

void models::thinning_begin ( thinning& state, const model& from ) {

	double* low = state.low;
	double size = 0.0;

	state.from = &from;
	state.indices = from.indices;
	state.parts.fill ( from.indices.count ( ) / 3, -1 );
	state.left.fill ( from.parts.count ( ), 0 );
	fitting_groups ( from, state.groups, state.firsts, state.corners );

	for ( int32_t v = 0; v < from.vertices.count ( ); v++ ) {

		const float* at = fitting_position ( from, v );

		for ( int32_t i = 0; i < 3; i++ )
			low [ i ] = v == 0 ? at [ i ] : stock::min ( low [ i ], static_cast < double > ( at [ i ] ) );

	}

	for ( int32_t v = 0; v < from.vertices.count ( ); v++ )
		for ( int32_t i = 0; i < 3; i++ )
			size = stock::max ( size, fitting_position ( from, v ) [ i ] - low [ i ] );

	state.scale = size > 0.0 && stock::is_finite ( size ) ? 1.0 / size : 1.0;

	state.points.resize ( from.vertices.count ( ) * 3 );
	state.traits.resize ( from.vertices.count ( ) * THINNING_TRAITS );

	for ( int32_t v = 0; v < from.vertices.count ( ); v++ ) {

		const float* at = fitting_position ( from, v );
		const float* normal = v < from.binds.count ( ) && from.binds [ v ].skin >= 0 ? from.binds [ v ].normal : from.vertices [ v ].normal;

		for ( int32_t i = 0; i < 3; i++ ) {

			state.points [ v * 3 + i ] = ( at [ i ] - low [ i ] ) * state.scale;
			state.traits [ v * THINNING_TRAITS + i ] = normal [ i ] * THINNING_NORMAL;

		}

		for ( int32_t i = 0; i < 2; i++ )
			state.traits [ v * THINNING_TRAITS + 3 + i ] = from.vertices [ v ].uv [ i ] * THINNING_UV;

		for ( int32_t i = 0; i < 4; i++ )
			state.traits [ v * THINNING_TRAITS + THINNING_TRAIT_TINT + i ] = ( static_cast < double > ( model_tint_share ( from.vertices [ v ].tint [ i ] ) ) - 1.0 ) * THINNING_TINT;

		for ( int32_t i = THINNING_TRAIT_JOINTS; i < THINNING_TRAITS; i++ )
			state.traits [ v * THINNING_TRAITS + i ] = 0.0;

		if ( v < from.binds.count ( ) && from.binds [ v ].skin >= 0 )
			thinning_mix ( from.binds [ v ], state.traits.data ( ) + v * THINNING_TRAITS + THINNING_TRAIT_JOINTS );

	}

	for ( int32_t p = 0; p < from.parts.count ( ); p++ )
		for ( int32_t i = from.parts [ p ].first_index; i + 2 < from.parts [ p ].first_index + from.parts [ p ].index_count; i += 3 )
			state.parts [ i / 3 ] = p;

	for ( int32_t t = 0; t < state.parts.count ( ); t++ ) {

		int32_t a = state.groups [ static_cast < int32_t > ( state.indices [ t * 3 ] ) ];
		int32_t b = state.groups [ static_cast < int32_t > ( state.indices [ t * 3 + 1 ] ) ];
		int32_t c = state.groups [ static_cast < int32_t > ( state.indices [ t * 3 + 2 ] ) ];

		if ( state.parts [ t ] >= 0 && ( a == b || b == c || a == c ) ) {

			state.parts [ t ] = -1;
			state.indices [ t * 3 + 1 ] = state.indices [ t * 3 ];

		}

		if ( state.parts [ t ] < 0 )
			continue;

		state.left [ state.parts [ t ] ]++;
		state.count++;

	}

	thinning_hold ( state );
	thinning_around ( state );
	thinning_kinds ( state );
	thinning_errors ( state );

}

void models::thinning_hold ( thinning& state ) {

	const model& from = *state.from;
	stock::list < int32_t > owners;

	state.held.fill ( state.firsts.count ( ), false );
	owners.fill ( state.firsts.count ( ), -1 );

	for ( int32_t i = 0; i < state.indices.count ( ); i++ ) {

		int32_t part = state.parts [ i / 3 ];
		int32_t group = thinning_group ( state, i );

		if ( part < 0 )
			continue;

		if ( owners [ group ] >= 0 && owners [ group ] != part )
			state.held [ group ] = true;

		owners [ group ] = part;

	}

	for ( const model_morph& morph : from.morphs )
		for ( int32_t i = 0; i < morph.count && i * 3 + 2 < morph.positions.count ( ); i++ ) {

			int32_t v = morph.first_vertex + i;

			if ( v >= 0 && v < from.vertices.count ( ) && ( morph.positions [ i * 3 ] != 0.0f || morph.positions [ i * 3 + 1 ] != 0.0f || morph.positions [ i * 3 + 2 ] != 0.0f ) )
				state.held [ state.groups [ v ] ] = true;

		}

}

void models::thinning_mix ( const model_bind& bind, double* out ) {

	for ( int32_t i = 0; i < MODEL_INFLUENCES; i++ ) {

		stock::random_state spread = stock::random_seeded ( static_cast < uint64_t > ( bind.joints [ i ] ), static_cast < uint64_t > ( bind.skin ) );

		for ( int32_t t = 0; t < THINNING_TRAITS - THINNING_TRAIT_JOINTS; t++ )
			out [ t ] += static_cast < double > ( bind.weights [ i ] ) * stock::random_range ( spread, -1000, 1000 ) * 0.001 * THINNING_JOINTS;

	}

}

int32_t models::thinning_group ( const thinning& state, int32_t corner ) {

	return state.groups [ static_cast < int32_t > ( state.indices [ corner ] ) ];

}

void models::thinning_around ( thinning& state ) {

	stock::list < int32_t > next;

	for ( int32_t& one : state.firsts )
		one = 0;

	for ( int32_t i = 0; i < state.indices.count ( ); i++ )
		if ( state.parts [ i / 3 ] >= 0 )
			state.firsts [ thinning_group ( state, i ) + 1 ]++;

	for ( int32_t i = 1; i < state.firsts.count ( ); i++ )
		state.firsts [ i ] += state.firsts [ i - 1 ];

	next = state.firsts;

	for ( int32_t i = 0; i < state.indices.count ( ); i++ )
		if ( state.parts [ i / 3 ] >= 0 )
			state.corners [ next [ thinning_group ( state, i ) ]++ ] = i;

}

void models::thinning_kinds ( thinning& state ) {

	int32_t groups = state.firsts.count ( ) - 1;

	state.kinds.fill ( groups, thin_kind::FREE );
	state.edges.fill ( groups, thin_edges ( ) );

	for ( int32_t g = 0; g < groups; g++ ) {

		int32_t first = state.firsts [ g ];
		int32_t last = state.firsts [ g + 1 ];
		int32_t wedges [ 2 ] = { -1, -1 };
		thin_edges& own = state.edges [ g ];
		bool fixed = state.held [ g ] || last - first > THINNING_AROUND_MOST;

		for ( int32_t i = first; i < last && !fixed; i++ ) {

			int32_t corner = state.corners [ i ];
			int32_t base = corner / 3 * 3;
			int32_t wedge = static_cast < int32_t > ( state.indices [ corner ] );
			int32_t ahead = base + ( corner - base + 1 ) % 3;
			int32_t behind = base + ( corner - base + 2 ) % 3;
			int32_t matches = 0;
			int32_t alike = 0;
			int32_t returns = 0;
			bool seam = false;

			if ( wedges [ 0 ] < 0 || wedges [ 0 ] == wedge )
				wedges [ 0 ] = wedge;
			else if ( wedges [ 1 ] < 0 || wedges [ 1 ] == wedge )
				wedges [ 1 ] = wedge;
			else
				fixed = true;

			for ( int32_t k = first; k < last; k++ ) {

				int32_t other = state.corners [ k ];
				int32_t under = other / 3 * 3;
				int32_t before = under + ( other - under + 2 ) % 3;
				int32_t after = under + ( other - under + 1 ) % 3;

				if ( thinning_group ( state, before ) == thinning_group ( state, ahead ) ) {

					matches++;
					seam = state.indices [ before ] != state.indices [ ahead ] && state.indices [ other ] != state.indices [ corner ];

				}

				alike += thinning_group ( state, after ) == thinning_group ( state, ahead ) ? 1 : 0;
				returns += thinning_group ( state, after ) == thinning_group ( state, behind ) ? 1 : 0;

			}

			fixed = fixed || matches > 1 || alike > 1;

			if ( matches == 0 ) {

				own.opens++;
				own.out = thinning_group ( state, ahead );

			}

			if ( returns == 0 ) {

				own.opens++;
				own.in = thinning_group ( state, behind );

			}

			if ( seam ) {

				if ( own.seams < 2 )
					own.seam [ own.seams ] = thinning_group ( state, ahead );

				own.seams++;

			}

		}

		if ( fixed || ( own.opens != 0 && ( own.opens != 2 || own.out < 0 || own.in < 0 || wedges [ 1 ] >= 0 || own.seams > 0 ) ) )
			state.kinds [ g ] = thin_kind::FIXED;
		else if ( own.opens == 2 )
			state.kinds [ g ] = thin_kind::BORDER;
		else if ( own.seams > 0 || wedges [ 1 ] >= 0 )
			state.kinds [ g ] = own.seams == 2 && wedges [ 1 ] >= 0 ? thin_kind::SEAM : thin_kind::FIXED;

	}

}

void models::thinning_errors ( thinning& state ) {

	state.shape.fill ( state.firsts.count ( ), thin_error ( ) );
	state.looks.fill ( state.from->vertices.count ( ), thin_traits ( ) );

	for ( int32_t t = 0; t < state.parts.count ( ); t++ ) {

		if ( state.parts [ t ] < 0 )
			continue;

		const double* at [ 3 ];
		double one [ 3 ];
		double two [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			at [ k ] = state.points.data ( ) + static_cast < int64_t > ( state.indices [ t * 3 + k ] ) * 3;

		for ( int32_t i = 0; i < 3; i++ ) {

			one [ i ] = at [ 1 ] [ i ] - at [ 0 ] [ i ];
			two [ i ] = at [ 2 ] [ i ] - at [ 0 ] [ i ];

		}

		double facing [ 3 ] = { one [ 1 ] * two [ 2 ] - one [ 2 ] * two [ 1 ], one [ 2 ] * two [ 0 ] - one [ 0 ] * two [ 2 ], one [ 0 ] * two [ 1 ] - one [ 1 ] * two [ 0 ] };
		double area = stock::sqrt ( facing [ 0 ] * facing [ 0 ] + facing [ 1 ] * facing [ 1 ] + facing [ 2 ] * facing [ 2 ] );

		if ( !( area > 0.0 ) || !stock::is_finite ( area ) )
			continue;

		for ( double& value : facing )
			value /= area;

		double distance = -( facing [ 0 ] * at [ 0 ] [ 0 ] + facing [ 1 ] * at [ 0 ] [ 1 ] + facing [ 2 ] * at [ 0 ] [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			state.shape [ thinning_group ( state, t * 3 + k ) ].plane ( facing, distance, area );

		thinning_slopes ( state, t, facing, area );

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t from = thinning_group ( state, t * 3 + k );
			int32_t to = thinning_group ( state, t * 3 + ( k + 1 ) % 3 );
			const double* start = at [ k ];
			const double* end = at [ ( k + 1 ) % 3 ];
			const thin_edges& own = state.edges [ from ];
			bool open = own.out == to;
			bool seam = own.seam [ 0 ] == to || own.seam [ 1 ] == to;

			if ( !open && !seam )
				continue;

			double along [ 3 ] = { end [ 0 ] - start [ 0 ], end [ 1 ] - start [ 1 ], end [ 2 ] - start [ 2 ] };
			double wall [ 3 ] = { along [ 1 ] * facing [ 2 ] - along [ 2 ] * facing [ 1 ], along [ 2 ] * facing [ 0 ] - along [ 0 ] * facing [ 2 ], along [ 0 ] * facing [ 1 ] - along [ 1 ] * facing [ 0 ] };
			double length = stock::sqrt ( wall [ 0 ] * wall [ 0 ] + wall [ 1 ] * wall [ 1 ] + wall [ 2 ] * wall [ 2 ] );

			if ( !( length > 0.0 ) )
				continue;

			for ( double& value : wall )
				value /= length;

			double away = -( wall [ 0 ] * start [ 0 ] + wall [ 1 ] * start [ 1 ] + wall [ 2 ] * start [ 2 ] );

			state.shape [ from ].plane ( wall, away, length * length * THINNING_BORDER );
			state.shape [ to ].plane ( wall, away, length * length * THINNING_BORDER );

		}

	}

}

void models::thinning_slopes ( thinning& state, int32_t triangle, const double* facing, double area ) {

	const int32_t* corner [ 3 ] = { };
	int32_t vertices [ 3 ];
	thin_traits made;

	for ( int32_t k = 0; k < 3; k++ ) {

		vertices [ k ] = static_cast < int32_t > ( state.indices [ triangle * 3 + k ] );
		corner [ k ] = &vertices [ k ];

	}

	const double* a = state.points.data ( ) + *corner [ 0 ] * 3;
	const double* b = state.points.data ( ) + *corner [ 1 ] * 3;
	const double* c = state.points.data ( ) + *corner [ 2 ] * 3;
	double one [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	double two [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
	double across [ 3 ] = { two [ 1 ] * facing [ 2 ] - two [ 2 ] * facing [ 1 ], two [ 2 ] * facing [ 0 ] - two [ 0 ] * facing [ 2 ], two [ 0 ] * facing [ 1 ] - two [ 1 ] * facing [ 0 ] };
	double beside [ 3 ] = { facing [ 1 ] * one [ 2 ] - facing [ 2 ] * one [ 1 ], facing [ 2 ] * one [ 0 ] - facing [ 0 ] * one [ 2 ], facing [ 0 ] * one [ 1 ] - facing [ 1 ] * one [ 0 ] };

	made.weight = area;

	for ( int32_t t = 0; t < THINNING_TRAITS; t++ ) {

		double base = state.traits [ *corner [ 0 ] * THINNING_TRAITS + t ];
		double first = state.traits [ *corner [ 1 ] * THINNING_TRAITS + t ] - base;
		double second = state.traits [ *corner [ 2 ] * THINNING_TRAITS + t ] - base;
		double slope [ 3 ];

		for ( int32_t i = 0; i < 3; i++ )
			slope [ i ] = ( across [ i ] * first + beside [ i ] * second ) / area;

		double rest = base - slope [ 0 ] * a [ 0 ] - slope [ 1 ] * a [ 1 ] - slope [ 2 ] * a [ 2 ];

		made.error.plane ( slope, rest, area );

		for ( int32_t i = 0; i < 3; i++ )
			made.slopes [ t ] [ i ] = slope [ i ] * area;

		made.slopes [ t ] [ 3 ] = rest * area;

	}

	for ( int32_t v : vertices )
		state.looks [ v ].add ( made );

}

bool models::thinning_move ( const thinning& state, int32_t from, int32_t to, thin_move& out ) {

	int32_t found = 0;

	out = thin_move ( );
	out.from = from;
	out.to = to;

	for ( int32_t i = state.firsts [ from ]; i < state.firsts [ from + 1 ]; i++ ) {

		int32_t corner = state.corners [ i ];
		int32_t base = corner / 3 * 3;
		int32_t wedge = static_cast < int32_t > ( state.indices [ corner ] );

		for ( int32_t k = 0; k < 3; k++ ) {

			if ( thinning_group ( state, base + k ) != to )
				continue;

			int32_t target = static_cast < int32_t > ( state.indices [ base + k ] );
			int32_t known = 0;

			while ( known < found && out.wedges [ known ] != wedge )
				known++;

			if ( known == 2 || ( known < found && out.targets [ known ] != target ) )
				return false;

			out.wedges [ known ] = wedge;
			out.targets [ known ] = target;
			found = stock::max ( found, known + 1 );

		}

	}

	return found == ( state.kinds [ from ] == thin_kind::SEAM ? 2 : 1 );

}

double models::thinning_cost ( const thinning& state, const thin_move& move ) {

	const double* point = state.points.data ( ) + move.targets [ 0 ] * 3;
	double total = state.shape [ move.from ].at ( point );

	for ( int32_t i = 0; i < 2 && move.wedges [ i ] >= 0; i++ )
		total += state.looks [ move.wedges [ i ] ].at ( point, state.traits.data ( ) + move.targets [ i ] * THINNING_TRAITS );

	return stock::max ( total, 0.0 );

}

bool models::thinning_allowed ( const thinning& state, const thin_move& move ) {

	const double* target = state.points.data ( ) + move.targets [ 0 ] * 3;
	int32_t near [ THINNING_AROUND_MOST * 2 ];
	int32_t shared = 0;
	int32_t common = 0;
	int32_t nears = 0;
	int32_t part = -1;

	if ( state.firsts [ move.to + 1 ] - state.firsts [ move.to ] > THINNING_AROUND_MOST )
		return false;

	for ( int32_t i = state.firsts [ move.from ]; i < state.firsts [ move.from + 1 ]; i++ ) {

		int32_t corner = state.corners [ i ];
		int32_t base = corner / 3 * 3;
		bool both = false;

		part = state.parts [ base / 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t group = thinning_group ( state, base + k );
			bool known = group == move.from;

			both = both || group == move.to;

			for ( int32_t n = 0; n < nears && !known; n++ )
				known = near [ n ] == group;

			if ( !known && nears < THINNING_AROUND_MOST * 2 )
				near [ nears++ ] = group;

		}

		if ( both ) {

			shared++;

			continue;

		}

		double normals [ 2 ] [ 3 ];

		for ( int32_t turn = 0; turn < 2; turn++ ) {

			const double* at [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				at [ k ] = turn == 1 && base + k == corner ? target : state.points.data ( ) + static_cast < int64_t > ( state.indices [ base + k ] ) * 3;

			double one [ 3 ] = { at [ 1 ] [ 0 ] - at [ 0 ] [ 0 ], at [ 1 ] [ 1 ] - at [ 0 ] [ 1 ], at [ 1 ] [ 2 ] - at [ 0 ] [ 2 ] };
			double two [ 3 ] = { at [ 2 ] [ 0 ] - at [ 0 ] [ 0 ], at [ 2 ] [ 1 ] - at [ 0 ] [ 1 ], at [ 2 ] [ 2 ] - at [ 0 ] [ 2 ] };

			normals [ turn ] [ 0 ] = one [ 1 ] * two [ 2 ] - one [ 2 ] * two [ 1 ];
			normals [ turn ] [ 1 ] = one [ 2 ] * two [ 0 ] - one [ 0 ] * two [ 2 ];
			normals [ turn ] [ 2 ] = one [ 0 ] * two [ 1 ] - one [ 1 ] * two [ 0 ];

		}

		double before = 0.0;
		double after = 0.0;
		double facing = 0.0;

		for ( int32_t a = 0; a < 3; a++ ) {

			before += normals [ 0 ] [ a ] * normals [ 0 ] [ a ];
			after += normals [ 1 ] [ a ] * normals [ 1 ] [ a ];
			facing += normals [ 0 ] [ a ] * normals [ 1 ] [ a ];

		}

		if ( before > 0.0 && !( facing > THINNING_BEND * stock::sqrt ( before * after ) && after > 0.0 ) )
			return false;

	}

	for ( int32_t n = 0; n < nears; n++ ) {

		bool there = false;

		for ( int32_t i = state.firsts [ move.to ]; i < state.firsts [ move.to + 1 ] && !there && near [ n ] != move.to; i++ )
			for ( int32_t k = 0; k < 3; k++ )
				there = there || thinning_group ( state, state.corners [ i ] / 3 * 3 + k ) == near [ n ];

		common += there ? 1 : 0;

	}

	return common == shared && part >= 0 && state.left [ part ] - shared >= THINNING_PART_LEAST;

}

void models::thinning_take ( thinning& state, const thin_move& move ) {

	const int32_t both [ 2 ] = { move.from, move.to };

	for ( int32_t group : both )
		for ( int32_t i = state.firsts [ group ]; i < state.firsts [ group + 1 ]; i++ )
			for ( int32_t k = 0; k < 3; k++ )
				state.touched [ thinning_group ( state, state.corners [ i ] / 3 * 3 + k ) ] = true;

	for ( int32_t i = state.firsts [ move.from ]; i < state.firsts [ move.from + 1 ]; i++ ) {

		int32_t corner = state.corners [ i ];
		int32_t base = corner / 3 * 3;
		bool gone = false;

		for ( int32_t k = 0; k < 3; k++ )
			gone = gone || thinning_group ( state, base + k ) == move.to;

		if ( gone ) {

			state.left [ state.parts [ base / 3 ] ]--;
			state.parts [ base / 3 ] = -1;
			state.count--;

			for ( int32_t k = 0; k < 3; k++ )
				state.indices [ base + k ] = static_cast < uint32_t > ( move.targets [ 0 ] );

			continue;

		}

		state.indices [ corner ] = static_cast < uint32_t > ( static_cast < int32_t > ( state.indices [ corner ] ) == move.wedges [ 0 ] ? move.targets [ 0 ] : move.targets [ 1 ] );

	}

	state.shape [ move.to ].add ( state.shape [ move.from ] );

	for ( int32_t i = 0; i < 2 && move.wedges [ i ] >= 0; i++ )
		state.looks [ move.targets [ i ] ].add ( state.looks [ move.wedges [ i ] ] );

}

int32_t models::thinning_pass ( thinning& state, model& made, int32_t wanted ) {

	stock::list < thin_move > moves;
	int32_t taken = 0;

	thinning_around ( state );
	thinning_kinds ( state );
	thinning_settle ( state, made );

	for ( int32_t g = 0; g + 1 < state.firsts.count ( ); g++ ) {

		thin_move best;
		const thin_edges& own = state.edges [ g ];

		if ( state.kinds [ g ] == thin_kind::FIXED )
			continue;

		for ( int32_t i = state.firsts [ g ]; i < state.firsts [ g + 1 ]; i++ ) {

			for ( int32_t k = 1; k < 3; k++ ) {

				int32_t base = state.corners [ i ] / 3 * 3;
				int32_t to = thinning_group ( state, base + ( state.corners [ i ] - base + k ) % 3 );
				thin_move move;

				if ( ( state.kinds [ g ] == thin_kind::BORDER && to != own.out && to != own.in ) || ( state.kinds [ g ] == thin_kind::SEAM && to != own.seam [ 0 ] && to != own.seam [ 1 ] ) || !thinning_move ( state, g, to, move ) )
					continue;

				move.error = thinning_cost ( state, move );

				if ( move.error >= 0.0 && ( best.from < 0 || move.error < best.error ) && thinning_allowed ( state, move ) )
					best = move;

			}

		}

		if ( best.from >= 0 )
			moves.push ( best );

	}

	stock::sort_stable ( moves, [ ] ( const thin_move& a, const thin_move& b ) {

		return a.error < b.error;

	} );

	if ( moves.empty ( ) )
		return 0;

	double limit = moves [ moves.count ( ) / 3 ].error * THINNING_CLOSE + THINNING_LEAST;

	state.touched.fill ( state.firsts.count ( ), false );

	for ( int32_t i = 0; i < moves.count ( ) && state.count > wanted; i++ ) {

		if ( moves [ i ].error > limit )
			break;

		if ( state.touched [ moves [ i ].from ] || state.touched [ moves [ i ].to ] )
			continue;

		thinning_take ( state, moves [ i ] );
		taken++;

	}

	return taken;

}

void models::thinning_settle ( thinning& state, model& made ) {

	if ( !made.binds.empty ( ) )
		return;

	for ( int32_t g = 0; g + 1 < state.firsts.count ( ); g++ ) {

		if ( state.kinds [ g ] != thin_kind::FREE || state.firsts [ g ] == state.firsts [ g + 1 ] )
			continue;

		int32_t vertex = static_cast < int32_t > ( state.indices [ state.corners [ state.firsts [ g ] ] ] );
		double* now = state.points.data ( ) + static_cast < int64_t > ( vertex ) * 3;
		double wanted [ 3 ];

		if ( !thinning_best ( state, g, now, wanted ) || !thinning_fits ( state, g, now, wanted ) )
			continue;

		const double moved [ 3 ] = { wanted [ 0 ] - now [ 0 ], wanted [ 1 ] - now [ 1 ], wanted [ 2 ] - now [ 2 ] };

		thinning_shift ( state, vertex, moved, made.vertices [ vertex ] );

		for ( int32_t i = 0; i < 3; i++ ) {

			now [ i ] = wanted [ i ];
			made.vertices [ vertex ].position [ i ] = static_cast < float > ( wanted [ i ] / state.scale + state.low [ i ] );

		}

	}

}

bool models::thinning_best ( const thinning& state, int32_t group, const double* now, double* out ) {

	const thin_error& error = state.shape [ group ];
	double hold = ( error.squares [ 0 ] + error.squares [ 1 ] + error.squares [ 2 ] ) * THINNING_SETTLE_HOLD;
	double a = error.squares [ 0 ] + hold;
	double b = error.squares [ 1 ] + hold;
	double c = error.squares [ 2 ] + hold;
	double d = error.squares [ 3 ];
	double e = error.squares [ 4 ];
	double f = error.squares [ 5 ];
	double right [ 3 ];

	for ( int32_t i = 0; i < 3; i++ )
		right [ i ] = now [ i ] * hold - error.slopes [ i ];

	const double turned [ 6 ] = { b * c - f * f, a * c - e * e, a * b - d * d, e * f - d * c, d * f - b * e, d * e - a * f };
	double whole = a * turned [ 0 ] + d * turned [ 3 ] + e * turned [ 4 ];

	if ( !( whole > 0.0 ) || !stock::is_finite ( whole ) )
		return false;

	out [ 0 ] = ( turned [ 0 ] * right [ 0 ] + turned [ 3 ] * right [ 1 ] + turned [ 4 ] * right [ 2 ] ) / whole;
	out [ 1 ] = ( turned [ 3 ] * right [ 0 ] + turned [ 1 ] * right [ 1 ] + turned [ 5 ] * right [ 2 ] ) / whole;
	out [ 2 ] = ( turned [ 4 ] * right [ 0 ] + turned [ 5 ] * right [ 1 ] + turned [ 2 ] * right [ 2 ] ) / whole;

	return stock::is_finite ( out [ 0 ] ) && stock::is_finite ( out [ 1 ] ) && stock::is_finite ( out [ 2 ] );

}

bool models::thinning_fits ( const thinning& state, int32_t group, const double* now, const double* wanted ) {

	double far = 0.0;

	for ( int32_t i = 0; i < 3; i++ )
		far += ( wanted [ i ] - now [ i ] ) * ( wanted [ i ] - now [ i ] );

	for ( int32_t i = state.firsts [ group ]; i < state.firsts [ group + 1 ]; i++ ) {

		int32_t base = state.corners [ i ] / 3 * 3;
		int32_t own = state.corners [ i ] - base;
		const double* one = state.points.data ( ) + static_cast < int64_t > ( state.indices [ base + ( own + 1 ) % 3 ] ) * 3;
		const double* two = state.points.data ( ) + static_cast < int64_t > ( state.indices [ base + ( own + 2 ) % 3 ] ) * 3;
		double sides [ 2 ] [ 3 ];
		double lengths [ 2 ] = { };
		double facing = 0.0;
		double near = 0.0;

		for ( int32_t turn = 0; turn < 2; turn++ ) {

			const double* at = turn == 0 ? now : wanted;

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t next = ( k + 1 ) % 3;
				int32_t last = ( k + 2 ) % 3;

				sides [ turn ] [ k ] = ( one [ next ] - at [ next ] ) * ( two [ last ] - at [ last ] ) - ( one [ last ] - at [ last ] ) * ( two [ next ] - at [ next ] );
				lengths [ turn ] += sides [ turn ] [ k ] * sides [ turn ] [ k ];

			}

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			facing += sides [ 0 ] [ k ] * sides [ 1 ] [ k ];
			near += ( one [ k ] - now [ k ] ) * ( one [ k ] - now [ k ] );

		}

		if ( far > near * THINNING_SETTLE_FAR * THINNING_SETTLE_FAR || !( facing > THINNING_BEND * stock::sqrt ( lengths [ 0 ] * lengths [ 1 ] ) && lengths [ 1 ] > 0.0 ) )
			return false;

	}

	return true;

}

void models::thinning_shift ( thinning& state, int32_t vertex, const double* moved, model_vertex& out ) {

	const thin_traits& looks = state.looks [ vertex ];
	double changes [ THINNING_TRAIT_JOINTS ] = { };

	if ( !( looks.weight > 0.0 ) )
		return;

	for ( int32_t t = 0; t < THINNING_TRAIT_JOINTS; t++ )
		for ( int32_t i = 0; i < 3; i++ )
			changes [ t ] += looks.slopes [ t ] [ i ] * moved [ i ] / looks.weight;

	stock::vector3 normal = fitting_read ( out.normal );
	stock::vector3 turned = normal + stock::vector3 { static_cast < float > ( changes [ 0 ] / THINNING_NORMAL ), static_cast < float > ( changes [ 1 ] / THINNING_NORMAL ), static_cast < float > ( changes [ 2 ] / THINNING_NORMAL ) };

	if ( stock::dot ( normal, turned ) > 0.0f )
		fitting_write ( out.normal, stock::normalize ( turned ) );

	for ( int32_t i = 0; i < 2; i++ )
		out.uv [ i ] += static_cast < float > ( changes [ 3 + i ] / THINNING_UV );

	for ( int32_t i = 0; i < 4; i++ )
		out.tint [ i ] = model_tint ( model_tint_share ( out.tint [ i ] ) + static_cast < float > ( changes [ THINNING_TRAIT_TINT + i ] / THINNING_TINT ) );

	double* traits = state.traits.data ( ) + static_cast < int64_t > ( vertex ) * THINNING_TRAITS;

	for ( int32_t i = 0; i < 3; i++ )
		traits [ i ] = out.normal [ i ] * THINNING_NORMAL;

	for ( int32_t i = 0; i < 2; i++ )
		traits [ 3 + i ] = out.uv [ i ] * THINNING_UV;

	for ( int32_t i = 0; i < 4; i++ )
		traits [ THINNING_TRAIT_TINT + i ] = ( static_cast < double > ( model_tint_share ( out.tint [ i ] ) ) - 1.0 ) * THINNING_TINT;

}