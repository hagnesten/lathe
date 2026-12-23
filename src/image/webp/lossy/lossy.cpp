#include "image/webp/lossy/lossy.h"
#include "image/webp/guessing/guessing.h"
#include "image/webp/softening/softening.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void image::webp_odds::begin ( const uint8_t* from, int64_t size ) {

	at = from;
	end = from + size;
	held = 0;
	range = 255;
	bits = 0;
	past = 0;

}

bool image::webp_odds::flag ( int32_t odds ) {

	while ( bits < 8 ) {

		held = held << 8 | ( at < end ? *at : 0u );
		bits += 8;

		if ( at < end )
			at++;
		else
			past++;

	}

	uint32_t split = 1 + ( ( range - 1 ) * static_cast < uint32_t > ( odds ) >> 8 );
	uint64_t edge = static_cast < uint64_t > ( split ) << ( bits - 8 );
	bool set = held >= edge;

	if ( set ) {

		held -= edge;
		range -= split;

	} else {

		range = split;

	}

	while ( range < 128 ) {

		range <<= 1;
		bits--;

	}

	return set;

}

uint32_t image::webp_odds::number ( int32_t count ) {

	uint32_t made = 0;

	for ( int32_t i = 0; i < count; i++ )
		made = made << 1 | ( flag ( 128 ) ? 1u : 0u );

	return made;

}

int32_t image::webp_odds::signed_number ( int32_t count ) {

	int32_t made = static_cast < int32_t > ( number ( count ) );

	return flag ( 128 ) ? -made : made;

}

int32_t image::webp_odds::change ( int32_t count ) {

	return flag ( 128 ) ? signed_number ( count ) : 0;

}

void image::webp_plane::create ( int32_t wide, int32_t high ) {

	width = wide;
	height = high;
	stride = wide + WEBP_BORDER + WEBP_BORDER_AFTER;
	pixels.fill ( stride * ( high + WEBP_BORDER ), WEBP_ABOVE_FIRST );

	for ( int32_t y = 0; y < high; y++ )
		*place ( -1, y ) = WEBP_LEFT_FIRST;

}

uint8_t* image::webp_plane::place ( int32_t x, int32_t y ) {

	return pixels.data ( ) + ( y + WEBP_BORDER ) * stride + x + WEBP_BORDER;

}

const uint8_t* image::webp_plane::place ( int32_t x, int32_t y ) const {

	return pixels.data ( ) + ( y + WEBP_BORDER ) * stride + x + WEBP_BORDER;

}

bool image::webp_lossy_size ( const uint8_t* bytes, int64_t size, int32_t& width, int32_t& height ) {

	if ( size < WEBP_LOSSY_HEAD || ( bytes [ 0 ] & 1 ) != 0 || ( bytes [ 0 ] >> 1 & 7 ) > 3 || bytes [ 3 ] != 0x9D || bytes [ 4 ] != 0x01 || bytes [ 5 ] != 0x2A )
		return false;

	width = stock::read_le16 ( bytes + 6 ) & 0x3FFF;
	height = stock::read_le16 ( bytes + 8 ) & 0x3FFF;

	return width > 0 && height > 0;

}

image::status image::webp_lossy_read ( const uint8_t* bytes, int64_t size, picture& into ) {

	webp_frame frame;
	picture work;

	if ( !webp_lossy_size ( bytes, size, frame.width, frame.height ) )
		return status::BAD_HEADER;

	if ( !size_allowed ( frame.width, frame.height ) )
		return status::TOO_LARGE;

	if ( !webp_frame_head ( bytes, size, frame ) )
		return status::TRUNCATED;

	frame.planes [ 0 ].create ( frame.across * 16, frame.down * 16 );
	frame.planes [ 1 ].create ( frame.across * 8, frame.down * 8 );
	frame.planes [ 2 ].create ( frame.across * 8, frame.down * 8 );
	frame.above_modes.fill ( frame.across * 4, 0 );
	frame.above_filled.fill ( frame.across * 9, 0 );
	frame.squares.reserve ( frame.across * frame.down );

	for ( int32_t y = 0; y < frame.down; y++ ) {

		stock::bytes_zero ( frame.left_modes, 4 );
		stock::bytes_zero ( frame.left_filled, 9 );

		for ( int32_t x = 0; x < frame.across; x++ )
			webp_square_read ( frame, x, y );

		if ( frame.head.past > WEBP_PAST_MOST || frame.parts [ y % frame.part_count ].past > WEBP_PAST_MOST )
			return status::TRUNCATED;

	}

	webp_soften ( frame );

	if ( !work.create ( frame.width, frame.height, layout::RGBA8 ) )
		return status::NO_MEMORY;

	webp_frame_colors ( frame, work );
	into = stock::move ( work );

	return status::OK;

}

