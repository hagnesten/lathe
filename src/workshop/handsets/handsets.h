#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "os/window/window_events/window_events.h"
#include "workshop/actions/actions.h"

#define HANDSETS 8
#define HANDSETS_NONE 0
#define HANDSETS_TIERS 4
#define HANDSETS_TIER_OWN 3
#define HANDSETS_FINGER 0xFFFFFFFEu
#define HANDSETS_MARGIN 8.0f
#define HANDSETS_BODY 0.035f
#define HANDSETS_ROUND 0.07f
#define HANDSETS_HOLE_WIDE 0.24f
#define HANDSETS_HOLE_DEEP 0.42f

namespace workshop {

	struct handset {

		const char* name = "";
		const char* title = "";
		int32_t width = 0;
		int32_t height = 0;
		float density = 1.0f;
		float insets [ 4 ] = { };
		bool touch = false;
		bool hole = false;
		int32_t tier = HANDSETS_TIER_OWN;

	};

	struct handset_state {

		int32_t device = HANDSETS_NONE;
		int32_t tier = HANDSETS_TIER_OWN;
		bool touch = false;
		bool pressing = false;

	};

	extern const handset handsets_known [ HANDSETS ];

	void handsets_register ( action_registry& registry );

	bool handsets_use ( action_context& at, const action_values& given, action_result& out );

	const handset& handsets_of ( const handset_state& of );

	const char* handsets_name ( int32_t index );

	const char* handsets_tier_name ( int32_t index );

	const char* handsets_tier_title ( int32_t index );

	int32_t handsets_quality ( const handset_state& of );

	void handsets_fit ( const handset& one, float x, float y, float width, float height, float* out );

	void handsets_body ( const handset& one, graphics::canvas& paint, const float* fit );

	void handsets_hole ( const handset& one, graphics::canvas& paint, const float* fit );

	bool handsets_finger ( handset_state& of, os::event& got );

}