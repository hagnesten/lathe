#include "gui/nodes/nodes.h"
#include "gui/layout/layout.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"

void gui::nodes_begin ( context& ui, const theme& look, const fonts::face* font, float width, float height, const pointer_state& pointer ) {

	ui.previous = stock::move ( ui.nodes );
	ui.nodes.clear ( );
	ui.open.clear ( );
	ui.look = &look;
	ui.font = font;
	ui.width = width;
	ui.height = height;
	ui.was_down = ui.pointer.down;
	ui.was_right = ui.pointer.right;
	ui.pointer = pointer;
	ui.frame++;
	ui.wheel_used = false;
	ui.blocks.clear ( );

	for ( const node& one : ui.previous ) {

		if ( !one.blocks )
			continue;

		block made;

		made.id = one.id;
		made.x = one.x;
		made.y = one.y;
		made.width = one.width;
		made.height = one.height;
		ui.blocks.push ( made );

	}

	int32_t root = nodes_add ( ui, node_kind::BOX, "root", 0 );

	ui.nodes [ root ].want_width = width;
	ui.nodes [ root ].want_height = height;
	ui.nodes [ root ].fill = tone::BACKGROUND;
	nodes_push ( ui, root );

}

void gui::nodes_end ( context& ui ) {

	if ( ui.nodes.empty ( ) )
		return;

	layout_measure ( ui, 0 );
	layout_arrange ( ui, 0, 0.0f, 0.0f, ui.width, ui.height );

	if ( !ui.pointer.down )
		ui.active = 0;

	if ( ui.focus != 0 && !nodes_find ( ui, ui.focus ) )
		ui.focus = 0;

	nodes_glow ( ui );

	const node* tipped = nullptr;

	for ( const node& one : ui.nodes )
		if ( one.hovered && !one.tip.empty ( ) )
			tipped = &one;

	if ( !tipped || ui.pointer.down || ui.popup_id != 0 ) {

		ui.tip_id = 0;

	} else if ( tipped->id != ui.tip_id ) {

		ui.tip_id = tipped->id;
		ui.tip_since = ui.pointer.time;
		ui.tip_words = tipped->tip;
		ui.tip_x = ui.pointer.x;
		ui.tip_y = tipped->y + tipped->height;

	} else {

		ui.tip_words = tipped->tip;

	}

}

void gui::nodes_glow ( context& ui ) {

	double now = ui.pointer.time;
	bool snap = now <= 0.0 || ui.glow_time <= 0.0 || now < ui.glow_time;
	double passed = snap ? 0.0 : stock::min ( now - ui.glow_time, NODES_GLOW_STEP_MOST );
	stock::list < node_glow > kept;

	ui.glow_time = now;

	for ( node& one : ui.nodes ) {

		const node_glow* was = nullptr;
		float hover = one.hovered ? 1.0f : 0.0f;
		float press = one.pressed ? 1.0f : 0.0f;

		for ( const node_glow& each : ui.glows ) {

			if ( each.id == one.id ) {

				was = &each;

				break;

			}

		}

		if ( !was && hover == 0.0f && press == 0.0f )
			continue;

		one.glow = snap ? hover : nodes_toward ( was ? was->hover : 0.0f, hover, static_cast < float > ( passed / NODES_GLOW_SECONDS ) );
		one.press_glow = snap ? press : nodes_toward ( was ? was->press : 0.0f, press, static_cast < float > ( passed / NODES_PRESS_SECONDS ) );

		if ( one.glow > 0.0f || one.press_glow > 0.0f ) {

			node_glow keep;

			keep.id = one.id;
			keep.hover = one.glow;
			keep.press = one.press_glow;
			kept.push ( keep );

		}

	}

	ui.glows = stock::move ( kept );

}

float gui::nodes_toward ( float from, float to, float step ) {

	if ( from < to )
		return stock::min ( from + step, to );

	return stock::max ( from - step, to );

}

