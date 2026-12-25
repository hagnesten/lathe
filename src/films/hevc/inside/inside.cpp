#include "films/hevc/inside/inside.h"
#include "films/hevc/beside/beside.h"
#include "films/hevc/tables/modes/modes.h"
#include "films/hevc/units/units.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

bool films::hevc_inside_open ( const hevc_decoder& of, int32_t x, int32_t y, int32_t to_x, int32_t to_y ) {

	if ( !hevc_beside_open ( of, x, y, to_x, to_y ) )
		return false;

	return !of.look.inside_only || ( hevc_spot_at ( of, to_x, to_y ).marks & HEVC_SPOT_INSIDE ) != 0;

}

void films::hevc_inside_gather ( const hevc_decoder& of, const hevc_task& task, uint16_t* line ) {

	int32_t across = task.plane == 0 ? 0 : of.shift_across;
	int32_t down = task.plane == 0 ? 0 : of.shift_down;
	int32_t stride = of.strides [ task.plane ];
	int32_t side = 1 << task.size;
	int32_t wide = 4 >> across;
	int32_t high = 4 >> down;
	int32_t middle = side * 2;
	int32_t x = task.x << across;
	int32_t y = task.y << down;
	int32_t filled = 0;
	const uint16_t* at = of.pictures [ of.current ].planes [ task.plane ].data ( ) + static_cast < int64_t > ( task.y ) * stride + task.x;

	for ( int32_t i = middle - high; i >= 0; i -= high ) {

		if ( !hevc_inside_open ( of, x, y, x - 1, y + ( i << down ) ) )
			continue;

		int32_t first = middle - i - high;

		for ( int32_t k = 0; k < high; k++ )
			line [ first + k ] = at [ static_cast < int64_t > ( i + high - 1 - k ) * stride - 1 ];

		for ( int32_t k = filled; k < first; k++ )
			line [ k ] = filled == 0 ? line [ first ] : line [ filled - 1 ];

		filled = first + high;

	}

	if ( hevc_inside_open ( of, x, y, x - 1, y - 1 ) ) {

		line [ middle ] = at [ -stride - 1 ];

		for ( int32_t k = filled; k < middle; k++ )
			line [ k ] = filled == 0 ? line [ middle ] : line [ filled - 1 ];

		filled = middle + 1;

	}

	for ( int32_t i = 0; i < middle; i += wide ) {

		if ( !hevc_inside_open ( of, x, y, x + ( i << across ), y - 1 ) )
			continue;

		int32_t first = middle + 1 + i;

		for ( int32_t k = 0; k < wide; k++ )
			line [ first + k ] = at [ i + k - stride ];

		for ( int32_t k = filled; k < first; k++ )
			line [ k ] = filled == 0 ? line [ first ] : line [ filled - 1 ];

		filled = first + wide;

	}

	uint16_t rest = filled == 0 ? static_cast < uint16_t > ( 1 << ( of.now.depth - 1 ) ) : line [ filled - 1 ];

	for ( int32_t k = filled; k <= middle * 2; k++ )
		line [ k ] = rest;

}

void films::hevc_inside_smooth ( const hevc_decoder& of, const hevc_task& task, uint16_t* line ) {

	int32_t side = 1 << task.size;
	int32_t middle = side * 2;
	int32_t last = side * 4;
	int32_t least = side == 8 ? 7 : side == 16 ? 1 : 0;

	if ( of.now.smooth_off || ( task.plane != 0 && of.now.chroma != 3 ) || task.mode == HEVC_MODE_EVEN || side == 4 )
		return;

	if ( task.mode != 0 && stock::min ( stock::abs ( task.mode - HEVC_MODE_DOWN ), stock::abs ( task.mode - HEVC_MODE_ACROSS ) ) <= least )
		return;

	int32_t low = line [ 0 ];
	int32_t corner = line [ middle ];
	int32_t high = line [ last ];
	int32_t limit = 1 << ( of.now.depth - 5 );

	if ( of.now.strong && task.plane == 0 && side == 32 && stock::abs ( corner + low - 2 * line [ middle - side ] ) < limit && stock::abs ( corner + high - 2 * line [ middle + side ] ) < limit ) {

		for ( int32_t i = 1; i < 64; i++ ) {

			line [ middle - i ] = static_cast < uint16_t > ( ( ( 64 - i ) * corner + i * low + 32 ) >> 6 );
			line [ middle + i ] = static_cast < uint16_t > ( ( ( 64 - i ) * corner + i * high + 32 ) >> 6 );

		}

		return;

	}

	int32_t before = low;

	for ( int32_t i = 1; i < last; i++ ) {

		int32_t now = line [ i ];

		line [ i ] = static_cast < uint16_t > ( ( before + now * 2 + line [ i + 1 ] + 2 ) >> 2 );
		before = now;

	}

}

