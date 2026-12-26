#include "shade/processor/pictures/pictures.h"
#include "shade/processor/numbers/numbers.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"

int32_t shade::processor_wrap ( int32_t coordinate, int32_t size, int32_t mode, bool& border ) {

	border = false;

	if ( size <= 0 ) {

		border = true;

		return 0;

	}

	switch ( mode ) {

		case 0: {

			int32_t rest = coordinate % size;

			return rest < 0 ? rest + size : rest;

		}

		case 1: {

			int32_t period = size * 2;
			int32_t rest = coordinate % period;

			if ( rest < 0 )
				rest += period;

			return rest < size ? rest : period - 1 - rest;

		}

		case 3:

			if ( coordinate < 0 || coordinate >= size )
				border = true;

			return coordinate < 0 ? 0 : coordinate >= size ? size - 1 : coordinate;

		default:

			return coordinate < 0 ? 0 : coordinate >= size ? size - 1 : coordinate;

	}

}

void shade::processor_texel ( const processor_picture& picture, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* out ) {

	for ( int32_t i = 0; i < 4; i++ )
		out [ i ] = 0;

	if ( picture.read && mip >= 0 && mip < picture.mips && layer >= 0 && layer < picture.layers )
		picture.read ( picture.context, x, y, z, layer, mip, out );

}

bool shade::processor_compare_passes ( int32_t operation, float reference, float texel ) {

	switch ( operation ) {

		case 1: return reference < texel;
		case 2: return reference == texel;
		case 3: return reference <= texel;
		case 4: return reference > texel;
		case 5: return reference != texel;
		case 6: return reference >= texel;
		case 7: return true;
		default: return false;

	}

}

void shade::processor_cube_face ( const float* direction, int32_t& face, float& u, float& v, float& major, int32_t* axes, float* signs ) {

	float x = direction [ 0 ];
	float y = direction [ 1 ];
	float z = direction [ 2 ];
	float ax = stock::abs ( x );
	float ay = stock::abs ( y );
	float az = stock::abs ( z );

	if ( ax >= ay && ax >= az ) {

		face = x >= 0.0f ? 0 : 1;
		axes [ 0 ] = 2;
		axes [ 1 ] = 1;
		axes [ 2 ] = 0;
		signs [ 0 ] = x >= 0.0f ? -1.0f : 1.0f;
		signs [ 1 ] = -1.0f;
		signs [ 2 ] = x >= 0.0f ? 1.0f : -1.0f;

	} else if ( ay >= az ) {

		face = y >= 0.0f ? 2 : 3;
		axes [ 0 ] = 0;
		axes [ 1 ] = 2;
		axes [ 2 ] = 1;
		signs [ 0 ] = 1.0f;
		signs [ 1 ] = y >= 0.0f ? 1.0f : -1.0f;
		signs [ 2 ] = y >= 0.0f ? 1.0f : -1.0f;

	} else {

		face = z >= 0.0f ? 4 : 5;
		axes [ 0 ] = 0;
		axes [ 1 ] = 1;
		axes [ 2 ] = 2;
		signs [ 0 ] = z >= 0.0f ? 1.0f : -1.0f;
		signs [ 1 ] = -1.0f;
		signs [ 2 ] = z >= 0.0f ? 1.0f : -1.0f;

	}

	major = signs [ 2 ] * direction [ axes [ 2 ] ];
	u = major > 0.0f ? 0.5f * ( signs [ 0 ] * direction [ axes [ 0 ] ] / major + 1.0f ) : 0.5f;
	v = major > 0.0f ? 0.5f * ( signs [ 1 ] * direction [ axes [ 1 ] ] / major + 1.0f ) : 0.5f;

}

