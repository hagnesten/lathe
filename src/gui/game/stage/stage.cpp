#include "gui/game/stage/stage.h"
#include "gui/game/lengthy/lengthy.h"
#include "gui/game/floats/floats.h"
#include "gui/game/lugging/lugging.h"
#include "gui/game/prompting/prompting.h"
#include "gui/game/wording/wording.h"
#include "gui/game/controls/controls.h"
#include "gui/game/subtitles/subtitles.h"
#include "gui/game/touches/touches.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/slider/slider.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/progress/progress.h"
#include "gui/paint/paint.h"
#include "gui/layout/layout.h"
#include "gui/game/focus/focus.h"
#include "stock/characters/collating/ordering/ordering.h"
#include "stock/characters/lettering/lettering.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"

float gui::stage_scale ( const stage_fit& fit, float width, float height ) {

	if ( fit.reference_width <= 0.0f || fit.reference_height <= 0.0f || width <= 0.0f || height <= 0.0f )
		return 1.0f;

	float across = width / fit.reference_width;
	float down = height / fit.reference_height;
	float match = stock::clamp ( fit.match, 0.0f, 1.0f );

	if ( match <= 0.0f )
		return across;

	if ( match >= 1.0f )
		return down;

	float scale = stock::pow ( across, 1.0f - match ) * stock::pow ( down, match );

	return scale > 0.0f ? scale : 1.0f;

}

gui::theme gui::stage_scaled ( const theme& look, float scale, float words ) {

	theme made = look;

	made.radius = layout_snap ( look.radius * scale );
	made.space_small = layout_snap ( look.space_small * scale );
	made.space = layout_snap ( look.space * scale );
	made.space_large = layout_snap ( look.space_large * scale );
	made.text = stock::max ( 1.0f, layout_snap ( look.text * scale * words ) );
	made.control_height = stock::max ( 1.0f, layout_snap ( look.control_height * scale * stock::max ( words, 1.0f ) ) );

	return made;

}

void gui::stage_safe ( const stage_fit& fit, float width, float height, float* out ) {

	float margin = stock::clamp ( fit.safe, 0.0f, 0.5f );
	float left = layout_snap ( width * margin + stock::max ( 0.0f, fit.insets [ 0 ] ) );
	float top = layout_snap ( height * margin + stock::max ( 0.0f, fit.insets [ 1 ] ) );
	float right = layout_snap ( width * margin + stock::max ( 0.0f, fit.insets [ 2 ] ) );
	float bottom = layout_snap ( height * margin + stock::max ( 0.0f, fit.insets [ 3 ] ) );

	out [ 0 ] = left;
	out [ 1 ] = top;
	out [ 2 ] = stock::max ( 0.0f, width - left - right );
	out [ 3 ] = stock::max ( 0.0f, height - top - bottom );

}

float gui::stage_length ( const stage& on, float value ) {

	return layout_snap ( value * on.scale );

}

void gui::stage_use_sheet ( stage& on, sheet& from ) {

	on.styled = stock::move ( from );
	on.look = on.styled.look;
	on.fit = on.styled.fit;
	on.sheet_loads++;
	stage_spares ( on );

}

void gui::stage_spares ( stage& on ) {

	on.spares = fonts::spare_fonts ( );
	on.spares.listed = true;

	for ( int32_t i = 0; i < on.styled.fonts.count ( ) && i < SHEET_FONTS_MOST; i++ )
		if ( on.fonts [ i ].open )
			fonts::spares_lend ( on.spares, on.fonts [ i ].face, on.fonts [ i ].id );

}

const fonts::face* gui::stage_plain ( stage& on, const fonts::face* font ) {

	if ( !font || on.spares.fonts.empty ( ) )
		return font;

	for ( stage_font& one : on.fonts )
		one.face.spares = &on.spares;

	on.plain = *font;
	on.plain.spares = &on.spares;

	return &on.plain;

}

