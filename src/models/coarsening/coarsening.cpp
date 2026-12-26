#include "models/coarsening/coarsening.h"
#include "jobs/crew/crew.h"
#include "jobs/loops/loops.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void models::coarsening_levels ( model& made ) {

	coarse_welds welds;
	float size = 0.0f;

	for ( int32_t c = 0; c < 3; c++ )
		size = stock::max ( size, made.high [ c ] - made.low [ c ] );

	stock::list < coarse_mesh > works;
	jobs::pool* crew = nullptr;

	coarsening_weld ( made, welds );
	works.resize ( made.parts.count ( ) );

	for ( int32_t p = 0; p < made.parts.count ( ); p++ ) {

		if ( made.parts [ p ].index_count / 3 <= COARSENING_TRIANGLES_LEAST )
			continue;

		coarsening_begin ( made, made.indices.data ( ) + made.parts [ p ].first_index, made.parts [ p ].index_count, welds, works [ p ] );
		works [ p ].size = size;

	}

	if ( works.count ( ) > 1 )
		crew = jobs::crew_hold ( );

	if ( crew ) {

		jobs::parallel_for ( *crew, works.count ( ), 1, [ & ] ( const jobs::piece& one ) {

			int32_t p = static_cast < int32_t > ( one.begin );

			coarsening_halve ( works [ p ], made.parts [ p ] );

		} );

		jobs::crew_release ( crew );

	} else {

		for ( int32_t p = 0; p < works.count ( ); p++ )
			coarsening_halve ( works [ p ], made.parts [ p ] );

	}

	for ( int32_t p = 0; p < works.count ( ); p++ ) {

		int32_t first = made.indices.count ( );

		for ( int32_t l = 0; l < made.parts [ p ].level_count; l++ )
			made.parts [ p ].levels [ l ].first_index += first;

		for ( uint32_t vertex : works [ p ].drawn )
			made.indices.push ( vertex );

	}

}

void models::coarsening_halve ( coarse_mesh& work, model_part& part ) {

	int32_t before = part.index_count / 3;

	while ( work.whole && part.level_count < MODEL_LEVELS_MOST && before > COARSENING_TRIANGLES_LEAST ) {

		int32_t wanted = stock::max ( before / 2, COARSENING_TRIANGLES_LEAST );

		while ( coarsening_pass ( work, wanted, work.size * COARSENING_ERROR_MOST ) ) { }

		int32_t left = work.indices.count ( ) / 3;

		if ( static_cast < float > ( left ) > static_cast < float > ( before ) * COARSENING_WORTH )
			break;

		model_level& level = part.levels [ part.level_count++ ];

		level.first_index = work.drawn.count ( );
		level.index_count = left * 3;
		level.error = coarsening_error ( work );
		before = left;

		for ( int32_t corner : work.indices )
			work.drawn.push ( static_cast < uint32_t > ( work.vertices [ corner ] ) );

	}

}

void models::coarsening_weld ( const model& made, coarse_welds& out ) {

	stock::list < int32_t > slots [ 2 ];
	int32_t count = made.vertices.count ( );
	int32_t size = 16;

	while ( size < count * 2 )
		size *= 2;

	for ( stock::list < int32_t >& one : slots ) {

		one.resize ( size );

		for ( int32_t& slot : one )
			slot = COARSENING_NONE;

	}

	for ( int32_t v = 0; v < count; v++ ) {

		out.place.push ( coarsening_find ( made, slots [ 0 ], v, false ) );
		out.twin.push ( coarsening_find ( made, slots [ 1 ], v, true ) );
		out.owner.push ( COARSENING_NONE );
		out.local.push ( COARSENING_NONE );

	}

	for ( int32_t p = 0; p < made.parts.count ( ); p++ ) {

		const model_part& part = made.parts [ p ];

		for ( int32_t i = part.first_index; i < part.first_index + part.index_count; i++ ) {

			int32_t& owner = out.owner [ out.place [ static_cast < int32_t > ( made.indices [ i ] ) ] ];

			owner = owner == COARSENING_NONE || owner == p ? p : COARSENING_SHARED;

		}

	}

}