void shade::processor_cube_beside ( int32_t size, int32_t& face, int32_t& x, int32_t& y ) {

	float direction [ 3 ] = { };
	int32_t axes [ 3 ] = { };
	float signs [ 3 ] = { };
	float u = 0.0f;
	float v = 0.0f;
	float major = 0.0f;

	direction [ face / 2 ] = face % 2 ? -1.0f : 1.0f;
	processor_cube_face ( direction, face, u, v, major, axes, signs );
	direction [ axes [ 0 ] ] = signs [ 0 ] * ( ( 2.0f * x + 1.0f ) / size - 1.0f );
	direction [ axes [ 1 ] ] = signs [ 1 ] * ( ( 2.0f * y + 1.0f ) / size - 1.0f );
	processor_cube_face ( direction, face, u, v, major, axes, signs );
	x = stock::min ( static_cast < int32_t > ( u * size ), size - 1 );
	y = stock::min ( static_cast < int32_t > ( v * size ), size - 1 );

}

double shade::processor_slant_of ( const double* x, const double* y, float most, processor_slant& out ) {

	double across = x [ 0 ] * x [ 0 ] + y [ 0 ] * y [ 0 ];
	double down = x [ 1 ] * x [ 1 ] + y [ 1 ] * y [ 1 ];
	double both = x [ 0 ] * x [ 1 ] + y [ 0 ] * y [ 1 ];
	double half = ( across - down ) * 0.5;
	double apart = stock::sqrt ( half * half + both * both );
	double longest = ( across + down ) * 0.5 + apart;
	double shortest = stock::max ( ( across + down ) * 0.5 - apart, 0.0 );
	double length = stock::sqrt ( longest );
	double narrow = stock::max ( stock::sqrt ( shortest ), length / static_cast < double > ( most ) );
	double way [ 2 ] = { half >= 0.0 ? longest - down : both, half >= 0.0 ? both : longest - across };
	double size = stock::sqrt ( way [ 0 ] * way [ 0 ] + way [ 1 ] * way [ 1 ] );

	if ( length <= 1.0 || size <= 0.0 )
		return length;

	out.count = stock::max ( static_cast < int32_t > ( stock::ceil ( length / narrow - 0.001 ) ), 1 );
	out.way [ 0 ] = static_cast < float > ( way [ 0 ] / size * length );
	out.way [ 1 ] = static_cast < float > ( way [ 1 ] / size * length );

	return narrow;

}

float shade::processor_level_of ( const processor_sample_request& asked, processor_slant& slant ) {

	const processor_picture& picture = *asked.picture;
	const processor_filter& filter = *asked.filter;
	float lod = asked.lod;

	if ( !asked.explicit_lod ) {

		double gx [ 3 ] = { };
		double gy [ 3 ] = { };

		if ( asked.dimension == 3 ) {

			int32_t face = 0;
			int32_t axes [ 3 ] = { };
			float signs [ 3 ] = { };
			float u = 0.0f;
			float v = 0.0f;
			float major = 1.0f;

			processor_cube_face ( asked.coordinates, face, u, v, major, axes, signs );

			double sc = signs [ 0 ] * asked.coordinates [ axes [ 0 ] ];
			double tc = signs [ 1 ] * asked.coordinates [ axes [ 1 ] ];
			double ma = major > 0.0f ? major : 1.0f;
			auto turn = [ & ] ( const float* gradient, double* into ) {

				double dsc = signs [ 0 ] * gradient [ axes [ 0 ] ];
				double dtc = signs [ 1 ] * gradient [ axes [ 1 ] ];
				double dma = signs [ 2 ] * gradient [ axes [ 2 ] ];

				into [ 0 ] = 0.5 * ( dsc - sc / ma * dma ) / ma * picture.width;
				into [ 1 ] = 0.5 * ( dtc - tc / ma * dma ) / ma * picture.height;

			};

			turn ( asked.gradient_x, gx );
			turn ( asked.gradient_y, gy );

		} else {

			int32_t sizes [ 3 ] = { picture.width, asked.dimension == 0 ? 1 : picture.height, asked.dimension == 2 ? picture.depth : 1 };
			int32_t axes = asked.dimension == 0 ? 1 : asked.dimension == 2 ? 3 : 2;

			for ( int32_t a = 0; a < axes; a++ ) {

				gx [ a ] = static_cast < double > ( asked.gradient_x [ a ] ) * sizes [ a ];
				gy [ a ] = static_cast < double > ( asked.gradient_y [ a ] ) * sizes [ a ];

			}

		}

		double along_x = stock::sqrt ( gx [ 0 ] * gx [ 0 ] + gx [ 1 ] * gx [ 1 ] + gx [ 2 ] * gx [ 2 ] );
		double along_y = stock::sqrt ( gy [ 0 ] * gy [ 0 ] + gy [ 1 ] * gy [ 1 ] + gy [ 2 ] * gy [ 2 ] );
		double rho = stock::max ( along_x, along_y );

		if ( filter.slant_most > 1.0f && asked.dimension == 1 && !asked.compare )
			rho = processor_slant_of ( gx, gy, filter.slant_most, slant );

		lod = rho > 0.0 ? static_cast < float > ( stock::log2 ( rho ) ) : -1000.0f;

	}

	lod += asked.bias + filter.lod_bias;

	return stock::min ( stock::max ( lod, filter.lod_least ), filter.lod_most );

}

