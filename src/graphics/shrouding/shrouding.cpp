#include "graphics/shrouding/shrouding.h"
#include "stock/math/scalar/scalar.h"

bool graphics::shrouding_begin ( shroud& state, const float* matrix, const float* eye ) {

	const int32_t from [ 3 ] = { 0, 1, 3 };

	state.on = false;
	state.drawn = 0;
	state.boxes.clear ( );
	state.eye = { eye [ 0 ], eye [ 1 ], eye [ 2 ] };

	for ( int32_t i = 0; i < 3; i++ ) {

		state.rows [ i ] = { matrix [ from [ i ] ], matrix [ 4 + from [ i ] ], matrix [ 8 + from [ i ] ] };
		state.lengths [ i ] = stock::length ( state.rows [ i ] );

		float left = stock::abs ( stock::dot ( state.rows [ i ], state.eye ) + matrix [ 12 + from [ i ] ] );

		if ( state.lengths [ i ] <= 0.0f || left > 0.001f * state.lengths [ i ] * ( 1.0f + stock::length ( state.eye ) ) )
			return false;

	}

	stock::vector3 side = stock::cross ( state.rows [ 1 ], state.rows [ 2 ] );
	float whole = stock::dot ( state.rows [ 0 ], side );

	if ( stock::abs ( whole ) < 0.000001f )
		return false;

	state.across = side * ( 1.0f / whole );
	state.up = stock::cross ( state.rows [ 2 ], state.rows [ 0 ] ) * ( 1.0f / whole );
	state.ahead = stock::cross ( state.rows [ 0 ], state.rows [ 1 ] ) * ( 1.0f / whole );

	for ( int32_t i = 0; i < 2; i++ ) {

		float kept = i == 0 ? 0.0f : 1.0f;
		float turned = i == 0 ? 1.0f : -1.0f;

		state.clip_turns [ i ] = { matrix [ 3 ] * kept + matrix [ 2 ] * turned, matrix [ 7 ] * kept + matrix [ 6 ] * turned, matrix [ 11 ] * kept + matrix [ 10 ] * turned };
		state.clip_places [ i ] = matrix [ 15 ] * kept + matrix [ 14 ] * turned + stock::dot ( state.clip_turns [ i ], state.eye );

	}

	state.cells.fill ( SHROUD_WIDE * SHROUD_HIGH, 0.0f );
	state.on = true;

	return true;

}

float graphics::shrouding_weight ( const shroud& state, const shroud_box& box ) {

	stock::vector3 toward = state.eye - box.middle;
	stock::vector3 nearest = box.middle;
	float widest = 0.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		float long_by = stock::dot ( box.sides [ i ], box.sides [ i ] );

		if ( long_by <= 0.0f )
			return 0.0f;

		nearest = nearest + box.sides [ i ] * stock::clamp ( stock::dot ( toward, box.sides [ i ] ) / long_by, -0.5f, 0.5f );
		widest = stock::max ( widest, stock::length ( stock::cross ( box.sides [ i ], box.sides [ ( i + 1 ) % 3 ] ) ) );

	}

	stock::vector3 away = nearest - state.eye;

	return widest / stock::max ( stock::dot ( away, away ), 0.0001f );

}

void graphics::shrouding_offer ( shroud& state, shroud_box& box ) {

	box.weight = shrouding_weight ( state, box );

	if ( box.weight < SHROUD_LEAST || ( state.boxes.count ( ) == SHROUD_BOXES && box.weight <= state.boxes [ SHROUD_BOXES - 1 ].weight ) )
		return;

	if ( state.boxes.count ( ) < SHROUD_BOXES )
		state.boxes.push ( box );

	int32_t at = state.boxes.count ( ) - 1;

	for ( ; at > 0 && state.boxes [ at - 1 ].weight < box.weight; at-- )
		state.boxes [ at ] = state.boxes [ at - 1 ];

	state.boxes [ at ] = box;

}

void graphics::shrouding_offer_core ( shroud& state, const float* model, stock::vector3 low, stock::vector3 high ) {

	stock::vector3 middle = ( low + high ) * 0.5f;
	stock::vector3 size = high - low;
	const stock::vector3 across = { model [ 0 ], model [ 1 ], model [ 2 ] };
	const stock::vector3 up = { model [ 4 ], model [ 5 ], model [ 6 ] };
	const stock::vector3 ahead = { model [ 8 ], model [ 9 ], model [ 10 ] };
	shroud_box box;

	box.middle = stock::vector3 { model [ 12 ], model [ 13 ], model [ 14 ] } + across * middle.x + up * middle.y + ahead * middle.z;
	box.sides [ 0 ] = across * size.x;
	box.sides [ 1 ] = up * size.y;
	box.sides [ 2 ] = ahead * size.z;
	shrouding_offer ( state, box );

}

graphics::shroud_slope graphics::shrouding_slope ( const shroud& state, stock::vector3 turn, float scale ) {

	return { stock::dot ( turn, state.ahead ) * scale, stock::dot ( turn, state.across ) * scale, stock::dot ( turn, state.up ) * scale };

}