int32_t models::coarsening_find ( const model& made, stock::list < int32_t >& slots, int32_t vertex, bool whole ) {

	float key [ COARSENING_KEY ];
	int32_t size = coarsening_key ( made.vertices [ vertex ], whole, key );
	uint64_t hash = stock::hash_bytes ( key, static_cast < int64_t > ( size ) * 4 );
	int32_t slot = static_cast < int32_t > ( hash & static_cast < uint64_t > ( slots.count ( ) - 1 ) );

	while ( slots [ slot ] != COARSENING_NONE && !coarsening_same ( made, slots [ slot ], vertex, whole ) )
		slot = ( slot + 1 ) & ( slots.count ( ) - 1 );

	if ( slots [ slot ] == COARSENING_NONE )
		slots [ slot ] = vertex;

	return slots [ slot ];

}

int32_t models::coarsening_key ( const model_vertex& from, bool whole, float* out ) {

	int32_t size = whole ? COARSENING_KEY : 3;

	stock::bytes_copy ( out, &from, static_cast < int64_t > ( size ) * 4 );

	for ( int32_t i = 0; i < stock::min ( size, COARSENING_KEY_REALS ); i++ )
		out [ i ] += 0.0f;

	return size;

}

bool models::coarsening_same ( const model& made, int32_t a, int32_t b, bool whole ) {

	float first_key [ COARSENING_KEY ];
	float second_key [ COARSENING_KEY ];
	int32_t size = coarsening_key ( made.vertices [ a ], whole, first_key );

	coarsening_key ( made.vertices [ b ], whole, second_key );

	if ( !stock::bytes_equal ( first_key, second_key, static_cast < int64_t > ( size ) * 4 ) )
		return false;

	if ( !whole )
		return true;

	if ( !made.pieces.empty ( ) && made.pieces [ a ] != made.pieces [ b ] )
		return false;

	if ( !made.binds.empty ( ) && !stock::bytes_equal ( &made.binds [ a ], &made.binds [ b ], sizeof ( model_bind ) ) )
		return false;

	for ( const model_morph& one : made.morphs ) {

		int32_t first = a - one.first_vertex;
		int32_t second = b - one.first_vertex;
		bool inside = first >= 0 && first < one.count;

		if ( inside != ( second >= 0 && second < one.count ) || ( inside && !stock::bytes_equal ( one.positions.data ( ) + first * 3, one.positions.data ( ) + second * 3, 12 ) ) )
			return false;

	}

	return true;

}

void models::coarsening_begin ( const model& made, const uint32_t* corners, int32_t count, coarse_welds& welds, coarse_mesh& out ) {

	stock::list < int32_t > shown;
	stock::list < int32_t > seen;

	out.whole = &made;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t twin = welds.twin [ static_cast < int32_t > ( corners [ i ] ) ];

		if ( welds.local [ twin ] == COARSENING_NONE ) {

			welds.local [ twin ] = out.vertices.count ( );
			out.vertices.push ( twin );
			out.places.push ( COARSENING_NONE );

		}

		shown.push ( welds.local [ twin ] );

	}

	for ( int32_t vertex : out.vertices )
		welds.local [ vertex ] = COARSENING_NONE;

	for ( int32_t c = 0; c < out.vertices.count ( ); c++ ) {

		int32_t place = welds.place [ out.vertices [ c ] ];

		if ( welds.local [ place ] == COARSENING_NONE ) {

			coarse_place spot;

			stock::bytes_copy ( &spot.at, made.vertices [ place ].position, 12 );
			spot.vertex = place;
			spot.fixed = welds.owner [ place ] == COARSENING_SHARED;
			welds.local [ place ] = out.spots.count ( );
			out.spots.push ( spot );

		}

		out.places [ c ] = welds.local [ place ];

	}

	for ( const coarse_place& spot : out.spots )
		welds.local [ spot.vertex ] = COARSENING_NONE;

	for ( int32_t i = 0; i + 2 < shown.count ( ); i += 3 ) {

		int32_t a = out.places [ shown [ i ] ];
		int32_t b = out.places [ shown [ i + 1 ] ];
		int32_t c = out.places [ shown [ i + 2 ] ];

		if ( a == b || b == c || c == a )
			continue;

		stock::vector3 across = stock::cross ( out.spots [ b ].at - out.spots [ a ].at, out.spots [ c ].at - out.spots [ a ].at );
		float area = stock::length ( across );

		for ( int32_t k = 0; k < 3; k++ ) {

			seen.push ( shown [ i + k ] );

			if ( area > 0.0f )
				coarsening_plane ( out.spots [ out.places [ shown [ i + k ] ] ], across * ( 1.0f / area ), out.spots [ a ].at, static_cast < double > ( area ) * 0.5 );

		}

	}

	out.indices = stock::move ( seen );
	coarsening_around ( out );
	coarsening_edges ( out );

}

