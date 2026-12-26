#include "models/splats/sogged/sogged.h"
#include "image/decoding/decoding.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

bool models::sogged_read ( const uint8_t* bytes, int64_t size, splat_cloud& out, stock::text& why ) {

	sogged_reading state;

	out = splat_cloud ( );
	state.bytes = bytes;
	state.size = size;

	if ( !stock::zip_open ( bytes, size, state.entries ) ) {

		why = stock::text ( "it is not a SOG file" );

		return false;

	}

	if ( !sogged_meta ( state, why ) || !sogged_pictures ( state, why ) )
		return false;

	sogged_open ( state, out );

	if ( cloud_finish ( out, why ) )
		return true;

	out = splat_cloud ( );

	return false;

}

bool models::sogged_book ( const sogged_reading& state, int32_t from, float* out ) {

	int32_t book = stock::json_member ( state.meta, from, "codebook" );
	const stock::json_node* whole = stock::json_at ( state.meta, book );

	if ( !whole || whole->kind != stock::json_kind::LIST || whole->count != SOGGED_BOOK )
		return false;

	int32_t at = whole->first;

	for ( int32_t i = 0; i < SOGGED_BOOK; i++ ) {

		const stock::json_node* one = stock::json_at ( state.meta, at );

		if ( !one || one->kind != stock::json_kind::NUMBER )
			return false;

		out [ i ] = static_cast < float > ( stock::clamp ( one->number, -1.0e9, 1.0e9 ) );
		at = one->next;

	}

	return true;

}

bool models::sogged_meta ( sogged_reading& state, stock::text& why ) {

	const stock::zip_entry* entry = stock::zip_find ( state.entries, SOGGED_META );
	stock::list < uint8_t > words;

	if ( !entry || !stock::zip_take ( state.bytes, state.size, *entry, SOGGED_META_MOST, words ) || !stock::json_read ( reinterpret_cast < const char* > ( words.data ( ) ), words.count ( ), state.meta ) ) {

		why = stock::text ( "the SOG file has no " SOGGED_META " that reads" );

		return false;

	}

	int32_t means = stock::json_member ( state.meta, 0, "means" );
	int32_t shine = stock::json_member ( state.meta, 0, "shN" );
	int64_t version = stock::json_integer_of ( state.meta, stock::json_member ( state.meta, 0, "version" ), 0 );

	if ( version != 2 && version != 3 ) {

		why = stock::writer ( ).add ( "Lathe reads versions 2 and 3 of SOG, and this file is version " ).number ( version ).take ( );

		return false;

	}

	state.version = static_cast < int32_t > ( version );
	state.count = stock::json_integer_of ( state.meta, stock::json_member ( state.meta, 0, "count" ), 0 );

	bool fine = state.count > 0 && state.count <= CLOUD_DOTS_MOST && sogged_book ( state, stock::json_member ( state.meta, 0, "scales" ), state.sizes ) && sogged_book ( state, stock::json_member ( state.meta, 0, "sh0" ), state.colors );

	for ( int32_t c = 0; c < 3; c++ ) {

		state.low [ c ] = stock::json_number_of ( state.meta, stock::json_item ( state.meta, stock::json_member ( state.meta, means, "mins" ), c ), SOGGED_REACH * 2.0 );
		state.high [ c ] = stock::json_number_of ( state.meta, stock::json_item ( state.meta, stock::json_member ( state.meta, means, "maxs" ), c ), SOGGED_REACH * 2.0 );
		fine = fine && stock::abs ( state.low [ c ] ) < SOGGED_REACH && stock::abs ( state.high [ c ] ) < SOGGED_REACH;

	}

	if ( fine && shine >= 0 ) {

		state.bands = static_cast < int32_t > ( stock::clamp < int64_t > ( stock::json_integer_of ( state.meta, stock::json_member ( state.meta, shine, "bands" ), 0 ), 0, 5 ) );
		state.shade_count = stock::json_integer_of ( state.meta, stock::json_member ( state.meta, shine, "count" ), 0 );
		fine = state.bands >= 1 && state.bands <= 4 && state.shade_count > 0 && state.shade_count <= SOGGED_SHADES_MOST && sogged_book ( state, shine, state.shades );

	}

	if ( fine )
		return true;

	why = stock::text ( "the " SOGGED_META " of the SOG file does not read" );

	return false;

}