void gui::stage_begin ( stage& on, const fonts::face* font, uint32_t face, float width, float height ) {

	stage_fit fit = on.fit;

	for ( int32_t i = 0; i < 4; i++ )
		fit.insets [ i ] = stock::max ( fit.insets [ i ], on.device_insets [ i ] );

	controls_begin ( on );
	stage_navigate ( on );
	on.top_at = NODES_NONE;
	on.menu_at = NODES_NONE;
	on.said.clear ( );
	on.traces.clear ( );
	on.trace_open.clear ( );
	on.touchables.clear ( );
	on.lengthy.clear ( );
	on.floats.clear ( );
	on.scale = stage_scale ( on.fit, width, height );
	on.words = on.words_next;
	on.scaled = stage_scaled ( on.look, on.scale, on.words );
	stage_safe ( fit, width, height, on.safe_box );
	on.ui.keys = on.keys;
	on.keys = keyboard_state ( );
	nodes_begin ( on.ui, on.scaled, stage_plain ( on, font ), width, height, on.pointer );
	on.ui.face = face;
	on.ui.skins = &on.styled.skins;
	on.ui.skin_scale = on.scale;
	on.ui.nodes [ 0 ].fill = tone::NONE;
	on.safe_at = nodes_add ( on.ui, node_kind::BOX, "safe", 0 );

	node& safe = on.ui.nodes [ on.safe_at ];

	safe.placed = true;
	safe.place_x = on.safe_box [ 0 ];
	safe.place_y = on.safe_box [ 1 ];
	safe.want_width = on.safe_box [ 2 ];
	safe.want_height = on.safe_box [ 3 ];
	nodes_push ( on.ui, on.safe_at );

	if ( on.steering || on.swallowed )
		on.ui.pointer.inside = false;

	lugging_begin ( on );
	on.pointer.wheel = 0.0f;
	on.pointer.twice = false;
	on.pointer.middle = false;
	on.building = true;
	on.last = NODES_NONE;

}

void gui::stage_end ( stage& on ) {

	if ( !on.building )
		return;

	controls_end ( on );
	subtitles_add ( on );
	floats_end ( on );
	nodes_end ( on.ui );
	lugging_end ( on );
	on.building = false;
	on.disabled = false;
	on.steer = stage_steer ( );
	on.wish = stage_wish ( );
	on.last = NODES_NONE;
	on.ui.keys = keyboard_state ( );

}

void gui::stage_paint ( const stage& on, graphics::canvas& paint ) {

	if ( !on.building && on.ui.look )
		paint_all ( on.ui, paint );

}

bool gui::stage_add ( stage& on, const lathe::ui_item& item, lathe::ui_result& out ) {

	context& ui = on.ui;
	const char* key = item.key ? item.key : item.words ? item.words : "";
	bool clicked = false;
	bool inside = ui.pointer.inside;

	out = lathe::ui_result ( );
	out.value = item.value;

	if ( !on.building )
		return false;

	if ( item.kind == lathe::ui_kind::END )
		return stage_close ( on );

	if ( item.kind == lathe::ui_kind::CONTROLS )
		return controls_list ( on, item );

	if ( item.kind == lathe::ui_kind::DRAG )
		return lugging_source ( on, item, key, out );

	if ( item.kind == lathe::ui_kind::DROP )
		return lugging_target ( on, key, out );

	bool live = stage_live ( on );

	if ( on.disabled || !live )
		ui.pointer.inside = false;

	int32_t at = stage_make ( on, item, key, clicked, out );

	ui.pointer.inside = inside;

	if ( at == NODES_NONE )
		return false;

	stage_dress_item ( on, item.kind, at );

	if ( on.disabled ) {

		clicked = false;
		out.changed = false;
		out.value = item.value;
		ui.nodes [ at ].disabled = true;

		if ( ui.focus == ui.nodes [ at ].id )
			ui.focus = 0;

	}

	if ( live && !on.disabled && stage_steers ( item.kind ) ) {

		ui.nodes [ at ].steerable = true;

		if ( on.wish.id != 0 && ui.nodes [ at ].id == on.wish.id )
			stage_wished ( on, item, at, clicked, out );

		if ( on.steering && ui.nodes [ at ].id == on.steered ) {

			ui.nodes [ at ].navigated = true;
			stage_steered ( on, item, at, clicked, out );

		}

	}

	const node& one = ui.nodes [ at ];

	if ( clicked && item.kind == lathe::ui_kind::CONTROL )
		controls_click ( on, item, key );

	if ( clicked && item.kind == lathe::ui_kind::BUTTON && floats_menu_inside ( on ) )
		on.menu.closing = true;

	out.clicked = clicked;
	out.hovered = one.hovered;
	out.pressed = one.pressed;
	out.focused = one.focused;
	on.last = at;

	if ( on.traced )
		stage_note ( on, item, key, at );

	for ( int32_t i = 0; on.traced && item.kind == lathe::ui_kind::RICH && i < on.links.count ( ); i++ ) {

		lathe::ui_item link;

		link.kind = lathe::ui_kind::BUTTON;
		link.words = on.links [ i ].words.get ( );
		link.index = i;
		stage_note ( on, link, on.links [ i ].name.get ( ), on.links [ i ].node );

	}

	return true;

}

