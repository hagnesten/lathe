#include "gui/game/stage/stage.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/slider/slider.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/progress/progress.h"
#include "gui/paint/paint.h"
#include "stock/math/scalar/scalar.h"

void gui::stage_begin ( stage& on, const fonts::face* font, uint32_t face, float width, float height ) {

	on.ui.keys = on.keys;
	on.keys = keyboard_state ( );
	nodes_begin ( on.ui, on.look, font, width, height, on.pointer );
	on.ui.face = face;
	on.ui.nodes [ 0 ].fill = tone::NONE;
	on.pointer.wheel = 0.0f;
	on.pointer.twice = false;
	on.pointer.middle = false;
	on.building = true;
	on.last = NODES_NONE;

}

void gui::stage_end ( stage& on ) {

	if ( !on.building )
		return;

	nodes_end ( on.ui );
	on.building = false;
	on.last = NODES_NONE;
	on.ui.keys = keyboard_state ( );

}

void gui::stage_paint ( const stage& on, graphics::canvas& paint ) {

	if ( !on.building && on.ui.look )
		paint_all ( on.ui, paint );

}

bool gui::stage_add ( stage& on, const lathe::ui_item& item, lathe::ui_result& out ) {

	context& ui = on.ui;
	const theme& look = on.look;
	const char* words = item.words ? item.words : "";
	const char* key = item.key ? item.key : words;
	int32_t at = NODES_NONE;
	bool clicked = false;

	out = lathe::ui_result ( );
	out.value = item.value;

	if ( !on.building )
		return false;

	if ( item.kind == lathe::ui_kind::END ) {

		if ( ui.open.count ( ) <= 1 )
			return false;

		on.last = ui.open.back ( );
		nodes_pop ( ui );

		return true;

	}

	if ( item.kind == lathe::ui_kind::PANEL ) {

		at = panel ( ui, key, tone::PANEL, look.space, look.space_large, item.index );

	} else if ( item.kind == lathe::ui_kind::ROW ) {

		at = row ( ui, key, look.space, 0.0f, item.index );

	} else if ( item.kind == lathe::ui_kind::COLUMN ) {

		at = column ( ui, key, look.space, 0.0f, item.index );

	} else if ( item.kind == lathe::ui_kind::GRID ) {

		at = grid ( ui, key, stock::max ( item.width, 1.0f ), stock::max ( item.height, 1.0f ), look.space, item.index );

	} else if ( item.kind == lathe::ui_kind::SCROLLER ) {

		at = scroller ( ui, key, look.space, 0.0f, item.index );

	} else if ( item.kind == lathe::ui_kind::SPACE ) {

		at = space ( ui, key, item.value > 0.0f ? item.value : 1.0f, item.index );

	} else if ( item.kind == lathe::ui_kind::LABEL ) {

		at = label ( ui, key, tone::TEXT, item.index );
		ui.nodes [ at ].words = stock::text ( words );

	} else if ( item.kind == lathe::ui_kind::BUTTON ) {

		clicked = button ( ui, key, item.index );
		at = ui.nodes.count ( ) - 1;
		ui.nodes [ at ].words = stock::text ( words );

	} else if ( item.kind == lathe::ui_kind::CHECK ) {

		at = stage_check ( on, key, words, item.value != 0.0f, item.index, clicked );
		out.changed = clicked;
		out.value = clicked == ( item.value != 0.0f ) ? 0.0f : 1.0f;

	} else if ( item.kind == lathe::ui_kind::SLIDER ) {

		double picked = static_cast < double > ( item.value );

		out.changed = slider ( ui, key, static_cast < double > ( item.value ), static_cast < double > ( item.least ), static_cast < double > ( item.most ), picked, item.index );
		out.value = static_cast < float > ( picked );
		at = ui.nodes.count ( ) - 1;

	} else if ( item.kind == lathe::ui_kind::FIELD ) {

		at = stage_field ( on, key, item.edit, item.edit_size, item.index, out );

	} else if ( item.kind == lathe::ui_kind::PICTURE ) {

		at = picture ( ui, key, words, 0.0f, tone::TEXT_DIM, item.index );
		ui.nodes [ at ].rooted = true;
		ui.nodes [ at ].want_width = item.width > 0.0f ? item.width : look.control_height;
		ui.nodes [ at ].want_height = item.height > 0.0f ? item.height : look.control_height;

	} else if ( item.kind == lathe::ui_kind::PROGRESS ) {

		at = progress ( ui, key, item.value, item.index );

	} else {

		return false;

	}

	const node& one = ui.nodes [ at ];

	out.clicked = clicked;
	out.hovered = one.hovered;
	out.pressed = one.pressed;
	out.focused = one.focused;
	on.last = at;

	return true;

}

