#pragma once

#include "basics.h"
#include "input.h"
#include "graphics.h"
#include "ui.h"
#include "registry.h"
#include "engine.h"
#include "math.h"
#include "world.h"
#include "controls.h"

namespace lathe {

	struct ui {

		context* at = nullptr;

		bool add ( const ui_item& item, ui_result* out = nullptr ) const {

			ui_result ignored;

			return at->calls->ui_add && at->calls->ui_add ( at, &item, out ? out : &ignored );

		}

		void open ( ui_kind kind, const char* key, int32_t index = 0, float width = 0.0f, float height = 0.0f ) const {

			ui_item made;

			made.kind = kind;
			made.key = key;
			made.index = index;
			made.width = width;
			made.height = height;
			add ( made );

		}

		void panel ( const char* key, int32_t index = 0 ) const {

			open ( ui_kind::PANEL, key, index );

		}

		void row ( const char* key, int32_t index = 0 ) const {

			open ( ui_kind::ROW, key, index );

		}

		void column ( const char* key, int32_t index = 0 ) const {

			open ( ui_kind::COLUMN, key, index );

		}

		void grid ( const char* key, float cell_width, float cell_height, int32_t index = 0 ) const {

			open ( ui_kind::GRID, key, index, cell_width, cell_height );

		}

		void scroller ( const char* key, int32_t index = 0 ) const {

			open ( ui_kind::SCROLLER, key, index );

		}

		bool tip ( const char* words ) const {

			ui_item made;

			made.kind = ui_kind::TIP;
			made.key = "tip";

			if ( !add ( made ) )
				return false;

			label ( words, 0, "words" );
			end ( );

			return true;

		}

		bool tip_panel ( const char* key = "tip" ) const {

			ui_item made;

			made.kind = ui_kind::TIP;
			made.key = key;

			return add ( made );

		}

		bool menu ( const char* key = "menu", bool open = false ) const {

			ui_item made;

			made.kind = ui_kind::MENU;
			made.key = key;
			made.value = open ? 1.0f : 0.0f;

			return add ( made );

		}

		bool drag ( const char* group, int32_t value ) const {

			ui_item made;

			made.kind = ui_kind::DRAG;
			made.key = group;
			made.index = value;

			return add ( made );

		}

		bool drop ( const char* group, int32_t& value, bool* over = nullptr ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::DROP;
			made.key = group;

			bool dropped = add ( made, &got );

			if ( over )
				*over = got.hovered;

			if ( dropped )
				value = got.first;

			return dropped;

		}

		bool dragged ( const char* group, int32_t& value ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::DRAGGED;
			made.key = group;

			bool shown = add ( made, &got );

			if ( shown )
				value = got.first;

			return shown;

		}

		bool find ( entity of, vector3 lift, ui_spot& out, entity camera = entity ( ) ) const {

			ui_spot_ask ask;

			ask.of = of;
			ask.camera = camera;
			ask.place = { static_cast < double > ( lift.x ), static_cast < double > ( lift.y ), static_cast < double > ( lift.z ) };

			return of.valid ( ) && at->calls->ui_find && at->calls->ui_find ( at, &ask, &out );

		}

		bool find ( vector3d place, ui_spot& out, entity camera = entity ( ) ) const {

			ui_spot_ask ask;

			ask.camera = camera;
			ask.place = place;

			return at->calls->ui_find && at->calls->ui_find ( at, &ask, &out );

		}

		bool marker ( const char* key, const ui_spot& spot, bool edge = false, int32_t index = 0, bool* outside = nullptr ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::MARKER;
			made.key = key;
			made.index = index;
			made.width = spot.at.x;
			made.height = spot.at.y;
			made.value = edge ? 1.0f : 0.0f;

			if ( ( !edge && !spot.seen ) || !add ( made, &got ) )
				return false;

			if ( outside )
				*outside = got.value != 0.0f;

			return true;

		}

		bool marker ( const char* key, entity of, vector3 lift = vector3 ( ), bool edge = false, int32_t index = 0, bool* outside = nullptr ) const {

			ui_spot spot;

			return find ( of, lift, spot ) && marker ( key, spot, edge, index, outside );

		}

		bool prompt ( const char* action, float size = 0.0f, int32_t index = 0 ) const {

			ui_item made;

			made.kind = ui_kind::PROMPT;
			made.key = action;
			made.index = index;
			made.width = size;

			return add ( made );

		}

		const char* prompt_words ( const char* action ) const {

			return at->calls->ui_prompt ? at->calls->ui_prompt ( at, action, nullptr ) : "";

		}

		ui_device device ( ) const {

			int32_t used = 0;

			if ( at->calls->ui_prompt )
				at->calls->ui_prompt ( at, nullptr, &used );

			return static_cast < ui_device > ( used );

		}