bool gui::stage_close ( stage& on ) {

	if ( on.ui.open.count ( ) <= STAGE_OPEN_LEAST )
		return false;

	lengthy_close ( on );
	on.last = on.ui.open.back ( );
	nodes_pop ( on.ui );
	floats_close ( on, on.last );

	if ( on.traced && !on.trace_open.empty ( ) )
		on.trace_open.pop ( );

	return true;

}

int32_t gui::stage_make ( stage& on, const lathe::ui_item& item, const char* key, bool& clicked, lathe::ui_result& out ) {

	context& ui = on.ui;
	const theme& look = on.scaled;
	const char* words = item.words ? item.words : "";
	int32_t at = NODES_NONE;

	if ( item.kind == lathe::ui_kind::SCREEN ) {

		if ( !stage_screen_open ( on, key ) )
			return NODES_NONE;

		at = column ( ui, key, look.space, 0.0f, item.index );
		ui.nodes [ at ].anchored = true;
		ui.nodes [ at ].stretch_x = true;
		ui.nodes [ at ].stretch_y = true;
		out.value = 1.0f;

		if ( on.screens.back ( ) == key )
			on.top_at = at;

	} else if ( item.kind == lathe::ui_kind::PANEL ) {

		at = panel ( ui, key, tone::PANEL, look.space, look.space_large, item.index );

	} else if ( item.kind == lathe::ui_kind::ROW ) {

		at = row ( ui, key, look.space, 0.0f, item.index );

	} else if ( item.kind == lathe::ui_kind::COLUMN ) {

		at = column ( ui, key, look.space, 0.0f, item.index );

	} else if ( item.kind == lathe::ui_kind::GRID ) {

		int32_t columns = static_cast < int32_t > ( item.value );

		at = grid ( ui, key, columns > 0 ? 0.0f : stock::max ( stage_length ( on, item.width ), 1.0f ), columns > 0 ? stage_length ( on, item.height ) : stock::max ( stage_length ( on, item.height ), 1.0f ), look.space, item.index );
		ui.nodes [ at ].columns = stock::max ( columns, 0 );

	} else if ( item.kind == lathe::ui_kind::SCROLLER ) {

		at = scroller ( ui, key, look.space, 0.0f, item.index );

	} else if ( item.kind == lathe::ui_kind::LIST ) {

		at = lengthy_begin ( on, item, key, out );

	} else if ( item.kind == lathe::ui_kind::TIP ) {

		at = floats_tip ( on, key );

	} else if ( item.kind == lathe::ui_kind::MENU ) {

		at = floats_menu ( on, item, key );

	} else if ( item.kind == lathe::ui_kind::MARKER ) {

		at = floats_marker ( on, item, key, out );

	} else if ( item.kind == lathe::ui_kind::DRAGGED ) {

		at = lugging_shown ( on, item, key, out );

	} else if ( item.kind == lathe::ui_kind::PROMPT ) {

		at = prompting_make ( on, item, key );

	} else if ( item.kind == lathe::ui_kind::RICH ) {

		at = wording_make ( on, item, key, clicked, out );

	} else if ( item.kind == lathe::ui_kind::FLOW ) {

		at = row ( ui, key, look.space, 0.0f, item.index );
		ui.nodes [ at ].flows = true;
		ui.nodes [ at ].align = node_align::CENTER;

		const node* before = nodes_before ( ui, ui.nodes [ at ].id );

		ui.nodes [ at ].last_width = before ? before->width : 0.0f;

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
		ui.nodes [ at ].want_width = stage_length ( on, SLIDER_WIDTH );

	} else if ( item.kind == lathe::ui_kind::FIELD ) {

		at = stage_field ( on, key, item.edit, item.edit_size, item.index, out );

	} else if ( item.kind == lathe::ui_kind::PICTURE ) {

		at = picture ( ui, key, words, 0.0f, tone::TEXT_DIM, item.index );
		ui.nodes [ at ].rooted = true;
		ui.nodes [ at ].want_width = item.width > 0.0f ? stage_length ( on, item.width ) : look.control_height;
		ui.nodes [ at ].want_height = item.height > 0.0f ? stage_length ( on, item.height ) : look.control_height;

	} else if ( item.kind == lathe::ui_kind::PROGRESS ) {

		at = progress ( ui, key, item.value, item.index );
		ui.nodes [ at ].want_width = stage_length ( on, PROGRESS_WIDTH );

	} else if ( item.kind == lathe::ui_kind::CONTROL ) {

		at = controls_make ( on, item, key, clicked, out );

	} else if ( item.kind == lathe::ui_kind::THUMB_STICK || item.kind == lathe::ui_kind::THUMB_BUTTON ) {

		at = touches_make ( on, item, key, out );

	}

	return at;

}

