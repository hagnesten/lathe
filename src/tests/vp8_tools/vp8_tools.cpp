#include "tests/vp8_tools/vp8_tools.h"
#include "image/webp/guessing/guessing.h"
#include "image/webp/softening/softening.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "video/motion/motion.h"

bool tests::vp8_reader::read ( const stock::list < uint8_t >& bytes ) {

	moved_squares = 0;
	drawn_squares = 0;

	if ( bytes.count ( ) < 3 || !( ( bytes [ 0 ] & 1 ) == 0 ? read_whole ( bytes ) : read_change ( bytes ) ) )
		return false;

	for ( int32_t i = 0; i < 3; i++ )
		before [ i ] = frame.planes [ i ];

	return true;

}

bool tests::vp8_reader::read_whole ( const stock::list < uint8_t >& bytes ) {

	frame = image::webp_frame ( );

	if ( !image::webp_lossy_size ( bytes.data ( ), bytes.count ( ), frame.width, frame.height ) || !image::webp_frame_head ( bytes.data ( ), bytes.count ( ), frame ) )
		return false;

	for ( int32_t i = 0; i < 3; i++ )
		frame.planes [ i ].create ( frame.across * ( i == 0 ? 16 : 8 ), frame.down * ( i == 0 ? 16 : 8 ) );

	frame.above_modes.fill ( frame.across * 4, 0 );
	frame.above_filled.fill ( frame.across * 9, 0 );

	for ( int32_t y = 0; y < frame.down; y++ ) {

		stock::bytes_zero ( frame.left_modes, 4 );
		stock::bytes_zero ( frame.left_filled, 9 );

		for ( int32_t x = 0; x < frame.across; x++ )
			image::webp_square_read ( frame, x, y );

	}

	image::webp_soften ( frame );
	moves.clear ( );
	moves.resize ( frame.across * frame.down );

	return true;

}

bool tests::vp8_reader::read_change ( const stock::list < uint8_t >& bytes ) {

	image::webp_odds& head = frame.head;
	int32_t first = ( bytes [ 0 ] | bytes [ 1 ] << 8 | bytes [ 2 ] << 16 ) >> 5;

	if ( moves.empty ( ) || first + 3 > bytes.count ( ) )
		return false;

	head.begin ( bytes.data ( ) + 3, first );

	if ( head.number ( 2 ) != 0 )
		return false;

	frame.level = static_cast < int32_t > ( head.number ( 6 ) );
	frame.sharpness = static_cast < int32_t > ( head.number ( 3 ) );

	if ( head.flag ( 128 ) )
		return false;

	frame.part_count = 1 << head.number ( 2 );

	if ( !image::webp_frame_parts ( bytes.data ( ) + 3 + first, bytes.count ( ) - 3 - first, frame ) )
		return false;

	image::webp_frame_steps ( frame );

	if ( head.number ( 8 ) != 0 || !head.flag ( 128 ) || !head.flag ( 128 ) )
		return false;

	for ( int32_t i = 0; i < static_cast < int32_t > ( sizeof ( frame.odds ) ); i++ )
		if ( head.flag ( ( &image::webp_token_update_odds [ 0 ] [ 0 ] [ 0 ] [ 0 ] ) [ i ] ) )
			( &frame.odds [ 0 ] [ 0 ] [ 0 ] [ 0 ] ) [ i ] = static_cast < uint8_t > ( head.number ( 8 ) );

	int32_t skip_odds = head.flag ( 128 ) ? static_cast < int32_t > ( head.number ( 8 ) ) : 0;
	int32_t moved_odds = static_cast < int32_t > ( head.number ( 8 ) );

	if ( skip_odds == 0 || head.number ( 8 ) != 255 || head.number ( 8 ) != 128 || head.number ( 2 ) != 0 )
		return false;

	for ( int32_t i = 0; i < 2 * MOTION_ODDS; i++ )
		if ( head.flag ( ( &video::motion_update_odds [ 0 ] [ 0 ] ) [ i ] ) )
			return false;

	frame.squares.clear ( );
	frame.above_filled.fill ( frame.across * 9, 0 );

	for ( int32_t y = 0; y < frame.down; y++ ) {

		stock::bytes_zero ( frame.left_filled, 9 );

		for ( int32_t x = 0; x < frame.across; x++ )
			square ( x, y, skip_odds, moved_odds );

	}

	soften ( );

	for ( int32_t i = 0; i < frame.part_count; i++ )
		if ( frame.parts [ i ].past > WEBP_PAST_MOST )
			return false;

	return head.past <= WEBP_PAST_MOST;

}

