#include "image/resize/resize.h"
#include "image/curves/curves.h"
#include "image/transfer/transfer.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

image::plane::~plane ( ) {

	stock::release ( values );

}

bool image::plane::create ( int32_t wide, int32_t high ) {

	stock::release ( values );
	values = nullptr;
	width = 0;
	height = 0;

	if ( !size_allowed ( wide, high ) )
		return false;

	values = static_cast < float* > ( stock::allocate ( static_cast < int64_t > ( wide ) * high * 4 * sizeof ( float ), stock::memory_tag::ASSETS ) );

	if ( !values )
		return false;

	width = wide;
	height = high;

	return true;

}

void image::plane::take ( plane& other ) {

	stock::release ( values );
	values = other.values;
	width = other.width;
	height = other.height;
	other.values = nullptr;
	other.width = 0;
	other.height = 0;

}

float* image::plane::row ( int32_t y ) {

	return values + static_cast < int64_t > ( y ) * width * 4;

}

const float* image::plane::row ( int32_t y ) const {

	return values + static_cast < int64_t > ( y ) * width * 4;

}

double image::filter_support ( filter how ) {

	return how == filter::BOX ? 0.5 : how == filter::BILINEAR ? 1.0 : how == filter::BICUBIC ? 2.0 : 3.0;

}

double image::filter_weight ( filter how, double at ) {

	double away = stock::abs ( at );

	if ( how == filter::BOX )
		return away <= 0.5 ? 1.0 : 0.0;

	if ( how == filter::BILINEAR )
		return away < 1.0 ? 1.0 - away : 0.0;

	if ( how == filter::BICUBIC ) {

		if ( away < 1.0 )
			return ( 1.5 * away - 2.5 ) * away * away + 1.0;

		if ( away < 2.0 )
			return ( ( -0.5 * away + 2.5 ) * away - 4.0 ) * away + 2.0;

		return 0.0;

	}

	if ( away >= 3.0 )
		return 0.0;

	if ( away == 0.0 )
		return 1.0;

	return 3.0 * curve_sine_pi ( away ) * curve_sine_pi ( away / 3.0 ) / ( stock::pi * stock::pi * away * away );

}

void image::resize_axis_make ( int32_t from, int32_t to, filter how, resize_axis& into ) {

	double scale = static_cast < double > ( from ) / static_cast < double > ( to );
	double stretch = scale > 1.0 ? scale : 1.0;
	double support = filter_support ( how ) * stretch;
	stock::list < double > found;

	into.firsts.clear ( );
	into.counts.clear ( );
	into.starts.clear ( );
	into.weights.clear ( );

	for ( int32_t i = 0; i < to; i++ ) {

		double left = static_cast < double > ( i ) * scale;
		double right = static_cast < double > ( i + 1 ) * scale;
		double center = ( static_cast < double > ( i ) + 0.5 ) * scale;
		int32_t low = static_cast < int32_t > ( how == filter::BOX ? stock::floor ( left ) : stock::ceil ( center - support - 0.5 ) );
		int32_t high = static_cast < int32_t > ( how == filter::BOX ? stock::ceil ( right ) - 1.0 : stock::floor ( center + support - 0.5 ) );
		int32_t first = stock::clamp ( low, 0, from - 1 );
		int32_t last = stock::clamp ( high, 0, from - 1 );
		double sum = 0.0;

		found.fill ( last - first + 1, 0.0 );

		for ( int32_t k = low; k <= high; k++ ) {

			double weight = 0.0;

			if ( how == filter::BOX ) {

				weight = stock::min ( static_cast < double > ( k ) + 1.0, right ) - stock::max ( static_cast < double > ( k ), left );
				weight = weight > 0.0 ? weight : 0.0;

			} else {

				weight = filter_weight ( how, ( static_cast < double > ( k ) + 0.5 - center ) / stretch );

			}

			found [ stock::clamp ( k, 0, from - 1 ) - first ] += weight;
			sum += weight;

		}

		if ( !( sum > 1.0e-12 || sum < -1.0e-12 ) ) {

			first = stock::clamp ( static_cast < int32_t > ( stock::floor ( center ) ), 0, from - 1 );
			found.fill ( 1, 1.0 );
			sum = 1.0;

		}

		into.firsts.push ( first );
		into.counts.push ( found.count ( ) );
		into.starts.push ( into.weights.count ( ) );

		for ( double each : found )
			into.weights.push ( static_cast < float > ( each / sum ) );

	}

}