void models::coarsening_around ( coarse_mesh& made ) {

	made.firsts.clear ( );
	made.around.resize ( made.indices.count ( ) );

	for ( int32_t p = 0; p <= made.spots.count ( ); p++ )
		made.firsts.push ( 0 );

	for ( int32_t corner : made.indices )
		made.firsts [ made.places [ corner ] ]++;

	for ( int32_t p = 1; p <= made.spots.count ( ); p++ )
		made.firsts [ p ] += made.firsts [ p - 1 ];

	for ( int32_t i = made.indices.count ( ) - 1; i >= 0; i-- )
		made.around [ --made.firsts [ made.places [ made.indices [ i ] ] ] ] = i / 3;

}

void models::coarsening_edges ( coarse_mesh& made ) {

	for ( int32_t i = 0; i < made.indices.count ( ); i++ ) {

		int32_t triangle = i / 3;
		int32_t first = made.indices [ i ];
		int32_t second = made.indices [ triangle * 3 + ( i + 1 ) % 3 ];
		int32_t third = made.indices [ triangle * 3 + ( i + 2 ) % 3 ];
		coarse_place& from = made.spots [ made.places [ first ] ];
		coarse_place& to = made.spots [ made.places [ second ] ];
		int32_t sharing = 0;
		bool seam = false;

		for ( int32_t t = made.firsts [ made.places [ first ] ]; t < made.firsts [ made.places [ first ] + 1 ]; t++ ) {

			int32_t other = made.around [ t ];
			int32_t side = coarsening_side ( made, other, made.places [ second ] );

			if ( side < 0 )
				continue;

			sharing++;
			seam = seam || made.indices [ side ] != second || made.indices [ coarsening_side ( made, other, made.places [ first ] ) ] != first;

		}

		from.border = from.border || sharing == 1;
		to.border = to.border || sharing == 1;
		from.fixed = from.fixed || sharing > 2;
		to.fixed = to.fixed || sharing > 2;

		if ( sharing == 2 && !seam )
			continue;

		stock::vector3 edge = to.at - from.at;
		stock::vector3 across = stock::cross ( edge, stock::cross ( edge, made.spots [ made.places [ third ] ].at - from.at ) );
		float length = stock::length ( across );

		if ( length <= 0.0f )
			continue;

		double weight = static_cast < double > ( stock::dot ( edge, edge ) ) * COARSENING_EDGE_WEIGHT;

		coarsening_plane ( from, across * ( 1.0f / length ), from.at, weight );
		coarsening_plane ( to, across * ( 1.0f / length ), from.at, weight );

	}

}

void models::coarsening_plane ( coarse_place& into, stock::vector3 normal, stock::vector3 at, double weight ) {

	const double plane [ 4 ] = { static_cast < double > ( normal.x ), static_cast < double > ( normal.y ), static_cast < double > ( normal.z ), -static_cast < double > ( stock::dot ( normal, at ) ) };
	int32_t slot = 0;

	for ( int32_t r = 0; r < 4; r++ )
		for ( int32_t c = r; c < 4; c++ )
			into.quadric [ slot++ ] += plane [ r ] * plane [ c ] * weight;

	into.weight += weight;

}