float graphics::shrouding_at ( const shroud_slope& of, int32_t column, int32_t row ) {

	return of.start + of.across * ( 2.0f * static_cast < float > ( column ) / SHROUD_WIDE - 1.0f ) + of.up * ( 2.0f * static_cast < float > ( row ) / SHROUD_HIGH - 1.0f );

}

bool graphics::shrouding_span ( const shroud& state, const shroud_box& box, int32_t* low, int32_t* high ) {

	const int32_t sizes [ 2 ] = { SHROUD_WIDE, SHROUD_HIGH };
	stock::vector3 middle = box.middle - state.eye;
	float least [ 2 ] = { 1.0f, 1.0f };
	float most [ 2 ] = { -1.0f, -1.0f };
	bool behind = false;

	for ( int32_t c = 0; c < 8; c++ ) {

		stock::vector3 corner = middle + box.sides [ 0 ] * ( c & 1 ? 0.5f : -0.5f ) + box.sides [ 1 ] * ( c & 2 ? 0.5f : -0.5f ) + box.sides [ 2 ] * ( c & 4 ? 0.5f : -0.5f );
		float away = stock::dot ( state.rows [ 2 ], corner );

		if ( away < 0.0001f ) {

			behind = true;

			continue;

		}

		for ( int32_t i = 0; i < 2; i++ ) {

			float at = stock::dot ( state.rows [ i ], corner ) / away;

			least [ i ] = stock::min ( least [ i ], at );
			most [ i ] = stock::max ( most [ i ], at );

		}

	}

	for ( int32_t i = 0; i < 2; i++ ) {

		float size = static_cast < float > ( sizes [ i ] );

		low [ i ] = behind ? 0 : static_cast < int32_t > ( stock::floor ( stock::clamp ( least [ i ] * 0.5f + 0.5f, 0.0f, 1.0f ) * size ) );
		high [ i ] = behind ? sizes [ i ] : stock::min ( static_cast < int32_t > ( stock::floor ( stock::clamp ( most [ i ] * 0.5f + 0.5f, 0.0f, 1.0f ) * size ) ) + 1, sizes [ i ] );

		if ( low [ i ] >= high [ i ] )
			return false;

	}

	return true;

}

void graphics::shrouding_edge ( const shroud_slope* fronts, int32_t front_count, const shroud_slope* backs, int32_t back_count, int32_t row, int32_t first, int32_t last, shroud_edge& out ) {

	for ( int32_t f = 0; f < front_count; f++ )
		for ( int32_t x = first; x <= last; x++ )
			out.fronts [ f ] [ x ] = shrouding_at ( fronts [ f ], x, row );

	for ( int32_t x = first; x <= last; x++ ) {

		out.entry [ x ] = out.fronts [ 0 ] [ x ];
		out.leave [ x ] = 0.0f;

	}

	for ( int32_t f = 1; f < front_count; f++ )
		for ( int32_t x = first; x <= last; x++ )
			out.entry [ x ] = stock::min ( out.entry [ x ], out.fronts [ f ] [ x ] );

	for ( int32_t b = 0; b < back_count; b++ )
		for ( int32_t x = first; x <= last; x++ )
			out.leave [ x ] = stock::max ( out.leave [ x ], shrouding_at ( backs [ b ], x, row ) );

}