bool models::sogged_picture ( sogged_reading& state, int32_t from, int32_t index, sogged_part which, stock::text& why ) {

	int32_t file = stock::json_item ( state.meta, stock::json_member ( state.meta, from, "files" ), index );
	const char* name = stock::json_kind_of ( state.meta, file ) == stock::json_kind::TEXT ? stock::json_text_of ( state.meta, file ) : "";
	const stock::zip_entry* entry = name [ 0 ] ? stock::zip_find ( state.entries, name ) : nullptr;
	image::picture& into = state.parts [ static_cast < int32_t > ( which ) ];
	stock::list < uint8_t > packed;
	stock::text reason;

	if ( !entry || !stock::zip_take ( state.bytes, state.size, *entry, SOGGED_FILE_MOST, packed ) || !image::decoding_plain ( packed.data ( ), packed.count ( ), into, reason ) || image::layout_sample ( into.form ) != image::sample::BITS8 ) {

		why = stock::writer ( ).add ( "the picture " ).add ( name ).add ( " in the SOG file does not read" ).take ( );

		return false;

	}

	bool whole = which != sogged_part::SHADES;
	int64_t width = SOGGED_ROW * static_cast < int64_t > ( ( state.bands + 1 ) * ( state.bands + 1 ) - 1 );

	if ( whole ? static_cast < int64_t > ( into.width ) * into.height >= state.count : into.width == width && static_cast < int64_t > ( into.height ) * SOGGED_ROW >= state.shade_count )
		return true;

	why = stock::writer ( ).add ( "the picture " ).add ( name ).add ( " in the SOG file is too small" ).take ( );

	return false;

}

bool models::sogged_pictures ( sogged_reading& state, stock::text& why ) {

	int32_t means = stock::json_member ( state.meta, 0, "means" );
	int32_t shine = stock::json_member ( state.meta, 0, "shN" );

	return sogged_picture ( state, means, 0, sogged_part::PLACE_LOW, why ) && sogged_picture ( state, means, 1, sogged_part::PLACE_HIGH, why ) && sogged_picture ( state, stock::json_member ( state.meta, 0, "scales" ), 0, sogged_part::SIZE, why ) && sogged_picture ( state, stock::json_member ( state.meta, 0, "quats" ), 0, sogged_part::TURN, why ) && sogged_picture ( state, stock::json_member ( state.meta, 0, "sh0" ), 0, sogged_part::COLOR, why ) && ( state.bands == 0 || ( sogged_picture ( state, shine, 0, sogged_part::SHADES, why ) && sogged_picture ( state, shine, 1, sogged_part::LABELS, why ) ) );

}

void models::sogged_pixel ( const sogged_reading& state, sogged_part which, int64_t index, uint8_t* out ) {

	const image::picture& from = state.parts [ static_cast < int32_t > ( which ) ];
	int32_t channels = from.channels ( );
	const uint8_t* at = from.row ( static_cast < int32_t > ( index / from.width ) ) + index % from.width * channels;

	out [ 0 ] = at [ 0 ];
	out [ 1 ] = channels >= 3 ? at [ 1 ] : at [ 0 ];
	out [ 2 ] = channels >= 3 ? at [ 2 ] : at [ 0 ];
	out [ 3 ] = channels == 4 ? at [ 3 ] : channels == 2 ? at [ 1 ] : 255;

}