bool image::webp_frame_head ( const uint8_t* bytes, int64_t size, webp_frame& frame ) {

	int64_t first = ( static_cast < int64_t > ( bytes [ 0 ] ) | bytes [ 1 ] << 8 | bytes [ 2 ] << 16 ) >> 5;

	if ( first > size - WEBP_LOSSY_HEAD )
		return false;

	frame.across = ( frame.width + WEBP_SQUARE - 1 ) / WEBP_SQUARE;
	frame.down = ( frame.height + WEBP_SQUARE - 1 ) / WEBP_SQUARE;
	frame.head.begin ( bytes + WEBP_LOSSY_HEAD, first );
	frame.head.number ( 2 );
	frame.segmented = frame.head.flag ( 128 );

	if ( frame.segmented )
		webp_frame_segments ( frame );

	frame.simple = frame.head.flag ( 128 );
	frame.level = static_cast < int32_t > ( frame.head.number ( 6 ) );
	frame.sharpness = static_cast < int32_t > ( frame.head.number ( 3 ) );

	if ( frame.head.flag ( 128 ) && frame.head.flag ( 128 ) ) {

		int32_t changes [ 8 ];

		for ( int32_t& one : changes )
			one = frame.head.change ( 6 );

		frame.level_change = changes [ 0 ];
		frame.split_change = changes [ 4 ];

	}

	frame.part_count = 1 << frame.head.number ( 2 );

	if ( !webp_frame_parts ( bytes + WEBP_LOSSY_HEAD + first, size - WEBP_LOSSY_HEAD - first, frame ) )
		return false;

	webp_frame_steps ( frame );
	frame.head.flag ( 128 );

	for ( int32_t plane = 0; plane < WEBP_PLANES; plane++ )
		for ( int32_t band = 0; band < WEBP_BANDS; band++ )
			for ( int32_t near = 0; near < WEBP_NEIGHBORS; near++ )
				for ( int32_t i = 0; i < WEBP_TOKEN_ODDS; i++ )
					frame.odds [ plane ] [ band ] [ near ] [ i ] = frame.head.flag ( webp_token_update_odds [ plane ] [ band ] [ near ] [ i ] ) ? static_cast < uint8_t > ( frame.head.number ( 8 ) ) : webp_token_odds [ plane ] [ band ] [ near ] [ i ];

	frame.may_skip = frame.head.flag ( 128 );

	if ( frame.may_skip )
		frame.skip_odds = static_cast < int32_t > ( frame.head.number ( 8 ) );

	return frame.head.past <= WEBP_PAST_MOST;

}

void image::webp_frame_segments ( webp_frame& frame ) {

	frame.segment_map = frame.head.flag ( 128 );

	if ( frame.head.flag ( 128 ) ) {

		frame.segment_exact = frame.head.flag ( 128 );

		for ( webp_segment& one : frame.segments )
			one.step = frame.head.change ( 7 );

		for ( webp_segment& one : frame.segments )
			one.level = frame.head.change ( 6 );

	}

	for ( int32_t i = 0; frame.segment_map && i < 3; i++ )
		if ( frame.head.flag ( 128 ) )
			frame.segment_odds [ i ] = static_cast < uint8_t > ( frame.head.number ( 8 ) );

}

void image::webp_frame_steps ( webp_frame& frame ) {

	int32_t shared = static_cast < int32_t > ( frame.head.number ( 7 ) );
	int32_t changes [ 5 ];

	for ( int32_t& one : changes )
		one = frame.head.change ( 4 );

	for ( webp_segment& one : frame.segments ) {

		int32_t base = !frame.segmented ? shared : one.step + ( frame.segment_exact ? 0 : shared );

		one.steps.luma [ 0 ] = webp_first_steps [ stock::clamp ( base + changes [ 0 ], 0, WEBP_STEPS - 1 ) ];
		one.steps.luma [ 1 ] = webp_other_steps [ stock::clamp ( base, 0, WEBP_STEPS - 1 ) ];
		one.steps.mean [ 0 ] = webp_first_steps [ stock::clamp ( base + changes [ 1 ], 0, WEBP_STEPS - 1 ) ] * 2;
		one.steps.mean [ 1 ] = stock::max ( webp_other_steps [ stock::clamp ( base + changes [ 2 ], 0, WEBP_STEPS - 1 ) ] * 155 / 100, 8 );
		one.steps.chroma [ 0 ] = stock::min ( static_cast < int32_t > ( webp_first_steps [ stock::clamp ( base + changes [ 3 ], 0, WEBP_STEPS - 1 ) ] ), 132 );
		one.steps.chroma [ 1 ] = webp_other_steps [ stock::clamp ( base + changes [ 4 ], 0, WEBP_STEPS - 1 ) ];

	}

}

