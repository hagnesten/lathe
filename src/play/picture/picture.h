#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "fonts/file/face/face.h"
#include "code/live/screen/screen.h"
#include "play/session/session.h"

#define PICTURE_LEAST 16
#define PICTURE_MOST 8192

namespace play {

	struct picture_job {

		play_state* play = nullptr;
		code::live_screen screen;
		float width = 0.0f;
		float height = 0.0f;
		graphics::still_order* still = nullptr;

	};

	bool play_picture ( play_state& state, int32_t width, int32_t height, stock::list < uint8_t >& pixels, stock::text& why, graphics::still_order* still = nullptr, bool plain = false, bool bare = false );

	bool picture_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool picture_png ( const stock::list < uint8_t >& pixels, int32_t width, int32_t height, stock::list < uint8_t >& out );

}