#include "image/flashes/flashes.h"
#include "image/transfer/transfer.h"
#include "stock/math/scalar/scalar.h"

bool image::flashes_add ( flash_watch& watch, const uint8_t* rgba, int32_t width, int32_t height, double time ) {

	int32_t cells = FLASHES_ACROSS * FLASHES_DOWN;

	if ( !rgba || width < FLASHES_ACROSS || height < FLASHES_DOWN )
		return false;

	if ( watch.tracks.empty ( ) )
		watch.tracks.resize ( cells * FLASHES_KINDS );

	for ( int32_t i = 0; i < cells; i++ ) {

		float light = 0.0f;
		float red = 0.0f;
		flash_track& lit = watch.tracks [ i ];
		flash_track& reddened = watch.tracks [ cells + i ];

		flashes_cell ( rgba, width, height, i % FLASHES_ACROSS, i / FLASHES_ACROSS, light, red );

		if ( watch.frames == 0 ) {

			lit.low = light;
			lit.high = light;
			reddened.low = red;
			reddened.high = red;

			continue;

		}

		flashes_follow ( lit, light, FLASHES_LIGHT_STEP, FLASHES_LIGHT_DARK, time );
		flashes_follow ( reddened, red, FLASHES_RED_STEP, FLASHES_RED_SCALE, time );

	}

	watch.frames++;
	flashes_judge ( watch, flash_kind::LIGHT, time );
	flashes_judge ( watch, flash_kind::RED, time );

	return true;

}

void image::flashes_cell ( const uint8_t* rgba, int32_t width, int32_t height, int32_t column, int32_t row, float& light, float& red ) {

	int32_t left = column * width / FLASHES_ACROSS;
	int32_t right = ( column + 1 ) * width / FLASHES_ACROSS;
	int32_t top = row * height / FLASHES_DOWN;
	int32_t bottom = ( row + 1 ) * height / FLASHES_DOWN;
	float sums [ 3 ] = { };

	for ( int32_t y = top; y < bottom; y++ ) {

		const uint8_t* at = rgba + ( static_cast < int64_t > ( y ) * width + left ) * 4;

		for ( int32_t x = left; x < right; x++, at += 4 )
			for ( int32_t c = 0; c < 3; c++ )
				sums [ c ] += transfer_now.linear [ at [ c ] ];

	}

	float share = 1.0f / static_cast < float > ( ( right - left ) * ( bottom - top ) );
	float r = sums [ 0 ] * share;
	float g = sums [ 1 ] * share;
	float b = sums [ 2 ] * share;

	light = 0.2126f * r + 0.7152f * g + 0.0722f * b;
	red = r > 0.0f && r >= FLASHES_RED_SHARE * ( r + g + b ) ? stock::max ( r - g - b, 0.0f ) * FLASHES_RED_SCALE : 0.0f;

}

void image::flashes_follow ( flash_track& track, float value, float step, float dark, double time ) {

	bool fell = track.way >= 0 && track.high - value >= step && value < dark;
	bool rose = track.way <= 0 && value - track.low >= step && track.low < dark;

	if ( !fell && !rose ) {

		track.low = track.way > 0 ? track.low : stock::min ( track.low, value );
		track.high = track.way < 0 ? track.high : stock::max ( track.high, value );

		return;

	}

	track.way = rose ? 1 : -1;
	track.low = value;
	track.high = value;
	track.times [ track.changes % FLASHES_CHANGES ] = time;
	track.changes++;

}

bool image::flashes_over ( const flash_track& track, double time ) {

	return track.changes >= FLASHES_CHANGES && time - track.times [ track.changes % FLASHES_CHANGES ] <= FLASHES_SECONDS;

}

void image::flashes_judge ( flash_watch& watch, flash_kind kind, double time ) {

	int32_t which = static_cast < int32_t > ( kind );
	const flash_track* tracks = watch.tracks.data ( ) + which * FLASHES_ACROSS * FLASHES_DOWN;
	int32_t sums [ FLASHES_DOWN + 1 ] [ FLASHES_ACROSS + 1 ] = { };
	flash_found worst;

	for ( int32_t y = 0; y < FLASHES_DOWN; y++ )
		for ( int32_t x = 0; x < FLASHES_ACROSS; x++ )
			sums [ y + 1 ] [ x + 1 ] = sums [ y ] [ x + 1 ] + sums [ y + 1 ] [ x ] - sums [ y ] [ x ] + ( flashes_over ( tracks [ y * FLASHES_ACROSS + x ], time ) ? 1 : 0 );

	for ( int32_t y = 0; y + FLASHES_FIELD_DOWN <= FLASHES_DOWN; y++ ) {

		for ( int32_t x = 0; x + FLASHES_FIELD_ACROSS <= FLASHES_ACROSS; x++ ) {

			int32_t count = sums [ y + FLASHES_FIELD_DOWN ] [ x + FLASHES_FIELD_ACROSS ] - sums [ y ] [ x + FLASHES_FIELD_ACROSS ] - sums [ y + FLASHES_FIELD_DOWN ] [ x ] + sums [ y ] [ x ];
			float share = static_cast < float > ( count ) / static_cast < float > ( FLASHES_FIELD_ACROSS * FLASHES_FIELD_DOWN );

			if ( share <= worst.share )
				continue;

			worst.share = share;
			worst.column = x;
			worst.row = y;

		}

	}

	if ( worst.share < FLASHES_FIELD_SHARE ) {

		watch.open [ which ] = -1;

		return;

	}

	if ( watch.open [ which ] < 0 ) {

		if ( watch.found.count ( ) >= FLASHES_FOUND_MOST )
			return;

		worst.kind = kind;
		worst.from = stock::max ( time - FLASHES_SECONDS, 0.0 );
		worst.to = time;
		watch.open [ which ] = watch.found.count ( );
		watch.found.push ( worst );

		return;

	}

	flash_found& known = watch.found [ watch.open [ which ] ];

	known.to = time;

	if ( worst.share <= known.share )
		return;

	known.share = worst.share;
	known.column = worst.column;
	known.row = worst.row;

}