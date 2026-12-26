#include "models/splats/surveyed/surveyed.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

const models::surveyed_form models::surveyed_forms [ SURVEYED_FORMS ] = { { 20, 0 }, { 28, 0 }, { 26, 20 }, { 34, 28 }, { 57, 0 }, { 63, 28 }, { 30, 0 }, { 36, 30 }, { 38, 30 }, { 59, 0 }, { 67, 30 } };

bool models::surveyed_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= 4 && stock::bytes_equal ( bytes, "LASF", 4 );

}

double models::surveyed_real ( const uint8_t* at ) {

	return stock::double_from_bits ( stock::read_le64 ( at ) );

}

bool models::surveyed_head ( surveyed_reading& state, const uint8_t* bytes, int64_t size, stock::text& why ) {

	if ( !surveyed_is ( bytes, size ) || size < SURVEYED_HEAD ) {

		why = stock::text ( "it is not a LAS file" );

		return false;

	}

	int64_t start = stock::read_le32 ( bytes + 96 );
	int32_t form = bytes [ 104 ] & ~SURVEYED_SQUEEZED;
	bool squeezed = ( bytes [ 104 ] & SURVEYED_SQUEEZED ) != 0;
	bool fine = bytes [ 24 ] == 1 && bytes [ 25 ] <= 4;

	state.length = stock::read_le16 ( bytes + 105 );
	state.count = stock::read_le32 ( bytes + 107 );

	if ( fine && bytes [ 25 ] == 4 && size >= SURVEYED_HEAD_LONG && stock::read_le16 ( bytes + 94 ) >= SURVEYED_HEAD_LONG ) {

		uint64_t whole = stock::read_le64 ( bytes + 247 );

		if ( whole > 0 )
			state.count = static_cast < int64_t > ( stock::min < uint64_t > ( whole, 1ull << 62 ) );

	}

	if ( !fine || form >= SURVEYED_FORMS || state.length < surveyed_forms [ form ].least || start < SURVEYED_HEAD || start > size ) {

		why = stock::text ( "the head of the LAS file does not read" );

		return false;

	}

	if ( !squeezed && state.count > ( size - start ) / state.length ) {

		why = stock::writer ( ).add ( "the file ends before the last of its " ).number ( state.count ).add ( " points" ).take ( );

		return false;

	}

	for ( int32_t c = 0; c < 3; c++ ) {

		state.scale [ c ] = surveyed_real ( bytes + 131 + c * 8 );
		state.offset [ c ] = surveyed_real ( bytes + 155 + c * 8 );
		fine = fine && stock::is_finite ( state.scale [ c ] ) && stock::is_finite ( state.offset [ c ] ) && state.scale [ c ] != 0.0;

	}

	if ( !fine ) {

		why = stock::text ( "the scale of the LAS file does not read" );

		return false;

	}

	state.form = form;
	state.points = bytes + start;

	if ( !squeezed )
		return true;

	state.squeezed.bytes = bytes;
	state.squeezed.size = size;
	state.squeezed.start = start;

	return surveyed_squeezed ( state, why );

}

bool models::surveyed_squeezed ( surveyed_reading& state, stock::text& why ) {

	squeezed_cloud& from = state.squeezed;

	from.count = state.count;
	from.length = state.length;
	from.step = stock::max < int64_t > ( ( state.count + CLOUD_DOTS_MOST - 1 ) / CLOUD_DOTS_MOST, 1 );

	if ( !squeezed_open ( from, why ) )
		return false;

	state.points = from.dots.data ( );
	state.count = from.dots.count ( ) / SQUEEZED_DOT;
	state.skipped = from.count - state.count;
	state.length = SQUEEZED_DOT;
	state.form = surveyed_forms [ state.form ].color > 0 ? 2 : 0;

	return true;

}

bool models::surveyed_withheld ( const surveyed_reading& state, const uint8_t* at ) {

	return state.form < 6 ? ( at [ 15 ] & 128 ) != 0 : ( at [ 15 ] & 4 ) != 0;

}

void models::surveyed_tones ( surveyed_reading& state ) {

	int32_t color = surveyed_forms [ state.form ].color;
	uint32_t most = 0;
	stock::list < float > seen;
	int64_t step = ( state.count + CLOUD_SAMPLES - 1 ) / CLOUD_SAMPLES;

	for ( int64_t i = 0; color > 0 && i < state.count; i++ )
		for ( int32_t c = 0; c < 3; c++ )
			most = stock::max < uint32_t > ( most, stock::read_le16 ( state.points + i * state.length + color + c * 2 ) );

	state.colored = most > 0;
	state.small_colors = most < 256;

	for ( int64_t i = 0; !state.colored && i < state.count; i += step )
		seen.push ( static_cast < float > ( stock::read_le16 ( state.points + i * state.length + 12 ) ) );

	if ( seen.empty ( ) )
		return;

	stock::sort_in_place ( seen, cloud_below );
	state.dim = seen [ seen.count ( ) / SURVEYED_TRIM ];
	state.bright = seen [ seen.count ( ) - 1 - seen.count ( ) / SURVEYED_TRIM ];

}

bool models::surveyed_read ( const uint8_t* bytes, int64_t size, splat_cloud& out, stock::text& why ) {

	surveyed_reading state;
	const cloud_frame frame = cloud_frame_make ( { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f } );

	out = splat_cloud ( );
	out.kind = cloud_kind::POINTS;
	out.moved = true;

	if ( !surveyed_head ( state, bytes, size, why ) )
		return false;

	surveyed_tones ( state );
	out.told = state.skipped;
	out.left_out = state.skipped;

	int32_t color = surveyed_forms [ state.form ].color;
	int64_t step = ( state.count + CLOUD_DOTS_MOST - 1 ) / CLOUD_DOTS_MOST;

	for ( int64_t i = 0; i < state.count; i++ ) {

		const uint8_t* at = state.points + i * state.length;
		cloud_raw raw;

		if ( i % step != 0 || surveyed_withheld ( state, at ) ) {

			out.told++;
			out.left_out++;

			continue;

		}

		for ( int32_t c = 0; c < 3; c++ ) {

			raw.place [ c ] = static_cast < double > ( static_cast < int32_t > ( stock::read_le32 ( at + c * 4 ) ) ) * state.scale [ c ] + state.offset [ c ];

			if ( state.colored )
				raw.color [ c ] = static_cast < float > ( stock::read_le16 ( at + color + c * 2 ) ) / ( state.small_colors ? 255.0f : 65535.0f );
			else if ( state.bright > state.dim )
				raw.color [ c ] = 0.1f + 0.9f * stock::clamp ( ( static_cast < float > ( stock::read_le16 ( at + 12 ) ) - state.dim ) / ( state.bright - state.dim ), 0.0f, 1.0f );
			else
				raw.color [ c ] = 0.8f;

			if ( out.dots.empty ( ) )
				out.origin [ c ] = stock::is_finite ( raw.place [ c ] ) ? raw.place [ c ] : 0.0;

		}

		cloud_push ( out, frame, raw );

	}

	if ( cloud_finish ( out, why ) )
		return true;

	out = splat_cloud ( );

	return false;

}