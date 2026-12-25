#include "play/stretching/stretching.h"
#include "play/cels/playing/playing.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void play::stretching_pictures ( const world::world& in, const drawing_item& item, const drawing_frame& view, stock::list < code::module_picture >& out ) {

	code::module_picture whole;
	lathe::stretch_2d stretch;

	if ( !drawing_picture ( in, item, view, whole ) )
		return;

	if ( !world::cells_read ( in, item.one, in.types.stretch_2d, stretch ) ) {

		code::module_picture old = whole;
		lathe::sprite_2d shown;
		float under = 0.0f;
		float over = 1.0f;

		if ( cel_leaving ( in, item.one, shown, old.window, under, over ) ) {

			drawing_lay ( item, view, &shown.size.x, &shown.pivot.x, old );
			old.color [ 3 ] *= under;
			whole.color [ 3 ] *= over;
			out.push ( old );

		}

		out.push ( whole );

		return;

	}

	const float art [ 2 ] = { stock::abs ( stretch.art.x * item.placed.scale.x ) * view.scale, stock::abs ( stretch.art.y * item.placed.scale.y ) * view.scale };
	const float first [ 2 ] = { stretch.cut.x, stretch.cut.w };
	const float last [ 2 ] = { stretch.cut.z, stretch.cut.y };
	const bool flips [ 2 ] = { whole.flip_x, whole.flip_y };
	stock::list < stretching_piece > pieces [ 2 ];

	for ( int32_t i = 0; i < 2; i++ ) {

		stretching_lay ( whole.size [ i ], art [ i ], first [ i ], last [ i ], stretch.fill, pieces [ i ] );

		if ( flips [ i ] ) {

			for ( stretching_piece& piece : pieces [ i ] ) {

				float low = whole.size [ i ] - piece.high;

				piece.high = whole.size [ i ] - piece.low;
				piece.low = low;

			}

		}

		if ( whole.angle == 0.0f )
			stretching_settle ( pieces [ i ], whole.center [ i ] - whole.size [ i ] * 0.5f, whole.size [ i ] );

	}

	float c = stock::cos ( whole.angle );
	float s = stock::sin ( whole.angle );

	for ( const stretching_piece& down : pieces [ 1 ] ) {

		for ( const stretching_piece& across : pieces [ 0 ] ) {

			if ( ( stretch.hollow && across.middle && down.middle ) || !( across.high > across.low ) || !( down.high > down.low ) )
				continue;

			code::module_picture made = whole;
			float x = ( across.low + across.high - whole.size [ 0 ] ) * 0.5f;
			float y = ( down.low + down.high - whole.size [ 1 ] ) * 0.5f;

			made.center [ 0 ] = whole.center [ 0 ] + x * c - y * s;
			made.center [ 1 ] = whole.center [ 1 ] + x * s + y * c;
			made.size [ 0 ] = across.high - across.low;
			made.size [ 1 ] = down.high - down.low;
			made.window [ 0 ] = whole.window [ 0 ] + across.from * whole.window [ 2 ];
			made.window [ 1 ] = whole.window [ 1 ] + down.from * whole.window [ 3 ];
			made.window [ 2 ] = across.share * whole.window [ 2 ];
			made.window [ 3 ] = down.share * whole.window [ 3 ];
			out.push ( made );

		}

	}

}

void play::stretching_lay ( float size, float art, float first, float last, uint32_t fill, stock::list < stretching_piece >& out ) {

	out.clear ( );
	first = stock::clamp ( first, 0.0f, 1.0f );
	last = stock::clamp ( last, 0.0f, 1.0f - first );

	float middle = 1.0f - first - last;
	float kept = ( first + last ) * art;
	float shrink = kept > size ? size / kept : 1.0f;
	float low = first * art * shrink;
	float high = middle > 0.0f ? size - last * art * shrink : low;
	float step = middle * art;
	float room = high - low;

	if ( first > 0.0f && low > 0.0f )
		out.push ( stretching_piece { 0.0f, low, 0.0f, first, false } );

	if ( room > 0.0f ) {

		float times = step > 0.0f ? room / step : 0.0f;
		int32_t count = 1;

		if ( fill != lathe::STRETCH_2D_STRETCH && times < static_cast < float > ( STRETCHING_PIECES_MOST ) && step >= 1.0f )
			count = stock::max ( 1, static_cast < int32_t > ( fill == lathe::STRETCH_2D_WHOLE ? stock::round ( times ) : stock::ceil ( times - STRETCHING_LEAST ) ) );

		bool cuts = fill == lathe::STRETCH_2D_REPEAT && times < static_cast < float > ( STRETCHING_PIECES_MOST ) && step >= 1.0f;
		float each = cuts ? step : room / static_cast < float > ( count );

		for ( int32_t i = 0; i < count; i++ ) {

			stretching_piece piece { low + each * static_cast < float > ( i ), low + each * static_cast < float > ( i + 1 ), first, middle, true };

			if ( i == count - 1 ) {

				piece.high = high;

				if ( cuts )
					piece.share = middle * stock::min ( ( high - piece.low ) / step, 1.0f );

			}

			out.push ( piece );

		}

	}

	if ( last > 0.0f && size > high )
		out.push ( stretching_piece { high, size, 1.0f - last, last, false } );

}

void play::stretching_settle ( stock::list < stretching_piece >& pieces, float start, float size ) {

	for ( stretching_piece& piece : pieces ) {

		if ( piece.low > 0.0f )
			piece.low = stock::round ( start + piece.low ) - start;

		if ( piece.high < size )
			piece.high = stock::round ( start + piece.high ) - start;

	}

}