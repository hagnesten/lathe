#include "films/avc/smoothing/smoothing.h"
#include "films/avc/beside/beside.h"
#include "films/avc/drawing/drawing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

constexpr uint8_t films::avc_edge_steps [ 52 ] = {

	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	4, 4, 5, 6, 7, 8, 9, 10, 12, 13, 15, 17, 20, 22, 25, 28,
	32, 36, 40, 45, 50, 56, 63, 71, 80, 90, 101, 113, 127, 144, 162, 182,
	203, 226, 255, 255

};

constexpr uint8_t films::avc_edge_slopes [ 52 ] = {

	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 6, 6, 7, 7, 8, 8,
	9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16, 16,
	17, 17, 18, 18

};

constexpr uint8_t films::avc_edge_limits [ 52 ] [ 3 ] = {

	{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
	{ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 },
	{ 0, 0, 0 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 1, 1 }, { 0, 1, 1 }, { 1, 1, 1 },
	{ 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 2 }, { 1, 1, 2 }, { 1, 1, 2 }, { 1, 1, 2 }, { 1, 2, 3 },
	{ 1, 2, 3 }, { 2, 2, 3 }, { 2, 2, 4 }, { 2, 3, 4 }, { 2, 3, 4 }, { 3, 3, 5 }, { 3, 4, 6 }, { 3, 4, 6 },
	{ 4, 5, 7 }, { 4, 5, 8 }, { 4, 6, 9 }, { 5, 7, 10 }, { 6, 8, 11 }, { 6, 8, 13 }, { 7, 10, 14 }, { 8, 11, 16 },
	{ 9, 12, 18 }, { 10, 13, 20 }, { 11, 15, 23 }, { 13, 17, 25 }

};

void films::avc_beside_loose ( const avc_decoder& of, avc_walk& in ) {

	int32_t across = of.now.across;
	int32_t high = of.mixed ? 2 : 1;
	int32_t row = of.mixed ? in.y & ~1 : in.y;
	int32_t at = of.first + row * across + in.x;

	in.beside [ AVC_LEFT ] = in.x > 0 ? at - 1 : -1;
	in.beside [ AVC_ABOVE ] = row > 0 ? at - high * across : -1;

	for ( int32_t side = AVC_LEFT; side <= AVC_ABOVE; side++ ) {

		int32_t& one = in.beside [ side ];

		if ( one >= 0 && ( of.squares [ one ].slice < 0 || ( in.rules->head.smooth == 2 && of.squares [ one ].slice != in.slice ) ) )
			one = -1;

	}

}

bool films::avc_move_apart ( const avc_move& a, const avc_move& b, int32_t limit ) {

	return stock::abs ( a.x - b.x ) >= 4 || stock::abs ( a.y - b.y ) >= limit;

}

int32_t films::avc_moves_apart ( const avc_square& a, int32_t from, const avc_square& b, int32_t to, int32_t limit ) {

	int32_t first = ( from >> 3 ) * 2 + ( ( from & 3 ) >> 1 );
	int32_t second = ( to >> 3 ) * 2 + ( ( to & 3 ) >> 1 );
	int32_t a0 = a.who [ 0 ] [ first ];
	int32_t a1 = a.who [ 1 ] [ first ];
	int32_t b0 = b.who [ 0 ] [ second ];
	int32_t b1 = b.who [ 1 ] [ second ];
	bool straight = a0 == b0 && a1 == b1;
	bool crossed = a0 == b1 && a1 == b0;

	if ( !straight && !crossed )
		return 1;

	bool apart = ( a0 >= 0 && avc_move_apart ( a.moves [ 0 ] [ from ], b.moves [ 0 ] [ to ], limit ) ) || ( a1 >= 0 && avc_move_apart ( a.moves [ 1 ] [ from ], b.moves [ 1 ] [ to ], limit ) );

	if ( straight && !apart )
		return 0;

	if ( !crossed )
		return 1;

	return ( a0 >= 0 && avc_move_apart ( a.moves [ 0 ] [ from ], b.moves [ 1 ] [ to ], limit ) ) || ( a1 >= 0 && avc_move_apart ( a.moves [ 1 ] [ from ], b.moves [ 0 ] [ to ], limit ) );

}

int32_t films::avc_edge_strength ( const avc_square& a, int32_t from, const avc_square& b, int32_t to, int32_t inside, bool mixed ) {

	if ( a.inside ( ) || b.inside ( ) )
		return inside;

	if ( ( ( a.solid >> from ) & 1 ) != 0 || ( ( b.solid >> to ) & 1 ) != 0 )
		return 2;

	return mixed ? 1 : avc_moves_apart ( a, from, b, to, b.field ? 2 : 4 );

}

void films::avc_cut_left ( const avc_decoder& of, const avc_walk& in, avc_cut& out ) {

	bool mixed = of.mixed && of.squares [ in.beside [ AVC_LEFT ] ].field != in.field;

	for ( int32_t y = 0; y < 16; y++ ) {

		if ( !mixed && ( y & 3 ) != 0 ) {

			out.strengths [ y ] = out.strengths [ y - 1 ];
			out.others [ y ] = out.others [ y - 1 ];
			continue;

		}

		avc_spot spot = avc_beside ( of, in, -1, y, 16, 16 );

		out.others [ y ] = &of.squares [ spot.square ];
		out.strengths [ y ] = avc_edge_strength ( *out.others [ y ], ( spot.y >> 2 ) * 4 + 3, *in.square, ( y >> 2 ) * 4, 4, mixed );

	}

}

bool films::avc_cut_above ( const avc_decoder& of, const avc_walk& in, int32_t half, avc_cut& out ) {

	avc_spot spot = avc_beside ( of, in, 0, -1, 16, 16 );

	if ( spot.square < 0 )
		return false;

	bool mixed = of.mixed && of.squares [ spot.square ].field != in.field;
	bool split = mixed && !in.field;

	if ( half > 0 && !split )
		return false;

	if ( split ) {

		spot.square = in.beside [ AVC_ABOVE ] + half * of.now.across;
		out.shift = half;
		out.scale = 2;

	}

	const avc_square& other = of.squares [ spot.square ];

	for ( int32_t x = 0; x < 16; x++ ) {

		out.others [ x ] = &other;
		out.strengths [ x ] = x & 3 ? out.strengths [ x - 1 ] : avc_edge_strength ( other, ( spot.y >> 2 ) * 4 + ( x >> 2 ), *in.square, x >> 2, in.field || other.field ? 3 : 4, mixed );

	}

	return true;

}

void films::avc_cut_inner ( const avc_walk& in, int32_t edge, bool down, avc_cut& out ) {

	out.inner = edge;

	for ( int32_t i = 0; i < 16; i++ ) {

		int32_t to = down ? edge * 4 + ( i >> 2 ) : ( i >> 2 ) * 4 + edge;

		out.others [ i ] = in.square;
		out.strengths [ i ] = i & 3 ? out.strengths [ i - 1 ] : avc_edge_strength ( *in.square, down ? to - 4 : to - 1, *in.square, to, 3, false );

	}

}

bool films::avc_cut_empty ( const avc_cut& cut ) {

	int32_t any = 0;

	for ( int32_t one : cut.strengths )
		any |= one;

	return any == 0;

}

void films::avc_edge_strong ( uint16_t* at, int64_t across, int32_t step, int32_t slope, bool thin ) {

	int32_t p0 = at [ -across ];
	int32_t p1 = at [ -2 * across ];
	int32_t q0 = at [ 0 ];
	int32_t q1 = at [ across ];

	if ( stock::abs ( p0 - q0 ) >= step || stock::abs ( p1 - p0 ) >= slope || stock::abs ( q1 - q0 ) >= slope )
		return;

	at [ -across ] = static_cast < uint16_t > ( ( 2 * p1 + p0 + q1 + 2 ) >> 2 );
	at [ 0 ] = static_cast < uint16_t > ( ( 2 * q1 + q0 + p1 + 2 ) >> 2 );

	if ( thin || stock::abs ( p0 - q0 ) >= ( step >> 2 ) + 2 )
		return;

	int32_t p2 = at [ -3 * across ];
	int32_t q2 = at [ 2 * across ];

	if ( stock::abs ( p2 - p0 ) < slope ) {

		int32_t p3 = at [ -4 * across ];

		at [ -across ] = static_cast < uint16_t > ( ( p2 + 2 * p1 + 2 * p0 + 2 * q0 + q1 + 4 ) >> 3 );
		at [ -2 * across ] = static_cast < uint16_t > ( ( p2 + p1 + p0 + q0 + 2 ) >> 2 );
		at [ -3 * across ] = static_cast < uint16_t > ( ( 2 * p3 + 3 * p2 + p1 + p0 + q0 + 4 ) >> 3 );

	}

	if ( stock::abs ( q2 - q0 ) < slope ) {

		int32_t q3 = at [ 3 * across ];

		at [ 0 ] = static_cast < uint16_t > ( ( p1 + 2 * p0 + 2 * q0 + 2 * q1 + q2 + 4 ) >> 3 );
		at [ across ] = static_cast < uint16_t > ( ( p0 + q0 + q1 + q2 + 2 ) >> 2 );
		at [ 2 * across ] = static_cast < uint16_t > ( ( 2 * q3 + 3 * q2 + q1 + q0 + p0 + 4 ) >> 3 );

	}

}

void films::avc_edge_soft ( uint16_t* at, int64_t across, int32_t limit, int32_t slope, int32_t most, bool thin ) {

	int32_t p0 = at [ -across ];
	int32_t p1 = at [ -2 * across ];
	int32_t q0 = at [ 0 ];
	int32_t q1 = at [ across ];
	int32_t reach = limit + 1;

	if ( !thin ) {

		int32_t p2 = at [ -3 * across ];
		int32_t q2 = at [ 2 * across ];

		reach = limit;

		if ( stock::abs ( p2 - p0 ) < slope ) {

			at [ -2 * across ] = static_cast < uint16_t > ( p1 + stock::clamp ( ( p2 + ( ( p0 + q0 + 1 ) >> 1 ) - 2 * p1 ) >> 1, -limit, limit ) );
			reach++;

		}

		if ( stock::abs ( q2 - q0 ) < slope ) {

			at [ across ] = static_cast < uint16_t > ( q1 + stock::clamp ( ( q2 + ( ( p0 + q0 + 1 ) >> 1 ) - 2 * q1 ) >> 1, -limit, limit ) );
			reach++;

		}

	}

	int32_t step = stock::clamp ( ( ( q0 - p0 ) * 4 + p1 - q1 + 4 ) >> 3, -reach, reach );

	at [ -across ] = static_cast < uint16_t > ( stock::clamp ( p0 + step, 0, most ) );
	at [ 0 ] = static_cast < uint16_t > ( stock::clamp ( q0 - step, 0, most ) );

}

void films::avc_edge_smooth ( uint16_t* at, int64_t across, int64_t along, int32_t count, int32_t strength, int32_t quant, const avc_head& head, int32_t depth, bool thin ) {

	int32_t first = stock::clamp ( quant + head.smooth_a, 0, 51 );
	int32_t scale = 1 << ( depth - 8 );
	int32_t step = avc_edge_steps [ first ] * scale;
	int32_t slope = avc_edge_slopes [ stock::clamp ( quant + head.smooth_b, 0, 51 ) ] * scale;

	if ( step == 0 || slope == 0 )
		return;

	if ( strength > 3 ) {

		for ( int32_t i = 0; i < count; i++ )
			avc_edge_strong ( at + i * along, across, step, slope, thin );

		return;

	}

	int32_t limit = avc_edge_limits [ first ] [ strength - 1 ] * scale;

	for ( int32_t i = 0; i < count; i++, at += along )
		if ( stock::abs ( at [ 0 ] - at [ -across ] ) < step && stock::abs ( at [ -2 * across ] - at [ -across ] ) < slope && stock::abs ( at [ across ] - at [ 0 ] ) < slope )
			avc_edge_soft ( at, across, limit, slope, ( 1 << depth ) - 1, thin );

}

void films::avc_cut_plane ( avc_decoder& of, const avc_walk& in, const avc_cut& cut, int32_t plane, int32_t at ) {

	avc_page page = avc_page_at ( of, in, plane );
	const avc_square& square = *in.square;
	int64_t stride = page.stride * cut.scale;
	int32_t size = cut.down ? page.wide : page.high;
	int32_t depth = plane == 0 ? of.now.depth : of.now.chroma_depth;
	bool thin = plane > 0 && of.now.chroma != 3;
	uint16_t* from = cut.down ? page.at + ( at + cut.shift ) * static_cast < int64_t > ( page.stride ) : page.at + at;

	for ( int32_t i = 0; i < size; ) {

		int32_t place = size == 16 ? i : of.mixed && !cut.down && !in.field ? ( i >> 1 ) * 4 + ( i & 1 ) : i * 2;
		int32_t strength = cut.strengths [ place ];
		const avc_square* other = cut.others [ place ];
		int32_t run = of.mixed && !cut.down ? 1 : size >> 2;

		if ( strength > 0 ) {

			int32_t mine = plane == 0 ? square.quant : square.chroma_quants [ plane - 1 ];
			int32_t theirs = plane == 0 ? other->quant : other->chroma_quants [ plane - 1 ];

			avc_edge_smooth ( cut.down ? from + i : from + i * stride, cut.down ? stride : 1, cut.down ? 1 : stride, run, strength, ( mine + theirs + 1 ) >> 1, in.rules->head, depth, thin );

		}

		i += run;

	}

}

void films::avc_cut_smooth ( avc_decoder& of, const avc_walk& in, const avc_cut& cut ) {

	bool fine = ( cut.inner & 1 ) == 0 || !in.square->wide;

	if ( avc_cut_empty ( cut ) )
		return;

	if ( fine )
		avc_cut_plane ( of, in, cut, 0, cut.inner * 4 );

	if ( of.now.chroma == 0 )
		return;

	bool full = ( cut.down ? of.chroma_high : of.chroma_wide ) == 16;

	if ( of.now.chroma == 3 ? !fine : !full && ( cut.inner & 1 ) != 0 )
		return;

	for ( int32_t plane = 1; plane < 3; plane++ )
		avc_cut_plane ( of, in, cut, plane, full ? cut.inner * 4 : cut.inner * 2 );

}

void films::avc_square_smooth ( avc_decoder& of, int32_t x, int32_t y ) {

	avc_walk in;

	avc_walk_set ( of, in, x, y );

	if ( in.slice < 0 || in.rules->head.smooth == 1 )
		return;

	avc_beside_loose ( of, in );

	bool plain = !in.square->inside ( ) && in.square->solid == 0 && avc_moves_same ( *in.square, 0, 0, 16 );

	if ( in.beside [ AVC_LEFT ] >= 0 ) {

		avc_cut cut;

		avc_cut_left ( of, in, cut );
		avc_cut_smooth ( of, in, cut );

	}

	for ( int32_t edge = 1; edge < 4 && !plain; edge++ ) {

		avc_cut cut;

		avc_cut_inner ( in, edge, false, cut );
		avc_cut_smooth ( of, in, cut );

	}

	for ( int32_t half = 0; half < 2; half++ ) {

		avc_cut cut;

		cut.down = true;

		if ( avc_cut_above ( of, in, half, cut ) )
			avc_cut_smooth ( of, in, cut );

	}

	for ( int32_t edge = 1; edge < 4 && !plain; edge++ ) {

		avc_cut cut;

		cut.down = true;
		avc_cut_inner ( in, edge, true, cut );
		avc_cut_smooth ( of, in, cut );

	}

}