void gui::stage_dress_item ( stage& on, lathe::ui_kind kind, int32_t at ) {

	if ( kind != lathe::ui_kind::CHECK ) {

		int32_t which = skin_find ( on.styled.skins, stage_kind_class ( kind ) );

		stage_dress ( on, at, which );

		if ( kind == lathe::ui_kind::BUTTON && floats_menu_inside ( on ) ) {

			on.ui.nodes [ at ].flat = true;
			stage_dress ( on, at, skin_find ( on.styled.skins, "menu_item" ) );

		}

		if ( kind == lathe::ui_kind::RICH )
			wording_dress ( on, at, which );


		return;

	}

	stock::list < node >& nodes = on.ui.nodes;
	int32_t box = nodes [ at ].first;
	int32_t said = box != NODES_NONE ? nodes [ box ].next : NODES_NONE;

	stage_dress ( on, box, skin_find ( on.styled.skins, "check" ) );
	stage_dress ( on, said, skin_find ( on.styled.skins, "label" ) );

	if ( on.disabled && box != NODES_NONE )
		nodes [ box ].disabled = true;

	if ( on.disabled && said != NODES_NONE )
		nodes [ said ].disabled = true;

}

void gui::stage_note ( stage& on, const lathe::ui_item& item, const char* key, int32_t at ) {

	stage_trace made;
	stock::writer path;

	if ( !on.trace_open.empty ( ) )
		path.add ( on.traces [ on.trace_open.back ( ) ].path ).letter ( '/' );

	path.add ( key );

	if ( item.index != 0 )
		path.letter ( '#' ).number ( item.index );

	made.node = at;
	made.depth = on.trace_open.count ( );
	made.kind = item.kind;
	made.key = stock::text ( key );
	made.words = item.kind == lathe::ui_kind::RICH ? on.plain_words : stock::text ( item.words ? item.words : "" );
	made.path = path.take ( );

	if ( on.ui.open.back ( ) == at || made.kind == lathe::ui_kind::LIST )
		on.trace_open.push ( on.traces.count ( ) );

	on.traces.push ( stock::move ( made ) );

}

const char* gui::stage_kind_class ( lathe::ui_kind kind ) {

	const char* names [ 29 ] = { nullptr, "panel", "row", "column", "grid", "scroller", "space", "label", "button", "check", "slider", "field", "picture", "progress", "screen", "button", nullptr, "thumb_stick", "thumb_button", "scroller", "tip", nullptr, nullptr, "dragged", "marker", nullptr, "rich", "flow", "menu" };
	int32_t at = static_cast < int32_t > ( kind );

	return at >= 0 && at < 29 ? names [ at ] : nullptr;

}

