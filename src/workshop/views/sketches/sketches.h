#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"
#include "play/sketches/sketches.h"
#include "workshop/shell/shell.h"

#define SKETCHES_NARROW 640.0f
#define SKETCHES_NAME 180.0f
#define SKETCHES_NAME_NARROW 120.0f
#define SKETCHES_SYSTEM 200.0f
#define SKETCHES_WHO 160.0f
#define SKETCHES_LEFT 84.0f
#define SKETCHES_COUNT_NARROW 48.0f
#define SKETCHES_CHOICE 200.0f
#define SKETCHES_CHOICE_NARROW 130.0f
#define SKETCHES_SIDE 104.0f
#define SKETCHES_ROWS 500

namespace workshop {

	void views_sketches ( shell& made );

	void views_sketches_bar ( shell& made, const play::sketches_state& of, bool narrow );

	void views_sketches_filter ( shell& made, const play::sketch_choice& choice );

	void views_sketches_names ( shell& made, const play::sketches_state& of, bool narrow );

	void views_sketches_drawn ( shell& made, const play::sketches_state& of, bool narrow );

	void views_sketches_cell ( shell& made, const char* words, float width, gui::tone ink );

	void views_sketches_row ( shell& made, const play::sketches_state& of, const play::sketch_seen& one, bool narrow, int32_t index );

	gui::glyph views_sketches_glyph ( lathe::sketch_kind kind );

	void views_sketches_solid ( const shell& made, const double* eye, const float* matrix, graphics::canvas& paint, float x, float y, float width, float height );

	void views_sketches_flat ( const shell& made, graphics::canvas& paint, float x, float y, float width, float height );

}