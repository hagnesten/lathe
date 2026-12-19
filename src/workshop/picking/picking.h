#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define PICKING_NONE 0
#define PICKING_SQUARE 1
#define PICKING_HUE 2
#define PICKING_ALPHA 3
#define PICKING_INTENSITY 4
#define PICKING_STOPS_MOST 10.0f

namespace workshop {

	struct color_picking {

		stock::text key;
		bool open = false;
		float hue = 0.0f;
		float saturation = 0.0f;
		float value = 0.0f;
		float alpha = 1.0f;
		float intensity = 0.0f;
		int32_t active = PICKING_NONE;
		double kept [ 4 ] = { -1.0, -1.0, -1.0, -1.0 };
		float edge [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	};

	void picking_to_rgb ( float hue, float saturation, float value, float* rgb );

	void picking_from_rgb ( const float* rgb, color_picking& into );

	void picking_from_rgba ( const double* rgba, color_picking& into );

	void picking_to_rgba ( const color_picking& from, double* rgba );

	void picking_keep ( color_picking& state, const double* rgba );

	bool picking_kept ( const color_picking& state, const double* rgba );

	stock::text picking_hex ( const double* rgba );

	bool picking_read_hex ( const stock::text& typed, double* rgba );

}