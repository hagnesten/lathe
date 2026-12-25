#pragma once

#include "graphics/instances/instances.h"
#include "graphics/sampling/sampling.h"
#include "graphics/solids/solids.h"
#include "gpu/frames/frames.h"
#include "gpu/pipelines/pipelines.h"
#include "stock/containers/list/list.h"

#define RIBBONS_CORNERS 6

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct ribbon_point {

		float place [ 3 ] = { };
		float normal [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float uv [ 2 ] = { };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		uint16_t tint [ 4 ] = { SOLIDS_TINT_WHOLE, SOLIDS_TINT_WHOLE, SOLIDS_TINT_WHOLE, SOLIDS_TINT_WHOLE };

	};

	static_assert ( sizeof ( ribbon_point ) == SOLIDS_POINT_BYTES, "trails are drawn by copies of the mesh pipelines" );

	struct ribbon_drawer {

		gpu::shader vertex;
		gpu::shader pixel;
		sampled_pipeline blended;
		sampled_pipeline mixed;
		sampled_pipeline added;
		const stock::list < ribbon_point >* points = nullptr;

	};

	extern const char* const ribbons_source;

	bool ribbons_begin ( mesh_drawer& drawer );

	bool ribbons_ready ( mesh_drawer& drawer );

	bool ribbons_take ( mesh_drawer& drawer );

	void ribbons_end ( mesh_drawer& drawer );

	void ribbons_across ( stock::list < ribbon_point >& into, const ribbon_point ( &from ) [ 2 ], const ribbon_point ( &to ) [ 2 ] );

	bool ribbons_draw ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps, const mesh_item& item );

}