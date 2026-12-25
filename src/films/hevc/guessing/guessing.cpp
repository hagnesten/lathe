#include "films/hevc/guessing/guessing.h"
#include "films/hevc/beside/beside.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

int32_t films::hevc_span ( int32_t from, int32_t to ) {

	return static_cast < int32_t > ( static_cast < uint32_t > ( from ) - static_cast < uint32_t > ( to ) );

}

bool films::hevc_motion_same ( const hevc_motion* one, const hevc_motion* other ) {

	return one && other && *one == *other;

}

const films::hevc_motion* films::hevc_motion_open ( const hevc_decoder& of, const hevc_walk& in, const hevc_box& at, int32_t index, int32_t x, int32_t y ) {

	int32_t side = 1 << in.size;
	bool same = x >= in.x && y >= in.y && x < in.x + side && y < in.y + side;

	if ( same && at.wide * 2 == side && at.high * 2 == side && index == 1 && y >= in.y + at.high && x < in.x + at.wide )
		return nullptr;

	if ( !same && !hevc_beside_open ( of, at.x, at.y, x, y ) )
		return nullptr;

	const hevc_motion& made = of.pictures [ of.current ].motions [ ( y >> 2 ) * of.across + ( x >> 2 ) ];

	return made.refs [ 0 ] < 0 && made.refs [ 1 ] < 0 ? nullptr : &made;

}

const films::hevc_motion* films::hevc_merge_near ( const hevc_decoder& of, const hevc_walk& in, const hevc_box& at, int32_t index, int32_t x, int32_t y ) {

	int32_t level = of.look.merge_level;

	if ( at.x >> level == x >> level && at.y >> level == y >> level )
		return nullptr;

	return hevc_motion_open ( of, in, at, index, x, y );

}

int32_t films::hevc_merge_beside ( const hevc_decoder& of, const hevc_walk& in, const hevc_box& at, int32_t index, hevc_motion* out ) {

	bool standing = in.part == 2 || in.part == 6 || in.part == 7;
	bool lying = in.part == 1 || in.part == 4 || in.part == 5;
	const hevc_motion* left = index == 1 && standing ? nullptr : hevc_merge_near ( of, in, at, index, at.x - 1, at.y + at.high - 1 );
	const hevc_motion* above = index == 1 && lying ? nullptr : hevc_merge_near ( of, in, at, index, at.x + at.wide - 1, at.y - 1 );
	const hevc_motion* right = hevc_merge_near ( of, in, at, index, at.x + at.wide, at.y - 1 );
	const hevc_motion* below = hevc_merge_near ( of, in, at, index, at.x - 1, at.y + at.high );
	const hevc_motion* corner = hevc_merge_near ( of, in, at, index, at.x - 1, at.y - 1 );
	int32_t count = 0;

	if ( left )
		out [ count++ ] = *left;

	if ( above && !hevc_motion_same ( left, above ) )
		out [ count++ ] = *above;

	if ( right && !hevc_motion_same ( above, right ) )
		out [ count++ ] = *right;

	if ( below && !hevc_motion_same ( left, below ) )
		out [ count++ ] = *below;

	if ( corner && count < 4 && !hevc_motion_same ( left, corner ) && !hevc_motion_same ( above, corner ) )
		out [ count++ ] = *corner;

	return count;

}

int32_t films::hevc_merge_mix ( const hevc_walk& in, hevc_motion* list, int32_t count ) {

	const uint8_t firsts [ 12 ] = { 0, 1, 0, 2, 1, 2, 0, 3, 1, 3, 2, 3 };
	const uint8_t seconds [ 12 ] = { 1, 0, 2, 0, 2, 1, 3, 0, 3, 1, 3, 2 };
	int32_t most = in.rules->head.merges;
	int32_t given = count;

	if ( given < 2 || given >= most )
		return count;

	for ( int32_t i = 0; i < given * ( given - 1 ) && count < most; i++ ) {

		const hevc_motion& one = list [ firsts [ i ] ];
		const hevc_motion& other = list [ seconds [ i ] ];

		if ( one.refs [ 0 ] < 0 || other.refs [ 1 ] < 0 )
			continue;

		if ( in.rules->names.orders [ 0 ] [ one.refs [ 0 ] ] == in.rules->names.orders [ 1 ] [ other.refs [ 1 ] ] && one.moves [ 0 ] == other.moves [ 1 ] )
			continue;

		hevc_motion& made = list [ count++ ];

		made.moves [ 0 ] = one.moves [ 0 ];
		made.moves [ 1 ] = other.moves [ 1 ];
		made.refs [ 0 ] = one.refs [ 0 ];
		made.refs [ 1 ] = other.refs [ 1 ];

	}

	return count;

}