void image::resize_span ( const float* from, const resize_axis& axis, float* to ) {

	int32_t count = axis.firsts.count ( );
	const int32_t* firsts = axis.firsts.data ( );
	const int32_t* counts = axis.counts.data ( );
	const int32_t* starts = axis.starts.data ( );
	const float* weights = axis.weights.data ( );
	float* out = to;

	for ( int32_t i = 0; i < count; i++ ) {

		const float* weight = weights + starts [ i ];
		const float* at = from + static_cast < int64_t > ( firsts [ i ] ) * 4;
		float red = 0.0f;
		float green = 0.0f;
		float blue = 0.0f;
		float alpha = 0.0f;

		for ( int32_t k = 0; k < counts [ i ]; k++ ) {

			red += weight [ k ] * at [ 0 ];
			green += weight [ k ] * at [ 1 ];
			blue += weight [ k ] * at [ 2 ];
			alpha += weight [ k ] * at [ 3 ];
			at += 4;

		}

		out [ 0 ] = red;
		out [ 1 ] = green;
		out [ 2 ] = blue;
		out [ 3 ] = alpha;
		out += 4;

	}

}

bool image::resize_columns ( const plane& from, const resize_axis& axis, plane& into ) {

	int32_t high = axis.firsts.count ( );

	if ( !into.create ( from.width, high ) )
		return false;

	int64_t size = static_cast < int64_t > ( from.width ) * 4;

	for ( int32_t y = 0; y < high; y++ ) {

		float* out = into.row ( y );
		const float* weight = axis.weights.data ( ) + axis.starts [ y ];

		for ( int64_t i = 0; i < size; i++ )
			out [ i ] = 0.0f;

		for ( int32_t k = 0; k < axis.counts [ y ]; k++ ) {

			const float* at = from.row ( axis.firsts [ y ] + k );
			float scale = weight [ k ];

			for ( int64_t i = 0; i < size; i++ )
				out [ i ] += scale * at [ i ];

		}

	}

	return true;

}

bool image::plane_from_picture ( const picture& from, int32_t wide, filter how, plane& into ) {

	if ( from.empty ( ) )
		return false;

	linear_rows rows;
	resize_axis axis;
	bool multiply = layout_has_alpha ( from.form ) && !from.premultiplied;
	float* held = static_cast < float* > ( stock::allocate ( static_cast < int64_t > ( from.width ) * 4 * sizeof ( float ), stock::memory_tag::ASSETS ) );

	if ( !held || !rows.prepare ( from.form, from.srgb ) || !into.create ( wide, from.height ) ) {

		stock::release ( held );

		return false;

	}

	resize_axis_make ( from.width, wide, how, axis );

	for ( int32_t y = 0; y < from.height; y++ ) {

		rows.decode ( from.row ( y ), from.width, held );

		for ( int32_t x = 0; multiply && x < from.width; x++ ) {

			float* at = held + static_cast < int64_t > ( x ) * 4;

			at [ 0 ] *= at [ 3 ];
			at [ 1 ] *= at [ 3 ];
			at [ 2 ] *= at [ 3 ];

		}

		resize_span ( held, axis, into.row ( y ) );

	}

	stock::release ( held );

	return true;

}

bool image::plane_resize ( const plane& from, int32_t wide, int32_t high, filter how, plane& into ) {

	plane narrowed;
	resize_axis axis;

	if ( !from.values || !narrowed.create ( wide, from.height ) )
		return false;

	resize_axis_make ( from.width, wide, how, axis );

	for ( int32_t y = 0; y < from.height; y++ )
		resize_span ( from.row ( y ), axis, narrowed.row ( y ) );

	resize_axis_make ( from.height, high, how, axis );

	return resize_columns ( narrowed, axis, into );

}