void films::hevc_inside_flat ( const uint16_t* line, int32_t size, uint16_t* out, int32_t stride ) {

	int32_t side = 1 << size;
	const uint16_t* corner = line + side * 2;
	int32_t right = corner [ side + 1 ];
	int32_t below = corner [ -side - 1 ];

	for ( int32_t y = 0; y < side; y++ )
		for ( int32_t x = 0; x < side; x++ )
			out [ y * stride + x ] = static_cast < uint16_t > ( ( ( side - 1 - x ) * corner [ -1 - y ] + ( x + 1 ) * right + ( side - 1 - y ) * corner [ 1 + x ] + ( y + 1 ) * below + side ) >> ( size + 1 ) );

}

void films::hevc_inside_even ( const uint16_t* line, int32_t size, bool edges, uint16_t* out, int32_t stride ) {

	int32_t side = 1 << size;
	const uint16_t* corner = line + side * 2;
	int32_t sum = side;

	for ( int32_t i = 1; i <= side; i++ )
		sum += corner [ i ] + corner [ -i ];

	int32_t value = sum >> ( size + 1 );

	for ( int32_t y = 0; y < side; y++ )
		for ( int32_t x = 0; x < side; x++ )
			out [ y * stride + x ] = static_cast < uint16_t > ( value );

	if ( !edges )
		return;

	out [ 0 ] = static_cast < uint16_t > ( ( corner [ -1 ] + 2 * value + corner [ 1 ] + 2 ) >> 2 );

	for ( int32_t i = 1; i < side; i++ ) {

		out [ i ] = static_cast < uint16_t > ( ( corner [ 1 + i ] + 3 * value + 2 ) >> 2 );
		out [ i * stride ] = static_cast < uint16_t > ( ( corner [ -1 - i ] + 3 * value + 2 ) >> 2 );

	}

}

void films::hevc_inside_ray ( const uint16_t* line, int32_t size, int32_t mode, bool edges, int32_t most, uint16_t* out, int32_t stride ) {

	int32_t side = 1 << size;
	bool standing = mode >= 18;
	int32_t way = standing ? 1 : -1;
	int32_t angle = hevc_angles [ mode ];
	int32_t back = hevc_angles_back [ mode ];
	int32_t least = ( side * angle ) >> 5;
	const uint16_t* corner = line + side * 2;
	uint16_t room [ HEVC_RAY ];
	uint16_t* ray = room + HEVC_RAY_START;

	for ( int32_t i = 0; i <= ( angle < 0 ? side : side * 2 ); i++ )
		ray [ i ] = corner [ i * way ];

	for ( int32_t i = least < -1 ? least : 0; i < 0; i++ )
		ray [ i ] = corner [ -( ( i * back + 128 ) >> 8 ) * way ];

	for ( int32_t along = 0; along < side; along++ ) {

		int32_t place = ( along + 1 ) * angle;
		int32_t part = place & 31;
		const uint16_t* from = ray + ( place >> 5 ) + 1;
		uint16_t made [ 32 ];

		if ( part == 0 )
			for ( int32_t i = 0; i < side; i++ )
				made [ i ] = from [ i ];
		else
			for ( int32_t i = 0; i < side; i++ )
				made [ i ] = static_cast < uint16_t > ( ( ( 32 - part ) * from [ i ] + part * from [ i + 1 ] + 16 ) >> 5 );

		if ( angle == 0 && edges )
			made [ 0 ] = static_cast < uint16_t > ( stock::clamp ( made [ 0 ] + ( ( corner [ -( along + 1 ) * way ] - corner [ 0 ] ) >> 1 ), 0, most ) );

		if ( standing )
			for ( int32_t i = 0; i < side; i++ )
				out [ along * stride + i ] = made [ i ];
		else
			for ( int32_t i = 0; i < side; i++ )
				out [ i * stride + along ] = made [ i ];

	}

}

void films::hevc_inside_draw ( hevc_decoder& of, const hevc_task& task ) {

	uint16_t line [ HEVC_LINE ];
	int32_t stride = of.strides [ task.plane ];
	uint16_t* out = of.pictures [ of.current ].planes [ task.plane ].data ( ) + static_cast < int64_t > ( task.y ) * stride + task.x;
	bool edges = task.plane == 0 && task.size < 5;

	hevc_inside_gather ( of, task, line );
	hevc_inside_smooth ( of, task, line );

	if ( task.mode == 0 )
		hevc_inside_flat ( line, task.size, out, stride );
	else if ( task.mode == HEVC_MODE_EVEN )
		hevc_inside_even ( line, task.size, edges, out, stride );
	else
		hevc_inside_ray ( line, task.size, task.mode, edges && !( of.now.add_silent && ( task.marks & HEVC_TASK_EXACT ) != 0 ), ( 1 << of.now.depth ) - 1, out, stride );

}