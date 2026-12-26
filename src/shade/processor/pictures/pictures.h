#pragma once

#include "stock/essentials/integers/integers.h"
#include "shade/processor/state/state.h"

namespace shade {

	struct processor_sample_request {

		const processor_picture* picture = nullptr;
		const processor_filter* filter = nullptr;
		int32_t dimension = 1;
		bool arrayed = false;
		bool whole = false;
		float coordinates [ 4 ] = { };
		bool explicit_lod = false;
		float lod = 0.0f;
		float bias = 0.0f;
		float gradient_x [ 3 ] = { };
		float gradient_y [ 3 ] = { };
		bool compare = false;
		float reference = 0.0f;
		int32_t offset [ 3 ] = { };
		bool gather = false;
		int32_t component = 0;
		int32_t sample = 0;

	};

	struct processor_slant {

		int32_t count = 1;
		float way [ 2 ] = { };

	};

	int32_t processor_wrap ( int32_t coordinate, int32_t size, int32_t mode, bool& border );

	void processor_texel ( const processor_picture& picture, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* out );

	bool processor_compare_passes ( int32_t operation, float reference, float texel );

	void processor_cube_face ( const float* direction, int32_t& face, float& u, float& v, float& major, int32_t* axes, float* signs );

	void processor_cube_beside ( int32_t size, int32_t& face, int32_t& x, int32_t& y );

	double processor_slant_of ( const double* x, const double* y, float most, processor_slant& out );

	float processor_level_of ( const processor_sample_request& asked, processor_slant& slant );

	void processor_filtered ( const processor_sample_request& asked, int32_t level, const float* place, int32_t face, bool linear, float* out );

	void processor_sample ( const processor_sample_request& asked, uint32_t* out );

	void processor_picture_size ( const processor_picture& picture, int32_t dimension, bool arrayed, int32_t mip, uint32_t* out );

}