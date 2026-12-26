#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/instances/instances.h"
#include "graphics/traced/around/around.h"
#include "graphics/traced/meeting/meeting.h"

#define LAMPING_MOST 3
#define LAMPING_ROWS 4
#define LAMPING_BYTES ( LAMPING_MOST * LAMPING_ROWS * 16 )
#define LAMPING_ITEMS 7
#define LAMPING_EVERY_WAY -2.0f
#define LAMPING_LACKS 4
#define LAMPING_SLOTS 16.0f

namespace graphics {

	struct mesh_lamp;

	struct mesh_light;

	extern const char* const lamping_one_source;

	extern const char* const lamping_source;

	struct lamping_drawer {

		gpu::device on;
		gpu::shader trace;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		instance_memory memory;
		int32_t bindings [ LAMPING_ITEMS ] = { };
		stock::text problem;

	};

	struct lamping_choice {

		int32_t at [ LAMPING_MOST ] = { -1, -1, -1 };
		uint64_t keys [ LAMPING_MOST ] = { };
		bool held [ LAMPING_MOST ] = { };
		uint32_t fresh = 0;
		uint32_t casters = 0;
		float reach = 0.0f;
		int32_t count = 0;

	};

	bool lamping_program ( lamping_drawer& drawer, gpu::device on, bool own, const char* source, const char* entry, const char* name );

	bool lamping_begin ( lamping_drawer& drawer, gpu::device on, bool own );

	void lamping_end ( lamping_drawer& drawer );

	bool lamping_make ( lamping_drawer& drawer, int32_t width, int32_t height, meeting_picture& out );

	bool lamping_seen ( const float* view_projection, const mesh_lamp& lamp );

	float lamping_away ( const mesh_lamp& lamp, const float* eye );

	void lamping_choose ( const mesh_light& light, const float* view_projection, const float* eye, lamping_choice& choice );

	void lamping_write ( const mesh_lamp& lamp, float* out );

	bool lamping_run ( lamping_drawer& drawer, const around_state& around, gpu::commands list, const meeting_view& view, int64_t offset, int64_t bytes, const meeting_picture& into );

	bool lamping_draw ( lamping_drawer& drawer, const around_state& around, gpu::commands list, const meeting_view& view, const lamping_choice& choice, const meeting_picture& into );

}