bool graphics::shrouding_draw ( shroud& state, const shroud_box& box ) {

	stock::vector3 middle = box.middle - state.eye;
	shroud_slope fronts [ SHROUD_FRONTS ];
	shroud_slope backs [ 6 ];
	int32_t front_count = 0;
	int32_t back_count = 0;
	int32_t low [ 2 ] = { };
	int32_t high [ 2 ] = { };

	if ( stock::dot ( box.sides [ 0 ], stock::cross ( box.sides [ 1 ], box.sides [ 2 ] ) ) <= 0.0f )
		return false;

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::vector3 turn = stock::cross ( box.sides [ ( i + 1 ) % 3 ], box.sides [ ( i + 2 ) % 3 ] );
		float place = stock::dot ( turn, middle );
		float half = stock::abs ( stock::dot ( turn, box.sides [ i ] ) ) * 0.5f;

		if ( stock::abs ( stock::abs ( place ) - half ) < half * 0.0001f )
			return false;

		if ( stock::abs ( place ) < half ) {

			backs [ back_count++ ] = shrouding_slope ( state, turn, 1.0f / ( place + half ) );
			backs [ back_count++ ] = shrouding_slope ( state, turn, 1.0f / ( place - half ) );

			continue;

		}

		float near_by = place > 0.0f ? place - half : place + half;
		float far_by = place > 0.0f ? place + half : place - half;

		fronts [ front_count++ ] = shrouding_slope ( state, turn, 1.0f / near_by );
		backs [ back_count++ ] = shrouding_slope ( state, turn, 1.0f / far_by );

	}

	if ( front_count == 0 || !shrouding_span ( state, box, low, high ) )
		return false;

	shroud_slope clips [ 2 ];
	shroud_edge edges [ 2 ];

	for ( int32_t c = 0; c < 2; c++ )
		clips [ c ] = shrouding_slope ( state, state.clip_turns [ c ], 1.0f );

	shrouding_edge ( fronts, front_count, backs, back_count, low [ 1 ], low [ 0 ], high [ 0 ], edges [ 0 ] );

	for ( int32_t y = low [ 1 ]; y < high [ 1 ]; y++ ) {

		const shroud_edge& below = edges [ ( y - low [ 1 ] ) & 1 ];
		shroud_edge& above = edges [ ( y - low [ 1 ] + 1 ) & 1 ];
		float* cells = state.cells.data ( ) + y * SHROUD_WIDE;

		shrouding_edge ( fronts, front_count, backs, back_count, y + 1, low [ 0 ], high [ 0 ], above );

		for ( int32_t x = low [ 0 ]; x < high [ 0 ]; x++ ) {

			float entry = stock::min ( stock::min ( below.entry [ x ], below.entry [ x + 1 ] ), stock::min ( above.entry [ x ], above.entry [ x + 1 ] ) );
			bool covered = below.entry [ x ] >= below.leave [ x ] && below.entry [ x + 1 ] >= below.leave [ x + 1 ] && above.entry [ x ] >= above.leave [ x ] && above.entry [ x + 1 ] >= above.leave [ x + 1 ];

			if ( !covered || entry <= cells [ x ] )
				continue;

			float nearest = stock::max ( stock::max ( below.fronts [ 0 ] [ x ], below.fronts [ 0 ] [ x + 1 ] ), stock::max ( above.fronts [ 0 ] [ x ], above.fronts [ 0 ] [ x + 1 ] ) );

			for ( int32_t f = 1; f < front_count; f++ )
				nearest = stock::min ( nearest, stock::max ( stock::max ( below.fronts [ f ] [ x ], below.fronts [ f ] [ x + 1 ] ), stock::max ( above.fronts [ f ] [ x ], above.fronts [ f ] [ x + 1 ] ) ) );

			for ( int32_t c = 0; c < 2; c++ ) {

				float inside = stock::min ( stock::min ( shrouding_at ( clips [ c ], x, y ), shrouding_at ( clips [ c ], x + 1, y ) ), stock::min ( shrouding_at ( clips [ c ], x, y + 1 ), shrouding_at ( clips [ c ], x + 1, y + 1 ) ) );

				covered = covered && inside + state.clip_places [ c ] * ( state.clip_places [ c ] < 0.0f ? nearest : entry ) >= 0.0f;

			}

			if ( covered )
				cells [ x ] = entry;

		}

	}

	state.drawn++;

	return true;

}

void graphics::shrouding_fill ( shroud& state ) {

	for ( const shroud_box& box : state.boxes )
		shrouding_draw ( state, box );

	state.on = state.on && state.drawn > 0;

}

bool graphics::shrouding_hides ( const shroud& state, const float* middle, float radius ) {

	if ( !state.on )
		return false;

	const int32_t sizes [ 2 ] = { SHROUD_WIDE, SHROUD_HIGH };
	stock::vector3 at = stock::vector3 { middle [ 0 ], middle [ 1 ], middle [ 2 ] } - state.eye;
	float away = stock::dot ( state.rows [ 2 ], at );
	float nearest = away - radius * state.lengths [ 2 ];
	float farthest = away + radius * state.lengths [ 2 ];
	int32_t low [ 2 ] = { };
	int32_t high [ 2 ] = { };

	if ( nearest <= 0.0f )
		return false;

	for ( int32_t i = 0; i < 2; i++ ) {

		float place = stock::dot ( state.rows [ i ], at );
		float left = place - radius * state.lengths [ i ];
		float right = place + radius * state.lengths [ i ];
		float least = stock::min ( left / nearest, left / farthest ) * 0.5f + 0.5f;
		float most = stock::max ( right / nearest, right / farthest ) * 0.5f + 0.5f;

		if ( most <= 0.0f || least >= 1.0f )
			return false;

		low [ i ] = static_cast < int32_t > ( stock::floor ( stock::max ( least, 0.0f ) * static_cast < float > ( sizes [ i ] ) ) );
		high [ i ] = stock::min ( static_cast < int32_t > ( stock::floor ( stock::min ( most, 1.0f ) * static_cast < float > ( sizes [ i ] ) ) ) + 1, sizes [ i ] );

	}

	float wanted = SHROUD_SAFETY / nearest;

	for ( int32_t y = low [ 1 ]; y < high [ 1 ]; y++ )
		for ( int32_t x = low [ 0 ]; x < high [ 0 ]; x++ )
			if ( state.cells [ y * SHROUD_WIDE + x ] <= wanted )
				return false;

	return true;

}