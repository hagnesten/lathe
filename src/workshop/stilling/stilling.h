#pragma once

#include "graphics/canvas/canvas.h"
#include "graphics/stills/developing/developing.h"
#include "play/session/session.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"

#define STILLING_COUNTS 4
#define STILLING_WIDTHS 4

namespace workshop {

	struct still_session {

		graphics::still_order order;
		bool on = false;
		int32_t width = 0;
		int32_t height = 0;
		int64_t began = 0;
		int64_t tick = 0;

	};

	void stilling_register ( action_registry& registry );

	bool stilling_start ( action_context& at, const action_values& given, action_result& out );

	bool stilling_stop ( action_context& at, const action_values& given, action_result& out );

	bool stilling_save ( action_context& at, const action_values& given, action_result& out );

	int32_t stilling_count ( int32_t index );

	int32_t stilling_width ( int32_t index );

	void stilling_rest ( still_session& of );

	void stilling_keep ( still_session& of, const play::play_state& play );

	void stilling_drop ( still_session& of, gpu::device on );

	bool stilling_wear ( still_session& of, graphics::canvas& paint, float width, float height );

	double stilling_left ( const still_session& of, int64_t now );

	void stilling_tell ( const still_session& of, int64_t now, stock::writer& out );

}