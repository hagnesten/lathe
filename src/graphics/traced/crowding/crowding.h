#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "gpu/drawing/drawing.h"
#include "graphics/lamps/lamps.h"
#include "graphics/traced/lamping/lamping.h"

#define CROWDING_HEAD 6
#define CROWDING_ROWS 6
#define CROWDING_MARK 8
#define CROWDING_COARSER 2

namespace graphics {

	struct mesh_lamp;

	struct mesh_light;

	extern const char* const crowding_source;

	struct crowding_choice {

		stock::list < int32_t > at;
		stock::list < mesh_lamp > lamps;
		lamp_grid grid;
		float reach = 0.0f;

	};

	bool crowding_begin ( lamping_drawer& drawer, gpu::device on, bool own );

	void crowding_choose ( const mesh_light& light, const float* view_projection, const float* eye, const lamping_choice& alone, crowding_choice& choice );

	void crowding_mark ( mesh_light& light, const lamping_choice& alone, const crowding_choice& choice );

	void crowding_write ( const crowding_choice& choice, const float* view_projection, float* out );

	bool crowding_draw ( lamping_drawer& drawer, const around_state& around, gpu::commands list, const meeting_view& view, const crowding_choice& choice, const meeting_picture& into );

}