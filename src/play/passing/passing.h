#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/packing/packing.h"
#include "sdk/lathe/lathe.h"
#include "animation/skeletal/gestures/gestures.h"
#include "animation/skeletal/shelf/shelf.h"

#define PASSING_GESTURE_BITS 7
#define PASSING_SECTION_BITS 5

static_assert ( GESTURES_MOST <= 1 << PASSING_GESTURE_BITS );
static_assert ( GESTURES_SECTIONS_MOST <= 1 << PASSING_SECTION_BITS );

namespace play {

	struct passing_place {

		int32_t gesture = -1;
		int32_t section = -1;

	};

	passing_place passing_find ( const animation::machine& made, uint32_t gesture, uint32_t section );

	void passing_write ( const animation::machine& made, const lathe::gesture_3d& run, stock::pack_writer& out );

	void passing_write_section ( const passing_place& at, stock::pack_writer& out );

	bool passing_read ( const animation::shelf_model& model, const animation::machine& made, stock::pack_reader& from, lathe::gesture_3d& run );

	void passing_read_section ( const animation::machine& made, stock::pack_reader& from, uint32_t& gesture, uint32_t& section );

	float passing_read_time ( const animation::shelf_model& model, const animation::machine& made, uint32_t gesture, uint32_t section, stock::pack_reader& from );

	bool passing_going ( const lathe::gesture_3d& run );

	void passing_step ( const animation::shelf_model& model, const animation::machine& made, float step, lathe::gesture_3d& run );

	bool passing_close ( const lathe::gesture_3d& a, const lathe::gesture_3d& b, float time, float fade );

}