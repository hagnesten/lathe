#include "image/transfer/transfer.h"
#include "stock/memory/allocator/allocator.h"

constinit const image::transfer_table image::transfer_now = image::transfer_table_make ( );

image::transfer_wide::~transfer_wide ( ) {

	stock::release ( linear );
	stock::release ( edges );

}

bool image::transfer_wide::make ( ) {

	if ( linear && edges )
		return true;

	stock::release ( linear );
	stock::release ( edges );
	linear = static_cast < float* > ( stock::allocate ( 65536 * sizeof ( float ), stock::memory_tag::ASSETS ) );
	edges = static_cast < float* > ( stock::allocate ( 65535 * sizeof ( float ), stock::memory_tag::ASSETS ) );

	if ( !linear || !edges )
		return false;

	for ( int32_t i = 0; i < 65536; i++ )
		linear [ i ] = static_cast < float > ( srgb_to_linear ( static_cast < double > ( i ) / 65535.0 ) );

	for ( int32_t i = 0; i < 65535; i++ )
		edges [ i ] = static_cast < float > ( srgb_to_linear ( ( static_cast < double > ( i ) + 0.5 ) / 65535.0 ) );

	return true;

}

uint8_t image::srgb8_from_linear ( float linear ) {

	int32_t low = 0;
	int32_t high = 255;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( linear >= transfer_now.edges [ middle ] )
			low = middle + 1;
		else
			high = middle;

	}

	return static_cast < uint8_t > ( low );

}

uint16_t image::srgb16_from_linear ( float linear, const transfer_wide& table ) {

	int32_t low = 0;
	int32_t high = 65535;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( linear >= table.edges [ middle ] )
			low = middle + 1;
		else
			high = middle;

	}

	return static_cast < uint16_t > ( low );

}

uint8_t image::unit_to_8 ( float value ) {

	float held = value > 0.0f ? ( value < 1.0f ? value : 1.0f ) : 0.0f;

	return static_cast < uint8_t > ( held * 255.0f + 0.5f );

}

uint16_t image::unit_to_16 ( float value ) {

	float held = value > 0.0f ? ( value < 1.0f ? value : 1.0f ) : 0.0f;

	return static_cast < uint16_t > ( held * 65535.0f + 0.5f );

}

bool image::linear_rows::prepare ( layout wanted, bool encoded ) {

	form = wanted;
	srgb = encoded;

	if ( srgb && layout_sample ( form ) == sample::BITS16 )
		return wide.make ( );

	return true;

}

void image::linear_rows::decode ( const uint8_t* row, int32_t count, float* rgba ) const {

	int32_t channels = layout_channels ( form );
	sample kind = layout_sample ( form );
	bool alpha = layout_has_alpha ( form );
	const uint8_t* at = row;
	float* out = rgba;

	if ( kind == sample::BITS8 && srgb && channels >= 3 ) {

		for ( int32_t i = 0; i < count; i++ ) {

			out [ 0 ] = transfer_now.linear [ at [ 0 ] ];
			out [ 1 ] = transfer_now.linear [ at [ 1 ] ];
			out [ 2 ] = transfer_now.linear [ at [ 2 ] ];
			out [ 3 ] = alpha ? static_cast < float > ( at [ 3 ] ) / 255.0f : 1.0f;
			at += channels;
			out += 4;

		}

		return;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		float values [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

		for ( int32_t c = 0; c < channels; c++ ) {

			bool curved = srgb && !( alpha && c == channels - 1 );

			if ( kind == sample::BITS8 ) {

				values [ c ] = curved ? transfer_now.linear [ at [ c ] ] : static_cast < float > ( at [ c ] ) / 255.0f;

			} else if ( kind == sample::BITS16 ) {

				uint16_t value = load16 ( at + c * 2 );

				values [ c ] = curved ? wide.linear [ value ] : static_cast < float > ( value ) / 65535.0f;

			} else {

				float value = load_float ( at + c * 4 );

				values [ c ] = curved ? static_cast < float > ( srgb_to_linear ( value ) ) : value;

			}

		}

		if ( channels <= 2 ) {

			out [ 0 ] = values [ 0 ];
			out [ 1 ] = values [ 0 ];
			out [ 2 ] = values [ 0 ];
			out [ 3 ] = alpha ? values [ 1 ] : 1.0f;

		} else {

			out [ 0 ] = values [ 0 ];
			out [ 1 ] = values [ 1 ];
			out [ 2 ] = values [ 2 ];
			out [ 3 ] = alpha ? values [ 3 ] : 1.0f;

		}

		at += layout_pixel_bytes ( form );
		out += 4;

	}

}

void image::linear_rows::encode ( const float* rgba, int32_t count, uint8_t* row ) const {

	int32_t channels = layout_channels ( form );
	sample kind = layout_sample ( form );
	bool alpha = layout_has_alpha ( form );
	const float* in = rgba;
	uint8_t* at = row;

	if ( kind == sample::BITS8 && srgb && channels >= 3 ) {

		for ( int32_t i = 0; i < count; i++ ) {

			at [ 0 ] = srgb8_from_linear ( in [ 0 ] );
			at [ 1 ] = srgb8_from_linear ( in [ 1 ] );
			at [ 2 ] = srgb8_from_linear ( in [ 2 ] );

			if ( alpha )
				at [ 3 ] = unit_to_8 ( in [ 3 ] );

			at += channels;
			in += 4;

		}

		return;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		float values [ 4 ] = { in [ 0 ], in [ 1 ], in [ 2 ], in [ 3 ] };

		if ( channels <= 2 )
			values [ 1 ] = in [ 3 ];

		for ( int32_t c = 0; c < channels; c++ ) {

			bool curved = srgb && !( alpha && c == channels - 1 );

			if ( kind == sample::BITS8 )
				at [ c ] = curved ? srgb8_from_linear ( values [ c ] ) : unit_to_8 ( values [ c ] );
			else if ( kind == sample::BITS16 )
				store16 ( at + c * 2, curved ? srgb16_from_linear ( values [ c ], wide ) : unit_to_16 ( values [ c ] ) );
			else
				store_float ( at + c * 4, curved ? static_cast < float > ( linear_to_srgb ( values [ c ] ) ) : values [ c ] );

		}

		at += layout_pixel_bytes ( form );
		in += 4;

	}

}