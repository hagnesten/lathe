#include "gui/game/controls/controls.h"
#include "gui/widgets/button/button.h"
#include "stock/strings/writer/writer.h"

void gui::controls_begin ( stage& on ) {

	on.catching = false;

	if ( !on.desk )
		return;

	if ( input::remapping_busy ( *on.desk ) ) {

		on.keys = keyboard_state ( );
		on.steer = stage_steer ( );
		on.pointer.inside = false;

	} else if ( input::remapping_asks ( *on.desk ) && ( on.keys.escape || on.steer.back ) ) {

		input::remapping_cancel ( *on.desk );
		on.keys.escape = false;
		on.steer.back = false;

	}

}

void gui::controls_end ( stage& on ) {

	if ( on.desk && !on.catching )
		input::remapping_cancel ( *on.desk );

}

void gui::controls_reset ( stage& on, const char* action ) {

	if ( !on.desk )
		return;

	int32_t found = action ? input::actions_find ( *on.desk->map, action ) : ACTIONS_NONE;

	if ( !action || found != ACTIONS_NONE )
		input::remapping_reset ( *on.desk, found );

}

int32_t gui::controls_make ( stage& on, const lathe::ui_item& item, const char* action, bool& clicked, lathe::ui_result& out ) {

	bool pad = item.value != 0.0f;
	input::remap_slot slot = controls_slot ( on, action, pad, item.index );

	clicked = button ( on.ui, stock::writer ( ).add ( action ).add ( pad ? "/pad" : "/keys" ).get ( ), item.index );
	on.ui.nodes.back ( ).words = controls_shown ( on, slot, item.words );
	on.ui.nodes.back ( ).want_width = stage_length ( on, CONTROLS_WIDTH );

	bool here = slot.action != ACTIONS_NONE && controls_here ( slot, on.desk->waiting );

	on.catching = on.catching || here;
	on.ui.nodes.back ( ).selected = here;
	out.value = here ? 1.0f : 0.0f;

	return on.ui.nodes.count ( ) - 1;

}

input::remap_slot gui::controls_slot ( const stage& on, const char* action, bool pad, int32_t index ) {

	stock::list < input::remap_slot > slots;
	int32_t found = on.desk ? input::actions_find ( *on.desk->map, action ) : ACTIONS_NONE;

	if ( found != ACTIONS_NONE )
		input::remapping_slots ( on.desk->map->actions [ found ], found, pad, slots );

	return index >= 0 && index < slots.count ( ) ? slots [ index ] : input::remap_slot ( );

}

void gui::controls_click ( stage& on, const lathe::ui_item& item, const char* action ) {

	input::remap_slot slot = controls_slot ( on, action, item.value != 0.0f, item.index );

	if ( slot.action == ACTIONS_NONE )
		return;

	if ( input::remapping_asks ( *on.desk ) && controls_here ( slot, on.desk->waiting ) )
		input::remapping_swap ( *on.desk );
	else
		input::remapping_wait ( *on.desk, slot );

	on.catching = true;

}

bool gui::controls_here ( const input::remap_slot& a, const input::remap_slot& b ) {

	return a.action == b.action && a.bound == b.bound && a.part == b.part && a.pad == b.pad;

}

stock::text gui::controls_shown ( stage& on, const input::remap_slot& slot, const char* asked ) {

	input::binding held;

	if ( slot.action == ACTIONS_NONE )
		return stock::text ( "-" );

	if ( controls_here ( slot, on.desk->waiting ) ) {

		if ( input::remapping_asks ( *on.desk ) )
			return stock::text ( asked ? asked : controls_say ( on, "controls.swap_with", "Swap with {0}?", controls_name ( on, on.desk->taken.action ).get ( ) ) );

		return stock::text ( slot.pad ? controls_say ( on, "controls.press_button", "Press a button" ) : controls_say ( on, "controls.press_key", "Press a key" ) );

	}

	return input::remapping_at ( *on.desk->map, slot, held ) ? input::remapping_words ( held, on.desk->family ) : stock::text ( controls_say ( on, "controls.unset", "Not set" ) );

}

stock::text gui::controls_name ( stage& on, int32_t action ) {

	const char* name = on.desk->map->actions [ action ].name.get ( );

	return stock::text ( controls_say ( on, stock::writer ( ).add ( "controls." ).add ( name ).get ( ), input::remapping_plain ( name ).get ( ) ) );

}

const char* gui::controls_say ( stage& on, const char* key, const char* plain, const char* first, const char* second ) {

	const language_table* from = nullptr;
	const lathe::ui_argument given [ 2 ] = { first, second };

	if ( strings_lookup ( on.languages, key, from ) )
		return stage_say ( on, key, given, 2, false, 0 );

	stock::writer out;

	strings_fill ( stock::text ( plain ), "en", given, 2, out );
	on.said.push ( out.take ( ) );

	return on.said.back ( ).get ( );

}

