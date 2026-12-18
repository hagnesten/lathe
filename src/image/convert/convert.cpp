#include "image/convert/convert.h"
#include "image/transfer/transfer.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

void image::convert_row_bytes ( const uint8_t* from, int32_t from_channels, uint8_t* to, int32_t to_channels, int32_t count ) {

	const uint8_t* in = from;
	uint8_t* out = to;

	for ( int32_t i = 0; i < count; i++ ) {

		uint8_t red = in [ 0 ];
		uint8_t green = from_channels >= 3 ? in [ 1 ] : red;
		uint8_t blue = from_channels >= 3 ? in [ 2 ] : red;
		uint8_t alpha = ( from_channels & 1 ) == 0 ? in [ from_channels - 1 ] : 255;

		out [ 0 ] = red;

		if ( to_channels >= 3 ) {

			out [ 1 ] = green;
			out [ 2 ] = blue;

		}

		if ( ( to_channels & 1 ) == 0 )
			out [ to_channels - 1 ] = alpha;

		in += from_channels;
		out += to_channels;

	}

}

bool image::convert ( const picture& from, layout wanted, picture& into ) {

	if ( from.empty ( ) || &from == &into )
		return false;

	if ( !into.create ( from.width, from.height, wanted ) )
		return false;

	into.flags_from ( from );

	if ( wanted == from.form ) {

		stock::bytes_copy ( into.pixels, from.pixels, from.bytes ( ) );

		return true;

	}

	int32_t from_channels = from.channels ( );
	int32_t to_channels = into.channels ( );
	bool mixes = from_channels >= 3 && to_channels <= 2;
	bool plain = layout_sample ( from.form ) == sample::BITS8 && layout_sample ( wanted ) == sample::BITS8 && !mixes;

	if ( plain ) {

		for ( int32_t y = 0; y < from.height; y++ )
			convert_row_bytes ( from.row ( y ), from_channels, into.row ( y ), to_channels, from.width );

		return true;

	}

	linear_rows reads;
	linear_rows writes;
	float* held = static_cast < float* > ( stock::allocate ( static_cast < int64_t > ( from.width ) * 4 * sizeof ( float ), stock::memory_tag::ASSETS ) );

	if ( !held || !reads.prepare ( from.form, mixes && from.srgb ) || !writes.prepare ( wanted, mixes && from.srgb ) ) {

		stock::release ( held );
		into.reset ( );

		return false;

	}

	for ( int32_t y = 0; y < from.height; y++ ) {

		reads.decode ( from.row ( y ), from.width, held );

		if ( mixes ) {

			for ( int32_t x = 0; x < from.width; x++ ) {

				float* at = held + x * 4;

				at [ 0 ] = CONVERT_LUMA_RED * at [ 0 ] + CONVERT_LUMA_GREEN * at [ 1 ] + CONVERT_LUMA_BLUE * at [ 2 ];

			}

		}

		writes.encode ( held, from.width, into.row ( y ) );

	}

	stock::release ( held );

	return true;

}

bool image::convert_in_place ( picture& changed, layout wanted ) {

	if ( changed.empty ( ) )
		return false;

	if ( changed.form == wanted )
		return true;

	picture made;

	if ( !convert ( changed, wanted, made ) )
		return false;

	changed = stock::move ( made );

	return true;

}

bool image::recode ( picture& changed, bool encoded ) {

	if ( changed.empty ( ) )
		return false;

	if ( changed.srgb == encoded )
		return true;

	linear_rows reads;
	linear_rows writes;
	float* held = static_cast < float* > ( stock::allocate ( static_cast < int64_t > ( changed.width ) * 4 * sizeof ( float ), stock::memory_tag::ASSETS ) );

	if ( !held || !reads.prepare ( changed.form, changed.srgb ) || !writes.prepare ( changed.form, encoded ) ) {

		stock::release ( held );

		return false;

	}

	for ( int32_t y = 0; y < changed.height; y++ ) {

		reads.decode ( changed.row ( y ), changed.width, held );
		writes.encode ( held, changed.width, changed.row ( y ) );

	}

	stock::release ( held );
	changed.srgb = encoded;

	return true;

}

bool image::to_linear ( picture& changed ) {

	return recode ( changed, false );

}

bool image::to_srgb ( picture& changed ) {

	return recode ( changed, true );

}