bool image::webp_frame_parts ( const uint8_t* bytes, int64_t size, webp_frame& frame ) {

	int64_t at = ( frame.part_count - 1 ) * 3;

	if ( at > size )
		return false;

	for ( int32_t i = 0; i < frame.part_count; i++ ) {

		const uint8_t* said = bytes + i * 3;
		int64_t length = i + 1 < frame.part_count ? said [ 0 ] | said [ 1 ] << 8 | said [ 2 ] << 16 : size - at;

		if ( length > size - at )
			return false;

		frame.parts [ i ].begin ( bytes + at, length );
		at += length;

	}

	return true;

}

void image::webp_square_read ( webp_frame& frame, int32_t x, int32_t y ) {

	webp_square made;
	webp_mode luma = webp_mode::FLAT;
	webp_mode chroma = webp_mode::FLAT;
	uint8_t modes [ 16 ] = { };
	int16_t values [ 25 * 16 ] = { };

	if ( frame.segment_map )
		made.segment = webp_segment_read ( frame );

	bool skipped = frame.may_skip && frame.head.flag ( frame.skip_odds );

	webp_modes_read ( frame, x, luma, chroma, modes );
	made.split = luma == webp_mode::SPLIT;
	made.empty = skipped || !webp_square_tokens ( frame, frame.parts [ y % frame.part_count ], x, frame.segments [ made.segment ].steps, made.split, values );

	if ( skipped )
		webp_square_skip ( frame, x, made.split );

	webp_draw_luma ( frame, x, y, luma, modes, values );
	webp_draw_chroma ( frame.planes [ 1 ], x, y, chroma, values + 16 * 16 );
	webp_draw_chroma ( frame.planes [ 2 ], x, y, chroma, values + 20 * 16 );
	frame.squares.push ( made );

}

uint8_t image::webp_segment_read ( webp_frame& frame ) {

	bool high = frame.head.flag ( frame.segment_odds [ 0 ] );

	return static_cast < uint8_t > ( ( high ? 2 : 0 ) + ( frame.head.flag ( frame.segment_odds [ high ? 2 : 1 ] ) ? 1 : 0 ) );

}

void image::webp_modes_read ( webp_frame& frame, int32_t x, webp_mode& luma, webp_mode& chroma, uint8_t* modes ) {

	webp_odds& head = frame.head;
	uint8_t* above = frame.above_modes.data ( ) + x * 4;

	if ( !head.flag ( 145 ) )
		luma = webp_mode::SPLIT;
	else if ( !head.flag ( 156 ) )
		luma = head.flag ( 163 ) ? webp_mode::DOWN : webp_mode::FLAT;
	else
		luma = head.flag ( 128 ) ? webp_mode::SLOPE : webp_mode::ACROSS;

	for ( int32_t i = 0; i < 16; i++ ) {

		uint8_t& over = above [ i % 4 ];
		uint8_t& beside = frame.left_modes [ i / 4 ];

		modes [ i ] = luma == webp_mode::SPLIT ? static_cast < uint8_t > ( webp_block_mode_read ( head, webp_block_mode_odds [ over ] [ beside ] ) ) : static_cast < uint8_t > ( luma );
		over = modes [ i ];
		beside = modes [ i ];

	}

	if ( head.flag ( 142 ) )
		chroma = !head.flag ( 114 ) ? webp_mode::DOWN : head.flag ( 183 ) ? webp_mode::SLOPE : webp_mode::ACROSS;

}

void image::webp_square_skip ( webp_frame& frame, int32_t x, bool split ) {

	stock::bytes_zero ( frame.above_filled.data ( ) + x * 9, split ? 8 : 9 );
	stock::bytes_zero ( frame.left_filled, split ? 8 : 9 );

}
bool image::webp_square_tokens ( webp_frame& frame, webp_odds& in, int32_t x, const webp_steps& steps, bool split, int16_t* values ) {

	uint8_t* above = frame.above_filled.data ( ) + x * 9;
	uint8_t* left = frame.left_filled;
	bool any = false;

	if ( !split ) {

		int16_t* means = values + 24 * 16;
		bool filled = webp_tokens ( in, frame.odds [ 1 ], 0, above [ 8 ] + left [ 8 ], steps.mean, means ) > 0;

		above [ 8 ] = filled;
		left [ 8 ] = filled;
		any = filled;
		webp_spread_means ( means, values );

	}

	for ( int32_t i = 0; i < 24; i++ ) {

		bool luma = i < 16;
		int32_t start = luma ? 0 : i < 20 ? 4 : 6;
		uint8_t& over = above [ luma ? i % 4 : start + i % 2 ];
		uint8_t& beside = left [ luma ? i / 4 : start + i % 4 / 2 ];
		int32_t first = luma && !split ? 1 : 0;
		bool filled = webp_tokens ( in, frame.odds [ !luma ? 2 : split ? 3 : 0 ], first, over + beside, luma ? steps.luma : steps.chroma, values + i * 16 ) > first;

		over = filled;
		beside = filled;
		any = any || filled;

	}

	return any;

}

