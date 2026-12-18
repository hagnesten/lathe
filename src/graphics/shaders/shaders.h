#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "shade/program/program.h"

namespace graphics {

	bool shaders_compile ( const char* source, const char* entry, shade::result& into, stock::text& problem );

	gpu::shader shaders_make ( gpu::device on, const shade::result& compiled );

	bool shaders_layouts ( gpu::device on, const shade::reflection* const* stages, int32_t stage_count, gpu::bind_layout* layouts );

	int32_t shaders_binding ( const shade::reflection& seen, const char* name );

}