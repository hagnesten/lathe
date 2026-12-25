#include "films/avc/words/words.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void films::avc_words_make ( avc_words& to ) {

	for ( int32_t table = 0; table < 6; table++ ) {

		for ( const avc_code& one : avc_token_codes [ table ] ) {

			if ( one.length == 0 )
				continue;

			if ( table == 3 ) {

				to.plain [ one.bits ] = avc_word { one.length, one.value };
				continue;

			}

			if ( one.bits == 0 ) {

				for ( avc_word& word : to.tokens [ table ] [ one.length ] )
					word = avc_word { one.length, one.value };

				continue;

			}

			int32_t tail = 31 - __builtin_clz ( static_cast < uint32_t > ( one.bits ) );
			int32_t lead = one.length - 1 - tail;
			int32_t spare = 3 - tail;
			int32_t from = ( one.bits - ( 1 << tail ) ) << spare;

			for ( int32_t i = 0; i < 1 << spare; i++ )
				to.tokens [ table ] [ lead ] [ from + i ] = avc_word { one.length, one.value };

		}

	}

	for ( int32_t i = 0; i < 15; i++ )
		avc_words_fill ( to.zeros [ i ], AVC_ZERO_BITS, avc_zero_codes [ i ], AVC_ZERO_CODES );

	for ( int32_t i = 0; i < 3; i++ )
		avc_words_fill ( to.zeros_small [ i ], AVC_ZERO_SMALL_BITS, avc_zero_codes_small [ i ], 4 );

	for ( int32_t i = 0; i < 7; i++ )
		avc_words_fill ( to.zeros_wide [ i ], AVC_ZERO_WIDE_BITS, avc_zero_codes_wide [ i ], 8 );

	for ( int32_t i = 0; i < 7; i++ )
		avc_words_fill ( to.runs [ i ], AVC_RUN_BITS, avc_run_codes [ i ], AVC_RUN_CODES );

}

void films::avc_words_fill ( avc_word* to, int32_t width, const avc_code* from, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t spare = width - from [ i ].length;

		if ( from [ i ].length == 0 || spare < 0 )
			continue;

		for ( int32_t k = 0; k < 1 << spare; k++ )
			to [ ( from [ i ].bits << spare ) + k ] = avc_word { from [ i ].length, from [ i ].value };

	}

}

int32_t films::avc_word_read ( avc_bits& from, const avc_word* in, int32_t width ) {

	const avc_word& word = in [ avc_look ( from, width ) ];

	if ( word.length == 0 ) {

		from.over = true;
		return 0;

	}

	avc_skip ( from, word.length );

	return word.value;

}

int32_t films::avc_token_read ( avc_bits& from, const avc_words& in, int32_t around ) {

	if ( around >= 8 )
		return avc_word_read ( from, in.plain, 6 );

	int32_t table = around == -1 ? 4 : around == -2 ? 5 : around < 2 ? 0 : around < 4 ? 1 : 2;
	uint32_t ahead = avc_look ( from, 19 );
	int32_t lead = ahead == 0 ? 19 : __builtin_clz ( ahead ) - 13;

	if ( table == 4 )
		lead = stock::min ( lead, 7 );

	if ( lead >= AVC_TOKEN_LEADS ) {

		from.over = true;
		return 0;

	}

	const avc_word& word = in.tokens [ table ] [ lead ] [ ( ahead >> ( 15 - lead ) ) & 7 ];

	if ( word.length == 0 ) {

		from.over = true;
		return 0;

	}

	avc_skip ( from, word.length );

	return word.value;

}

int32_t films::avc_block_read ( avc_bits& from, const avc_words& in, int32_t around, int32_t most, int32_t* levels ) {

	int32_t token = avc_token_read ( from, in, around );
	int32_t total = token >> 2;
	int32_t ones = token & 3;
	int32_t values [ AVC_BLOCK_MOST ] = { };
	int32_t suffix = total > 10 && ones < 3 ? 1 : 0;

	if ( total > most ) {

		from.over = true;
		return 0;

	}

	for ( int32_t i = 0; i < total; i++ ) {

		if ( i < ones ) {

			values [ i ] = avc_flag ( from ) ? -1 : 1;
			continue;

		}

		uint32_t ahead = avc_look ( from, 32 );
		int32_t prefix = ahead == 0 ? 32 : __builtin_clz ( ahead );

		if ( prefix > 24 ) {

			from.over = true;
			return 0;

		}

		avc_skip ( from, prefix + 1 );

		int32_t code = stock::min ( 15, prefix ) << suffix;
		int32_t width = prefix == 14 && suffix == 0 ? 4 : prefix >= 15 ? prefix - 3 : suffix;

		code += static_cast < int32_t > ( avc_take ( from, width ) );

		if ( prefix >= 15 && suffix == 0 )
			code += 15;

		if ( prefix >= 16 )
			code += ( 1 << ( prefix - 3 ) ) - 4096;

		if ( i == ones && ones < 3 )
			code += 2;

		values [ i ] = code & 1 ? ( -code - 1 ) >> 1 : ( code + 2 ) >> 1;

		if ( suffix == 0 )
			suffix = 1;

		if ( stock::abs ( values [ i ] ) > ( 3 << ( suffix - 1 ) ) && suffix < 6 )
			suffix++;

	}

	int32_t left = 0;

	if ( total > 0 && total < most ) {

		if ( most == 4 )
			left = avc_word_read ( from, in.zeros_small [ total - 1 ], AVC_ZERO_SMALL_BITS );
		else if ( most == 8 )
			left = avc_word_read ( from, in.zeros_wide [ total - 1 ], AVC_ZERO_WIDE_BITS );
		else
			left = avc_word_read ( from, in.zeros [ total - 1 ], AVC_ZERO_BITS );

	}

	int32_t place = total + left - 1;

	if ( place >= most ) {

		from.over = true;
		return 0;

	}

	for ( int32_t i = 0; i < total; i++ ) {

		levels [ place ] = values [ i ];

		int32_t run = left > 0 && i < total - 1 ? avc_word_read ( from, in.runs [ stock::min ( left, 7 ) - 1 ], AVC_RUN_BITS ) : 0;

		if ( run > left ) {

			from.over = true;
			return total;

		}

		left -= run;
		place -= run + 1;

	}

	return total;

}