bool image::multiply_alpha ( picture& changed, bool forward ) {

	if ( changed.empty ( ) )
		return false;

	if ( !layout_has_alpha ( changed.form ) || changed.premultiplied == forward )
		return true;

	linear_rows rows;
	float* held = static_cast < float* > ( stock::allocate ( static_cast < int64_t > ( changed.width ) * 4 * sizeof ( float ), stock::memory_tag::ASSETS ) );

	if ( !held || !rows.prepare ( changed.form, changed.srgb ) ) {

		stock::release ( held );

		return false;

	}

	for ( int32_t y = 0; y < changed.height; y++ ) {

		rows.decode ( changed.row ( y ), changed.width, held );

		for ( int32_t x = 0; x < changed.width; x++ ) {

			float* at = held + x * 4;
			float alpha = at [ 3 ];

			if ( forward ) {

				at [ 0 ] *= alpha;
				at [ 1 ] *= alpha;
				at [ 2 ] *= alpha;

			} else if ( alpha > 0.0f ) {

				at [ 0 ] /= alpha;
				at [ 1 ] /= alpha;
				at [ 2 ] /= alpha;

			} else {

				at [ 0 ] = 0.0f;
				at [ 1 ] = 0.0f;
				at [ 2 ] = 0.0f;

			}

		}

		rows.encode ( held, changed.width, changed.row ( y ) );

	}

	stock::release ( held );
	changed.premultiplied = forward;

	return true;

}

bool image::premultiply ( picture& changed ) {

	return multiply_alpha ( changed, true );

}

bool image::unpremultiply ( picture& changed ) {

	return multiply_alpha ( changed, false );

}

bool image::convert_for_file ( const picture& from, layout wanted, picture& into ) {

	if ( from.empty ( ) || &from == &into )
		return false;

	bool straight = !from.premultiplied || !layout_has_alpha ( from.form );

	if ( from.srgb && straight ) {

		if ( !convert ( from, wanted, into ) )
			return false;

		into.premultiplied = false;

		return true;

	}

	picture real;

	if ( !convert ( from, layout_make ( from.channels ( ), sample::FLOAT32 ), real ) )
		return false;

	if ( !unpremultiply ( real ) || !to_srgb ( real ) )
		return false;

	real.premultiplied = false;

	return convert ( real, wanted, into );

}

bool image::alpha_all_zero ( const picture& from ) {

	if ( from.empty ( ) || !layout_has_alpha ( from.form ) )
		return false;

	int32_t step = from.pixel_bytes ( );
	int32_t size = layout_sample_bytes ( from.form );

	for ( int32_t y = 0; y < from.height; y++ ) {

		const uint8_t* line = from.row ( y );

		for ( int32_t x = 0; x < from.width; x++ )
			for ( int32_t i = 0; i < size; i++ )
				if ( line [ static_cast < int64_t > ( x ) * step + step - size + i ] != 0 )
					return false;

	}

	return true;

}

bool image::alpha_all_opaque ( const picture& from ) {

	if ( from.empty ( ) || !layout_has_alpha ( from.form ) )
		return true;

	for ( int32_t y = 0; y < from.height; y++ ) {

		for ( int32_t x = 0; x < from.width; x++ ) {

			float pixel [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

			from.read ( x, y, pixel );

			if ( pixel [ 3 ] != 1.0f )
				return false;

		}

	}

	return true;

}

void image::alpha_fill_opaque ( picture& changed ) {

	if ( changed.empty ( ) || !layout_has_alpha ( changed.form ) )
		return;

	int32_t step = changed.pixel_bytes ( );
	int32_t size = layout_sample_bytes ( changed.form );
	sample kind = layout_sample ( changed.form );

	for ( int32_t y = 0; y < changed.height; y++ ) {

		uint8_t* line = changed.row ( y );

		for ( int32_t x = 0; x < changed.width; x++ ) {

			uint8_t* at = line + static_cast < int64_t > ( x ) * step + step - size;

			if ( kind == sample::FLOAT32 )
				store_float ( at, 1.0f );
			else
				stock::bytes_fill ( at, 255, size );

		}

	}

}

bool image::colors_all_gray ( const picture& from ) {

	if ( from.empty ( ) )
		return false;

	if ( from.channels ( ) <= 2 )
		return true;

	int32_t step = from.pixel_bytes ( );
	int32_t size = layout_sample_bytes ( from.form );

	for ( int32_t y = 0; y < from.height; y++ ) {

		const uint8_t* line = from.row ( y );

		for ( int32_t x = 0; x < from.width; x++ ) {

			const uint8_t* at = line + static_cast < int64_t > ( x ) * step;

			if ( !stock::bytes_equal ( at, at + size, size ) || !stock::bytes_equal ( at, at + size * 2, size ) )
				return false;

		}

	}

	return true;

}