void gui::stage_dress ( stage& on, int32_t at, int32_t which ) {

	if ( at < 0 || at >= on.ui.nodes.count ( ) || which < 0 || which >= on.styled.skins.count ( ) )
		return;

	const skin& from = on.styled.skins [ which ];
	node& one = on.ui.nodes [ at ];

	one.skin = which;

	if ( from.radius >= 0.0f || one.kind != node_kind::BOX )
		one.radius = from.radius >= 0.0f ? stage_length ( on, from.radius ) : on.scaled.radius;

	if ( from.padding >= 0.0f )
		one.padding = stage_length ( on, from.padding );

	if ( from.text > 0.0f )
		one.text_size = stock::max ( 1.0f, stage_length ( on, from.text * on.words ) );

	if ( from.width >= 0.0f )
		one.want_width = stage_length ( on, from.width );

	if ( from.height >= 0.0f )
		one.want_height = stage_length ( on, from.height * ( one.kind == node_kind::BUTTON || one.kind == node_kind::FIELD || one.kind == node_kind::TEXT ? stock::max ( on.words, 1.0f ) : 1.0f ) );

	if ( from.gap >= 0.0f )
		one.gap = stage_length ( on, from.gap );

	if ( from.font >= 0 && from.font < SHEET_FONTS_MOST && on.fonts [ from.font ].open ) {

		one.font = &on.fonts [ from.font ].face;
		one.face = on.fonts [ from.font ].id;

	}

}

bool gui::stage_style ( stage& on, const char* name ) {

	int32_t which = skin_find ( on.styled.skins, name );

	if ( !on.building || which < 0 || on.last < 0 )
		return false;

	stage_dress ( on, on.last, which );

	if ( on.ui.nodes [ on.last ].worded )
		wording_dress ( on, on.last, which );

	return true;

}

int32_t gui::stage_check ( stage& on, const char* key, const char* words, bool value, int32_t index, bool& clicked ) {

	context& ui = on.ui;
	float side = stock::round ( on.scaled.control_height * STAGE_CHECK_SHARE );
	int32_t at = row ( ui, key, on.scaled.space, 0.0f, index );

	ui.nodes [ at ].align = node_align::CENTER;
	ui.nodes [ at ].want_height = on.scaled.control_height;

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

	if ( field_kept ( text_field ( on.ui, key, shown.get ( ), got, index ) ) && edit && edit_size > 0 ) {

		stage_copy_out ( got, edit, edit_size );
		out.changed = true;

	}

	return on.ui.nodes.count ( ) - 1;

}

