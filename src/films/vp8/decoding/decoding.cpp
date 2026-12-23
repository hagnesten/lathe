#include "films/vp8/decoding/decoding.h"
#include "films/vp8/drawing/drawing.h"
#include "films/vp8/heading/heading.h"
#include "films/vp8/moving/moving.h"
#include "image/webp/guessing/guessing.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

films::vp8_decoder* films::vp8_open ( ) {

	return stock::create < vp8_decoder > ( stock::memory_tag::DATA );

}

void films::vp8_close ( vp8_decoder* of ) {

	if ( of )
		stock::destroy ( of );

}

const films::raw_picture* films::vp8_decode ( vp8_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why ) {

	image::webp_frame& frame = of.frame;

	if ( !vp8_head_read ( of, bytes, size, why ) ) {

		of.ready = false;
		return nullptr;

	}

	vp8_room_make ( of );

	if ( !vp8_squares_read ( of, why ) ) {

		of.ready = false;
		return nullptr;

	}

	jobs::parallel_waves ( on, frame.across, frame.down, VP8_LAG, VP8_GRAIN, [ & ] ( int32_t x, int32_t y ) { vp8_square_draw ( of, x, y ); } );

	if ( frame.level > 0 )
		jobs::parallel_waves ( on, frame.across, frame.down, VP8_LAG, VP8_GRAIN, [ & ] ( int32_t x, int32_t y ) { vp8_square_soften ( of, x, y ); } );

	vp8_frame_end ( of );

	return of.head.show ? &of.shown : nullptr;

}

void films::vp8_room_make ( vp8_decoder& of ) {

	image::webp_frame& frame = of.frame;
	int32_t count = frame.across * frame.down;

	for ( int32_t plane = 0; plane < 3; plane++ ) {

		int32_t side = plane == 0 ? 16 : 8;

		if ( frame.planes [ plane ].width != frame.across * side || frame.planes [ plane ].height != frame.down * side )
			frame.planes [ plane ].create ( frame.across * side, frame.down * side );

	}

	if ( of.squares.count ( ) != count ) {

		of.squares.resize ( count );
		of.values.resize ( count * VP8_VALUES );

	}

	stock::bytes_zero ( of.values.data ( ), static_cast < int64_t > ( of.values.count ( ) ) * 2 );
	frame.above_modes.fill ( frame.across * 4, static_cast < uint8_t > ( 0 ) );
	frame.above_filled.fill ( frame.across * 9, static_cast < uint8_t > ( 0 ) );

}

bool films::vp8_squares_read ( vp8_decoder& of, stock::text& why ) {

	image::webp_frame& frame = of.frame;

	for ( int32_t y = 0; y < frame.down; y++ ) {

		stock::bytes_zero ( frame.left_modes, sizeof ( frame.left_modes ) );
		stock::bytes_zero ( frame.left_filled, sizeof ( frame.left_filled ) );

		for ( int32_t x = 0; x < frame.across; x++ )
			vp8_square_read ( of, x, y );

		if ( frame.head.past > WEBP_PAST_MOST || frame.parts [ y % frame.part_count ].past > WEBP_PAST_MOST ) {

			why = stock::text ( "a VP8 frame ends before its last square" );
			return false;

		}

	}

	return true;

}

void films::vp8_square_read ( vp8_decoder& of, int32_t x, int32_t y ) {

	image::webp_frame& frame = of.frame;
	image::webp_odds& in = frame.head;
	int32_t at = y * frame.across + x;
	vp8_square& square = of.squares [ at ];
	uint8_t& segment = of.segments [ at ];

	square = vp8_square { };

	if ( frame.segment_map )
		segment = image::webp_segment_read ( frame );

	bool skipped = frame.may_skip && in.flag ( frame.skip_odds );

	if ( of.head.key )
		image::webp_modes_read ( frame, x, square.luma, square.chroma, square.modes );
	else if ( in.flag ( of.head.moved_odds ) )
		vp8_square_move ( of, x, y, square );
	else
		vp8_square_inside ( of, x, square );

	bool split = square.pieces || square.luma == image::webp_mode::SPLIT;

	if ( skipped )
		image::webp_square_skip ( frame, x, split );

	square.empty = skipped || !image::webp_square_tokens ( frame, frame.parts [ y % frame.part_count ], x, frame.segments [ frame.segmented ? segment : 0 ].steps, split, of.values.data ( ) + static_cast < int64_t > ( at ) * VP8_VALUES );

}