stock::quaternion models::sogged_turn ( const uint8_t* pixel, int32_t version ) {

	float parts [ 4 ] = { };

	if ( version == 2 ) {

		int32_t most = stock::clamp ( pixel [ 3 ] - SOGGED_MODE, 0, 3 );
		int32_t next = 0;
		float left = 1.0f;

		for ( int32_t i = 0; i < 4; i++ ) {

			if ( i == most )
				continue;

			parts [ i ] = ( static_cast < float > ( pixel [ next++ ] ) / 255.0f - 0.5f ) * stock::sqrt_two_float;
			left -= parts [ i ] * parts [ i ];

		}

		parts [ most ] = stock::sqrt ( stock::max ( left, 0.0f ) );

	} else {

		float sum = 0.0f;

		for ( int32_t i = 0; i < 3; i++ ) {

			parts [ 1 + i ] = ( static_cast < float > ( pixel [ i ] ) - 128.0f ) / 127.0f;
			sum += parts [ 1 + i ] * parts [ 1 + i ];

		}

		float far = stock::sqrt ( sum );
		float share = far > 0.0f ? stock::sin ( stock::half_pi_float * far ) / far : 0.0f;

		parts [ 0 ] = stock::cos ( stock::half_pi_float * far );

		for ( int32_t i = 1; i < 4; i++ )
			parts [ i ] *= share;

	}

	return { parts [ 1 ], parts [ 2 ], parts [ 3 ], parts [ 0 ] };

}

void models::sogged_open ( const sogged_reading& state, splat_cloud& out ) {

	const cloud_frame frame = cloud_frame_make ( { 1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } );
	int32_t whole = ( state.bands + 1 ) * ( state.bands + 1 ) - 1;

	out.bands = stock::min ( state.bands, CLOUD_BANDS_MOST );
	out.terms_most = 0.01f;

	for ( int32_t i = 0; i < SOGGED_BOOK; i++ )
		out.terms_most = stock::clamp ( stock::abs ( state.shades [ i ] ), out.terms_most, 4.0f );

	for ( int64_t i = 0; i < state.count; i++ ) {

		uint8_t low [ 4 ];
		uint8_t high [ 4 ];
		uint8_t size [ 4 ];
		uint8_t turn [ 4 ];
		uint8_t color [ 4 ];
		cloud_raw raw;

		sogged_pixel ( state, sogged_part::PLACE_LOW, i, low );
		sogged_pixel ( state, sogged_part::PLACE_HIGH, i, high );
		sogged_pixel ( state, sogged_part::SIZE, i, size );
		sogged_pixel ( state, sogged_part::TURN, i, turn );
		sogged_pixel ( state, sogged_part::COLOR, i, color );

		for ( int32_t c = 0; c < 3; c++ ) {

			double share = static_cast < double > ( high [ c ] << 8 | low [ c ] ) / 65535.0;
			double folded = state.low [ c ] + ( state.high [ c ] - state.low [ c ] ) * share;
			double far = stock::exp ( stock::abs ( folded ) ) - 1.0;

			raw.place [ c ] = folded < 0.0 ? -far : far;
			raw.size [ c ] = stock::exp ( stock::min ( state.sizes [ size [ c ] ], 80.0f ) );
			raw.color [ c ] = 0.5f + CLOUD_BASE * state.colors [ color [ c ] ];

		}

		float clear = static_cast < float > ( color [ 3 ] ) / ( state.version == 2 ? 255.0f : SOGGED_CLEAR );

		raw.alpha = state.version == 2 ? clear : stock::min ( clear * clear, 1.0f );
		raw.turn = sogged_turn ( turn, state.version );

		if ( out.bands > 0 ) {

			uint8_t label [ 4 ];

			sogged_pixel ( state, sogged_part::LABELS, i, label );

			int64_t which = label [ 0 ] | label [ 1 ] << 8 | ( state.version == 2 ? 0 : label [ 2 ] << 16 );

			for ( int32_t k = 0; which < state.shade_count && k < cloud_terms ( out.bands ); k++ ) {

				uint8_t shade [ 4 ];

				sogged_pixel ( state, sogged_part::SHADES, which / SOGGED_ROW * SOGGED_ROW * whole + which % SOGGED_ROW * whole + k, shade );

				for ( int32_t c = 0; c < 3; c++ )
					raw.terms [ k * 3 + c ] = state.shades [ shade [ c ] ];

			}

		}

		cloud_push ( out, frame, raw );

	}

}