#include "films/avc/asking/asking.h"
#include "films/avc/beside/beside.h"
#include "films/avc/tables/codes/codes.h"
#include "stock/essentials/basics/basics.h"

const films::avc_square* films::avc_square_beside ( const avc_decoder& of, const avc_walk& in, int32_t side ) {

	avc_spot spot = side == AVC_LEFT ? avc_beside ( of, in, -1, 0, 16, 16 ) : avc_beside ( of, in, 0, -1, 16, 16 );

	return spot.square < 0 ? nullptr : &of.squares [ spot.square ];

}

bool films::avc_skip_ask ( const avc_decoder& of, avc_walk& in ) {

	const avc_square* left = avc_square_beside ( of, in, AVC_LEFT );
	const avc_square* above = avc_square_beside ( of, in, AVC_ABOVE );
	int32_t around = ( left && !left->skipped ? 1 : 0 ) + ( above && !above->skipped ? 1 : 0 );

	return avc_bin ( in.chances, ( in.rules->head.kind == avc_slice_kind::B ? 24 : 11 ) + around );

}

bool films::avc_field_ask ( const avc_decoder& of, avc_walk& in ) {

	if ( !of.look.by_chance )
		return avc_flag ( in.bits );

	int32_t around = 0;

	for ( int32_t side = AVC_LEFT; side <= AVC_ABOVE; side++ )
		if ( in.beside [ side ] >= 0 && of.squares [ in.beside [ side ] ].field )
			around++;

	return avc_bin ( in.chances, 70 + around );

}

int32_t films::avc_kind_inside_ask ( avc_chances& from, int32_t first, int32_t start, int32_t apart ) {

	if ( !avc_bin ( from, first ) )
		return 0;

	if ( avc_chances_last ( from ) )
		return AVC_KIND_PLAIN;

	int32_t kind = 1;

	if ( avc_bin ( from, start + 1 ) )
		kind += 12;

	if ( avc_bin ( from, start + 2 ) )
		kind += avc_bin ( from, start + 2 + apart ) ? 8 : 4;

	if ( avc_bin ( from, start + 3 + apart ) )
		kind += 2;

	if ( avc_bin ( from, start + 3 + 2 * apart ) )
		kind++;

	return kind;

}

int32_t films::avc_kind_both_ask ( const avc_decoder& of, avc_walk& in ) {

	const avc_square* left = avc_square_beside ( of, in, AVC_LEFT );
	const avc_square* above = avc_square_beside ( of, in, AVC_ABOVE );
	int32_t around = ( left && !left->guessed_whole ? 1 : 0 ) + ( above && !above->guessed_whole ? 1 : 0 );

	if ( !avc_bin ( in.chances, 27 + around ) )
		return 0;

	if ( !avc_bin ( in.chances, 30 ) )
		return 1 + avc_bin ( in.chances, 32 );

	int32_t made = avc_bin ( in.chances, 31 );

	for ( int32_t i = 0; i < 3; i++ )
		made = made * 2 + avc_bin ( in.chances, 32 );

	if ( made < 8 )
		return made + 3;

	if ( made == 13 )
		return AVC_KIND_INSIDE + avc_kind_inside_ask ( in.chances, 32, 32, 0 );

	if ( made == 14 )
		return 11;

	if ( made == 15 )
		return 22;

	return made * 2 + avc_bin ( in.chances, 32 ) - 4;

}

int32_t films::avc_kind_ask ( const avc_decoder& of, avc_walk& in ) {

	avc_slice_kind slice = in.rules->head.kind;

	if ( !of.look.by_chance ) {

		int32_t kind = avc_number ( in.bits );
		int32_t moved = slice == avc_slice_kind::P ? 5 : slice == avc_slice_kind::B ? 23 : 0;

		if ( kind - moved > AVC_KIND_PLAIN )
			in.damaged = true;

		return kind < moved ? kind : AVC_KIND_INSIDE + stock::min ( kind - moved, AVC_KIND_PLAIN );

	}

	if ( slice == avc_slice_kind::B )
		return avc_kind_both_ask ( of, in );

	if ( slice == avc_slice_kind::P ) {

		if ( avc_bin ( in.chances, 14 ) )
			return AVC_KIND_INSIDE + avc_kind_inside_ask ( in.chances, 17, 17, 0 );

		if ( !avc_bin ( in.chances, 15 ) )
			return avc_bin ( in.chances, 16 ) ? 3 : 0;

		return avc_bin ( in.chances, 17 ) ? 1 : 2;

	}

	int32_t around = 0;

	for ( int32_t side = AVC_LEFT; side <= AVC_ABOVE; side++ ) {

		const avc_square* one = avc_square_beside ( of, in, side );

		if ( one && one->kind != avc_kind::INSIDE_4 && one->kind != avc_kind::INSIDE_8 )
			around++;

	}

	return AVC_KIND_INSIDE + avc_kind_inside_ask ( in.chances, 3 + around, 5, 1 );

}