bool image::plane_to_picture ( const plane& from, layout form, bool srgb, bool premultiplied, picture& into ) {

	linear_rows rows;
	bool divide = layout_has_alpha ( form ) && !premultiplied;
	float* held = static_cast < float* > ( stock::allocate ( static_cast < int64_t > ( from.width ) * 4 * sizeof ( float ), stock::memory_tag::ASSETS ) );

	if ( !held || !from.values || !rows.prepare ( form, srgb ) || !into.create ( from.width, from.height, form ) ) {

		stock::release ( held );

		return false;

	}

	into.srgb = srgb;
	into.premultiplied = premultiplied;

	for ( int32_t y = 0; y < from.height; y++ ) {

		stock::bytes_copy ( held, from.row ( y ), static_cast < int64_t > ( from.width ) * 4 * sizeof ( float ) );

		for ( int32_t x = 0; divide && x < from.width; x++ ) {

			float* at = held + static_cast < int64_t > ( x ) * 4;
			float alpha = at [ 3 ];

			if ( alpha > 0.0f ) {

				at [ 0 ] /= alpha;
				at [ 1 ] /= alpha;
				at [ 2 ] /= alpha;

			} else {

				at [ 0 ] = 0.0f;
				at [ 1 ] = 0.0f;
				at [ 2 ] = 0.0f;

			}

		}

		rows.encode ( held, from.width, into.row ( y ) );

	}

	stock::release ( held );

	return true;

}

bool image::resize ( const picture& from, int32_t wide, int32_t high, filter how, picture& into ) {

	if ( from.empty ( ) || &from == &into || !size_allowed ( wide, high ) )
		return false;

	plane narrowed;
	plane done;
	resize_axis axis;

	if ( !plane_from_picture ( from, wide, how, narrowed ) )
		return false;

	resize_axis_make ( from.height, high, how, axis );

	if ( !resize_columns ( narrowed, axis, done ) )
		return false;

	return plane_to_picture ( done, from.form, from.srgb, from.premultiplied, into );

}

int32_t image::mip_count ( int32_t wide, int32_t high ) {

	int32_t count = 1;

	for ( int32_t side = stock::max ( wide, high ); side > 1; side /= 2 )
		count++;

	return count;

}

bool image::mip_chain ( const picture& from, filter how, stock::list < picture >& levels ) {

	levels.clear ( );

	if ( from.empty ( ) )
		return false;

	levels.push ( from );

	if ( levels.back ( ).empty ( ) ) {

		levels.clear ( );

		return false;

	}

	plane last;
	int32_t wide = from.width;
	int32_t high = from.height;

	while ( wide > 1 || high > 1 ) {

		plane next;
		picture made;
		bool fine = false;

		wide = stock::max ( wide / 2, 1 );
		high = stock::max ( high / 2, 1 );

		if ( !last.values ) {

			plane narrowed;
			resize_axis axis;

			resize_axis_make ( from.height, high, how, axis );
			fine = plane_from_picture ( from, wide, how, narrowed ) && resize_columns ( narrowed, axis, next );

		} else {

			fine = plane_resize ( last, wide, high, how, next );

		}

		if ( !fine || !plane_to_picture ( next, from.form, from.srgb, from.premultiplied, made ) ) {

			levels.clear ( );

			return false;

		}

		levels.push ( stock::move ( made ) );
		last.take ( next );

	}

	return true;

}

void image::mip_spread ( stock::list < picture >& levels ) {

	for ( int32_t l = levels.count ( ) - 2; l >= 0; l-- ) {

		picture& into = levels [ l ];
		const picture& from = levels [ l + 1 ];

		if ( into.form != layout::RGBA8 || into.premultiplied )
			return;

		for ( int32_t y = 0; y < into.height; y++ ) {

			uint8_t* to = into.row ( y );
			const uint8_t* near = from.row ( stock::min ( y / 2, from.height - 1 ) );

			for ( int32_t x = 0; x < into.width; x++ )
				if ( to [ x * 4 + 3 ] == 0 )
					stock::bytes_copy ( to + x * 4, near + stock::min ( x / 2, from.width - 1 ) * 4, 3 );

		}

	}

}