void tests::vp8_reader::square ( int32_t x, int32_t y, int32_t skip_odds, int32_t moved_odds ) {

	image::webp_odds& head = frame.head;
	image::webp_square made;
	int16_t values [ 25 * 16 ] = { };
	bool skipped = head.flag ( skip_odds );
	vp8_moved& mine = moves [ y * frame.across + x ];
	image::webp_mode luma = image::webp_mode::FLAT;
	image::webp_mode chroma = image::webp_mode::FLAT;

	mine = vp8_moved ( );

	if ( head.flag ( moved_odds ) ) {

		head.flag ( 255 );
		mine = vector ( x, y );
		moved_squares++;

	} else {

		if ( head.flag ( 112 ) )
			luma = head.flag ( 86 ) ? ( head.flag ( 37 ) ? image::webp_mode::SPLIT : image::webp_mode::SLOPE ) : head.flag ( 140 ) ? image::webp_mode::ACROSS : image::webp_mode::DOWN;

		if ( head.flag ( 162 ) )
			chroma = !head.flag ( 101 ) ? image::webp_mode::DOWN : head.flag ( 204 ) ? image::webp_mode::SLOPE : image::webp_mode::ACROSS;

		drawn_squares++;

	}

	made.empty = skipped || !image::webp_square_tokens ( frame, frame.parts [ y % frame.part_count ], x, frame.segments [ 0 ].steps, false, values );

	if ( skipped ) {

		stock::bytes_zero ( frame.above_filled.data ( ) + x * 9, 9 );
		stock::bytes_zero ( frame.left_filled, 9 );

	}

	frame.squares.push ( made );

	if ( !mine.moved ) {

		const uint8_t modes [ 16 ] = { };

		image::webp_draw_luma ( frame, x, y, luma, modes, values );
		image::webp_draw_chroma ( frame.planes [ 1 ], x, y, chroma, values + 16 * 16 );
		image::webp_draw_chroma ( frame.planes [ 2 ], x, y, chroma, values + 20 * 16 );

		return;

	}

	draw ( 0, x * 16, y * 16, 16, mine.row, mine.column );
	draw ( 1, x * 8, y * 8, 8, mine.row / 2, mine.column / 2 );
	draw ( 2, x * 8, y * 8, 8, mine.row / 2, mine.column / 2 );

	for ( int32_t i = 0; i < 24; i++ ) {

		image::webp_plane& into = frame.planes [ i < 16 ? 0 : i < 20 ? 1 : 2 ];

		image::webp_add_block ( values + i * 16, i < 16 ? into.place ( x * 16 + i % 4 * 4, y * 16 + i / 4 * 4 ) : into.place ( x * 8 + i % 2 * 4, y * 8 + i % 4 / 2 * 4 ), into.stride );

	}

}