void shade::processor_filtered ( const processor_sample_request& asked, int32_t level, const float* place, int32_t face, bool linear, float* out ) {

	const processor_picture& picture = *asked.picture;
	const processor_filter& filter = *asked.filter;
	bool cube = asked.dimension == 3;
	bool volume = asked.dimension == 2;
	int32_t width = stock::max ( 1, picture.width >> level );
	int32_t height = asked.dimension == 0 ? 1 : stock::max ( 1, picture.height >> level );
	int32_t depth = volume ? stock::max ( 1, picture.depth >> level ) : 1;
	int32_t layer = 0;
	int32_t layer_at = asked.dimension == 0 ? 1 : volume || cube ? 3 : 2;

	if ( asked.arrayed )
		layer = static_cast < int32_t > ( stock::round_even ( asked.coordinates [ layer_at ] ) );

	if ( cube )
		layer = face + 6 * stock::max ( 0, layer );
	else
		layer = stock::min ( stock::max ( layer, 0 ), picture.layers - 1 );

	int32_t modes [ 3 ] = { cube ? 2 : filter.address [ 0 ], cube ? 2 : filter.address [ 1 ], filter.address [ 2 ] };
	float u = place [ 0 ] * width;
	float v = place [ 1 ] * height;
	float w = volume ? place [ 2 ] * depth : 0.0f;

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = 0.0f;

	auto add = [ & ] ( int32_t i, int32_t j, int32_t k, float weight ) {

		bool border_x = false;
		bool border_y = false;
		bool border_z = false;
		int32_t from = layer;

		if ( cube && linear && ( i < 0 || i >= width || j < 0 || j >= width ) ) {

			int32_t beside = face;

			processor_cube_beside ( width, beside, i, j );
			from += beside - face;

		}

		int32_t x = processor_wrap ( i + asked.offset [ 0 ], width, modes [ 0 ], border_x );
		int32_t y = processor_wrap ( j + asked.offset [ 1 ], height, modes [ 1 ], border_y );
		int32_t z = volume ? processor_wrap ( k + asked.offset [ 2 ], depth, modes [ 2 ], border_z ) : 0;
		uint32_t texel [ 4 ] = { };
		float value [ 4 ] = { };

		if ( border_x || border_y || border_z ) {

			for ( int32_t c = 0; c < 4; c++ )
				value [ c ] = filter.border [ c ];

		} else {

			processor_texel ( picture, x, y, z, from, level, texel );

			for ( int32_t c = 0; c < 4; c++ )
				value [ c ] = processor_real ( texel [ c ] );

		}

		if ( asked.compare ) {

			out [ 0 ] += weight * ( processor_compare_passes ( filter.compare, asked.reference, value [ 0 ] ) ? 1.0f : 0.0f );

			return;

		}

		for ( int32_t c = 0; c < 4; c++ )
			out [ c ] += weight * value [ c ];

	};

	if ( !linear ) {

		add ( static_cast < int32_t > ( stock::floor ( u ) ), static_cast < int32_t > ( stock::floor ( v ) ), static_cast < int32_t > ( stock::floor ( w ) ), 1.0f );

		return;

	}

	float su = u - 0.5f;
	float sv = v - 0.5f;
	float sw = w - 0.5f;
	int32_t i0 = static_cast < int32_t > ( stock::floor ( su ) );
	int32_t j0 = asked.dimension == 0 ? 0 : static_cast < int32_t > ( stock::floor ( sv ) );
	int32_t k0 = volume ? static_cast < int32_t > ( stock::floor ( sw ) ) : 0;
	float a = su - stock::floor ( su );
	float b = asked.dimension == 0 ? 0.0f : sv - stock::floor ( sv );
	float g = volume ? sw - stock::floor ( sw ) : 0.0f;

	for ( int32_t dk = 0; dk < ( volume ? 2 : 1 ); dk++ ) {

		for ( int32_t t = 0; t < 4; t++ ) {

			int32_t i = i0 + t % 2;
			int32_t j = j0 + t / 2;
			int32_t inner_i = stock::min ( stock::max ( i, 0 ), width - 1 );
			int32_t inner_j = stock::min ( stock::max ( j, 0 ), height - 1 );
			float weight = ( t % 2 ? a : 1.0f - a ) * ( t / 2 ? b : 1.0f - b ) * ( volume ? ( dk ? g : 1.0f - g ) : 1.0f );

			if ( cube && i != inner_i && j != inner_j ) {

				add ( inner_i, inner_j, 0, weight / 3.0f );
				add ( i, inner_j, 0, weight / 3.0f );
				add ( inner_i, j, 0, weight / 3.0f );

			} else {

				add ( i, j, k0 + dk, weight );

			}

		}

	}

}