int32_t gui::nodes_add ( context& ui, node_kind kind, const char* key, int32_t index ) {

	node made;
	int32_t parent = ui.open.empty ( ) ? NODES_NONE : ui.open.back ( );

	made.id = nodes_id ( ui, key, index );
	made.kind = kind;
	made.parent = parent;

	if ( ui.look )
		made.text_size = ui.look->text;

	const node* before = nodes_before ( ui, made.id );

	if ( before ) {

		made.hovered = nodes_hit ( ui.pointer, *before ) && !nodes_blocked ( ui, parent );
		made.pressed = before->pressed;

	}

	int32_t at = ui.nodes.count ( );

	ui.nodes.push ( stock::move ( made ) );

	if ( parent != NODES_NONE ) {

		node& holder = ui.nodes [ parent ];

		if ( holder.last == NODES_NONE )
			holder.first = at;
		else
			ui.nodes [ holder.last ].next = at;

		holder.last = at;

	}

	return at;

}

void gui::nodes_push ( context& ui, int32_t at ) {

	ui.open.push ( at );

}

void gui::nodes_pop ( context& ui ) {

	if ( ui.open.count ( ) > 1 )
		ui.open.pop ( );

}

uint64_t gui::nodes_id ( const context& ui, const char* key, int32_t index ) {

	uint64_t seed = ui.open.empty ( ) ? NODES_ROOT_ID : ui.nodes [ ui.open.back ( ) ].id;
	const char* letters = key ? key : "";

	return stock::hash_bytes ( letters, stock::length ( letters ), seed ^ stock::hash_of ( static_cast < uint64_t > ( index ) + HASH_THIRD ) );

}

const gui::node* gui::nodes_before ( const context& ui, uint64_t id ) {

	for ( const node& one : ui.previous )
		if ( one.id == id )
			return &one;

	return nullptr;

}

const gui::node* gui::nodes_find ( const context& ui, uint64_t id ) {

	for ( const node& one : ui.nodes )
		if ( one.id == id )
			return &one;

	return nullptr;

}

gui::node& gui::nodes_last ( context& ui ) {

	return ui.nodes.back ( );

}

bool gui::nodes_press ( context& ui, int32_t at ) {

	node& one = ui.nodes [ at ];
	bool started = ui.pointer.down && !ui.was_down;
	bool ended = !ui.pointer.down && ui.was_down;
	bool clicked = false;

	if ( one.hovered && started )
		ui.active = one.id;

	if ( ended && ui.active == one.id && one.hovered )
		clicked = true;

	one.pressed = ui.active == one.id && ui.pointer.down;

	return clicked;

}

bool gui::nodes_blocked ( const context& ui, int32_t parent ) {

	for ( const block& one : ui.blocks ) {

		if ( !input_hits ( ui.pointer, one.x, one.y, one.width, one.height ) )
			continue;

		bool inside = false;

		for ( int32_t at = parent; at != NODES_NONE && !inside; at = ui.nodes [ at ].parent )
			inside = ui.nodes [ at ].id == one.id;

		if ( !inside )
			return true;

	}

	return false;

}

bool gui::nodes_over_block ( const context& ui ) {

	for ( const block& one : ui.blocks )
		if ( input_hits ( ui.pointer, one.x, one.y, one.width, one.height ) )
			return true;

	return false;

}

gui::block gui::nodes_area ( const context& ui, float x, float y ) {

	block whole;

	for ( const block& one : ui.areas )
		if ( x >= one.x && y >= one.y && x < one.x + one.width && y < one.y + one.height )
			return one;

	whole.width = ui.width;
	whole.height = ui.height;

	return whole;

}

bool gui::nodes_hit ( const pointer_state& pointer, const node& one ) {

	return input_hits ( pointer, one.x, one.y, one.width, one.height ) && pointer.x >= one.clip_x && pointer.y >= one.clip_y && pointer.x < one.clip_right && pointer.y < one.clip_bottom;

}