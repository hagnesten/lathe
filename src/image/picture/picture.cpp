#include "image/picture/picture.h"
#include "stock/essentials/check/check.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

const char* image::status_name ( status which ) {

	const char* names [ static_cast < int32_t > ( status::COUNT ) ] = { "ok", "it is not in this format", "the file ends too early", "its first part is damaged", "its data is damaged", "its checksum does not match", "it is of a kind Lathe does not read", "it is too large", "there is no memory left for it", "it holds no picture" };

	return names [ static_cast < int32_t > ( which ) ];

}

const char* image::layout_name ( layout form ) {

	const char* names [ static_cast < int32_t > ( layout::COUNT ) ] = { "gray8", "gray_alpha8", "rgb8", "rgba8", "gray16", "gray_alpha16", "rgb16", "rgba16", "gray32f", "gray_alpha32f", "rgb32f", "rgba32f" };

	return names [ static_cast < int32_t > ( form ) ];

}

int32_t image::layout_channels ( layout form ) {

	return static_cast < int32_t > ( form ) % 4 + 1;

}

image::sample image::layout_sample ( layout form ) {

	return static_cast < sample > ( static_cast < int32_t > ( form ) / 4 );

}

int32_t image::layout_sample_bytes ( layout form ) {

	sample kind = layout_sample ( form );

	return kind == sample::BITS8 ? 1 : kind == sample::BITS16 ? 2 : 4;

}

int32_t image::layout_pixel_bytes ( layout form ) {

	return layout_channels ( form ) * layout_sample_bytes ( form );

}

bool image::layout_has_alpha ( layout form ) {

	return ( layout_channels ( form ) & 1 ) == 0;

}

image::layout image::layout_make ( int32_t channels, sample kind ) {

	return static_cast < layout > ( static_cast < int32_t > ( kind ) * 4 + channels - 1 );

}

bool image::size_allowed ( int32_t wide, int32_t high ) {

	return wide > 0 && high > 0 && wide <= PICTURE_MOST_SIDE && high <= PICTURE_MOST_SIDE && static_cast < int64_t > ( wide ) * high <= PICTURE_MOST_PIXELS;

}

image::picture::picture ( const picture& other ) {

	*this = other;

}

image::picture::picture ( picture&& other ) : pixels ( other.pixels ), width ( other.width ), height ( other.height ), form ( other.form ), srgb ( other.srgb ), premultiplied ( other.premultiplied ), mips ( other.mips ) {

	other.pixels = nullptr;
	other.width = 0;
	other.height = 0;

}

image::picture::~picture ( ) {

	stock::release ( pixels );

}

image::picture& image::picture::operator = ( const picture& other ) {

	if ( this == &other )
		return *this;

	if ( other.empty ( ) || !create ( other.width, other.height, other.form ) ) {

		reset ( );
		form = other.form;

	} else {

		stock::bytes_copy ( pixels, other.pixels, bytes ( ) );

	}

	srgb = other.srgb;
	premultiplied = other.premultiplied;
	mips = other.mips;

	return *this;

}

image::picture& image::picture::operator = ( picture&& other ) {

	if ( this == &other )
		return *this;

	stock::release ( pixels );
	pixels = other.pixels;
	width = other.width;
	height = other.height;
	form = other.form;
	srgb = other.srgb;
	premultiplied = other.premultiplied;
	mips = other.mips;
	other.pixels = nullptr;
	other.width = 0;
	other.height = 0;

	return *this;

}

bool image::picture::create ( int32_t wide, int32_t high, layout wanted ) {

	reset ( );

	if ( !size_allowed ( wide, high ) )
		return false;

	int64_t size = static_cast < int64_t > ( wide ) * high * layout_pixel_bytes ( wanted );

	pixels = static_cast < uint8_t* > ( stock::allocate_zeroed ( size, stock::memory_tag::ASSETS ) );

	if ( !pixels )
		return false;

	width = wide;
	height = high;
	form = wanted;

	return true;

}

void image::picture::reset ( ) {

	stock::release ( pixels );
	pixels = nullptr;
	width = 0;
	height = 0;

}

bool image::picture::empty ( ) const {

	return pixels == nullptr;

}

int32_t image::picture::channels ( ) const {

	return layout_channels ( form );

}

int32_t image::picture::pixel_bytes ( ) const {

	return layout_pixel_bytes ( form );

}

int64_t image::picture::row_bytes ( ) const {

	return static_cast < int64_t > ( width ) * layout_pixel_bytes ( form );

}

int64_t image::picture::bytes ( ) const {

	return row_bytes ( ) * height;

}

uint8_t* image::picture::row ( int32_t y ) {

	LATHE_CHECK ( y >= 0 && y < height );

	return pixels + row_bytes ( ) * y;

}

const uint8_t* image::picture::row ( int32_t y ) const {

	LATHE_CHECK ( y >= 0 && y < height );

	return pixels + row_bytes ( ) * y;

}

void image::picture::flags_from ( const picture& other ) {

	srgb = other.srgb;
	premultiplied = other.premultiplied;
	mips = other.mips;

}

void image::picture::read ( int32_t x, int32_t y, float out [ 4 ] ) const {

	LATHE_CHECK ( x >= 0 && x < width );

	int32_t count = channels ( );
	sample kind = layout_sample ( form );
	const uint8_t* at = row ( y ) + static_cast < int64_t > ( x ) * pixel_bytes ( );
	float values [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	for ( int32_t i = 0; i < count; i++ ) {

		if ( kind == sample::BITS8 )
			values [ i ] = static_cast < float > ( at [ i ] ) / 255.0f;
		else if ( kind == sample::BITS16 )
			values [ i ] = static_cast < float > ( load16 ( at + i * 2 ) ) / 65535.0f;
		else
			values [ i ] = load_float ( at + i * 4 );

	}

	if ( count <= 2 ) {

		out [ 0 ] = values [ 0 ];
		out [ 1 ] = values [ 0 ];
		out [ 2 ] = values [ 0 ];
		out [ 3 ] = count == 2 ? values [ 1 ] : 1.0f;

		return;

	}

	out [ 0 ] = values [ 0 ];
	out [ 1 ] = values [ 1 ];
	out [ 2 ] = values [ 2 ];
	out [ 3 ] = count == 4 ? values [ 3 ] : 1.0f;

}

void image::picture::write ( int32_t x, int32_t y, const float in [ 4 ] ) {

	LATHE_CHECK ( x >= 0 && x < width );

	int32_t count = channels ( );
	sample kind = layout_sample ( form );
	uint8_t* at = row ( y ) + static_cast < int64_t > ( x ) * pixel_bytes ( );
	float values [ 4 ] = { in [ 0 ], in [ 1 ], in [ 2 ], in [ 3 ] };

	if ( count <= 2 )
		values [ 1 ] = in [ 3 ];

	for ( int32_t i = 0; i < count; i++ ) {

		float value = values [ i ];
		float held = value > 0.0f ? ( value < 1.0f ? value : 1.0f ) : 0.0f;

		if ( kind == sample::BITS8 )
			at [ i ] = static_cast < uint8_t > ( held * 255.0f + 0.5f );
		else if ( kind == sample::BITS16 )
			store16 ( at + i * 2, static_cast < uint16_t > ( held * 65535.0f + 0.5f ) );
		else
			store_float ( at + i * 4, value );

	}

}

bool image::picture::same ( const picture& other ) const {

	if ( width != other.width || height != other.height || form != other.form || srgb != other.srgb || premultiplied != other.premultiplied )
		return false;

	return empty ( ) || stock::bytes_equal ( pixels, other.pixels, bytes ( ) );

}