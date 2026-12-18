#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/picture/picture.h"
#include "image/curves/curves.h"

namespace image {

	constexpr double srgb_to_linear ( double encoded ) {

		return encoded <= 0.04045 ? encoded / 12.92 : curve_power ( ( encoded + 0.055 ) / 1.055, 2.4 );

	}

	constexpr double linear_to_srgb ( double linear ) {

		return linear <= 0.0031308 ? linear * 12.92 : 1.055 * curve_power ( linear, 1.0 / 2.4 ) - 0.055;

	}

	struct transfer_table {

		float linear [ 256 ] = { };
		float edges [ 255 ] = { };

	};

	constexpr transfer_table transfer_table_make ( ) {

		transfer_table made;

		for ( int32_t i = 0; i < 256; i++ )
			made.linear [ i ] = static_cast < float > ( srgb_to_linear ( static_cast < double > ( i ) / 255.0 ) );

		for ( int32_t i = 0; i < 255; i++ )
			made.edges [ i ] = static_cast < float > ( srgb_to_linear ( ( static_cast < double > ( i ) + 0.5 ) / 255.0 ) );

		return made;

	}

	extern const transfer_table transfer_now;

	struct transfer_wide {

		float* linear = nullptr;
		float* edges = nullptr;

		transfer_wide ( ) = default;

		transfer_wide ( const transfer_wide& other ) = delete;

		~transfer_wide ( );

		transfer_wide& operator = ( const transfer_wide& other ) = delete;

		bool make ( );

	};

	uint8_t srgb8_from_linear ( float linear );

	uint16_t srgb16_from_linear ( float linear, const transfer_wide& table );

	uint8_t unit_to_8 ( float value );

	uint16_t unit_to_16 ( float value );

	struct linear_rows {

		layout form = layout::RGBA8;
		bool srgb = true;
		transfer_wide wide;

		bool prepare ( layout wanted, bool encoded );

		void decode ( const uint8_t* row, int32_t count, float* rgba ) const;

		void encode ( const float* rgba, int32_t count, uint8_t* row ) const;

	};

}