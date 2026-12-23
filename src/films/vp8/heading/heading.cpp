#include "films/vp8/heading/heading.h"
#include "films/frame/frame.h"
#include "stock/memory/bytes/bytes.h"

void films::vp8_odds::begin ( ) {

	const uint8_t first_luma [ VP8_LUMA_ODDS ] = { 112, 86, 140, 37 };
	const uint8_t first_chroma [ VP8_CHROMA_ODDS ] = { 162, 101, 204 };

	stock::bytes_copy ( tokens, image::webp_token_odds, sizeof ( tokens ) );
	stock::bytes_copy ( luma, first_luma, sizeof ( luma ) );
	stock::bytes_copy ( chroma, first_chroma, sizeof ( chroma ) );
	stock::bytes_copy ( moves, video::motion_odds, sizeof ( moves ) );

}

bool films::vp8_begins ( uint8_t first ) {

	return ( first & 1 ) == 0;

}

bool films::vp8_shows ( uint8_t first ) {

	return ( first >> 4 & 1 ) != 0;

}

bool films::vp8_head_read ( vp8_decoder& of, const uint8_t* bytes, int64_t size, stock::text& why ) {

	image::webp_frame& frame = of.frame;
	image::webp_odds& in = frame.head;
	vp8_head& head = of.head;

	if ( size < VP8_HEAD ) {

		why = stock::text ( "a VP8 frame ends inside its head" );
		return false;

	}

	head = vp8_head { };
	head.key = vp8_begins ( bytes [ 0 ] );
	head.kind = bytes [ 0 ] >> 1 & 7;
	head.show = vp8_shows ( bytes [ 0 ] );
	head.first = ( bytes [ 0 ] | bytes [ 1 ] << 8 | bytes [ 2 ] << 16 ) >> 5;

	if ( head.kind > VP8_KINDS_MOST ) {

		why = stock::text ( "a VP8 frame is of a kind that is not known" );
		return false;

	}

	if ( !head.key && !of.ready ) {

		why = stock::text ( "a VP8 film goes on without a whole picture before it" );
		return false;

	}

	if ( head.key && !vp8_key_begin ( of, bytes, size, why ) )
		return false;

	int64_t start = head.key ? WEBP_LOSSY_HEAD : VP8_HEAD;

	if ( head.first > size - start ) {

		why = stock::text ( "a VP8 frame ends before its first part does" );
		return false;

	}

	in.begin ( bytes + start, head.first );

	if ( head.key )
		in.number ( 2 );

	frame.segmented = in.flag ( 128 );
	frame.segment_map = false;
	stock::bytes_fill ( frame.segment_odds, 255, sizeof ( frame.segment_odds ) );

	if ( frame.segmented )
		image::webp_frame_segments ( frame );

	vp8_soften_read ( of );
	frame.part_count = 1 << in.number ( 2 );

	if ( !image::webp_frame_parts ( bytes + start + head.first, size - start - head.first, frame ) ) {

		why = stock::text ( "a part of a VP8 frame is longer than the frame" );
		return false;

	}

	image::webp_frame_steps ( frame );

	if ( !head.key )
		vp8_refills_read ( of );

	head.keep_odds = in.flag ( 128 );

	if ( !head.keep_odds )
		of.saved = of.odds;

	if ( !head.key )
		head.keep_last = in.flag ( 128 );

	vp8_odds_read ( of );

	if ( in.past <= WEBP_PAST_MOST )
		return true;

	why = stock::text ( "a VP8 frame ends inside its head" );

	return false;

}

bool films::vp8_key_begin ( vp8_decoder& of, const uint8_t* bytes, int64_t size, stock::text& why ) {

	image::webp_frame& frame = of.frame;
	int32_t width = 0;
	int32_t height = 0;

	if ( !image::webp_lossy_size ( bytes, size, width, height ) ) {

		why = stock::text ( "a whole picture of a VP8 film does not start as it should" );
		return false;

	}

	if ( static_cast < int64_t > ( width ) * height > FRAME_PIXELS_MOST ) {

		why = stock::text ( "a VP8 frame is too large" );
		return false;

	}

	frame.width = width;
	frame.height = height;
	frame.across = ( width + WEBP_SQUARE - 1 ) / WEBP_SQUARE;
	frame.down = ( height + WEBP_SQUARE - 1 ) / WEBP_SQUARE;
	frame.segment_exact = false;

	for ( image::webp_segment& one : frame.segments )
		one = image::webp_segment ( );

	of.segments.fill ( frame.across * frame.down, static_cast < uint8_t > ( 0 ) );

	stock::bytes_zero ( of.source_changes, sizeof ( of.source_changes ) );
	stock::bytes_zero ( of.way_changes, sizeof ( of.way_changes ) );
	stock::bytes_zero ( of.turned, sizeof ( of.turned ) );
	of.odds.begin ( );

	return true;

}

