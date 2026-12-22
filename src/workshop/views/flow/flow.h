#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define FLOW_BOX 140.0f
#define FLOW_BOX_HEIGHT 72.0f
#define FLOW_GAP 72.0f
#define FLOW_LANE 24.0f
#define FLOW_WIRE_PARTS 24
#define FLOW_BETWEEN 16.0f
#define FLOW_LINE 18.0f
#define FLOW_METER 4.0f
#define FLOW_LOG_ROWS 200
#define FLOW_LOG_TIME 56.0f
#define FLOW_LOG_WORD 76.0f
#define FLOW_LOG_BUS 72.0f

namespace workshop {

	struct flow_spot {

		int32_t depth = 0;
		float row = 0.0f;

	};

	struct flow_wire {

		float x0 = 0.0f;
		float y0 = 0.0f;
		float x1 = 0.0f;
		float y1 = 0.0f;
		bool back = false;

	};

	stock::text views_flow_effects ( const sound::desk_bus& bus );

	void views_flow_wire_at ( const flow_wire& wire, float along, float& x, float& y );

	void views_flow_wire_draw ( graphics::canvas& paint, const flow_wire& wire, float width, const float* color );

	void views_flow ( shell& made );

	flow_wire views_flow_wire ( const flow_spot* spots, int32_t deepest, int32_t from, int32_t to, bool send, float x, float y );

	int32_t views_flow_lay ( const sound::desk& in, flow_spot* spots, int32_t& deepest );

	int32_t views_flow_parent ( const sound::desk& in, int32_t bus );

	float views_flow_branch ( const sound::desk& in, int32_t bus, int32_t depth, flow_spot* spots, int32_t& rows, int32_t& deepest );

	void views_flow_place ( const flow_spot& spot, int32_t deepest, float x, float y, float& left, float& top );

	int32_t views_flow_at ( const shell& made, float x, float y, float px, float py );

	void views_flow_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_flow_draw_box ( const shell& made, graphics::canvas& paint, int32_t bus, float left, float top );

	void views_flow_log ( shell& made );

	void views_flow_log_row ( shell& made, const play::log_entry& one, float time, int32_t index );

}