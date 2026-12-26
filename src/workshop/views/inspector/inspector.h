#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define INSPECTOR_NAME_WIDTH 136.0f
#define INSPECTOR_HEADER 28.0f
#define INSPECTOR_SECTION_GAP 1.0f
#define INSPECTOR_ROW_GAP 2.0f
#define INSPECTOR_BODY_PADDING 6.0f
#define INSPECTOR_TEXT 0
#define INSPECTOR_CHECK 1
#define INSPECTOR_NUMBERS 2
#define INSPECTOR_NAMED 3
#define INSPECTOR_GRADIENT 4
#define INSPECTOR_CURVE 5
#define INSPECTOR_LAYERS 6
#define INSPECTOR_LAYERS_FIXED 2
#define INSPECTOR_MASK 7
#define INSPECTOR_MIXED "\xe2\x80\x94"
#define INSPECTOR_LINE 4
#define INSPECTOR_LINE_MOST 8
#define INSPECTOR_NUMBER_WIDTH 16.0f
#define INSPECTOR_PARTS_MOST 16
#define INSPECTOR_KEYED_MOST 16
#define INSPECTOR_SLOTS_MOST 8
#define INSPECTOR_STEP 0.01
#define INSPECTOR_RANGE_STEPS 200.0
#define INSPECTOR_BRIEF 1000.0
#define INSPECTOR_LONG 6
#define INSPECTOR_SHORT_LEAST 0.001
#define INSPECTOR_SHORT_MOST 1.0e9
#define INSPECTOR_SHORT_STEPS 1.0e6
#define INSPECTOR_UNIT_SHORT 3
#define INSPECTOR_UNIT_WIDTH 24.0f
#define INSPECTOR_UNIT_LETTER 8.0f

namespace workshop {

	struct inspector_keying {

		bool shown = false;
		uint32_t target = CLIPS_SELF;
		animation::clip_data data;

	};

	struct inspector_value {

		stock::text key;
		stock::text shown;
		stock::text typed;
		stock::list < stock::text > parts;
		int32_t style = INSPECTOR_TEXT;
		bool whole = false;
		bool mixed [ INSPECTOR_PARTS_MOST ] = { };
		float unit_width = INSPECTOR_UNIT_WIDTH;

	};

	void views_inspector ( shell& made );

	void views_inspector_head ( shell& made, const world::world& in, world::entity one, stock::text& pending );

	void views_inspector_pattern ( shell& made, stock::text& pending );

	bool views_inspector_revert ( shell& made, const char* path, stock::text& pending );

	void views_inspector_section ( shell& made, const world::world& in, world::entity one, int32_t type, inspector_keying& keying, stock::text& pending );

	void views_inspector_section_head ( shell& made, const world::world& in, int32_t type, bool open, stock::text& pending );

	bool views_inspector_over ( const gui::context& ui, int32_t first );

	bool views_inspector_section_tools ( shell& made, const world::world& in, int32_t type, stock::text& pending );

	bool views_inspector_own_rows ( shell& made, const world::world& in, world::entity one, int32_t type, const world::field_record& field, inspector_keying& keying, stock::text& pending );

	void views_inspector_field ( shell& made, const world::world& in, world::entity one, int32_t type, const world::field_record& field, const uint8_t* cell, inspector_keying& keying, stock::text& pending );

	bool views_inspector_live ( const shell& made, const world::world& in, int32_t type );

	void views_inspector_read ( const shell& made, const world::world& in, int32_t type, const world::field_record& field, const uint8_t* cell, inspector_value& out );

	void views_inspector_played ( shell& made, const world::world& in, const world::field_record& field, const uint8_t* cell, const inspector_value& value );

	void views_inspector_edit ( shell& made, const world::world& in, const world::field_record& field, const uint8_t* cell, inspector_value& value, stock::text& pending );

	void views_inspector_ramp ( shell& made, const char* key, const uint8_t* at, bool stops, stock::text& pending );

	void views_inspector_curve ( shell& made, const char* key, const uint8_t* at, bool points, stock::text& pending );

	void views_inspector_choice ( shell& made, const world::field_record& field, const inspector_value& value, stock::text& pending );

	void views_inspector_words ( shell& made, const world::world& in, const world::field_record& field, inspector_value& value, stock::text& pending );

	void views_inspector_adding ( shell& made, const world::world& in, stock::text& pending );

	stock::text views_field_label ( const world::field_record& field );

	bool views_field_slotted ( const world::field_record& field );

	bool views_following_slot ( const uint8_t* cell, int32_t at );

	stock::text views_field_reverted ( const stock::text& key );

	bool views_field_wanted ( const world::type_record& record, const world::field_record& field, const uint8_t* cell );

	void views_inspector_keying ( const shell& made, const world::world& in, world::entity one, inspector_keying& out );

	bool views_inspector_keyed ( const shell& made, const world::world& in, world::entity one, inspector_keying& keying, const stock::list < stock::text >& parts );

	void views_inspector_key_tool ( shell& made, const char* field, bool keyed, stock::text& pending );

	void views_inspector_key ( shell& made, const world::world& in, world::entity one, inspector_keying& keying, const char* field, bool keyable, stock::text& pending );

	int32_t views_field_style ( const world::world& in, const world::field_record& field, const stock::text& shown, stock::list < stock::text >& parts, bool& whole );

	stock::text views_inspector_layers_shown ( const play::meeting_rules& layers, const world::field_record& field, const stock::text& shown );

	void views_inspector_layers ( shell& made, const char* key, const world::field_record& field, const stock::text& shown, stock::text& pending );

	stock::text views_inspector_short ( const stock::text& exact, double value );

	float views_inspector_unit_width ( const world::type_record& record );

	bool views_inspector_stacks ( const inspector_value& value );

	void views_inspector_numbers ( shell& made, const world::field_record& field, const inspector_value& value, stock::text& pending );

	bool views_inspector_shared ( const shell& made, const world::world& in, int32_t type );

	bool views_inspector_mixed ( const shell& made, const world::world& in, int32_t type, const world::field_record& field, const stock::text& shown, bool* mixed );

	stock::text views_inspector_brief ( const stock::list < stock::text >& parts );

	stock::text views_inspector_picking ( const shell& made, const char* key );

	void views_inspector_picker ( shell& made, const char* key, const stock::list < stock::text >& parts, stock::text& pending );

	void views_inspector_apply ( shell& made, const stock::text& line, int32_t done, stock::text& pending );

	void views_inspector_toggle_picker ( shell& made, const stock::text& picking );

	stock::text views_inspector_type ( const world::world& in, const stock::text& wanted );

	stock::text views_field_plain ( const world::world& in, const world::field_record& field, const stock::text& shown );

	stock::text views_field_links ( const stock::text& shown );

	stock::text views_field_typed ( const world::field_record& field, const stock::text& typed );

	stock::text views_field_line ( const shell& made, const char* key, const stock::text& values );

	stock::text views_field_text ( const world::world& in, const world::field_record& field, const uint8_t* at );

	stock::text views_field_buffer ( const world::world& in, const world::field_record& field, const uint8_t* at );

}