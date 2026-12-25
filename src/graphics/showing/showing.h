#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/resources/resources.h"
#include "gpu/device/device.h"
#include "graphics/canvas/canvas.h"
#include "graphics/vision/vision.h"

namespace graphics {

	void showing_filter ( canvas& paint, const vision_filter& filter, float x, float y, float width, float height );

	bool showing_draw ( canvas& paint, gpu::commands list, gpu::texture into, const float* clear, const char* name );

}