void films::vp8_soften_read ( vp8_decoder& of ) {

	image::webp_frame& frame = of.frame;
	image::webp_odds& in = frame.head;

	frame.simple = in.flag ( 128 );
	frame.level = static_cast < int32_t > ( in.number ( 6 ) );
	frame.sharpness = static_cast < int32_t > ( in.number ( 3 ) );
	of.soften_apart = in.flag ( 128 );

	if ( !of.soften_apart || !in.flag ( 128 ) )
		return;

	for ( int32_t& one : of.source_changes )
		if ( in.flag ( 128 ) )
			one = in.signed_number ( 6 );

	for ( int32_t& one : of.way_changes )
		if ( in.flag ( 128 ) )
			one = in.signed_number ( 6 );

}

void films::vp8_refills_read ( vp8_decoder& of ) {

	image::webp_odds& in = of.frame.head;
	vp8_head& head = of.head;
	bool golden = in.flag ( 128 );
	bool spare = in.flag ( 128 );

	head.golden = golden ? vp8_refill::FROM_THIS : static_cast < vp8_refill > ( in.number ( 2 ) );
	head.spare = spare ? vp8_refill::FROM_THIS : static_cast < vp8_refill > ( in.number ( 2 ) );

	if ( !golden && head.golden == vp8_refill::FROM_THIS )
		head.golden = vp8_refill::KEEP;

	if ( !spare && head.spare == vp8_refill::FROM_THIS )
		head.spare = vp8_refill::KEEP;

	of.turned [ static_cast < int32_t > ( vp8_source::GOLDEN ) ] = in.flag ( 128 );
	of.turned [ static_cast < int32_t > ( vp8_source::SPARE ) ] = in.flag ( 128 );

}

void films::vp8_odds_read ( vp8_decoder& of ) {

	image::webp_frame& frame = of.frame;
	image::webp_odds& in = frame.head;
	vp8_head& head = of.head;
	uint8_t* tokens = &of.odds.tokens [ 0 ] [ 0 ] [ 0 ] [ 0 ];
	const uint8_t* changed = &image::webp_token_update_odds [ 0 ] [ 0 ] [ 0 ] [ 0 ];

	for ( int32_t i = 0; i < static_cast < int32_t > ( sizeof ( of.odds.tokens ) ); i++ )
		if ( in.flag ( changed [ i ] ) )
			tokens [ i ] = static_cast < uint8_t > ( in.number ( 8 ) );

	stock::bytes_copy ( frame.odds, of.odds.tokens, sizeof ( frame.odds ) );
	frame.may_skip = in.flag ( 128 );
	frame.skip_odds = frame.may_skip ? static_cast < int32_t > ( in.number ( 8 ) ) : 0;

	if ( head.key )
		return;

	head.moved_odds = static_cast < int32_t > ( in.number ( 8 ) );
	head.last_odds = static_cast < int32_t > ( in.number ( 8 ) );
	head.golden_odds = static_cast < int32_t > ( in.number ( 8 ) );

	if ( in.flag ( 128 ) )
		for ( uint8_t& one : of.odds.luma )
			one = static_cast < uint8_t > ( in.number ( 8 ) );

	if ( in.flag ( 128 ) )
		for ( uint8_t& one : of.odds.chroma )
			one = static_cast < uint8_t > ( in.number ( 8 ) );

	for ( int32_t part = 0; part < 2; part++ ) {

		for ( int32_t i = 0; i < MOTION_ODDS; i++ ) {

			if ( !in.flag ( video::motion_update_odds [ part ] [ i ] ) )
				continue;

			int32_t half = static_cast < int32_t > ( in.number ( 7 ) );

			of.odds.moves [ part ] [ i ] = static_cast < uint8_t > ( half > 0 ? half * 2 : 1 );

		}

	}

}