int32_t image::webp_tokens ( webp_odds& in, const uint8_t odds [ WEBP_BANDS ] [ WEBP_NEIGHBORS ] [ WEBP_TOKEN_ODDS ], int32_t first, int32_t neighbors, const int32_t* steps, int16_t* values ) {

	const uint8_t bands [ 16 ] = { 0, 1, 2, 3, 6, 4, 5, 6, 6, 6, 6, 6, 6, 6, 6, 7 };
	const uint8_t places [ 16 ] = { 0, 1, 4, 8, 5, 2, 3, 6, 9, 12, 13, 10, 7, 11, 14, 15 };
	bool after_zero = false;

	for ( int32_t i = first; i < 16; i++ ) {

		const uint8_t* one = odds [ bands [ i ] ] [ neighbors ];

		if ( !after_zero && !in.flag ( one [ 0 ] ) )
			return i;

		after_zero = !in.flag ( one [ 1 ] );
		neighbors = 0;

		if ( after_zero )
			continue;

		int32_t value = in.flag ( one [ 2 ] ) ? webp_token_large ( in, one ) : 1;

		neighbors = value > 1 ? 2 : 1;
		values [ places [ i ] ] = static_cast < int16_t > ( ( in.flag ( 128 ) ? -value : value ) * steps [ i > 0 ? 1 : 0 ] );

	}

	return 16;

}

int32_t image::webp_token_large ( webp_odds& in, const uint8_t* odds ) {

	const uint8_t extra [ 6 ] [ 12 ] = { { 159 }, { 165, 145 }, { 173, 148, 140 }, { 176, 155, 140, 135 }, { 180, 157, 141, 134, 130 }, { 254, 254, 243, 230, 196, 177, 153, 140, 133, 130, 129 } };
	const int32_t bases [ 6 ] = { 5, 7, 11, 19, 35, 67 };
	int32_t group = 0;
	int32_t more = 0;

	if ( !in.flag ( odds [ 3 ] ) )
		return !in.flag ( odds [ 4 ] ) ? 2 : in.flag ( odds [ 5 ] ) ? 4 : 3;

	if ( !in.flag ( odds [ 6 ] ) )
		group = in.flag ( odds [ 7 ] ) ? 1 : 0;
	else if ( !in.flag ( odds [ 8 ] ) )
		group = in.flag ( odds [ 9 ] ) ? 3 : 2;
	else
		group = in.flag ( odds [ 10 ] ) ? 5 : 4;

	for ( const uint8_t* one = extra [ group ]; *one != 0; one++ )
		more = more * 2 + ( in.flag ( *one ) ? 1 : 0 );

	return bases [ group ] + more;

}

void image::webp_frame_colors ( const webp_frame& frame, picture& into ) {

	for ( int32_t y = 0; y < frame.height; y++ ) {

		const uint8_t* light = frame.planes [ 0 ].place ( 0, y );
		int32_t last_row = ( frame.height + 1 ) / 2 - 1;
		int32_t last_column = ( frame.width + 1 ) / 2 - 1;
		int32_t near_row = y / 2;
		int32_t far_row = stock::clamp ( y % 2 == 0 ? near_row - 1 : near_row + 1, 0, last_row );
		uint8_t* pixel = into.row ( y );

		for ( int32_t x = 0; x < frame.width; x++, pixel += 4 ) {

			int32_t near = x / 2;
			int32_t far = stock::clamp ( x % 2 == 0 ? near - 1 : near + 1, 0, last_column );
			int32_t tints [ 2 ];

			for ( int32_t i = 0; i < 2; i++ ) {

				const uint8_t* close = frame.planes [ i + 1 ].place ( 0, near_row );
				const uint8_t* away = frame.planes [ i + 1 ].place ( 0, far_row );

				tints [ i ] = ( close [ near ] * 9 + close [ far ] * 3 + away [ near ] * 3 + away [ far ] + 8 ) / 16 - 128;

			}

			int32_t base = ( light [ x ] - 16 ) * 76309 + 32768;

			pixel [ 0 ] = static_cast < uint8_t > ( stock::clamp ( ( base + tints [ 1 ] * 104597 ) >> 16, 0, 255 ) );
			pixel [ 1 ] = static_cast < uint8_t > ( stock::clamp ( ( base - tints [ 0 ] * 25675 - tints [ 1 ] * 53279 ) >> 16, 0, 255 ) );
			pixel [ 2 ] = static_cast < uint8_t > ( stock::clamp ( ( base + tints [ 0 ] * 132201 ) >> 16, 0, 255 ) );
			pixel [ 3 ] = 255;

		}

	}

}