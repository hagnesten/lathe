#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gui/nodes/nodes.h"
#include "fonts/text/layout/layout.h"

#define FIELD_DRAG 3.0f

namespace gui {

	enum class field_end : uint8_t {

		NONE,
		CANCELED,
		LEFT,
		ENTERED

	};

	field_end text_field ( context& ui, const char* key, const char* shown, stock::text& out, int32_t index = 0 );

	bool field_kept ( field_end how );

	void field_hint ( context& ui, int32_t at, const char* words );

	void field_edit ( context& ui );

	void field_fresh ( context& ui, uint64_t id );

	void field_point ( context& ui, const node& before );

	void field_follow ( context& ui, const node& before );

	float field_lead ( const node& one );

	void field_layout ( const context& ui, const node& one, const stock::text& words, fonts::text_layout& out );

	int32_t field_place ( const context& ui, const node& one, const stock::text& words, float x );

	void field_middle ( context& ui );

	void field_share ( context& ui );

	bool field_has_selection ( const context& ui );

	stock::text field_selected ( const context& ui );

	void field_cut ( context& ui );

	stock::text field_one_line ( const stock::text& words );

	int32_t field_step_back ( const stock::text& words, int32_t at );

	int32_t field_step_on ( const stock::text& words, int32_t at );

	int32_t field_word_back ( const stock::text& words, int32_t at );

	int32_t field_word_on ( const stock::text& words, int32_t at );

}