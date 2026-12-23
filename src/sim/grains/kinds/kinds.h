#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"

#define KINDS_MOST 254
#define KINDS_COLORS_MOST 8
#define KINDS_AIR 0
#define KINDS_AIR_WEIGHT 1.2f

namespace sim {

	enum class kind_form : uint8_t {

		SOLID,
		POWDER,
		LIQUID,
		GAS

	};

	struct grain_kind {

		stock::text name;
		kind_form form = kind_form::SOLID;
		float weight = 1000.0f;
		float flow = 4.0f;
		float slip = 1.0f;
		float life_least = 0.0f;
		float life_most = 0.0f;
		stock::text becomes;
		stock::list < uint32_t > colors;

	};

	struct grain_meeting {

		stock::text one;
		stock::text other;
		stock::text one_becomes;
		stock::text other_becomes;
		float time = 0.0f;

	};

	struct grain_kit {

		stock::list < grain_kind > kinds;
		stock::list < grain_meeting > meetings;

	};

	extern const char* const kinds_starter;

	const char* kinds_form_name ( kind_form form );

	int32_t kinds_find ( const grain_kit& kit, const stock::text& name );

	bool kinds_parse ( const char* letters, int32_t size, grain_kit& out, stock::text& why );

	bool kinds_line ( const stock::lines_document& read, int32_t line, grain_kit& out );

	bool kinds_check ( const grain_kit& kit, stock::text& why );

}