void gui::stage_set ( stage& on, lathe::ui_property what, const float* values, int32_t count ) {

	if ( what == lathe::ui_property::TEXT_SIZE ) {

		if ( values && count > 0 && stock::is_finite ( values [ 0 ] ) )
			on.words_next = stock::clamp ( values [ 0 ], STAGE_WORDS_LEAST, STAGE_WORDS_MOST );

		return;

	}

	if ( what == lathe::ui_property::COLOR_VISION ) {

		if ( !values || count < 2 || !stock::is_finite ( values [ 0 ] ) || !stock::is_finite ( values [ 1 ] ) || values [ 0 ] < 0.0f || values [ 0 ] >= static_cast < float > ( VISION_KINDS ) )
			return;

		on.vision.kind = static_cast < graphics::vision_kind > ( static_cast < int32_t > ( values [ 0 ] ) );
		on.vision.strength = stock::clamp ( values [ 1 ], 0.0f, 1.0f );
		on.vision.seen = false;

		return;

	}

	if ( what == lathe::ui_property::CAPTIONS ) {

		if ( values && count > 0 && values [ 0 ] >= 0.0f && values [ 0 ] <= static_cast < float > ( lathe::ui_captions::ALL ) )
			on.captions = static_cast < lathe::ui_captions > ( static_cast < int32_t > ( values [ 0 ] ) );

		return;

	}

	if ( what == lathe::ui_property::ENABLED && values && count > 0 ) {

		on.disabled = values [ 0 ] == 0.0f;

		return;

	}

	if ( !on.building || on.last < 0 || on.last >= on.ui.nodes.count ( ) || !values || count <= 0 )
		return;

	node& one = on.ui.nodes [ on.last ];
	float first = values [ 0 ];
	float second = count > 1 ? values [ 1 ] : 0.0f;
	float third = count > 2 ? values [ 2 ] : 0.0f;
	float fourth = count > 3 ? values [ 3 ] : 0.0f;

	if ( what == lathe::ui_property::SIZE ) {

		one.want_width = stage_length ( on, stock::max ( 0.0f, first ) );
		one.want_height = stage_length ( on, stock::max ( 0.0f, second ) );

	} else if ( what == lathe::ui_property::ANCHOR ) {

		one.anchored = true;
		one.anchor_x = stock::clamp ( first, 0.0f, 1.0f );
		one.anchor_y = stock::clamp ( second, 0.0f, 1.0f );
		one.anchor_dx = stage_length ( on, third );
		one.anchor_dy = stage_length ( on, fourth );

	} else if ( what == lathe::ui_property::STRETCH ) {

		one.anchored = true;
		one.stretch_x = first != 0.0f;
		one.stretch_y = second != 0.0f;

	} else if ( what == lathe::ui_property::BLEED ) {

		one.anchored = true;
		one.bleed = first != 0.0f;

	} else if ( what == lathe::ui_property::GROW ) {

		one.grow = stock::max ( 0.0f, first );

	} else if ( what == lathe::ui_property::ALIGN ) {

		int32_t how = static_cast < int32_t > ( first );

		if ( how >= 0 && how <= static_cast < int32_t > ( node_align::STRETCH ) )
			one.align = static_cast < node_align > ( how );

	} else if ( what == lathe::ui_property::GAP ) {

		one.gap = stage_length ( on, stock::max ( 0.0f, first ) );

	} else if ( what == lathe::ui_property::PADDING ) {

		one.padding = stage_length ( on, stock::max ( 0.0f, first ) );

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

bool gui::stage_output_style ( void* given, const char* name ) {

	return given && name && stage_style ( *static_cast < stage* > ( given ), name );

}

void gui::stage_navigate ( stage& on ) {

	stage_steer& steer = on.steer;
	const keyboard_state& keys = on.keys;

	if ( on.ui.focus != 0 ) {

		steer = stage_steer ( );

	} else {

		if ( keys.left || keys.right )
			steer.dx = keys.left ? -1 : 1;

		if ( keys.up || keys.down )
			steer.dy = keys.up ? -1 : 1;

		if ( keys.tab )
			steer.order = keys.chord == "Shift+Tab" ? -1 : 1;

		steer.confirm = steer.confirm || keys.enter;
		steer.back = steer.back || keys.escape;

	}

	on.swallowed = floats_menu_begin ( on );

	bool moved = on.pointer.inside && ( on.pointer.x != on.pointer_was [ 0 ] || on.pointer.y != on.pointer_was [ 1 ] || on.pointer.down != on.down_was );
	bool asked = steer.dx != 0 || steer.dy != 0 || steer.order != 0 || steer.confirm;

	on.pointer_was [ 0 ] = on.pointer.x;
	on.pointer_was [ 1 ] = on.pointer.y;
	on.down_was = on.pointer.down;
	on.backed = steer.back;

	if ( moved && !asked )
		on.steering = false;

	if ( steer.back && lugging_back ( on ) ) {

		steer.back = false;
		on.backed = false;

	}

	if ( steer.back && !on.screens.empty ( ) )
		stage_pop ( on );

	if ( !asked && !on.steering )
		return;

	stock::list < focus_spot > spots;
	int32_t from = on.menu.id != 0 && on.menu_at >= 0 && on.menu_at < on.ui.nodes.count ( ) ? on.menu_at : on.top_at >= 0 && on.top_at < on.ui.nodes.count ( ) ? on.top_at : on.safe_at;

	focus_gather ( on.ui.nodes, from, spots );

	if ( spots.empty ( ) )
		return;

	int32_t current = focus_find ( spots, on.steered );

	if ( current == FOCUS_NONE || !on.steering ) {

		on.steered = spots [ current == FOCUS_NONE ? 0 : current ].id;

		if ( asked ) {

			on.steering = true;
			steer = stage_steer ( );

		}

		return;

	}

	if ( !asked )
		return;

	const node* focused = nodes_find ( on.ui, on.steered );
	bool sliding = focused && focused->kind == node_kind::SLIDER && steer.dx != 0 && steer.dy == 0;
	bool wrap = on.styled.steer.wrap;

	if ( steer.dx != 0 && !sliding )
		current = focus_step ( spots, current, steer.dx, 0, wrap );
	else if ( steer.dy != 0 )
		current = focus_step ( spots, current, 0, steer.dy, wrap );

	if ( steer.order != 0 )
		current = focus_order ( spots, current, steer.order, wrap );

	if ( current >= 0 )
		on.steered = spots [ current ].id;

	lengthy_reveal ( on.ui, on.steered );
	steer.dx = sliding ? steer.dx : 0;
	steer.dy = 0;
	steer.order = 0;

}

bool gui::stage_live ( const stage& on ) {

	if ( on.screens.empty ( ) )
		return true;

	for ( int32_t open : on.ui.open )
		if ( open != NODES_NONE && open == on.top_at )
			return true;

	return false;

}

bool gui::stage_steers ( lathe::ui_kind kind ) {

	return kind == lathe::ui_kind::BUTTON || kind == lathe::ui_kind::CHECK || kind == lathe::ui_kind::SLIDER || kind == lathe::ui_kind::FIELD || kind == lathe::ui_kind::CONTROL;

}

void gui::stage_steered ( stage& on, const lathe::ui_item& item, int32_t at, bool& clicked, lathe::ui_result& out ) {

	context& ui = on.ui;
	const stage_steer& steer = on.steer;

	if ( ( item.kind == lathe::ui_kind::BUTTON || item.kind == lathe::ui_kind::CONTROL ) && steer.confirm ) {

		clicked = true;

	} else if ( item.kind == lathe::ui_kind::CHECK && steer.confirm ) {

		bool ticked = item.value == 0.0f;
		int32_t box = ui.nodes [ at ].first;

		if ( box != NODES_NONE )
			ui.nodes [ box ].selected = ticked;

		clicked = true;
		out.changed = true;
		out.value = ticked ? 1.0f : 0.0f;

	} else if ( item.kind == lathe::ui_kind::SLIDER && steer.dx != 0 && item.most > item.least ) {

		float moved = stock::clamp ( item.value + static_cast < float > ( steer.dx ) * on.styled.steer.step * ( item.most - item.least ), item.least, item.most );

		out.changed = moved != item.value;
		out.value = moved;
		ui.nodes [ at ].amount = ( moved - item.least ) / ( item.most - item.least );

	} else if ( item.kind == lathe::ui_kind::FIELD && steer.confirm && ui.focus != ui.nodes [ at ].id ) {

		ui.focus = ui.nodes [ at ].id;
		ui.editing = ui.nodes [ at ].words;
		ui.caret = ui.editing.size ( );
		ui.anchor = -1;

	}

}

void gui::stage_wished ( stage& on, const lathe::ui_item& item, int32_t at, bool& clicked, lathe::ui_result& out ) {

	context& ui = on.ui;
	const stage_wish& wish = on.wish;

	if ( wish.kind == stage_wish_kind::FOCUS ) {

		on.steered = wish.id;
		on.steering = true;

	} else if ( wish.kind == stage_wish_kind::PRESS && item.kind != lathe::ui_kind::SLIDER ) {

		stage_steer before = on.steer;

		on.steer = stage_steer ( );
		on.steer.confirm = true;
		stage_steered ( on, item, at, clicked, out );
		on.steer = before;

	} else if ( wish.kind == stage_wish_kind::SLIDE && item.kind == lathe::ui_kind::SLIDER && item.most > item.least ) {

		float share = stock::clamp ( wish.amount, 0.0f, 1.0f );

		out.value = item.least + share * ( item.most - item.least );
		out.changed = out.value != item.value;
		ui.nodes [ at ].amount = share;

	} else if ( wish.kind == stage_wish_kind::WRITE && item.kind == lathe::ui_kind::FIELD && item.edit && item.edit_size > 0 ) {

		stage_copy_out ( wish.words, item.edit, item.edit_size );
		ui.nodes [ at ].words = wish.words;
		out.changed = true;

		if ( ui.focus == wish.id ) {

			ui.editing = wish.words;
			ui.caret = wish.words.size ( );
			ui.anchor = -1;

		}

	}

}

bool gui::stage_screen_open ( const stage& on, const char* name ) {

	for ( const stock::text& one : on.screens )
		if ( name && one == name )
			return true;

	return false;

}

void gui::stage_pop ( stage& on ) {

	if ( on.screens.empty ( ) )
		return;

	on.screens.pop ( );
	on.steered = on.steered_below.empty ( ) ? 0 : on.steered_below.back ( );

	if ( !on.steered_below.empty ( ) )
		on.steered_below.pop ( );

}

int32_t gui::stage_stack ( stage& on, lathe::ui_verb verb, const char* name ) {

	if ( verb == lathe::ui_verb::PUSH && name && name [ 0 ] && on.screens.count ( ) < STAGE_SCREENS_MOST && ( on.screens.empty ( ) || on.screens.back ( ) != name ) ) {

		on.screens.push ( stock::text ( name ) );
		on.steered_below.push ( on.steered );
		on.steered = 0;

	} else if ( verb == lathe::ui_verb::POP ) {

		stage_pop ( on );

	} else if ( verb == lathe::ui_verb::TOP ) {

		return !on.screens.empty ( ) && name && on.screens.back ( ) == name ? 1 : 0;

	} else if ( verb == lathe::ui_verb::BACK ) {

		return on.backed ? 1 : 0;

	} else if ( verb == lathe::ui_verb::RESET ) {

		controls_reset ( on, name );

	}

	return on.screens.count ( );

}

int32_t gui::stage_output_stack ( void* given, lathe::ui_verb verb, const char* name ) {

	return given ? stage_stack ( *static_cast < stage* > ( given ), verb, name ) : 0;

}

const char* gui::stage_say ( stage& on, const char* key, const lathe::ui_argument* given, int32_t given_count, bool counted, int64_t amount ) {

	stock::writer out;

	strings_say ( on.languages, key, given, given_count, counted, amount, out );
	on.said.push ( stock::text ( out.get ( ), out.size ( ) ) );

	return on.said.back ( ).get ( );

}

const char* gui::stage_language ( stage& on, const char* wanted ) {

	if ( wanted && wanted [ 0 ] )
		strings_pick ( on.languages, wanted );

	const language_set& set = on.languages;

	return set.current >= 0 && set.current < set.tables.count ( ) ? set.tables [ set.current ].code.get ( ) : "";

}

const char* gui::stage_output_say ( void* given, const char* key, const lathe::ui_argument* arguments, int32_t given_count, bool counted, int64_t amount ) {

	return given ? stage_say ( *static_cast < stage* > ( given ), key, arguments, given_count, counted, amount ) : key;

}

const char* gui::stage_output_language ( void* given, const char* wanted ) {

	return given ? stage_language ( *static_cast < stage* > ( given ), wanted ) : "";

}

const char* gui::stage_case ( stage& on, const char* words, bool capitals ) {

	const char* language = stage_language ( on, nullptr );

	on.said.push ( capitals ? stock::text_upper_in ( words, language ) : stock::text_lower_in ( words, language ) );

	return on.said.back ( ).get ( );

}

int32_t gui::stage_order ( stage& on, const char* a, const char* b ) {

	return stock::text_order ( a, b, stage_language ( on, nullptr ) );

}

const char* gui::stage_output_case ( void* given, const char* words, bool capitals ) {

	return given ? stage_case ( *static_cast < stage* > ( given ), words, capitals ) : words;

}

int32_t gui::stage_output_order ( void* given, const char* a, const char* b ) {

	return given ? stage_order ( *static_cast < stage* > ( given ), a, b ) : stock::text_order ( a, b, "" );

}