		const char* page ( const char* file, entity about = entity ( ), int32_t* index = nullptr, const char* given = nullptr ) const {

			ui_page_ask ask;
			ui_page_told told;

			ask.file = file;
			ask.given = given;
			ask.about = about;

			if ( at->calls->ui_page )
				at->calls->ui_page ( at, &ask, &told );

			if ( index )
				*index = told.index;

			return told.clicked;

		}

		bool list ( const char* key, int32_t count, float row_height, int32_t& first, int32_t& last, int32_t index = 0 ) const {

			return tiles ( key, count, 0, row_height, first, last, index );

		}

		bool tiles ( const char* key, int32_t count, int32_t across, float cell_height, int32_t& first, int32_t& last, int32_t index = 0 ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::LIST;
			made.key = key;
			made.index = index;
			made.value = static_cast < float > ( across );
			made.height = cell_height;
			made.edit_size = count;

			bool added = add ( made, &got );

			first = got.first;
			last = got.last;

			return added;

		}

		void end ( ) const {

			open ( ui_kind::END, nullptr );

		}

		void space ( float weight = 1.0f, int32_t index = 0 ) const {

			ui_item made;

			made.kind = ui_kind::SPACE;
			made.key = "space";
			made.index = index;
			made.value = weight;
			add ( made );

		}

		void label ( const char* words, int32_t index = 0, const char* key = nullptr ) const {

			ui_item made;

			made.kind = ui_kind::LABEL;
			made.key = key;
			made.words = words;
			made.index = index;
			add ( made );

		}

		const char* rich ( const char* words, int32_t index = 0, const char* key = nullptr ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::RICH;
			made.key = key;
			made.words = words;
			made.index = index;

			return add ( made, &got ) && got.clicked ? got.link : nullptr;

		}

		void flow ( const char* key, int32_t index = 0 ) const {

			ui_item made;

			made.kind = ui_kind::FLOW;
			made.key = key;
			made.index = index;
			add ( made );

		}

		bool button ( const char* words, int32_t index = 0, const char* key = nullptr ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::BUTTON;
			made.key = key;
			made.words = words;
			made.index = index;

			return add ( made, &got ) && got.clicked;

		}

		bool check ( const char* words, bool& value, int32_t index = 0, const char* key = nullptr ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::CHECK;
			made.key = key;
			made.words = words;
			made.index = index;
			made.value = value ? 1.0f : 0.0f;

			if ( !add ( made, &got ) || !got.changed )
				return false;

			value = got.value != 0.0f;

			return true;

		}

		bool slider ( const char* key, float& value, float least, float most, int32_t index = 0 ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::SLIDER;
			made.key = key;
			made.index = index;
			made.value = value;
			made.least = least;
			made.most = most;

			if ( !add ( made, &got ) || !got.changed )
				return false;

			value = got.value;

			return true;

		}

		bool field ( const char* key, char* text, int32_t size, int32_t index = 0 ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::FIELD;
			made.key = key;
			made.index = index;
			made.edit = text;
			made.edit_size = size;

			return add ( made, &got ) && got.changed;

		}

		void picture ( const char* path, float width, float height, int32_t index = 0 ) const {

			ui_item made;

			made.kind = ui_kind::PICTURE;
			made.key = path;
			made.words = path;
			made.index = index;
			made.width = width;
			made.height = height;
			add ( made );

		}

		void progress ( const char* key, float amount, int32_t index = 0 ) const {

			ui_item made;

			made.kind = ui_kind::PROGRESS;
			made.key = key;
			made.index = index;
			made.value = amount;
			add ( made );

		}

		bool control ( const char* action, bool pad = false, int32_t index = 0 ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::CONTROL;
			made.key = action;
			made.index = index;
			made.value = pad ? 1.0f : 0.0f;

			return add ( made, &got ) && got.value != 0.0f;

		}

		void controls ( const char* key = "controls" ) const {

			open ( ui_kind::CONTROLS, key );

		}

		bool thumb_stick ( const char* action, float size = 0.0f, int32_t index = 0 ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::THUMB_STICK;
			made.key = action;
			made.index = index;
			made.width = size;

			return add ( made, &got ) && got.value != 0.0f;

		}

		bool thumb_button ( const char* action, const char* words, float size = 0.0f, int32_t index = 0 ) const {

			ui_item made;
			ui_result got;

			made.kind = ui_kind::THUMB_BUTTON;
			made.key = action;
			made.words = words;
			made.index = index;
			made.width = size;

			return add ( made, &got ) && got.value != 0.0f;

		}

		void controls_reset ( const char* action = nullptr ) const {

			stack ( ui_verb::RESET, action );

		}

		void set ( ui_property what, float a, float b = 0.0f, float c = 0.0f, float d = 0.0f ) const {

			const float values [ 4 ] = { a, b, c, d };

			if ( at->calls->ui_set )
				at->calls->ui_set ( at, what, values, 4 );

		}

		void anchor ( ui_anchor where, float dx = 0.0f, float dy = 0.0f ) const {

			int32_t place = static_cast < int32_t > ( where );

			if ( place >= 0 && place < 9 )
				set ( ui_property::ANCHOR, static_cast < float > ( place % 3 ) * 0.5f, static_cast < float > ( place / 3 ) * 0.5f, dx, dy );

		}