int32_t films::avc_part_ask ( const avc_decoder& of, avc_walk& in ) {

	bool both = in.rules->head.kind == avc_slice_kind::B;

	if ( !of.look.by_chance ) {

		int32_t part = avc_number ( in.bits );

		if ( part > ( both ? 12 : 3 ) )
			in.damaged = true;

		return in.damaged ? 0 : part;

	}

	avc_chances& from = in.chances;

	if ( !both ) {

		if ( avc_bin ( from, 21 ) )
			return 0;

		if ( !avc_bin ( from, 22 ) )
			return 1;

		return avc_bin ( from, 23 ) ? 2 : 3;

	}

	if ( !avc_bin ( from, 36 ) )
		return 0;

	if ( !avc_bin ( from, 37 ) )
		return 1 + avc_bin ( from, 39 );

	int32_t part = 3;

	if ( avc_bin ( from, 38 ) ) {

		if ( avc_bin ( from, 39 ) )
			return 11 + avc_bin ( from, 39 );

		part += 4;

	}

	part += avc_bin ( from, 39 ) ? 2 : 0;

	return part + avc_bin ( from, 39 );

}

bool films::avc_wide_ask ( const avc_decoder& of, avc_walk& in ) {

	if ( !of.look.by_chance )
		return avc_flag ( in.bits );

	const avc_square* left = avc_square_beside ( of, in, AVC_LEFT );
	const avc_square* above = avc_square_beside ( of, in, AVC_ABOVE );

	return avc_bin ( in.chances, 399 + ( left && left->wide ? 1 : 0 ) + ( above && above->wide ? 1 : 0 ) );

}

int32_t films::avc_mode_ask ( const avc_decoder& of, avc_walk& in, int32_t usual ) {

	int32_t other = 0;

	if ( of.look.by_chance ) {

		if ( avc_bin ( in.chances, 68 ) )
			return usual;

		for ( int32_t i = 0; i < 3; i++ )
			other |= avc_bin ( in.chances, 69 ) << i;

	} else {

		if ( avc_flag ( in.bits ) )
			return usual;

		other = static_cast < int32_t > ( avc_take ( in.bits, 3 ) );

	}

	return other < usual ? other : other + 1;

}

int32_t films::avc_chroma_mode_ask ( const avc_decoder& of, avc_walk& in ) {

	if ( !of.look.by_chance ) {

		int32_t mode = avc_number ( in.bits );

		if ( mode > 3 )
			in.damaged = true;

		return mode & 3;

	}

	const avc_square* left = avc_square_beside ( of, in, AVC_LEFT );
	const avc_square* above = avc_square_beside ( of, in, AVC_ABOVE );

	if ( !avc_bin ( in.chances, 64 + ( left && left->chroma_mode != 0 ? 1 : 0 ) + ( above && above->chroma_mode != 0 ? 1 : 0 ) ) )
		return 0;

	if ( !avc_bin ( in.chances, 67 ) )
		return 1;

	return avc_bin ( in.chances, 67 ) ? 3 : 2;

}

int32_t films::avc_pattern_ask ( const avc_decoder& of, avc_walk& in ) {

	bool colored = of.now.chroma == 1 || of.now.chroma == 2;

	if ( !of.look.by_chance ) {

		int32_t code = avc_number ( in.bits );
		int32_t column = in.square->inside ( ) ? 0 : 1;

		if ( code >= ( colored ? 48 : 16 ) ) {

			in.damaged = true;
			return 0;

		}

		return colored ? avc_patterns [ code ] [ column ] : avc_patterns_gray [ code ] [ column ];

	}

	int32_t made = 0;

	for ( int32_t part = 0; part < 4; part++ ) {

		int32_t x = ( part & 1 ) * 8;
		int32_t y = ( part >> 1 ) * 8;
		int32_t around = 0;

		for ( int32_t side = AVC_LEFT; side <= AVC_ABOVE; side++ ) {

			avc_spot spot = side == AVC_LEFT ? avc_beside ( of, in, x - 1, y, 16, 16 ) : avc_beside ( of, in, x, y - 1, 16, 16 );

			if ( spot.square < 0 )
				continue;

			int32_t pattern = spot.square == in.at ? made : of.squares [ spot.square ].pattern;

			if ( ( ( pattern >> ( ( spot.y >> 3 ) * 2 + ( spot.x >> 3 ) ) ) & 1 ) == 0 )
				around += side == AVC_LEFT ? 1 : 2;

		}

		made |= avc_bin ( in.chances, 73 + around ) << part;

	}

	if ( !colored )
		return made;

	const avc_square* left = avc_square_beside ( of, in, AVC_LEFT );
	const avc_square* above = avc_square_beside ( of, in, AVC_ABOVE );
	int32_t before = left ? left->pattern >> 4 : 0;
	int32_t over = above ? above->pattern >> 4 : 0;

	if ( !avc_bin ( in.chances, 77 + ( before != 0 ? 1 : 0 ) + ( over != 0 ? 2 : 0 ) ) )
		return made;

	return made | ( avc_bin ( in.chances, 81 + ( before == 2 ? 1 : 0 ) + ( over == 2 ? 2 : 0 ) ) ? 32 : 16 );

}