void films::vp8_square_inside ( vp8_decoder& of, int32_t x, vp8_square& out ) {

	const uint8_t block_odds [ WEBP_BLOCK_MODE_ODDS ] = { 120, 90, 79, 133, 87, 85, 80, 111, 151 };
	image::webp_odds& in = of.frame.head;
	const uint8_t* luma = of.odds.luma;
	const uint8_t* chroma = of.odds.chroma;

	if ( !in.flag ( luma [ 0 ] ) )
		out.luma = image::webp_mode::FLAT;
	else if ( !in.flag ( luma [ 1 ] ) )
		out.luma = in.flag ( luma [ 2 ] ) ? image::webp_mode::ACROSS : image::webp_mode::DOWN;
	else
		out.luma = in.flag ( luma [ 3 ] ) ? image::webp_mode::SPLIT : image::webp_mode::SLOPE;

	for ( uint8_t& one : out.modes )
		if ( out.luma == image::webp_mode::SPLIT )
			one = static_cast < uint8_t > ( image::webp_block_mode_read ( in, block_odds ) );

	if ( in.flag ( chroma [ 0 ] ) )
		out.chroma = !in.flag ( chroma [ 1 ] ) ? image::webp_mode::DOWN : in.flag ( chroma [ 2 ] ) ? image::webp_mode::SLOPE : image::webp_mode::ACROSS;

}

void films::vp8_frame_end ( vp8_decoder& of ) {

	const vp8_head& head = of.head;
	int32_t& last = of.slots [ 0 ];
	int32_t& golden = of.slots [ 1 ];
	int32_t& spare = of.slots [ 2 ];
	int32_t now = 0;

	while ( now == last || now == golden || now == spare )
		now++;

	for ( int32_t plane = 0; plane < 3; plane++ )
		stock::swap ( of.buffers [ now ] [ plane ], of.frame.planes [ plane ] );

	if ( head.spare == vp8_refill::FROM_LAST || head.spare == vp8_refill::FROM_OTHER )
		spare = head.spare == vp8_refill::FROM_LAST ? last : golden;

	if ( head.golden == vp8_refill::FROM_LAST || head.golden == vp8_refill::FROM_OTHER )
		golden = head.golden == vp8_refill::FROM_LAST ? last : spare;

	if ( head.spare == vp8_refill::FROM_THIS )
		spare = now;

	if ( head.golden == vp8_refill::FROM_THIS )
		golden = now;

	if ( head.keep_last )
		last = now;

	if ( !head.keep_odds )
		of.odds = of.saved;

	of.ready = true;

	if ( head.show )
		vp8_picture_take ( of.frame, of.buffers [ now ], of.shown );

}

void films::vp8_picture_take ( const image::webp_frame& frame, const image::webp_plane* from, raw_picture& to ) {

	to.width = frame.width;
	to.height = frame.height;
	to.across = 1;
	to.down = 1;
	to.depth = 8;

	for ( int32_t plane = 0; plane < 3; plane++ ) {

		int32_t wide = plane == 0 ? frame.width : ( frame.width + 1 ) / 2;
		int32_t high = plane == 0 ? frame.height : ( frame.height + 1 ) / 2;

		to.strides [ plane ] = wide;
		to.planes [ plane ].resize ( wide * high );

		for ( int32_t y = 0; y < high; y++ ) {

			const uint8_t* line = from [ plane ].place ( 0, y );
			uint16_t* out = to.planes [ plane ].data ( ) + static_cast < int64_t > ( y ) * wide;

			for ( int32_t x = 0; x < wide; x++ )
				out [ x ] = line [ x ];

		}

	}

}