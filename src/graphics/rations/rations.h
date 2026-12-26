#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/formats/formats.h"
#include "graphics/solids/solids.h"
#include "stock/strings/names/names.h"

#define RATIONS_WHOLE 1.0e9f
#define RATIONS_SIDE 64
#define RATIONS_STEPS 8
#define RATIONS_BLUR_MOST 16
#define RATIONS_NEAR 0.05f
#define RATIONS_BINS 256
#define RATIONS_BINS_ONE 8
#define RATIONS_COVERED 0.95
#define RATIONS_LINGER 0.1f
#define RATIONS_SPARE 1.5f
#define RATIONS_A_FRAME 2
#define RATIONS_MEGABYTE 1048576
#define RATIONS_SQUEEZED_LEAST 64

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct mesh_picture_slot;

	struct material_slot;

	struct solid_batch;

	struct ration_ask {

		gpu::format pixels = gpu::format::RGBA8_UNORM;
		int32_t width = 0;
		int32_t height = 0;
		int32_t levels = 0;
		int32_t least = 0;
		int32_t tight = 0;
		float across = RATIONS_WHOLE;
		int32_t had = -1;
		int64_t used = 0;
		int32_t given = 0;

	};

	struct ration_state {

		float spreads [ SOLIDS_COUNT ] = { };
		ration_ask sent;
		float asking = RATIONS_WHOLE;
		float blur = 0.0f;
		int32_t again = 0;
		int32_t refused = 0;
		int32_t squeezed = 0;
		bool measured = false;

	};

	struct ration_total {

		float blur = 0.0f;
		int64_t bytes = 0;
		int64_t whole = 0;

	};

	struct ration_eye {

		float place [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float pixels = 0.0f;
		bool flat = false;

	};

	int32_t rations_budget ( const mesh_drawer& drawer );

	void rations_squeeze ( mesh_drawer& drawer );

	float rations_level ( const ration_ask& of );

	int32_t rations_last ( const ration_ask& of );

	int32_t rations_first ( const ration_ask& of, float blur );

	int64_t rations_bytes ( const ration_ask& of, int32_t first );

	ration_total rations_share ( ration_ask* asks, int32_t count, int64_t budget );

	int32_t rations_next ( const ration_ask* asks, int32_t count, int64_t before );

	float rations_spread ( const float* places, const float* turns, int64_t stride, const uint32_t* indices, int32_t count );

	ration_eye rations_look ( const float* view_projection, const float* eye, float height );

	float rations_across ( const ration_eye& eye, const float* model, const float* low, const float* high, float spread );

	void rations_begin ( mesh_drawer& drawer );

	void rations_shape ( mesh_drawer& drawer );

	void rations_raise ( mesh_drawer& drawer, stock::name path, float across );

	void rations_view ( mesh_drawer& drawer, const ration_eye& eye, const double* origin, const solid_batch* standing, const mesh_item* items, int32_t count );

	float rations_item ( const mesh_drawer& drawer, const ration_eye& eye, const mesh_item& item );

	bool rations_plain ( const material_slot& look );

	void rations_end ( mesh_drawer& drawer );

	int32_t rations_wanted ( const mesh_drawer& drawer, const mesh_picture_slot& of );

	bool rations_settled ( mesh_drawer& drawer, const mesh_picture_slot& of );

}