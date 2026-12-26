#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "fonts/text/layout/layout.h"
#include "graphics/canvas/canvas.h"
#include "workshop/noting/noting.h"
#include "workshop/shell/shell.h"

#define NOTES_LETTERS 40
#define NOTES_WRAP 260.0f
#define NOTES_RISE 16.0f
#define NOTES_LEAN 10.0f
#define NOTES_DOT 5.0f
#define NOTES_POINT 2.5f
#define NOTES_REACH 8.0f
#define NOTES_STEM 1.5f
#define NOTES_GAP 3.0f
#define NOTES_RADIUS 4.0f
#define NOTES_NAME_WIDTH 160.0f
#define NOTES_AUTHOR_WIDTH 100.0f
#define NOTES_SWATCH 12.0f

namespace workshop {

	struct note_mark {

		uint64_t id = 0;
		float x = 0.0f;
		float y = 0.0f;
		float left = 0.0f;
		float top = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		float away = 0.0f;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		bool chosen = false;
		bool open = false;
		bool leaning = false;
		stock::text words;
		fonts::text_layout laid;

	};

	void views_notes ( shell& made );

	void views_notes_filter ( shell& made, const stock::list < scene_remark >& notes );

	void views_notes_row ( shell& made, const world::world& in, const scene_remark& note, int32_t index, stock::text& wanted );

	bool views_notes_place ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, note_mark& out );

	stock::text views_notes_short ( const stock::text& words );

	void views_notes_marks ( const shell& made, const world::world& in, float x, float y, float width, float height, stock::list < note_mark >& out );

	uint64_t views_notes_pick ( const shell& made, const world::world& in, float x, float y, float width, float height, float px, float py );

	void views_notes_draw ( const shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height );

}