void films::hevc_merge_guess ( const hevc_decoder& of, const hevc_walk& in, const hevc_box& at, int32_t index, int32_t which, hevc_motion& out ) {

	const hevc_head& head = in.rules->head;
	bool both = head.kind == hevc_slice_kind::B;
	bool shared = of.look.merge_level > 2 && in.size == 3;
	hevc_box box = shared ? hevc_box { in.x, in.y, 8, 8 } : at;
	hevc_motion list [ HEVC_MERGES_MOST ];
	int32_t count = hevc_merge_beside ( of, in, box, shared ? 0 : index, list );

	if ( count <= which ) {

		hevc_motion made;

		for ( int32_t i = 0; i < ( both ? 2 : 1 ); i++ )
			if ( hevc_move_past ( of, in, box, i, 0, made.moves [ i ] ) )
				made.refs [ i ] = 0;

		if ( made.refs [ 0 ] >= 0 || made.refs [ 1 ] >= 0 )
			list [ count++ ] = made;

	}

	if ( both && count <= which )
		count = hevc_merge_mix ( in, list, count );

	if ( which < count )
		out = list [ which ];
	else {

		int32_t refs = both ? stock::min ( head.counts [ 0 ], head.counts [ 1 ] ) : head.counts [ 0 ];
		int32_t ref = which - count < refs ? which - count : 0;

		out = hevc_motion { };
		out.refs [ 0 ] = static_cast < int8_t > ( ref );
		out.refs [ 1 ] = static_cast < int8_t > ( both ? ref : -1 );

	}

	if ( out.refs [ 0 ] >= 0 && out.refs [ 1 ] >= 0 && at.wide + at.high == 12 ) {

		out.refs [ 1 ] = -1;
		out.moves [ 1 ] = hevc_move { };

	}

}

films::hevc_move films::hevc_move_scale ( const hevc_move& from, int32_t span, int32_t wanted ) {

	int32_t by = stock::clamp ( span, -128, 127 );
	int32_t to = stock::clamp ( wanted, -128, 127 );

	if ( by == 0 )
		return from;

	int32_t part = ( 16384 + ( stock::abs ( by ) >> 1 ) ) / by;
	int32_t scale = stock::clamp ( ( to * part + 32 ) >> 6, -4096, 4095 );
	int32_t given [ 2 ] = { from.x, from.y };

	for ( int32_t& one : given ) {

		int32_t made = scale * one;
		int32_t size = ( stock::abs ( made ) + 127 ) >> 8;

		one = stock::clamp ( made < 0 ? -size : size, -32768, 32767 );

	}

	return hevc_move { static_cast < int16_t > ( given [ 0 ] ), static_cast < int16_t > ( given [ 1 ] ) };

}

bool films::hevc_move_near ( const hevc_walk& in, const hevc_motion* from, int32_t list, int32_t ref, hevc_move& out ) {

	const hevc_names& names = in.rules->names;

	for ( int32_t i = 0; i < 2 && from; i++ ) {

		int32_t other = i == 0 ? list : 1 - list;

		if ( from->refs [ other ] >= 0 && names.orders [ other ] [ from->refs [ other ] ] == names.orders [ list ] [ ref ] ) {

			out = from->moves [ other ];
			return true;

		}

	}

	return false;

}

bool films::hevc_move_far ( const hevc_decoder& of, const hevc_walk& in, const hevc_motion* from, int32_t list, int32_t ref, hevc_move& out ) {

	const hevc_names& names = in.rules->names;
	int32_t order = of.pictures [ of.current ].order;

	for ( int32_t i = 0; i < 2 && from; i++ ) {

		int32_t other = i == 0 ? list : 1 - list;
		int32_t theirs = from->refs [ other ];

		if ( theirs < 0 || names.far [ other ] [ theirs ] != names.far [ list ] [ ref ] )
			continue;

		out = from->moves [ other ];

		if ( names.orders [ other ] [ theirs ] != names.orders [ list ] [ ref ] && !names.far [ list ] [ ref ] )
			out = hevc_move_scale ( out, hevc_span ( order, names.orders [ other ] [ theirs ] ), hevc_span ( order, names.orders [ list ] [ ref ] ) );

		return true;

	}

	return false;

}

