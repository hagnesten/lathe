#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/memory/bytes/bytes.h"

#define PICTURE_MOST_SIDE 32768
#define PICTURE_MOST_PIXELS 268435456ll

namespace image {

	enum class status : int32_t {

		OK,
		NOT_THIS_FORMAT,
		TRUNCATED,
		BAD_HEADER,
		BAD_DATA,
		BAD_CHECKSUM,
		UNSUPPORTED,
		TOO_LARGE,
		NO_MEMORY,
		BAD_PICTURE,
		COUNT

	};

	enum class sample : int32_t {

		BITS8,
		BITS16,
		FLOAT32

	};

	enum class layout : int32_t {

		GRAY8,
		GRAY_ALPHA8,
		RGB8,
		RGBA8,
		GRAY16,
		GRAY_ALPHA16,
		RGB16,
		RGBA16,
		GRAY32F,
		GRAY_ALPHA32F,
		RGB32F,
		RGBA32F,
		COUNT

	};

	const char* status_name ( status which );

	const char* layout_name ( layout form );

	int32_t layout_channels ( layout form );

	sample layout_sample ( layout form );

	int32_t layout_sample_bytes ( layout form );

	int32_t layout_pixel_bytes ( layout form );

	bool layout_has_alpha ( layout form );

	layout layout_make ( int32_t channels, sample kind );

	bool size_allowed ( int32_t wide, int32_t high );

	inline uint16_t load16 ( const uint8_t* at ) {

		uint16_t value;

		stock::bytes_copy ( &value, at, 2 );

		return value;

	}

	inline float load_float ( const uint8_t* at ) {

		float value;

		stock::bytes_copy ( &value, at, 4 );

		return value;

	}

	inline void store16 ( uint8_t* at, uint16_t value ) {

		stock::bytes_copy ( at, &value, 2 );

	}

	inline void store_float ( uint8_t* at, float value ) {

		stock::bytes_copy ( at, &value, 4 );

	}

	enum class mip_way : int32_t {

		EVEN,
		SHARP,
		NONE,
		COUNT

	};

	enum class picture_group : int32_t {

		WORLD,
		CHARACTER,
		WEAPON,
		EFFECT,
		COUNT

	};

	struct picture {

		uint8_t* pixels = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		layout form = layout::RGBA8;
		bool srgb = true;
		bool premultiplied = false;
		mip_way mips = mip_way::EVEN;
		bool whole = false;
		picture_group group = picture_group::WORLD;

		picture ( ) = default;

		picture ( const picture& other );

		picture ( picture&& other );

		~picture ( );

		picture& operator = ( const picture& other );

		picture& operator = ( picture&& other );

		bool create ( int32_t wide, int32_t high, layout wanted );

		void reset ( );

		bool empty ( ) const;

		int32_t channels ( ) const;

		int32_t pixel_bytes ( ) const;

		int64_t row_bytes ( ) const;

		int64_t bytes ( ) const;

		uint8_t* row ( int32_t y );

		const uint8_t* row ( int32_t y ) const;

		void flags_from ( const picture& other );

		void read ( int32_t x, int32_t y, float out [ 4 ] ) const;

		void write ( int32_t x, int32_t y, const float in [ 4 ] );

		bool same ( const picture& other ) const;

	};

}