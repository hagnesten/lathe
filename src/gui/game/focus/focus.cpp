#include "gui/game/focus/focus.h"
#include "stock/math/scalar/scalar.h"

bool gui::focus_takes ( const node& one ) {

	return one.steerable && !one.disabled && one.width > 0.0f && one.height > 0.0f;

}

void gui::focus_gather ( const stock::list < node >& nodes, int32_t from, stock::list < focus_spot >& out ) {

	if ( from < 0 || from >= nodes.count ( ) )
		return;

	const node& one = nodes [ from ];

	if ( focus_takes ( one ) ) {

		focus_spot made;

		made.id = one.id;
		made.x = one.x;
		made.y = one.y;
		made.width = one.width;
		made.height = one.height;
		out.push ( made );

		return;

	}

	for ( int32_t child = one.first; child != NODES_NONE; child = nodes [ child ].next )
		focus_gather ( nodes, child, out );

}

int32_t gui::focus_find ( const stock::list < focus_spot >& spots, uint64_t id ) {

	for ( int32_t i = 0; id != 0 && i < spots.count ( ); i++ )
		if ( spots [ i ].id == id )
			return i;

	return FOCUS_NONE;

}

int32_t gui::focus_step ( const stock::list < focus_spot >& spots, int32_t current, int32_t dx, int32_t dy, bool wrap ) {

	if ( spots.empty ( ) )
		return FOCUS_NONE;

	if ( current < 0 || current >= spots.count ( ) )
		return 0;

	const focus_spot& at = spots [ current ];
	float cx = at.x + at.width * 0.5f;
	float cy = at.y + at.height * 0.5f;
	int32_t best = FOCUS_NONE;
	float best_score = NODES_FAR;
	int32_t back = FOCUS_NONE;
	float back_across = NODES_FAR;
	float back_far = -NODES_FAR;

	for ( int32_t i = 0; i < spots.count ( ); i++ ) {

		if ( i == current )
			continue;

		const focus_spot& one = spots [ i ];
		float ox = one.x + one.width * 0.5f;
		float oy = one.y + one.height * 0.5f;
		bool sideways = dx != 0;
		float ahead = sideways ? ( ox - cx ) * static_cast < float > ( dx ) : ( oy - cy ) * static_cast < float > ( dy );
		float across = sideways ? focus_gap ( at.y, at.y + at.height, one.y, one.y + one.height ) : focus_gap ( at.x, at.x + at.width, one.x, one.x + one.width );
		float offset = sideways ? stock::abs ( oy - cy ) : stock::abs ( ox - cx );

		if ( ahead > 0.5f ) {

			float edge = sideways ? ( dx > 0 ? one.x - ( at.x + at.width ) : at.x - ( one.x + one.width ) ) : ( dy > 0 ? one.y - ( at.y + at.height ) : at.y - ( one.y + one.height ) );
			float score = stock::max ( 0.0f, edge ) + across * FOCUS_ACROSS_WEIGHT + offset * 0.001f;

			if ( score < best_score ) {

				best_score = score;
				best = i;

			}

		} else if ( ahead < -0.5f && ( across < back_across || ( across == back_across && -ahead > back_far ) ) ) {

			back_across = across;
			back_far = -ahead;
			back = i;

		}

	}

	if ( best != FOCUS_NONE )
		return best;

	return wrap && back != FOCUS_NONE ? back : current;

}

int32_t gui::focus_order ( const stock::list < focus_spot >& spots, int32_t current, int32_t step, bool wrap ) {

	int32_t count = spots.count ( );

	if ( count == 0 )
		return FOCUS_NONE;

	if ( current < 0 || current >= count )
		return step >= 0 ? 0 : count - 1;

	int32_t next = current + step;

	if ( next >= 0 && next < count )
		return next;

	if ( !wrap )
		return current;

	return ( next % count + count ) % count;

}

float gui::focus_gap ( float low, float high, float other_low, float other_high ) {

	if ( other_high <= low )
		return low - other_high;

	if ( other_low >= high )
		return other_low - high;

	return 0.0f;

}