films::hevc_move films::hevc_move_guess ( const hevc_decoder& of, const hevc_walk& in, const hevc_box& at, int32_t index, int32_t list, int32_t ref, int32_t which ) {

	const hevc_motion* sides [ 2 ] = {

		hevc_motion_open ( of, in, at, index, at.x - 1, at.y + at.high ),
		hevc_motion_open ( of, in, at, index, at.x - 1, at.y + at.high - 1 )

	};
	const hevc_motion* tops [ 3 ] = {

		hevc_motion_open ( of, in, at, index, at.x + at.wide, at.y - 1 ),
		hevc_motion_open ( of, in, at, index, at.x + at.wide - 1, at.y - 1 ),
		hevc_motion_open ( of, in, at, index, at.x - 1, at.y - 1 )

	};
	hevc_move left;
	hevc_move above;
	hevc_move made [ 3 ];
	bool any_left = false;
	bool any_above = false;
	int32_t count = 0;

	for ( int32_t i = 0; i < 2 && !any_left; i++ )
		any_left = hevc_move_near ( in, sides [ i ], list, ref, left );

	for ( int32_t i = 0; i < 2 && !any_left; i++ )
		any_left = hevc_move_far ( of, in, sides [ i ], list, ref, left );

	for ( int32_t i = 0; i < 3 && !any_above; i++ )
		any_above = hevc_move_near ( in, tops [ i ], list, ref, above );

	if ( !sides [ 0 ] && !sides [ 1 ] ) {

		if ( any_above ) {

			any_left = true;
			left = above;

		}

		any_above = false;

		for ( int32_t i = 0; i < 3 && !any_above; i++ )
			any_above = hevc_move_far ( of, in, tops [ i ], list, ref, above );

	}

	if ( any_left )
		made [ count++ ] = left;

	if ( any_above && !( any_left && left == above ) )
		made [ count++ ] = above;

	if ( count <= which && hevc_move_past ( of, in, at, list, ref, made [ count ] ) )
		count++;

	return which < count ? made [ which ] : hevc_move { };

}

bool films::hevc_move_beside ( const hevc_decoder& of, const hevc_walk& in, int32_t x, int32_t y, int32_t list, int32_t ref, hevc_move& out ) {

	const hevc_slice& slice = *in.rules;
	const hevc_picture& past = of.pictures [ slice.beside ];
	int32_t to_x = ( x >> 4 ) << 4;
	int32_t to_y = ( y >> 4 ) << 4;
	const hevc_motion& from = past.motions [ ( to_y >> 2 ) * of.across + ( to_x >> 2 ) ];
	int32_t which = past.slices [ hevc_tree_at ( of, to_x, to_y ) ];

	if ( ( from.refs [ 0 ] < 0 && from.refs [ 1 ] < 0 ) || which < 0 )
		return false;

	int32_t side = from.refs [ 0 ] < 0 ? 1 : from.refs [ 1 ] < 0 ? 0 : !slice.backward ? list : 1 - slice.head.beside_list;
	const hevc_names& names = past.names [ which ];

	if ( names.far [ side ] [ from.refs [ side ] ] != slice.names.far [ list ] [ ref ] )
		return false;

	int32_t span = hevc_span ( past.order, names.orders [ side ] [ from.refs [ side ] ] );
	int32_t wanted = hevc_span ( of.pictures [ of.current ].order, slice.names.orders [ list ] [ ref ] );

	out = from.moves [ side ];

	if ( !slice.names.far [ list ] [ ref ] && span != wanted )
		out = hevc_move_scale ( out, span, wanted );

	return true;

}

bool films::hevc_move_past ( const hevc_decoder& of, const hevc_walk& in, const hevc_box& at, int32_t list, int32_t ref, hevc_move& out ) {

	int32_t x = at.x + at.wide;
	int32_t y = at.y + at.high;

	if ( in.rules->beside < 0 )
		return false;

	if ( at.y >> of.now.unit == y >> of.now.unit && y < of.now.height && x < of.now.width && hevc_move_beside ( of, in, x, y, list, ref, out ) )
		return true;

	return hevc_move_beside ( of, in, at.x + ( at.wide >> 1 ), at.y + ( at.high >> 1 ), list, ref, out );

}