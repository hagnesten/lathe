#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define FRAME_PLANES 4
#define FRAME_ALPHA 3
#define FRAME_SIDE_MOST 16384
#define FRAME_PIXELS_MOST 142606336ll
#define FRAME_FIXED 14

namespace films {

	enum class frame_chroma : uint8_t {

		FULL,
		HALF_WIDE,
		HALF,
		NONE,
		COUNT

	};

	enum class frame_matrix : uint8_t {

		BT601,
		BT709,
		BT2020,
		COUNT

	};

	struct frame_shape {

		int32_t width = 0;
		int32_t height = 0;
		frame_chroma chroma = frame_chroma::HALF;
		frame_matrix matrix = frame_matrix::BT709;
		bool wide = false;
		bool alpha = false;

	};

	struct frame_plane {

		int32_t width = 0;
		int32_t height = 0;
		stock::list < uint8_t > bytes;

	};

	struct frame {

		frame_shape shape;
		frame_plane planes [ FRAME_PLANES ];
		double time = 0.0;
		bool opaque = false;

	};

	struct frame_weights {

		int32_t black = 0;
		int32_t light = 0;
		int32_t red = 0;
		int32_t green_blue = 0;
		int32_t green_red = 0;
		int32_t blue = 0;

	};

	bool frame_shape_fine ( const frame_shape& shape );

	bool frame_shape_same ( const frame_shape& a, const frame_shape& b );

	void frame_plane_size ( const frame_shape& shape, int32_t plane, int32_t& width, int32_t& height );

	bool frame_make ( frame& out, const frame_shape& shape );

	frame_shape frame_level ( const frame_shape& shape, int32_t level );

	bool frame_halve ( const frame& from, frame& out );

	void frame_shares ( frame_matrix matrix, double& red, double& blue );

	frame_weights frame_weigh ( const frame_shape& shape );

	void frame_to_rgba ( const frame& from, uint8_t* rgba, int32_t first, int32_t last );

	void frame_chroma_row ( const frame& from, int32_t plane, int32_t row, uint8_t* out );

	void frame_from_rgba ( const uint8_t* rgba, frame& into );

	uint8_t frame_byte ( int32_t value );

	uint8_t frame_byte ( double value );

}