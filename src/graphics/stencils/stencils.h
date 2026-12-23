#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"

#define STENCIL_NONE -1
#define STENCIL_IDLE 120
#define STENCILS_MOST 256
#define STENCIL_KNOBS 4
#define STENCIL_PLAIN \
	"float stencil_share ( float2 at, float4 cut ) {\n" \
	"\treturn 1.0;\n" \
	"}\n" \
	"\n"
#define STENCIL_CUT \
	"[pass] texture2d stencil_picture;\n" \
	"\n" \
	"float stencil_share ( float2 at, float4 cut ) {\n" \
	"\tfloat share = load ( stencil_picture, int2 ( at * abs ( cut.x ) + cut.zw ), 0 ).a;\n" \
	"\tif ( cut.y > 0.0 )\n" \
	"\t\tshare = share >= cut.y ? 1.0 : 0.0;\n" \
	"\treturn cut.x < 0.0 ? 1.0 - share : share;\n" \
	"}\n" \
	"\n"

namespace graphics {

	struct stencil_cut {

		gpu::texture picture;
		float knobs [ STENCIL_KNOBS ] = { };

	};

	struct stencil_set {

		gpu::texture picture;
		gpu::bind_set set;

	};

	struct stencil_gate {

		gpu::pipeline_desc plain;
		const char* source = nullptr;
		const char* vertex_name = nullptr;
		const char* pixel_name = nullptr;
		bool tried = false;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		int32_t binding = 0;
		stock::list < stencil_set > sets;

	};

	struct stencil_page {

		gpu::texture picture;
		int32_t width = 0;
		int32_t height = 0;
		int64_t used = 0;
		bool taken = false;

	};

	void stencils_note ( stencil_gate& gate, const gpu::pipeline_desc& plain, const char* source, const char* vertex_name, const char* pixel_name );

	bool stencils_ready ( stencil_gate& gate, gpu::device on, stock::text& problem );

	void stencils_end ( stencil_gate& gate, gpu::device on );

	bool stencils_use ( stencil_gate& gate, gpu::device on, gpu::commands list, const stencil_cut& cut, stock::text& problem );

	void stencils_forget ( stencil_gate& gate, gpu::device on, gpu::texture picture );

	int32_t stencils_page ( stock::list < stencil_page >& pages, gpu::device on, gpu::format pixels, int32_t width, int32_t height, int64_t frame );

}