int32_t models::coarsening_side ( const coarse_mesh& made, int32_t triangle, int32_t place ) {

	for ( int32_t i = triangle * 3; i < triangle * 3 + 3; i++ )
		if ( made.places [ made.indices [ i ] ] == place )
			return i;

	return COARSENING_NONE;

}

int32_t models::coarsening_corner ( const coarse_mesh& made, int32_t corner, int32_t to ) {

	int32_t from = made.places [ corner ];
	int32_t found = COARSENING_NONE;

	for ( int32_t t = made.firsts [ from ]; t < made.firsts [ from + 1 ]; t++ ) {

		int32_t side = coarsening_side ( made, made.around [ t ], to );

		if ( side < 0 || made.indices [ coarsening_side ( made, made.around [ t ], from ) ] != corner )
			continue;

		if ( found != COARSENING_NONE && found != made.indices [ side ] )
			return COARSENING_NONE;

		found = made.indices [ side ];

	}

	return found;

}

bool models::coarsening_allowed ( const coarse_mesh& made, int32_t from, int32_t to ) {

	int32_t ring [ COARSENING_AROUND_MOST * 2 ];
	int32_t neighbors = 0;
	int32_t sharing = 0;
	int32_t common = 0;

	if ( made.spots [ from ].fixed || made.firsts [ from + 1 ] - made.firsts [ from ] > COARSENING_AROUND_MOST )
		return false;

	for ( int32_t t = made.firsts [ from ]; t < made.firsts [ from + 1 ]; t++ ) {

		int32_t triangle = made.around [ t ];
		int32_t own = coarsening_side ( made, triangle, from );
		stock::vector3 at [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t place = made.places [ made.indices [ triangle * 3 + k ] ];
			bool known = place == from || place == to;

			for ( int32_t r = 0; r < neighbors && !known; r++ )
				known = ring [ r ] == place;

			if ( !known )
				ring [ neighbors++ ] = place;

			at [ k ] = made.spots [ place ].at;

		}

		if ( coarsening_side ( made, triangle, to ) >= 0 ) {

			sharing++;

			continue;

		}

		if ( coarsening_corner ( made, made.indices [ own ], to ) == COARSENING_NONE )
			return false;

		stock::vector3 before = stock::cross ( at [ 1 ] - at [ 0 ], at [ 2 ] - at [ 0 ] );

		at [ own - triangle * 3 ] = made.spots [ to ].at;

		stock::vector3 after = stock::cross ( at [ 1 ] - at [ 0 ], at [ 2 ] - at [ 0 ] );

		if ( stock::dot ( before, after ) <= stock::length ( before ) * stock::length ( after ) * COARSENING_TURN_LEAST )
			return false;

	}

	for ( int32_t r = 0; r < neighbors; r++ )
		common += coarsening_meet ( made, ring [ r ], to ) ? 1 : 0;

	return common == sharing && sharing == ( made.spots [ from ].border ? 1 : 2 );

}

bool models::coarsening_meet ( const coarse_mesh& made, int32_t a, int32_t b ) {

	if ( made.firsts [ a + 1 ] - made.firsts [ a ] > made.firsts [ b + 1 ] - made.firsts [ b ] )
		stock::swap ( a, b );

	for ( int32_t t = made.firsts [ a ]; t < made.firsts [ a + 1 ]; t++ )
		if ( coarsening_side ( made, made.around [ t ], b ) >= 0 )
			return true;

	return false;

}

