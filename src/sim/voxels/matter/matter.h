#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "sim/voxels/chunks/chunks.h"

#define MATTER_MOST 255
#define MATTER_NONE -1
#define MATTER_STRENGTH_SCALE 1000.0f
#define MATTER_STRENGTH_MOST 1000000.0f
#define MATTER_BRIGHT_MOST 60000.0f

namespace sim {

	struct matter {

		stock::text name;
		uint32_t color = 0xFFFFFFFFu;
		uint32_t glow = 0;
		float bright = 1.0f;
		float rough = 0.8f;
		float metal = 0.0f;
		float weight = 2000.0f;
		float strength = 1.0f;

	};

	struct matter_kit {

		stock::list < matter > kinds;

	};

	extern const char* const matter_starter;

	int32_t matter_find ( const matter_kit& kit, const char* name );

	bool matter_parse ( const char* letters, int32_t size, matter_kit& out, stock::text& why );

	bool matter_line ( const stock::lines_document& read, int32_t line, matter_kit& out );

	bool matter_check ( const matter_kit& kit, stock::text& why );

	uint32_t matter_power ( float impulse );

	void matter_strengths ( const matter_kit& kit, uint32_t* out );

}