void shade::processor_sample ( const processor_sample_request& asked, uint32_t* out ) {

	const processor_picture& picture = *asked.picture;
	const processor_filter& filter = *asked.filter;
	float place [ 3 ] = { asked.coordinates [ 0 ], asked.coordinates [ 1 ], asked.coordinates [ 2 ] };
	int32_t face = 0;

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = 0;

	if ( asked.dimension == 3 ) {

		int32_t axes [ 3 ] = { };
		float signs [ 3 ] = { };
		float major = 1.0f;

		processor_cube_face ( asked.coordinates, face, place [ 0 ], place [ 1 ], major, axes, signs );

	}

	if ( asked.gather ) {

		int32_t width = picture.width;
		int32_t height = picture.height;
		float su = place [ 0 ] * width - 0.5f;
		float sv = place [ 1 ] * height - 0.5f;
		int32_t i0 = static_cast < int32_t > ( stock::floor ( su ) );
		int32_t j0 = static_cast < int32_t > ( stock::floor ( sv ) );
		const int32_t corners [ 4 ] [ 2 ] = { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 0, 0 } };

		for ( int32_t q = 0; q < 4; q++ ) {

			processor_sample_request one = asked;
			float value [ 4 ] = { };
			float spot [ 3 ] = { ( static_cast < float > ( i0 + corners [ q ] [ 0 ] ) + 0.5f ) / static_cast < float > ( width ), ( static_cast < float > ( j0 + corners [ q ] [ 1 ] ) + 0.5f ) / static_cast < float > ( height ), 0.0f };

			one.gather = false;
			processor_filtered ( one, 0, spot, face, false, value );
			out [ q ] = processor_bits ( asked.compare ? value [ 0 ] : value [ asked.component & 3 ] );

		}

		return;

	}

	processor_slant slant;
	float lod = processor_level_of ( asked, slant );
	bool larger = lod <= 0.0f;
	bool linear = !asked.whole && ( larger ? filter.linear_larger : filter.linear_smaller );
	int32_t last = stock::max ( picture.mips - 1, 0 );
	int32_t levels [ 2 ] = { 0, 0 };
	float blend = 0.0f;

	if ( !larger ) {

		if ( filter.linear_mips && !asked.whole ) {

			levels [ 0 ] = stock::min ( static_cast < int32_t > ( stock::floor ( lod ) ), last );
			levels [ 1 ] = stock::min ( levels [ 0 ] + 1, last );
			blend = levels [ 0 ] == levels [ 1 ] ? 0.0f : lod - stock::floor ( lod );

		} else {

			levels [ 0 ] = stock::min ( stock::max ( static_cast < int32_t > ( stock::ceil ( lod + 0.5f ) ) - 1, 0 ), last );
			levels [ 1 ] = levels [ 0 ];

		}

	}

	float first [ 4 ] = { };
	float second [ 4 ] = { };

	if ( asked.whole ) {

		bool border [ 3 ] = { };
		int32_t width = stock::max ( 1, picture.width >> levels [ 0 ] );
		int32_t height = stock::max ( 1, picture.height >> levels [ 0 ] );
		int32_t x = processor_wrap ( static_cast < int32_t > ( stock::floor ( place [ 0 ] * width ) ) + asked.offset [ 0 ], width, filter.address [ 0 ], border [ 0 ] );
		int32_t y = processor_wrap ( static_cast < int32_t > ( stock::floor ( place [ 1 ] * height ) ) + asked.offset [ 1 ], height, filter.address [ 1 ], border [ 1 ] );
		int32_t layer = asked.arrayed ? static_cast < int32_t > ( stock::round_even ( asked.coordinates [ 2 ] ) ) : 0;

		if ( !border [ 0 ] && !border [ 1 ] )
			processor_texel ( picture, x, y, 0, layer, levels [ 0 ], out );

		return;

	}

	float sum [ 4 ] = { };

	for ( int32_t n = 0; n < slant.count; n++ ) {

		float along = ( static_cast < float > ( n ) + 0.5f ) / static_cast < float > ( slant.count ) - 0.5f;
		float spot [ 3 ] = { place [ 0 ], place [ 1 ], place [ 2 ] };

		if ( slant.count > 1 ) {

			spot [ 0 ] += slant.way [ 0 ] * along / static_cast < float > ( picture.width );
			spot [ 1 ] += slant.way [ 1 ] * along / static_cast < float > ( picture.height );

		}

		processor_filtered ( asked, levels [ 0 ], spot, face, linear, first );

		if ( blend > 0.0f )
			processor_filtered ( asked, levels [ 1 ], spot, face, linear, second );

		for ( int32_t c = 0; c < 4; c++ )
			sum [ c ] += blend > 0.0f ? first [ c ] * ( 1.0f - blend ) + second [ c ] * blend : first [ c ];

	}

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = processor_bits ( slant.count > 1 ? sum [ c ] / static_cast < float > ( slant.count ) : sum [ c ] );

}

void shade::processor_picture_size ( const processor_picture& picture, int32_t dimension, bool arrayed, int32_t mip, uint32_t* out ) {

	int32_t width = stock::max ( 1, picture.width >> mip );
	int32_t height = stock::max ( 1, picture.height >> mip );
	int32_t depth = stock::max ( 1, picture.depth >> mip );
	int32_t count = 0;

	out [ count++ ] = static_cast < uint32_t > ( width );

	if ( dimension != 0 )
		out [ count++ ] = static_cast < uint32_t > ( height );

	if ( dimension == 2 )
		out [ count++ ] = static_cast < uint32_t > ( depth );

	if ( arrayed )
		out [ count++ ] = static_cast < uint32_t > ( dimension == 3 ? picture.layers / 6 : picture.layers );

}