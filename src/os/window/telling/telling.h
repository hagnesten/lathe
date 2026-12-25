#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"

#define TELLING_NONE -1
#define TELLING_ACTS_MOST 64
#define TELLING_PARENT 0
#define TELLING_NEXT 1
#define TELLING_BEFORE 2
#define TELLING_FIRST 3
#define TELLING_LAST 4

namespace os {

	enum class told_kind : int32_t {

		GROUP,
		WORDS,
		BUTTON,
		CHECK,
		SLIDER,
		FIELD,
		PICTURE,
		PROGRESS

	};

	struct told {

		uint64_t id = 0;
		int32_t parent = TELLING_NONE;
		told_kind kind = told_kind::GROUP;
		stock::text name;
		stock::text value;
		float amount = 0.0f;
		bool on = false;
		bool focused = false;
		bool focusable = false;
		bool disabled = false;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	enum class told_act_kind : int32_t {

		PRESS,
		FOCUS,
		SLIDE,
		WRITE

	};

	struct told_act {

		told_act_kind kind = told_act_kind::PRESS;
		uint64_t id = 0;
		float amount = 0.0f;
		stock::text words;

	};

	struct telling_desk {

		stock::spin guard;
		stock::atomic < int32_t > holds;
		stock::atomic < int32_t > asked;
		void* window = nullptr;
		void* root = nullptr;
		stock::list < told > tree;
		stock::list < told_act > acts;
		uint64_t focus = 0;

	};

	telling_desk* telling_open ( void* window );

	void telling_close ( telling_desk*& desk );

	void telling_hold ( telling_desk* desk );

	void telling_drop ( telling_desk* desk );

	bool telling_wanted ( const telling_desk* desk );

	void telling_set ( telling_desk* desk, const stock::list < told >& tree );

	bool telling_find ( telling_desk* desk, uint64_t id, told& out, int32_t& at );

	bool telling_step ( telling_desk* desk, uint64_t from, int32_t way, uint64_t& out );

	uint64_t telling_hit ( telling_desk* desk, float x, float y );

	bool telling_ask ( telling_desk* desk, const told_act& act );

	bool telling_take ( telling_desk* desk, told_act& out );

}