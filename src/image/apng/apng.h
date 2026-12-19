#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"
#include "image/png/png.h"

#define APNG_CONTROL_BYTES 26
#define APNG_DISPOSE_NONE 0
#define APNG_DISPOSE_BACKGROUND 1
#define APNG_DISPOSE_PREVIOUS 2
#define APNG_BLEND_SOURCE 0
#define APNG_BLEND_OVER 1
#define APNG_FRAMES_MOST 65536
#define APNG_DELAY_MOST 65535

namespace image {

	struct apng_control {

		uint32_t sequence = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t x = 0;
		int32_t y = 0;
		uint16_t delay_numerator = 0;
		uint16_t delay_denominator = 0;
		uint8_t dispose = APNG_DISPOSE_NONE;
		uint8_t blend = APNG_BLEND_SOURCE;

	};

	struct apng_frame {

		picture image;
		int32_t delay_numerator = 0;
		int32_t delay_denominator = 0;

	};

	struct apng_writer {

		int32_t width = 0;
		int32_t height = 0;
		uint16_t delay_numerator = 1;
		uint16_t delay_denominator = 30;
		int32_t tolerance = 0;
		int32_t frames = 0;
		uint32_t sequence = 0;
		int32_t last_control = -1;
		stock::list < uint8_t > body;
		stock::list < uint8_t > last;

	};

	struct apng_reading {

		png_header header;
		picture canvas;
		picture saved;
		apng_control previous;
		bool has_previous = false;

	};

	bool apng_begin ( apng_writer& writer, int32_t width, int32_t height, uint16_t delay_numerator, uint16_t delay_denominator );

	bool apng_near ( const uint8_t* a, const uint8_t* b, int32_t tolerance );

	bool apng_changed ( const uint8_t* before, const uint8_t* after, int32_t width, int32_t height, int32_t tolerance, int32_t box [ 4 ] );

	void apng_control_write ( stock::list < uint8_t >& out, const apng_control& control );

	bool apng_control_read ( const uint8_t* body, uint32_t length, apng_control& control );

	bool apng_clear_kept ( const uint8_t* before, const uint8_t* after, int64_t stride, int32_t width, int32_t height, int32_t tolerance, stock::list < uint8_t >& part );

	bool apng_add ( apng_writer& writer, const uint8_t* rgba );

	bool apng_finish ( const apng_writer& writer, int32_t plays, stock::list < uint8_t >& into );

	void apng_compose ( picture& canvas, const picture& part, const apng_control& control );

	status apng_settle ( apng_reading& reading, const apng_control& control, const stock::list < uint8_t >& packed, stock::list < apng_frame >& frames );

	status apng_read ( const uint8_t* data, int64_t size, stock::list < apng_frame >& frames, int32_t& plays );

}