		void anchor_at ( float x, float y, float dx = 0.0f, float dy = 0.0f ) const {

			set ( ui_property::ANCHOR, x, y, dx, dy );

		}

		void stretch ( bool across = true, bool down = false ) const {

			set ( ui_property::STRETCH, across ? 1.0f : 0.0f, down ? 1.0f : 0.0f );

		}

		void bleed ( ) const {

			set ( ui_property::BLEED, 1.0f );

		}

		void enabled ( bool on ) const {

			set ( ui_property::ENABLED, on ? 1.0f : 0.0f );

		}

		void text_size ( float times ) const {

			set ( ui_property::TEXT_SIZE, times );

		}

		void color_vision ( ui_vision kind, float strength = 1.0f ) const {

			set ( ui_property::COLOR_VISION, static_cast < float > ( kind ), strength );

		}

		void captions ( ui_captions shown ) const {

			set ( ui_property::CAPTIONS, static_cast < float > ( shown ) );

		}

		bool style ( const char* name ) const {

			return at->calls->ui_style && at->calls->ui_style ( at, name );

		}

		bool screen ( const char* name, int32_t index = 0 ) const {

			ui_item made;

			made.kind = ui_kind::SCREEN;
			made.key = name;
			made.index = index;

			return add ( made );

		}

		int32_t stack ( ui_verb verb, const char* name = nullptr ) const {

			return at->calls->ui_stack ? at->calls->ui_stack ( at, verb, name ) : 0;

		}

		void push ( const char* name ) const {

			stack ( ui_verb::PUSH, name );

		}

		void pop ( ) const {

			stack ( ui_verb::POP );

		}

		bool top ( const char* name ) const {

			return stack ( ui_verb::TOP, name ) != 0;

		}

		bool back ( ) const {

			return stack ( ui_verb::BACK ) != 0;

		}

		int32_t depth ( ) const {

			return stack ( ui_verb::DEPTH );

		}

		const char* say_with ( const char* key, const ui_argument* given, int32_t given_count, bool counted, int64_t amount ) const {

			return at->calls->ui_say ? at->calls->ui_say ( at, key, given, given_count, counted, amount ) : key;

		}

		const char* say ( const char* key ) const {

			return say_with ( key, nullptr, 0, false, 0 );

		}

		const char* say ( const char* key, ui_argument a ) const {

			const ui_argument given [ 1 ] = { a };

			return say_with ( key, given, 1, false, 0 );

		}

		const char* say ( const char* key, ui_argument a, ui_argument b ) const {

			const ui_argument given [ 2 ] = { a, b };

			return say_with ( key, given, 2, false, 0 );

		}

		const char* say ( const char* key, ui_argument a, ui_argument b, ui_argument c ) const {

			const ui_argument given [ 3 ] = { a, b, c };

			return say_with ( key, given, 3, false, 0 );

		}

		const char* plural ( const char* key, int64_t amount ) const {

			const ui_argument given [ 1 ] = { ui_argument ( amount ) };

			return say_with ( key, given, 1, true, amount );

		}

		const char* plural ( const char* key, int64_t amount, ui_argument b ) const {

			const ui_argument given [ 2 ] = { ui_argument ( amount ), b };

			return say_with ( key, given, 2, true, amount );

		}

		const char* language ( const char* code = nullptr ) const {

			return at->calls->ui_language ? at->calls->ui_language ( at, code ) : "";

		}

		const char* capitals ( const char* words ) const {

			return at->calls->ui_case ? at->calls->ui_case ( at, words, true ) : words;

		}

		const char* small_letters ( const char* words ) const {

			return at->calls->ui_case ? at->calls->ui_case ( at, words, false ) : words;

		}

		int32_t order ( const char* a, const char* b ) const {

			return at->calls->ui_order ? at->calls->ui_order ( at, a, b ) : 0;

		}

		void columns ( const char* key, int32_t count, float cell_height = 0.0f, int32_t index = 0 ) const {

			ui_item made;

			made.kind = ui_kind::GRID;
			made.key = key;
			made.index = index;
			made.value = static_cast < float > ( count );
			made.height = cell_height;
			add ( made );

		}

		void size ( float width, float height ) const {

			set ( ui_property::SIZE, width, height );

		}

		void grow ( float weight = 1.0f ) const {

			set ( ui_property::GROW, weight );

		}

		void align ( ui_align how ) const {

			set ( ui_property::ALIGN, static_cast < float > ( static_cast < int32_t > ( how ) ) );

		}

		void gap ( float amount ) const {

			set ( ui_property::GAP, amount );

		}

		void padding ( float amount ) const {

			set ( ui_property::PADDING, amount );

		}

		bool press ( const char* action ) const {

			return at->calls->ui_press && at->calls->ui_press ( at, action );

		}

	};

}