double models::coarsening_cost ( const coarse_mesh& made, const coarse_place& from, const coarse_place& to ) {

	const double at [ 4 ] = { static_cast < double > ( to.at.x ), static_cast < double > ( to.at.y ), static_cast < double > ( to.at.z ), 1.0 };
	double sum = 0.0;
	int32_t slot = 0;

	for ( int32_t r = 0; r < 4; r++ )
		for ( int32_t c = r; c < 4; c++, slot++ )
			sum += ( from.quadric [ slot ] + to.quadric [ slot ] ) * at [ r ] * at [ c ] * ( r == c ? 1.0 : 2.0 );

	const float all = 1.0f;
	double moved = static_cast < double > ( coarsening_pulled ( *made.whole, from.vertex, &to.vertex, &all, 1 ) * stock::length ( to.at - from.at ) );

	for ( const model_morph& one : made.whole->morphs )
		moved = stock::max ( moved, static_cast < double > ( stock::length ( coarsening_morphed ( one, from.vertex ) - coarsening_morphed ( one, to.vertex ) ) ) );

	return stock::max ( sum, 0.0 ) / stock::max ( from.weight + to.weight, 0.000000000001 ) + moved * moved;

}

float models::coarsening_weight ( const model_bind& from, int32_t joint ) {

	float sum = 0.0f;

	for ( int32_t i = 0; i < MODEL_INFLUENCES; i++ )
		sum += from.joints [ i ] == joint ? from.weights [ i ] : 0.0f;

	return sum;

}

float models::coarsening_pulled ( const model& made, int32_t vertex, const int32_t* others, const float* shares, int32_t count ) {

	float apart = 0.0f;

	for ( int32_t i = 0; !made.binds.empty ( ) && i < MODEL_INFLUENCES; i++ ) {

		const model_bind& was = made.binds [ vertex ];
		float left = was.weights [ i ];

		for ( int32_t k = 0; k < count && left > 0.0f; k++ )
			left -= shares [ k ] * coarsening_weight ( made.binds [ others [ k ] ], was.joints [ i ] );

		apart += stock::max ( left, 0.0f );

	}

	return apart;

}

stock::vector3 models::coarsening_morphed ( const model_morph& by, int32_t vertex ) {

	stock::vector3 made;

	if ( vertex >= by.first_vertex && vertex < by.first_vertex + by.count )
		stock::bytes_copy ( &made, by.positions.data ( ) + ( vertex - by.first_vertex ) * 3, 12 );

	return made;

}

float models::coarsening_posed ( const coarse_mesh& made, int32_t vertex, const int32_t* corners, const float* shares, float wide ) {

	const float all = 1.0f;
	float span = 0.0f;

	for ( int32_t k = 0; k < 3; k++ )
		span = stock::max ( span, coarsening_pulled ( *made.whole, corners [ k ], &corners [ ( k + 1 ) % 3 ], &all, 1 ) );

	float far = coarsening_pulled ( *made.whole, vertex, corners, shares, 3 ) * made.size + span * wide * 0.25f;

	for ( const model_morph& one : made.whole->morphs ) {

		stock::vector3 gap = coarsening_morphed ( one, vertex );

		for ( int32_t k = 0; k < 3; k++ )
			gap = gap - coarsening_morphed ( one, corners [ k ] ) * shares [ k ];

		far = stock::max ( far, stock::length ( gap ) );

	}

	return far;

}

