#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gui/game/stage/stage.h"

#define NARRATING_NONE -1
#define NARRATING_ROLES 9

namespace gui {

	enum class narrated_role : int32_t {

		GROUP,
		WORDS,
		BUTTON,
		CHECK,
		SLIDER,
		FIELD,
		PICTURE,
		PROGRESS,
		CONTROL

	};

	struct narrated {

		uint64_t id = 0;
		int32_t parent = NARRATING_NONE;
		narrated_role role = narrated_role::GROUP;
		stock::text name;
		stock::text value;
		float amount = 0.0f;
		bool on = false;
		bool focused = false;
		bool disabled = false;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	bool narrating_role ( lathe::ui_kind kind, narrated_role& out );

	void narrating_tree ( const stage& on, stock::list < narrated >& out );

	void narrating_fill ( const stage& on, const stage_trace& from, narrated& out );

	int32_t narrating_focus ( const stock::list < narrated >& tree );

	stock::text narrating_line ( const narrated& one );

}