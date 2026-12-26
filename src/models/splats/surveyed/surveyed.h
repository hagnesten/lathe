#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/splats/cloud/cloud.h"
#include "models/splats/squeezed/chunks/chunks.h"

#define SURVEYED_HEAD 227
#define SURVEYED_HEAD_LONG 375
#define SURVEYED_FORMS 11
#define SURVEYED_SQUEEZED 0xC0
#define SURVEYED_TRIM 50

namespace models {

	struct surveyed_form {

		int32_t least = 0;
		int32_t color = 0;

	};

	struct surveyed_reading {

		const uint8_t* points = nullptr;
		int64_t count = 0;
		int64_t skipped = 0;
		int32_t length = 0;
		int32_t form = 0;
		double scale [ 3 ] = { };
		double offset [ 3 ] = { };
		bool colored = false;
		bool small_colors = false;
		float dim = 0.0f;
		float bright = 0.0f;
		squeezed_cloud squeezed;

	};

	extern const surveyed_form surveyed_forms [ SURVEYED_FORMS ];

	bool surveyed_is ( const uint8_t* bytes, int64_t size );

	bool surveyed_read ( const uint8_t* bytes, int64_t size, splat_cloud& out, stock::text& why );

	bool surveyed_head ( surveyed_reading& state, const uint8_t* bytes, int64_t size, stock::text& why );

	bool surveyed_squeezed ( surveyed_reading& state, stock::text& why );

	double surveyed_real ( const uint8_t* at );

	bool surveyed_withheld ( const surveyed_reading& state, const uint8_t* at );

	void surveyed_tones ( surveyed_reading& state );

}