int32_t gui::stage_check ( stage& on, const char* key, const char* words, bool value, int32_t index, bool& clicked ) {

	context& ui = on.ui;
	float side = stock::round ( on.look.control_height * STAGE_CHECK_SHARE );
	int32_t at = row ( ui, key, on.look.space, 0.0f, index );

	ui.nodes [ at ].align = node_align::CENTER;
	ui.nodes [ at ].want_height = on.look.control_height;

	int32_t box = nodes_add ( ui, node_kind::CHECK, "box", 0 );

	ui.nodes [ box ].want_width = side;
	ui.nodes [ box ].want_height = side;

	int32_t said = label ( ui, "words", tone::TEXT, 0 );

	ui.nodes [ said ].words = stock::text ( words ? words : "" );
	nodes_pop ( ui );
	clicked = nodes_press ( ui, at );
	ui.nodes [ box ].selected = clicked ? !value : value;
	ui.nodes [ box ].hovered = ui.nodes [ at ].hovered;
	ui.nodes [ box ].pressed = ui.nodes [ at ].pressed;

	return at;

}

int32_t gui::stage_field ( stage& on, const char* key, char* edit, int32_t edit_size, int32_t index, lathe::ui_result& out ) {

	int32_t length = 0;

	while ( edit && length < edit_size && edit [ length ] != 0 )
		length++;

	stock::text shown ( edit ? edit : "", length );
	stock::text got;

	if ( text_field ( on.ui, key, shown.get ( ), got, index ) && edit && edit_size > 0 ) {

		stage_copy_out ( got, edit, edit_size );
		out.changed = true;

	}

	return on.ui.nodes.count ( ) - 1;

}

void gui::stage_set ( stage& on, lathe::ui_property what, const float* values, int32_t count ) {

	if ( !on.building || on.last < 0 || on.last >= on.ui.nodes.count ( ) || !values || count <= 0 )
		return;

	node& one = on.ui.nodes [ on.last ];
	float first = values [ 0 ];
	float second = count > 1 ? values [ 1 ] : 0.0f;

	if ( what == lathe::ui_property::SIZE ) {

		one.want_width = stock::max ( 0.0f, first );
		one.want_height = stock::max ( 0.0f, second );

	} else if ( what == lathe::ui_property::GROW ) {

		one.grow = stock::max ( 0.0f, first );

	} else if ( what == lathe::ui_property::ALIGN ) {

		int32_t how = static_cast < int32_t > ( first );

		if ( how >= 0 && how <= static_cast < int32_t > ( node_align::STRETCH ) )
			one.align = static_cast < node_align > ( how );

	} else if ( what == lathe::ui_property::GAP ) {

		one.gap = stock::max ( 0.0f, first );

	} else if ( what == lathe::ui_property::PADDING ) {

		one.padding = stock::max ( 0.0f, first );

	}

}

bool gui::stage_press ( stage& on, const char* action ) {

	if ( !action || !action [ 0 ] )
		return false;

	for ( const stock::text& one : on.pressed )
		if ( one == action )
			return true;

	if ( on.pressed.count ( ) >= STAGE_PRESSES_MOST )
		return false;

	on.pressed.push ( stock::text ( action ) );

	return true;

}

void gui::stage_take ( stage& on, stock::list < stock::text >& out ) {

	out = stock::move ( on.pressed );
	on.pressed.clear ( );

}

void gui::stage_copy_out ( const stock::text& from, char* into, int32_t size ) {

	if ( !into || size <= 0 )
		return;

	const uint8_t* letters = reinterpret_cast < const uint8_t* > ( from.get ( ) );
	int32_t amount = stock::min ( from.size ( ), size - 1 );

	while ( amount > 0 && amount < from.size ( ) && ( letters [ amount ] & 0xC0 ) == 0x80 )
		amount--;

	for ( int32_t i = 0; i < amount; i++ )
		into [ i ] = from [ i ];

	into [ amount ] = 0;

}

bool gui::stage_output_add ( void* given, const lathe::ui_item& item, lathe::ui_result& out ) {

	return given && stage_add ( *static_cast < stage* > ( given ), item, out );

}

void gui::stage_output_set ( void* given, lathe::ui_property what, const float* values, int32_t count ) {

	if ( given )
		stage_set ( *static_cast < stage* > ( given ), what, values, count );

}

bool gui::stage_output_press ( void* given, const char* action ) {

	return given && stage_press ( *static_cast < stage* > ( given ), action );

}