float models::coarsening_apart ( const coarse_mesh& made, int32_t from, int32_t to ) {

	const coarse_place& spot = made.spots [ from ];
	bool covered = false;
	float far = 0.0f;

	for ( int32_t c = made.firsts [ from ]; c < made.firsts [ from + 1 ]; c++ ) {

		int32_t corner = made.indices [ coarsening_side ( made, made.around [ c ], from ) ];
		int32_t mate = coarsening_corner ( made, corner, to );
		const model_vertex& was = made.whole->vertices [ made.vertices [ corner ] ];
		float nearest = -1.0f;
		float slid = 0.0f;

		for ( int32_t t = made.firsts [ from ]; t < made.firsts [ from + 1 ]; t++ ) {

			int32_t triangle = made.around [ t ];
			int32_t own = coarsening_side ( made, triangle, from );

			if ( made.indices [ own ] != corner || coarsening_side ( made, triangle, to ) >= 0 )
				continue;

			const model_vertex* points [ 3 ];
			int32_t corners [ 3 ];
			stock::vector3 at [ 3 ];

			for ( int32_t k = 0; k < 3; k++ ) {

				corners [ k ] = made.vertices [ triangle * 3 + k == own ? mate : made.indices [ triangle * 3 + k ] ];
				points [ k ] = &made.whole->vertices [ corners [ k ] ];
				stock::bytes_copy ( &at [ k ], points [ k ]->position, 12 );

			}

			stock::vector3 shares = coarsening_nearest ( spot.at, at [ 0 ], at [ 1 ], at [ 2 ] );
			stock::vector3 gap = at [ 0 ] * shares.x + at [ 1 ] * shares.y + at [ 2 ] * shares.z - spot.at;
			float away = stock::length ( gap );

			if ( nearest >= 0.0f && away >= nearest )
				continue;

			float wide = stock::max ( stock::length ( at [ 1 ] - at [ 0 ] ), stock::length ( at [ 2 ] - at [ 0 ] ) );
			float drawn = 0.0f;
			float moved = 0.0f;
			float turned = 0.0f;
			float stained = 0.0f;

			for ( int32_t a = 0; a < 2; a++ ) {

				float met = points [ 0 ]->uv [ a ] * shares.x + points [ 1 ]->uv [ a ] * shares.y + points [ 2 ]->uv [ a ] * shares.z - was.uv [ a ];

				moved += met * met;
				drawn = stock::max ( drawn, stock::max ( stock::abs ( points [ 1 ]->uv [ a ] - points [ 0 ]->uv [ a ] ), stock::abs ( points [ 2 ]->uv [ a ] - points [ 0 ]->uv [ a ] ) ) );

			}

			for ( int32_t a = 0; a < 3; a++ ) {

				float met = points [ 0 ]->normal [ a ] * shares.x + points [ 1 ]->normal [ a ] * shares.y + points [ 2 ]->normal [ a ] * shares.z - was.normal [ a ];

				turned += met * met;

			}

			for ( int32_t a = 0; a < 4; a++ ) {

				float met = model_tint_share ( points [ 0 ]->tint [ a ] ) * shares.x + model_tint_share ( points [ 1 ]->tint [ a ] ) * shares.y + model_tint_share ( points [ 2 ]->tint [ a ] ) * shares.z - model_tint_share ( was.tint [ a ] );

				stained += met * met;

			}

			nearest = away;
			slid = stock::max ( drawn > 0.0f ? stock::sqrt ( moved ) * wide / drawn : 0.0f, stock::sqrt ( turned ) * wide * made.turns );
			slid = stock::max ( slid, stock::max ( stock::sqrt ( stained ) - COARSENING_TINT_LEAST, 0.0f ) * wide * COARSENING_TINT );
			slid = stock::max ( slid, coarsening_posed ( made, made.vertices [ corner ], corners, &shares.x, wide ) );

		}

		covered = covered || nearest >= 0.0f;
		far = stock::max ( far, stock::max ( nearest, slid ) );

	}

	if ( spot.border )
		far = stock::max ( far, coarsening_rim ( made, from, to ) );

	return covered ? far : stock::max ( far, coarsening_lost ( made, from, to ) );

}

float models::coarsening_rim ( const coarse_mesh& made, int32_t from, int32_t to ) {

	stock::vector3 at = made.spots [ from ].at;
	stock::vector3 end = made.spots [ to ].at;
	float far = 0.0f;

	for ( int32_t t = made.firsts [ from ]; t < made.firsts [ from + 1 ]; t++ ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t place = made.places [ made.indices [ made.around [ t ] * 3 + k ] ];
			int32_t sharing = 0;

			if ( place == from || place == to )
				continue;

			for ( int32_t o = made.firsts [ from ]; o < made.firsts [ from + 1 ]; o++ )
				sharing += coarsening_side ( made, made.around [ o ], place ) >= 0 ? 1 : 0;

			if ( sharing != 1 )
				continue;

			stock::vector3 along = made.spots [ place ].at - end;
			float long_square = stock::dot ( along, along );
			float share = long_square > 0.0f ? stock::clamp ( stock::dot ( at - end, along ) / long_square, 0.0f, 1.0f ) : 0.0f;

			far = stock::max ( far, stock::length ( end + along * share - at ) );

		}

	}

	return far;

}

