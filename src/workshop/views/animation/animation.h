#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "animation/clips/clips.h"
#include "workshop/shell/shell.h"

#define ANIMATION_NAMES 188.0f
#define ANIMATION_RULER 24.0f
#define ANIMATION_ROW 22.0f
#define ANIMATION_KEY 9.0f
#define ANIMATION_PICK 6.0f
#define ANIMATION_INDENT 14.0f
#define ANIMATION_CURVE_SHARE 0.45f
#define ANIMATION_LABEL_GAP 48.0f
#define ANIMATION_DIGIT 8.0f
#define ANIMATION_STEP_MOST 0.1
#define ANIMATION_HANDLE 4.0f
#define ANIMATION_ROW_TARGET 0
#define ANIMATION_ROW_TRACK 1
#define ANIMATION_ROW_EVENTS 2

namespace workshop {

	struct sheet_row {

		int32_t kind = ANIMATION_ROW_TARGET;
		uint32_t target = CLIPS_SELF;
		int32_t track = -1;
		stock::text label;

	};

	struct sheet_box {

		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		float time_left = 0.0f;
		float time_right = 0.0f;
		float rows_top = 0.0f;
		float rows_bottom = 0.0f;
		float curve_top = 0.0f;
		float curve_bottom = 0.0f;
		float scale = 1.0f;
		float offset = 0.0f;

	};

	void views_animation ( shell& made );

	bool views_animation_load ( const shell& made, world::entity& clip, world::entity& animator, animation::clip_data& data );

	world::entity views_animation_owner ( const shell& made );

	void views_animation_rows ( const animation::clip_data& data, stock::list < sheet_row >& out );

	stock::text views_animation_label ( const animation::clip_data& data, uint32_t target );

	stock::text views_animation_channel ( const animation::clip_data& data, uint32_t channel );

	sheet_box views_animation_box ( const shell& made, float x, float y, float width, float height, const animation::clip_data& data );

	float views_animation_x ( const sheet_box& box, float time );

	bool views_animation_inside ( const sheet_box& box, float x );

	float views_animation_beside ( float x, float right, int32_t digits );

	float views_animation_time ( const sheet_box& box, const animation::clip_data& data, float px );

	void views_animation_times ( const animation::clip_data& data, const sheet_row& row, stock::list < float >& out );

	bool views_animation_picked ( const shell& made, const animation::clip_data& data, const sheet_row& row, float time );

	void views_animation_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_animation_ruler ( const shell& made, const animation::clip_data& data, const sheet_box& box, graphics::canvas& paint );

	void views_animation_key ( graphics::canvas& paint, float x, float y, uint32_t curve, const float* color );

	void views_animation_curve ( const shell& made, const animation::clip_data& data, const sheet_box& box, graphics::canvas& paint );

	bool views_animation_range ( const animation::clip_track& track, float& low, float& high );

	float views_animation_value_y ( const sheet_box& box, float low, float high, float value );

	void views_animation_bar ( shell& made, world::entity clip, world::entity animator, const animation::clip_data& data, bool loaded );

	void views_animation_preview ( shell& made );

	void views_animation_input ( shell& made, float x, float y, float width, float height );

	bool views_animation_hit ( const shell& made, const animation::clip_data& data, const sheet_box& box, const stock::list < sheet_row >& rows, float px, float py, int32_t& row, float& time );

	stock::text views_animation_filter ( const shell& made, world::entity animator, const animation::clip_data& data, const sheet_row& row );

	void views_animation_pick ( shell& made, const animation::clip_data& data, const sheet_row& row, float time, bool adding );

	void views_animation_curves_set ( shell& made, world::entity clip, world::entity animator, const animation::clip_data& data, uint32_t curve );

	void views_animation_delete ( shell& made, world::entity clip, world::entity animator, const animation::clip_data& data );

	bool views_animation_handle_hit ( const shell& made, const animation::clip_data& data, const sheet_box& box, float px, float py, int32_t& key, int32_t& handle );

}