void image::mip_sharpen ( stock::list < picture >& levels ) {

	for ( int32_t l = 1; l < levels.count ( ); l++ ) {

		picture& level = levels [ l ];
		int32_t channels = level.channels ( );
		int32_t colors = channels - ( layout_has_alpha ( level.form ) ? 1 : 0 );
		stock::list < float > held;

		held.resize ( level.width * level.height * channels );

		for ( int32_t i = 0; i < level.width * level.height; i++ ) {

			float color [ 4 ] = { };

			level.read ( i % level.width, i / level.width, color );

			for ( int32_t c = 0; c < channels; c++ )
				held [ i * channels + c ] = c < colors && level.srgb ? static_cast < float > ( srgb_to_linear ( static_cast < double > ( color [ c ] ) ) ) : color [ c ];

		}

		for ( int32_t y = 0; y < level.height; y++ ) {

			for ( int32_t x = 0; x < level.width; x++ ) {

				float color [ 4 ] = { };

				for ( int32_t c = 0; c < channels; c++ ) {

					float own = held [ ( y * level.width + x ) * channels + c ];
					float around = 0.0f;

					for ( int32_t n = 0; n < 9; n++ ) {

						int32_t beside = ( stock::clamp ( x + n % 3 - 1, 0, level.width - 1 ) + stock::clamp ( y + n / 3 - 1, 0, level.height - 1 ) * level.width ) * channels + c;

						around += held [ beside ] / 9.0f;

					}

					color [ c ] = own;

					if ( c >= colors )
						continue;

					color [ c ] = stock::clamp ( own + ( own - around ) * MIP_SHARPNESS, 0.0f, 1.0f );
					color [ c ] = level.srgb ? static_cast < float > ( linear_to_srgb ( static_cast < double > ( color [ c ] ) ) ) : color [ c ];

				}

				level.write ( x, y, color );

			}

		}

	}

}

void image::mip_cover ( stock::list < picture >& levels, float cut ) {

	int32_t edge = stock::clamp ( static_cast < int32_t > ( cut * 255.0f + 0.5f ), 1, 255 );
	int64_t counts [ 256 ] = { };
	int64_t kept = 0;

	if ( levels.empty ( ) || levels [ 0 ].form != layout::RGBA8 || levels [ 0 ].premultiplied )
		return;

	mip_alphas ( levels [ 0 ], counts );

	for ( int32_t i = edge; i < 256; i++ )
		kept += counts [ i ];

	int64_t whole = static_cast < int64_t > ( levels [ 0 ].width ) * levels [ 0 ].height;

	if ( kept == 0 || kept == whole )
		return;

	for ( int32_t l = 1; l < levels.count ( ); l++ ) {

		picture& level = levels [ l ];
		double wanted = static_cast < double > ( kept ) / static_cast < double > ( whole ) * level.width * level.height;
		double nearest = -1.0;
		int64_t over = 0;
		int32_t found = edge;

		mip_alphas ( level, counts );

		for ( int32_t i = 255; i > 0; i-- ) {

			over += counts [ i ];

			double off = static_cast < double > ( over ) - wanted;

			off = off < 0.0 ? -off : off;

			if ( counts [ i ] == 0 || ( nearest >= 0.0 && off >= nearest ) )
				continue;

			nearest = off;
			found = i;

		}

		for ( int32_t y = 0; y < level.height; y++ ) {

			uint8_t* row = level.row ( y );

			for ( int32_t x = 0; x < level.width; x++ )
				row [ x * 4 + 3 ] = static_cast < uint8_t > ( stock::min ( ( row [ x * 4 + 3 ] * edge + found - 1 ) / found, 255 ) );

		}

	}

}

void image::mip_alphas ( const picture& level, int64_t* counts ) {

	for ( int32_t i = 0; i < 256; i++ )
		counts [ i ] = 0;

	for ( int32_t y = 0; y < level.height; y++ ) {

		const uint8_t* row = level.row ( y );

		for ( int32_t x = 0; x < level.width; x++ )
			counts [ row [ x * 4 + 3 ] ]++;

	}

}