float models::coarsening_lost ( const coarse_mesh& made, int32_t from, int32_t to ) {

	float nearest = -1.0f;
	float wide = 0.0f;

	for ( int32_t t = made.firsts [ to ]; t < made.firsts [ to + 1 ]; t++ ) {

		int32_t triangle = made.around [ t ];
		stock::vector3 at [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			at [ k ] = made.spots [ made.places [ made.indices [ triangle * 3 + k ] ] ].at;

		if ( coarsening_side ( made, triangle, from ) >= 0 ) {

			for ( int32_t k = 0; k < 3; k++ )
				wide = stock::max ( wide, stock::length ( at [ ( k + 1 ) % 3 ] - at [ k ] ) );

			continue;

		}

		stock::vector3 shares = coarsening_nearest ( made.spots [ from ].at, at [ 0 ], at [ 1 ], at [ 2 ] );
		float away = stock::length ( at [ 0 ] * shares.x + at [ 1 ] * shares.y + at [ 2 ] * shares.z - made.spots [ from ].at );

		nearest = nearest < 0.0f ? away : stock::min ( nearest, away );

	}

	return nearest < 0.0f ? wide : nearest;

}

stock::vector3 models::coarsening_nearest ( stock::vector3 at, stock::vector3 a, stock::vector3 b, stock::vector3 c ) {

	stock::vector3 ab = b - a;
	stock::vector3 ac = c - a;
	stock::vector3 ap = at - a;
	float d1 = stock::dot ( ab, ap );
	float d2 = stock::dot ( ac, ap );

	if ( d1 <= 0.0f && d2 <= 0.0f )
		return { 1.0f, 0.0f, 0.0f };

	float d3 = stock::dot ( ab, at - b );
	float d4 = stock::dot ( ac, at - b );

	if ( d3 >= 0.0f && d4 <= d3 )
		return { 0.0f, 1.0f, 0.0f };

	float outside_c = d1 * d4 - d3 * d2;

	if ( outside_c <= 0.0f && d1 >= 0.0f && d3 <= 0.0f )
		return { 1.0f - d1 / ( d1 - d3 ), d1 / ( d1 - d3 ), 0.0f };

	float d5 = stock::dot ( ab, at - c );
	float d6 = stock::dot ( ac, at - c );

	if ( d6 >= 0.0f && d5 <= d6 )
		return { 0.0f, 0.0f, 1.0f };

	float outside_b = d5 * d2 - d1 * d6;

	if ( outside_b <= 0.0f && d2 >= 0.0f && d6 <= 0.0f )
		return { 1.0f - d2 / ( d2 - d6 ), 0.0f, d2 / ( d2 - d6 ) };

	float outside_a = d3 * d6 - d5 * d4;

	if ( outside_a <= 0.0f && d4 >= d3 && d5 >= d6 ) {

		float share = ( d4 - d3 ) / ( d4 - d3 + d5 - d6 );

		return { 0.0f, 1.0f - share, share };

	}

	float whole = 1.0f / ( outside_a + outside_b + outside_c );

	return { outside_a * whole, outside_b * whole, outside_c * whole };

}

bool models::coarsening_pass ( coarse_mesh& made, int32_t wanted, float most ) {

	stock::list < uint64_t > keys;
	stock::list < int32_t > order;
	int32_t left = made.indices.count ( ) / 3;
	int32_t joined = 0;

	if ( left <= wanted )
		return false;

	for ( int32_t p = 0; p < made.spots.count ( ); p++ ) {

		coarse_place& spot = made.spots [ p ];

		spot.touched = false;

		if ( spot.stale )
			coarsening_choose ( made, p );

		if ( spot.toward == COARSENING_NONE )
			continue;

		keys.push ( stock::float_bits ( static_cast < float > ( spot.cheapest ) ) );
		order.push ( p );

	}

	stock::sort_by_keys ( keys, order );

	for ( int32_t i = 0; i < order.count ( ) && left > wanted && ( joined == 0 || i < order.count ( ) / 3 + 1 ); i++ ) {

		int32_t from = order [ i ];
		int32_t to = made.spots [ from ].toward;
		bool busy = made.spots [ from ].touched || made.spots [ to ].touched;

		if ( busy )
			continue;

		if ( made.spots [ from ].apart < 0.0f )
			made.spots [ from ].apart = coarsening_apart ( made, from, to );

		float off = made.spots [ from ].off + made.spots [ from ].apart;

		if ( off > most )
			continue;

		left -= made.spots [ from ].border ? 1 : 2;
		joined++;
		coarsening_join ( made, from, to, off );

	}

	if ( joined == 0 )
		return false;

	int32_t kept = 0;

	for ( int32_t i = 0; i < made.indices.count ( ); i += 3 ) {

		int32_t a = made.places [ made.indices [ i ] ];
		int32_t b = made.places [ made.indices [ i + 1 ] ];
		int32_t c = made.places [ made.indices [ i + 2 ] ];

		if ( a == b || b == c || c == a )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			made.indices [ kept++ ] = made.indices [ i + k ];

	}

	made.indices.resize ( kept );
	coarsening_around ( made );
	coarsening_stale ( made );

	return true;

}

void models::coarsening_choose ( coarse_mesh& made, int32_t place ) {

	coarse_place& spot = made.spots [ place ];

	spot.stale = false;
	spot.toward = COARSENING_NONE;
	spot.cheapest = 0.0;
	spot.apart = -1.0f;

	for ( int32_t t = made.firsts [ place ]; t < made.firsts [ place + 1 ] && !spot.fixed; t++ ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t to = made.places [ made.indices [ made.around [ t ] * 3 + k ] ];

			if ( to == place || to == spot.toward )
				continue;

			double cost = coarsening_cost ( made, spot, made.spots [ to ] );

			if ( ( spot.toward == COARSENING_NONE || cost < spot.cheapest ) && coarsening_allowed ( made, place, to ) ) {

				spot.cheapest = cost;
				spot.toward = to;

			}

		}

	}

}

