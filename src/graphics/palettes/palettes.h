#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/batches/batches.h"
#include "graphics/materials/materials.h"

#define PALETTES_LOOKS_MOST BATCH_MATERIALS_MOST
#define PALETTES_PICTURES_MOST ( PALETTES_LOOKS_MOST * MESH_MATERIAL_PICTURES )
#define PALETTES_FLOATS 12

namespace graphics {

	struct mesh_drawer;

	extern const char* const palettes_single_source;

	extern const char* const palettes_table_source;

	struct palette_look {

		material_buffer values;
		float clamped = 0.0f;
		float spare [ 3 ] = { };

	};

	static_assert ( sizeof ( palette_look ) == PALETTES_FLOATS * 16, "a look is read as twelve float4 by the shaders" );

	struct palette_store {

		uint64_t batch = 0;
		uint64_t frame = 0;
		gpu::buffer values;
		gpu::bind_set set;
		stock::list < uint64_t > sent;
		stock::list < uint32_t > pictures;

	};

	struct palette_state {

		gpu::device on;
		gpu::bind_layout layout;
		int32_t values_slot = -1;
		int32_t pictures_slot = -1;
		int32_t repeat_slot = -1;
		int32_t clamp_slot = -1;
		bool ready = false;
		stock::list < palette_look > sending;
		int32_t looks_sent = 0;
		int32_t pictures_put = 0;

	};

}