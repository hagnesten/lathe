#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"

#define CEL_SIDE_MOST 256
#define CEL_PIXELS_MOST 65536
#define CEL_CELLS_MOST 4096
#define CEL_CLIPS_MOST 512
#define CEL_STEPS_MOST 1024
#define CEL_LOOKS_MOST 256
#define CEL_POINTS_MOST 32
#define CEL_CORNERS_MOST 32
#define CEL_NAME_MOST 63
#define CEL_RATE_MOST 1000.0
#define CEL_HOLD_MOST 1000.0
#define CEL_NONE -1

namespace play {

	enum class cel_way : int32_t {

		LOOP,
		ONCE,
		SWING

	};

	struct cel_cell {

		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 1;
		int32_t height = 1;

	};

	struct cel_point {

		stock::text name;
		stock::vector2 at = { 0.5f, 0.5f };
		float turn = 0.0f;

	};

	struct cel_frame {

		stock::text name;
		uint32_t key = 0;
		bool pivoted = false;
		bool bordered = false;
		stock::vector4 border;
		stock::vector2 pivot = { 0.5f, 0.5f };
		stock::list < cel_point > points;
		stock::list < stock::vector2 > shape;

	};

	struct cel_look {

		stock::text name;
		stock::text picture;
		stock::text normals;

	};

	struct cel_step {

		int32_t frame = 0;
		float hold = 1.0f;
		stock::text event;

	};

	struct cel_clip {

		stock::text name;
		uint32_t key = 0;
		float rate = 12.0f;
		cel_way way = cel_way::LOOP;
		stock::list < cel_step > steps;
		stock::list < int32_t > path;
		stock::list < float > starts;
		float length = 0.0f;

	};

	struct cel_sheet {

		int32_t columns = 1;
		int32_t rows = 1;
		int32_t width = 0;
		int32_t height = 0;
		float pixels = 0.0f;
		stock::list < cel_cell > cells;
		stock::list < cel_look > looks;
		stock::list < cel_frame > frames;
		stock::list < cel_clip > clips;

	};

	bool cel_parse ( const char* letters, int32_t size, cel_sheet& out, stock::text& why );

	const char* cel_line ( const stock::lines_document& read, int32_t line, cel_sheet& out );

	const char* cel_sheet_line ( const stock::lines_document& read, int32_t line, cel_sheet& out );

	const char* cel_cell_line ( const stock::lines_document& read, int32_t line, cel_sheet& out );

	const char* cel_look_line ( const stock::lines_document& read, int32_t line, cel_sheet& out );

	const char* cel_frame_line ( const stock::lines_document& read, int32_t line, cel_sheet& out );

	const char* cel_name_line ( const stock::lines_document& read, int32_t line, int32_t frame, cel_sheet& out );

	const char* cel_border_line ( const stock::lines_document& read, int32_t line, int32_t frame, cel_sheet& out );

	cel_cell cel_cell_at ( const cel_sheet& from, int32_t frame );

	const char* cel_shape_line ( const stock::lines_document& read, int32_t line, cel_frame& into );

	const char* cel_clip_line ( const stock::lines_document& read, int32_t line, cel_sheet& out );

	const char* cel_step_line ( const stock::lines_document& read, int32_t line, cel_sheet& out );

	bool cel_name ( const stock::lines_document& read, int32_t line, int32_t at, stock::text& out );

	const char* cel_way_word ( cel_way way );

	int32_t cel_frame_count ( const cel_sheet& from );

	cel_frame& cel_frame_at ( cel_sheet& into, int32_t frame );

	void cel_plan ( cel_clip& clip );

	void cel_write ( const cel_sheet& from, stock::lines_writer& out );

	void cel_write_frame ( const cel_frame& from, int32_t frame, stock::lines_writer& out );

	void cel_write_clip ( const cel_clip& from, stock::lines_writer& out );

	bool cel_step_plain ( const cel_step& step );

}