void models::coarsening_stale ( coarse_mesh& made ) {

	for ( int32_t p = 0; p < made.spots.count ( ); p++ ) {

		coarse_place& spot = made.spots [ p ];

		spot.stale = spot.stale || spot.touched;

		for ( int32_t t = made.firsts [ p ]; t < made.firsts [ p + 1 ] && !spot.stale; t++ )
			for ( int32_t k = 0; k < 3; k++ )
				spot.stale = spot.stale || made.spots [ made.places [ made.indices [ made.around [ t ] * 3 + k ] ] ].touched;

	}

}

void models::coarsening_join ( coarse_mesh& made, int32_t from, int32_t to, float off ) {

	const int32_t ends [ 2 ] = { from, to };
	int32_t turned [ COARSENING_AROUND_MOST ];
	coarse_place& kept = made.spots [ to ];
	int32_t first = made.firsts [ from ];
	int32_t count = made.firsts [ from + 1 ] - first;

	for ( int32_t t = 0; t < count; t++ )
		turned [ t ] = coarsening_corner ( made, made.indices [ coarsening_side ( made, made.around [ first + t ], from ) ], to );

	for ( int32_t place : ends )
		for ( int32_t t = made.firsts [ place ]; t < made.firsts [ place + 1 ]; t++ )
			for ( int32_t k = 0; k < 3; k++ )
				made.spots [ made.places [ made.indices [ made.around [ t ] * 3 + k ] ] ].touched = true;

	for ( int32_t t = 0; t < count; t++ )
		made.indices [ coarsening_side ( made, made.around [ first + t ], from ) ] = turned [ t ];

	for ( int32_t q = 0; q < COARSENING_QUADRIC; q++ )
		kept.quadric [ q ] += made.spots [ from ].quadric [ q ];

	kept.weight += made.spots [ from ].weight;
	kept.off = stock::max ( kept.off, off );

}

float models::coarsening_error ( const coarse_mesh& made ) {

	float most = 0.0f;

	for ( const coarse_place& one : made.spots )
		most = stock::max ( most, one.off );

	return most;

}