bool gui::controls_list ( stage& on, const lathe::ui_item& item ) {

	lathe::ui_item made;
	lathe::ui_result got;

	if ( !on.desk )
		return false;

	made.kind = lathe::ui_kind::COLUMN;
	made.key = item.key;
	made.index = item.index;
	stage_add ( on, made, got );
	made = lathe::ui_item ( );
	made.kind = lathe::ui_kind::ROW;
	made.key = "heads";
	stage_add ( on, made, got );
	controls_label ( on, "", "action", CONTROLS_NAME_WIDTH );
	controls_label ( on, controls_say ( on, "controls.keyboard", "Keys and mouse" ), "keyboard", CONTROLS_WIDTH );
	controls_label ( on, controls_say ( on, "controls.controller", "Controller" ), "controller", CONTROLS_WIDTH );

	if ( controls_ways ( on ) )
		controls_label ( on, controls_say ( on, "controls.way", "Works by" ), "way", CONTROLS_WAY_WIDTH );

	stage_close ( on );

	for ( int32_t a = 0; a < on.desk->map->actions.count ( ); a++ ) {

		stock::list < input::remap_row > rows;

		input::remapping_rows ( *on.desk->map, a, rows );

		for ( int32_t i = 0; i < rows.count ( ); i++ )
			controls_row ( on, rows [ i ], i );

	}

	if ( controls_button ( on, controls_say ( on, "controls.reset", "Reset all" ), "reset" ) )
		input::remapping_reset ( *on.desk, ACTIONS_NONE );

	return stage_close ( on );

}

void gui::controls_row ( stage& on, const input::remap_row& row, int32_t index ) {

	lathe::ui_item made;
	lathe::ui_result got;
	stock::text name = controls_name ( on, row.action );

	if ( row.side [ 0 ] != 0 )
		name = stock::writer ( ).add ( name ).letter ( ' ' ).add ( controls_say ( on, stock::writer ( ).add ( "controls." ).add ( row.side ).get ( ), row.side ) ).take ( );

	made.kind = lathe::ui_kind::ROW;
	made.key = on.desk->map->actions [ row.action ].name.get ( );
	made.index = index;
	stage_add ( on, made, got );
	controls_label ( on, name.get ( ), "name", CONTROLS_NAME_WIDTH );
	controls_cell ( on, row.keys );
	controls_cell ( on, row.pads );

	if ( index == 0 )
		controls_way ( on, row.action );

	stage_close ( on );

	if ( input::remapping_asks ( *on.desk ) && ( controls_here ( row.keys, on.desk->waiting ) || controls_here ( row.pads, on.desk->waiting ) ) )
		controls_question ( on );

}

bool gui::controls_ways ( const stage& on ) {

	for ( const input::action& one : on.desk->map->actions )
		if ( one.way != input::action_way::FIXED )
			return true;

	return false;

}

void gui::controls_way ( stage& on, int32_t action ) {

	input::action_way way = on.desk->map->actions [ action ].way;
	const float size [ 2 ] = { CONTROLS_WAY_WIDTH, 0.0f };

	if ( way == input::action_way::FIXED )
		return;

	const char* words = way == input::action_way::HOLD ? controls_say ( on, "controls.hold", "Holding" ) : controls_say ( on, "controls.press", "Pressing" );

	if ( controls_button ( on, words, "way" ) )
		input::remapping_way ( *on.desk, action );

	stage_set ( on, lathe::ui_property::SIZE, size, 2 );

}

void gui::controls_cell ( stage& on, const input::remap_slot& slot ) {

	lathe::ui_item made;
	lathe::ui_result got;
	stock::list < input::remap_slot > slots;

	if ( slot.action == ACTIONS_NONE ) {

		controls_label ( on, "", slot.pad ? "no pad" : "no keys", CONTROLS_WIDTH );

		return;

	}

	input::remapping_slots ( on.desk->map->actions [ slot.action ], slot.action, slot.pad, slots );
	made.kind = lathe::ui_kind::CONTROL;
	made.key = on.desk->map->actions [ slot.action ].name.get ( );
	made.value = slot.pad ? 1.0f : 0.0f;
	made.words = controls_say ( on, "controls.swap_question", "Swap?" );

	while ( made.index < slots.count ( ) - 1 && !controls_here ( slots [ made.index ], slot ) )
		made.index++;

	stage_add ( on, made, got );

}

void gui::controls_question ( stage& on ) {

	lathe::ui_item made;
	lathe::ui_result got;
	stock::text name = controls_name ( on, on.desk->taken.action );

	made.kind = lathe::ui_kind::ROW;
	made.key = "taken";
	stage_add ( on, made, got );
	controls_label ( on, controls_say ( on, "controls.taken", "{0} is already used by {1}", input::remapping_words ( on.desk->caught, on.desk->family ).get ( ), name.get ( ) ), "words", 0.0f );

	bool swapped = controls_button ( on, controls_say ( on, "controls.swap", "Swap" ), "swap" );
	bool canceled = controls_button ( on, controls_say ( on, "controls.cancel", "Cancel" ), "cancel" );

	stage_close ( on );

	if ( swapped )
		input::remapping_swap ( *on.desk );
	else if ( canceled )
		input::remapping_cancel ( *on.desk );

}

void gui::controls_label ( stage& on, const char* words, const char* key, float width ) {

	lathe::ui_item made;
	lathe::ui_result got;
	const float size [ 2 ] = { width, 0.0f };

	made.kind = lathe::ui_kind::LABEL;
	made.words = words;
	made.key = key;
	stage_add ( on, made, got );
	stage_set ( on, lathe::ui_property::SIZE, size, 2 );

}

bool gui::controls_button ( stage& on, const char* words, const char* key ) {

	lathe::ui_item made;
	lathe::ui_result got;

	made.kind = lathe::ui_kind::BUTTON;
	made.words = words;
	made.key = key;
	stage_add ( on, made, got );

	return got.clicked;

}