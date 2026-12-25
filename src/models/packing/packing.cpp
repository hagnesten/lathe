#include "models/packing/packing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

bool models::pack_before::operator ( ) ( int32_t a, int32_t b ) const {

	int32_t one = stock::max ( rects [ a ].width, rects [ a ].height );
	int32_t two = stock::max ( rects [ b ].width, rects [ b ].height );

	if ( one != two )
		return one > two;

	one = stock::min ( rects [ a ].width, rects [ a ].height );
	two = stock::min ( rects [ b ].width, rects [ b ].height );

	return one != two ? one > two : a < b;

}

bool models::packing_lay ( stock::list < pack_rect >& rects, int32_t gap, int32_t most, stock::list < pack_page >& pages ) {

	stock::list < int32_t > order;
	stock::list < int32_t > left;
	int32_t widest = 0;

	pages.clear ( );

	for ( int32_t i = 0; i < rects.count ( ); i++ ) {

		widest = stock::max ( widest, stock::max ( rects [ i ].width, rects [ i ].height ) );
		order.push ( i );

	}

	if ( widest > most )
		return false;

	stock::sort_in_place ( order, pack_before { rects.data ( ) } );

	while ( !order.empty ( ) ) {

		int64_t texels = 0;
		int64_t least = 0;
		pack_page best;

		widest = 0;

		for ( int32_t one : order ) {

			texels += static_cast < int64_t > ( rects [ one ].width + gap ) * ( rects [ one ].height + gap );
			widest = stock::max ( widest, stock::max ( rects [ one ].width, rects [ one ].height ) );

		}

		int32_t side = static_cast < int32_t > ( stock::min ( stock::sqrt ( static_cast < double > ( texels ) ), static_cast < double > ( most ) ) );

		for ( int32_t k = 0; k < PACKING_WIDTHS; k++ ) {

			int32_t width = stock::min ( ( stock::max ( side + side * k / ( PACKING_WIDTHS * 2 ), widest ) + PACKING_GRAIN - 1 ) / PACKING_GRAIN * PACKING_GRAIN, most );
			int32_t height = packing_try ( rects, order, gap, width, most, PACKING_NONE, left );
			int64_t size = static_cast < int64_t > ( width ) * height;

			if ( left.empty ( ) && ( best.width == 0 || size < least ) ) {

				best = { width, height };
				least = size;

			}

		}

		if ( best.width == 0 )
			best.width = most;

		best.height = packing_try ( rects, order, gap, best.width, most, pages.count ( ), left );
		pages.push ( best );

		if ( left.count ( ) == order.count ( ) )
			return false;

		order = left;

	}

	return true;

}

int32_t models::packing_try ( stock::list < pack_rect >& rects, const stock::list < int32_t >& order, int32_t gap, int32_t width, int32_t most, int32_t page, stock::list < int32_t >& left ) {

	stock::list < pack_step > steps;
	int32_t tall = 0;

	left.clear ( );
	steps.push ( { 0, 0, width + gap } );

	for ( int32_t one : order ) {

		pack_rect& rect = rects [ one ];
		int32_t step = PACKING_NONE;
		int32_t top = most + gap + 1;
		int64_t lost = 0;
		bool turned = false;

		packing_spot ( steps, rect.width + gap, rect.height + gap, width + gap, step, top, lost );

		if ( rect.width != rect.height )
			turned = packing_spot ( steps, rect.height + gap, rect.width + gap, width + gap, step, top, lost );

		if ( step == PACKING_NONE ) {

			left.push ( one );
			continue;

		}

		if ( page != PACKING_NONE ) {

			rect.x = steps [ step ].x;
			rect.y = top - gap - ( turned ? rect.width : rect.height );
			rect.page = page;
			rect.turned = turned;

		}

		tall = stock::max ( tall, top - gap );
		packing_raise ( steps, step, ( turned ? rect.height : rect.width ) + gap, top );

	}

	return stock::min ( ( tall + PACKING_GRAIN - 1 ) / PACKING_GRAIN * PACKING_GRAIN, most );

}

bool models::packing_spot ( const stock::list < pack_step >& steps, int32_t across, int32_t up, int32_t width, int32_t& step, int32_t& top, int64_t& lost ) {

	bool found = false;

	for ( int32_t s = 0; s < steps.count ( ) && steps [ s ].x + across <= width; s++ ) {

		int32_t floor = 0;
		int64_t under = 0;
		int32_t left = across;

		for ( int32_t k = s; left > 0; k++ ) {

			floor = stock::max ( floor, steps [ k ].y );
			left -= steps [ k ].width;

		}

		if ( floor + up > top )
			continue;

		left = across;

		for ( int32_t k = s; left > 0; k++ ) {

			under += static_cast < int64_t > ( floor - steps [ k ].y ) * stock::min ( left, steps [ k ].width );
			left -= steps [ k ].width;

		}

		if ( floor + up < top || ( step != PACKING_NONE && under < lost ) ) {

			step = s;
			top = floor + up;
			lost = under;
			found = true;

		}

	}

	return found;

}

void models::packing_raise ( stock::list < pack_step >& steps, int32_t step, int32_t width, int32_t top ) {

	pack_step made = { steps [ step ].x, top, width };
	int32_t left = width;

	while ( left > 0 ) {

		pack_step& one = steps [ step ];

		if ( one.width > left ) {

			one.x += left;
			one.width -= left;
			break;

		}

		left -= one.width;
		steps.remove ( step );

	}

	if ( step > 0 && steps [ step - 1 ].y == top )
		steps [ step - 1 ].width += width;
	else
		steps.insert ( step++, made );

	if ( step < steps.count ( ) && steps [ step ].y == top ) {

		steps [ step - 1 ].width += steps [ step ].width;
		steps.remove ( step );

	}

}