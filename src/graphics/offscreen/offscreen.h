#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "graphics/canvas/canvas.h"

#define OFFSCREEN_SETTLED 0
#define OFFSCREEN_ROUNDS 2
#define OFFSCREEN_TRACED 32

namespace graphics {

	typedef bool ( *offscreen_fill ) ( canvas& paint, gpu::commands list, void* given );

	typedef bool ( *offscreen_next ) ( const stock::list < uint8_t >& pixels, void* given );

	bool offscreen_draw ( gpu::device on, int32_t width, int32_t height, const float* clear, offscreen_fill fill, void* given, stock::list < uint8_t >& pixels, stock::text& why, int32_t frames = 1, int32_t last = 1, offscreen_next next = nullptr );

	int32_t offscreen_frames ( const canvas& paint );

}