bool films::avc_quant_ask ( const avc_decoder& of, avc_walk& in ) {

	int32_t extra = 6 * ( of.now.depth - 8 );
	int32_t step = 0;

	if ( of.look.by_chance ) {

		int32_t which = in.stepped ? 1 : 0;
		int32_t code = 0;

		while ( avc_bin ( in.chances, 60 + which ) ) {

			which = 2 + ( which >> 1 );

			if ( ++code > 2 * ( 52 + extra ) )
				return false;

		}

		step = code & 1 ? ( code + 1 ) >> 1 : -( code >> 1 );

	} else
		step = avc_signed ( in.bits );

	in.stepped = step != 0;

	if ( step < -( 26 + extra / 2 ) || step > 25 + extra / 2 )
		return false;

	in.quant = ( in.quant + step + 52 + 2 * extra ) % ( 52 + extra ) - extra;

	return true;

}

bool films::avc_ref_past ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t x, int32_t y ) {

	avc_spot spot = avc_beside ( of, in, x, y, 16, 16 );

	if ( spot.square < 0 )
		return false;

	const avc_square& square = of.squares [ spot.square ];
	int32_t part = ( spot.y >> 3 ) * 2 + ( spot.x >> 3 );

	if ( ( square.guessed >> part ) & 1 )
		return false;

	return square.refs [ list ] [ part ] > ( of.mixed && !in.field && square.field ? 1 : 0 );

}

int32_t films::avc_ref_ask ( const avc_decoder& of, avc_walk& in, int32_t list, int32_t part, int32_t count ) {

	if ( count < 2 )
		return 0;

	int32_t ref = 0;

	if ( !of.look.by_chance ) {

		ref = count == 2 ? !avc_flag ( in.bits ) : avc_number ( in.bits );

	} else {

		int32_t x = ( part & 1 ) * 8;
		int32_t y = ( part >> 1 ) * 8;
		int32_t which = ( avc_ref_past ( of, in, list, x - 1, y ) ? 1 : 0 ) + ( avc_ref_past ( of, in, list, x, y - 1 ) ? 2 : 0 );

		while ( ref < count && avc_bin ( in.chances, 54 + which ) ) {

			ref++;
			which = ( which >> 2 ) + 4;

		}

	}

	if ( ref >= count ) {

		in.damaged = true;
		return 0;

	}

	return ref;

}

int32_t films::avc_step_beside ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t x, int32_t y, int32_t part ) {

	avc_spot spot = avc_beside ( of, in, x, y, 16, 16 );

	if ( spot.square < 0 )
		return 0;

	int32_t step = of.steps [ spot.square ].moves [ list ] [ ( spot.y >> 2 ) * 4 + ( spot.x >> 2 ) ] [ part ];

	if ( !of.mixed || part == 0 || of.squares [ spot.square ].field == in.field )
		return step;

	return in.field ? step >> 1 : step * 2;

}

int32_t films::avc_step_part_ask ( avc_walk& in, int32_t first, int32_t around ) {

	avc_chances& from = in.chances;

	if ( !avc_bin ( from, first + ( around < 3 ? 0 : around > 32 ? 2 : 1 ) ) )
		return 0;

	int32_t step = 1;
	int32_t which = 3;

	while ( step < AVC_STEP_PLAIN && avc_bin ( from, first + which ) ) {

		which = stock::min ( which + 1, 6 );
		step++;

	}

	if ( step >= AVC_STEP_PLAIN ) {

		int32_t width = 3;

		while ( avc_even_bin ( from ) ) {

			step += 1 << width;

			if ( ++width > AVC_STEP_BITS_MOST ) {

				in.damaged = true;
				return 0;

			}

		}

		while ( width-- > 0 )
			step += avc_even_bin ( from ) << width;

	}

	return avc_even_bin ( from ) ? -step : step;

}

films::avc_move films::avc_step_ask ( const avc_decoder& of, avc_walk& in, int32_t list, int32_t x, int32_t y ) {

	int32_t steps [ 2 ] = { };

	for ( int32_t part = 0; part < 2; part++ ) {

		if ( of.look.by_chance )
			steps [ part ] = avc_step_part_ask ( in, part == 0 ? 40 : 47, avc_step_beside ( of, in, list, x - 1, y, part ) + avc_step_beside ( of, in, list, x, y - 1, part ) );
		else
			steps [ part ] = avc_signed ( in.bits );

	}

	return avc_move { static_cast < int16_t > ( steps [ 0 ] ), static_cast < int16_t > ( steps [ 1 ] ) };

}