tests::vp8_moved tests::vp8_reader::vector ( int32_t x, int32_t y ) {

	image::webp_odds& head = frame.head;
	const int32_t places [ 3 ] [ 3 ] = { { 0, -1, 2 }, { -1, 0, 2 }, { -1, -1, 1 } };
	vp8_moved seen [ 3 ];
	int32_t weights [ 3 ] = { };
	int32_t still = 0;
	int32_t count = 0;
	bool meets_first = false;

	for ( const int32_t ( &place ) [ 3 ] : places ) {

		int32_t column = x + place [ 0 ];
		int32_t row = y + place [ 1 ];

		if ( column < 0 || row < 0 )
			continue;

		const vp8_moved& other = moves [ row * frame.across + column ];

		if ( !other.moved )
			continue;

		if ( other.row == 0 && other.column == 0 ) {

			still += place [ 2 ];

		} else if ( count > 0 && seen [ count - 1 ].row == other.row && seen [ count - 1 ].column == other.column ) {

			weights [ count - 1 ] += place [ 2 ];

		} else {

			meets_first = count == 2 && seen [ 0 ].row == other.row && seen [ 0 ].column == other.column;
			seen [ count ] = other;
			weights [ count++ ] = place [ 2 ];

		}

	}

	if ( meets_first )
		weights [ 0 ]++;

	if ( weights [ 1 ] > weights [ 0 ] ) {

		stock::swap ( weights [ 0 ], weights [ 1 ] );
		stock::swap ( seen [ 0 ], seen [ 1 ] );

	}

	for ( vp8_moved& one : seen ) {

		one.moved = true;
		one.row = stock::clamp ( one.row, -( y * 16 + 16 ) * 8, ( frame.down - y ) * 16 * 8 );
		one.column = stock::clamp ( one.column, -( x * 16 + 16 ) * 8, ( frame.across - x ) * 16 * 8 );

	}

	vp8_moved made;

	made.moved = true;

	if ( !head.flag ( video::motion_way_odds [ still ] [ 0 ] ) )
		return made;

	if ( !head.flag ( video::motion_way_odds [ weights [ 0 ] ] [ 1 ] ) )
		return seen [ 0 ];

	if ( !head.flag ( video::motion_way_odds [ weights [ 1 ] ] [ 2 ] ) )
		return seen [ 1 ];

	head.flag ( video::motion_way_odds [ 0 ] [ 3 ] );

	if ( weights [ 0 ] >= still )
		made = seen [ 0 ];

	made.row += vector_part ( video::motion_odds [ 0 ] ) * 2;
	made.column += vector_part ( video::motion_odds [ 1 ] ) * 2;

	return made;

}

int32_t tests::vp8_reader::vector_part ( const uint8_t* odds ) {

	image::webp_odds& head = frame.head;
	int32_t size = 0;

	if ( head.flag ( odds [ 0 ] ) ) {

		const int32_t order [ 9 ] = { 0, 1, 2, 9, 8, 7, 6, 5, 4 };

		for ( int32_t bit : order )
			size += head.flag ( odds [ 9 + bit ] ) ? 1 << bit : 0;

		if ( size < 16 || head.flag ( odds [ 12 ] ) )
			size += 8;

	} else {

		int32_t node = 1;

		for ( int32_t i = 0; i < 3; i++ ) {

			const int32_t places [ 8 ] = { 0, 0, 1, 4, 2, 3, 5, 6 };

			node = node * 2 + ( head.flag ( odds [ 2 + places [ node ] ] ) ? 1 : 0 );

		}

		size = node - 8;

	}

	return size > 0 && head.flag ( odds [ 1 ] ) ? -size : size;

}

int32_t tests::vp8_sample ( const image::webp_plane& from, int32_t x, int32_t y ) {

	return *from.place ( stock::clamp ( x, 0, from.width - 1 ), stock::clamp ( y, 0, from.height - 1 ) );

}

void tests::vp8_reader::draw ( int32_t plane, int32_t left, int32_t top, int32_t side, int32_t row, int32_t column ) {

	const int16_t* wide = video::motion_taps [ column & 7 ];
	const int16_t* high = video::motion_taps [ row & 7 ];

	for ( int32_t y = 0; y < side; y++ ) {

		for ( int32_t x = 0; x < side; x++ ) {

			int32_t sum = 64;

			for ( int32_t j = 0; j < 6; j++ ) {

				int32_t across = 64;

				for ( int32_t i = 0; i < 6; i++ )
					across += vp8_sample ( before [ plane ], left + x + ( column >> 3 ) + i - 2, top + y + ( row >> 3 ) + j - 2 ) * wide [ i ];

				sum += stock::clamp ( across >> 7, 0, 255 ) * high [ j ];

			}

			*frame.planes [ plane ].place ( left + x, top + y ) = static_cast < uint8_t > ( stock::clamp ( sum >> 7, 0, 255 ) );

		}

	}

}

void tests::vp8_reader::soften ( ) {

	for ( int32_t i = 0; frame.level > 0 && i < frame.squares.count ( ); i++ ) {

		image::webp_limits limits = image::webp_limits_of ( frame, frame.squares [ i ] );

		limits.busy = frame.level >= 40 ? 3 : frame.level >= 20 ? 2 : frame.level >= 15 ? 1 : 0;

		for ( int32_t p = 0; p < 3; p++ )
			image::webp_soften_edges ( frame.planes [ p ], i % frame.across, i / frame.across, p == 0 ? 16 : 8, limits, false, !frame.squares [ i ].empty );

	}

}