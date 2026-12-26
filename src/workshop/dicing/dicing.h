#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "play/cels/reading/reading.h"
#include "workshop/actions/actions.h"
#include "workshop/cels/cels.h"

#define DICING_SIDE 32
#define DICING_APART 2
#define DICING_LEAST 4

namespace workshop {

	enum class dicing_hold : int32_t {

		NONE,
		MOVE,
		DRAW,
		SHEET,
		PIVOT,
		BORDER

	};

	struct dicing_row {

		void* owner = nullptr;
		int32_t cell = 0;

	};

	struct dicing_view {

		bool open = false;
		stock::text sheet;
		bool panning = false;
		int32_t picked = 0;
		int32_t shown = -1;
		int32_t over_at = -1;
		int32_t sized [ 2 ] = { };
		float zoom = 0.0f;
		float moved [ 2 ] = { };
		float last [ 2 ] = { };
		dicing_hold hold = dicing_hold::NONE;
		int32_t sides = 0;
		float from [ 2 ] = { };
		stock::list < dicing_row > rows;
		play::cel_cell cell;
		stock::vector4 border;
		stock::vector2 pivot;
		bool gaps = true;
		int32_t width = DICING_SIDE;
		int32_t height = DICING_SIDE;
		int32_t margin = 0;
		int32_t spacing = 0;
		int32_t apart = DICING_APART;
		int32_t least = DICING_LEAST;

	};

	void dicing_register ( action_registry& registry );

	bool dicing_picture ( action_context& at, const cels_edit& edit, image::picture& out, action_result& said );

	bool dicing_size ( action_context& at, cels_edit& edit, image::picture& plain, action_result& out );

	bool dicing_open ( action_context& at, cels_edit& edit, image::picture& plain, action_result& out );

	int32_t dicing_whole ( const action_values& given, const char* name, int32_t fallback );

	int32_t dicing_find ( const play::cel_sheet& from, const char* cell, action_result& out );

	stock::text dicing_name ( const play::cel_sheet& from, int32_t cell );

	void dicing_loosen ( play::cel_sheet& into, int32_t width, int32_t height );

	bool dicing_grid ( const image::picture& from, const play::cel_cell& first, int32_t margin, int32_t spacing, bool empty, stock::list < play::cel_cell >& out );

	bool dicing_gaps ( const image::picture& from, int32_t apart, int32_t least, stock::list < play::cel_cell >& out );

	int64_t dicing_area ( const play::cel_cell& of );

	int64_t dicing_shared ( const play::cel_cell& a, const play::cel_cell& b );

	void dicing_carry ( const play::cel_sheet& before, play::cel_sheet& into );

	void dicing_steps ( play::cel_sheet& into, const stock::list < int32_t >& places );

	void dicing_names ( play::cel_sheet& into, const stock::text& stem );

	void dicing_scale ( action_context& at, const cels_edit& edit, const action_values& given, play::cel_sheet& into );

	void dicing_border_fit ( play::cel_sheet& into, int32_t cell );

	bool dicing_cut ( action_context& at, const action_values& given, action_result& out );

	bool dicing_cell ( action_context& at, const action_values& given, action_result& out );

	bool dicing_border ( action_context& at, const action_values& given, action_result& out );

	bool dicing_remove ( action_context& at, cels_edit& edit, const char* cell, action_result& out );

	bool dicing_place ( action_context& at, const action_values& given, action_result& out );

	uint64_t dicing_wearer ( const action_context& at, const stock::text& file );

	bool dicing_beside ( const action_context& at, const stock::text& file, stock::text& picture, image::picture& out );

	bool dicing_show ( action_context& at, const action_values& given, action_result& out );

}