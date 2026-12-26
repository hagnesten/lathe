#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/game/stage/stage.h"
#include "play/screening/screening.h"
#include "play/hearing/hearing.h"
#include "sdk/lathe/lathe.h"
#include "workshop/actions/actions.h"

#define LOOKING_FACES 8192u
#define LOOKING_CHANNELS 4
#define LOOKING_ZOOM_LEAST 0.02f
#define LOOKING_ZOOM_MOST 64.0f
#define LOOKING_SCREEN ".file viewer"
#define LOOKING_SCREEN_BESIDE ".file viewer beside"
#define LOOKING_LATE 0.25
#define LOOKING_SAMPLE "The quick brown fox jumps over the lazy dog 0123456789"
#define LOOKING_SAMPLE_COLORED "\U0001F600 \U0001F60E \U0001F525 \U0001F680 \U0001F355 \u2764\uFE0F \U0001F44D\U0001F3FD \U0001F1F8\U0001F1EA \U0001F469\u200D\U0001F680"

namespace workshop {

	struct looking_beside {

		stock::text path;
		stock::text full;
		stock::text problem;
		int64_t stamp = -1;
		int64_t size = -1;
		int32_t width = 0;
		int32_t height = 0;
		bool film = false;
		double length = 0.0;

	};

	struct looking_sheet {

		stock::text path;
		stock::text full;
		stock::text problem;
		stock::text unheard;
		stock::text sample = stock::text ( LOOKING_SAMPLE );
		gui::stage_font font;
		uint32_t faces = 0;
		int64_t stamp = -1;
		int64_t size = -1;
		int32_t width = 0;
		int32_t height = 0;
		int32_t channel = 0;
		float zoom = 0.0f;
		float moved [ 2 ] = { 0.0f, 0.0f };
		float grab [ 2 ] = { 0.0f, 0.0f };
		bool letters = false;
		bool grabbed = false;
		bool film = false;
		bool dragged = false;
		bool seen = false;
		lathe::film reel;
		looking_beside beside;
		bool slider = false;
		bool split_held = false;
		float split = 0.5f;

	};

	struct looking_cinema {

		play::screening_state films;
		play::hearing_state hearing;
		stock::text full;
		int64_t stamp = -1;
		stock::text beside;
		int64_t beside_stamp = -1;
		int64_t ticked = 0;

	};

	void looking_register ( action_registry& registry );

	bool looking_takes ( const stock::text& path );

	void looking_clear ( looking_sheet& sheet );

	void looking_look ( looking_sheet& sheet, const project* game );

	void looking_look_beside ( looking_beside& beside, const project* game );

	stock::text looking_facts ( const looking_sheet& sheet );

	stock::text looking_facts_beside ( const looking_beside& beside );

	void looking_dark ( looking_cinema& cinema );

	void looking_follow ( looking_sheet& sheet, looking_cinema& cinema, const stock::text& root, bool aloud, bool game );

	bool looking_watch ( action_context& at, const action_values& given, action_result& out );

	bool looking_compare ( action_context& at, const action_values& given, action_result& out );

	stock::text looking_place ( const action_context& at, const action_values& given );

	bool looking_there ( const action_context& at, const stock::text& path, action_result& out );

	void looking_order ( looking_sheet& sheet );

	bool looking_show ( action_context& at, const action_values& given, action_result& out );

}