#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "graphics/glimpses/glimpses.h"
#include "graphics/paints/paints.h"
#include "image/picture/picture.h"
#include "models/materials/materials.h"
#include "models/model/model.h"
#include "shade/processor/state/state.h"

#define GLAZES_PICTURE_SIDE 512
#define GLAZES_BLANK_BYTES 1024
#define GLAZES_QUAD_STEPS_MOST 100000
#define GLAZES_STEPS_MOST 40000000ll
#define GLAZES_FLAT_SIDE 128
#define GLAZES_SIDE_LEAST 16
#define GLAZES_TRIES 9
#define GLAZES_INPUTS 4
#define GLAZES_ANSWERS 3

namespace graphics {

	extern const char* const glazes_source;

	struct glaze_picture {

		stock::list < image::picture > levels;
		bool shown = false;

	};

	struct glaze_spot {

		stock::vector3 normal;
		stock::vector3 tangent;
		stock::vector3 toward;
		float uv [ 2 ] = { };
		bool there = false;

	};

	struct glaze_answer {

		float color [ 4 ] = { };
		float glow [ 4 ] = { };
		float facing [ 4 ] = { };
		bool there = false;

	};

	struct glaze {

		models::material look;
		paint_program program;
		shade::processor_module module;
		shade::processor_bindings bound;
		shade::processor_run run;
		stock::list < glaze_picture > pictures;
		stock::list < stock::list < uint8_t > > buffers;
		int32_t inputs [ GLAZES_INPUTS ] = { -1, -1, -1, -1 };
		int64_t steps = 0;

		glaze ( ) = default;

		glaze ( const glaze& other ) = delete;

		glaze& operator = ( const glaze& other ) = delete;

	};

	bool glazes_wanted ( const models::material& look );

	bool glazes_open ( const stock::text& root, const stock::text& relative, glaze& out, stock::list < stock::text >& uses );

	stock::text glazes_file ( const glaze& of, const stock::text& name, bool& shown );

	void glazes_load ( const stock::text& root, const stock::text& file, glaze_picture& out, stock::list < stock::text >& uses );

	void glazes_buffer ( const glaze& of, const shade::resource& one, stock::list < uint8_t >& out );

	void glazes_bind ( const stock::text& root, glaze& of, stock::list < stock::text >& uses );

	void glazes_read ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* texel );

	bool glazes_quad ( glaze& of, const glaze_spot* spots, glaze_answer* out );

	glaze_spot glazes_spot ( float x, float y, const stock::vector3& toward );

	bool glazes_ball ( glaze& of, int32_t side, image::picture& out );

	bool glazes_flat ( glaze& of, int32_t side, image::picture& color, image::picture& glow, bool& glows );

	bool glazes_draw ( const stock::text& path, int32_t side, image::picture& out, stock::list < stock::text >& uses );

	int32_t glazes_fit ( glaze& of, int32_t side );

	bool glazes_dress ( const stock::text& root, const stock::text& relative, models::model& out, models::model_part& part, float* placing );

}