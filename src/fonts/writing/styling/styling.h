#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "fonts/file/face/face.h"
#include "fonts/file/glyf/glyf.h"
#include "fonts/file/view/view.h"
#include "fonts/writing/builder/builder.h"

#define STYLING_AXES_MOST 64
#define STYLING_NAMES_MOST 24
#define STYLING_BYTES_MOST 134217728
#define STYLING_STEPS_MOST 268435456
#define STYLING_FACES_MOST 256
#define STYLING_PHANTOMS 4
#define STYLING_PART_TAUGHT 0x0100
#define STYLING_MEASURES 10
#define STYLING_TUPLE_COUNT 0x0FFF
#define STYLING_SHARED_POINTS 0x8000
#define STYLING_OWN_PEAK 0x8000
#define STYLING_BETWEEN 0x4000
#define STYLING_OWN_POINTS 0x2000
#define STYLING_VARIES 0x8000

namespace fonts {

	struct styling_axis {

		uint32_t name = 0;
		double least = 0.0;
		double normal = 0.0;
		double most = 0.0;
		double value = 0.0;
		double at = 0.0;

	};

	struct styling_point {

		double x = 0.0;
		double y = 0.0;

	};

	struct styling_measure {

		const char* measure = nullptr;
		const char* table = nullptr;
		int32_t at = 0;

	};

	struct styling {

		view file;
		int32_t index = 0;
		int64_t directory = 0;
		face from;
		stock::list < styling_axis > axes;
		stock::list < int32_t > advances;
		stock::list < int32_t > bearings;
		int64_t steps = 0;

	};

	int64_t styling_directory ( const view& file, int32_t index );

	view styling_table ( const styling& made, const char* name );

	void styling_axes ( styling& made );

	stock::text styling_plain ( const stock::text& name );

	bool styling_same ( const stock::text& a, const stock::text& b );

	bool styling_named ( styling& made, const stock::text& name );

	bool styling_set ( styling& made, const stock::text& word );

	void styling_names ( const view& file, stock::list < stock::text >& out );

	bool styling_find ( const view& file, const stock::text& style, styling& made, stock::text& why );

	void styling_settle ( styling& made );

	bool styling_moved ( const styling& made );

	double styling_share ( const styling& made, const view& peak, const view& low, const view& high );

	bool styling_points ( const view& from, int64_t& at, int32_t count, stock::list < int32_t >& out, bool& all );

	bool styling_steps ( const view& from, int64_t& at, int32_t count, stock::list < int32_t >& out );

	double styling_between ( double at, double from_a, double from_b, double step_a, double step_b );

	void styling_fill ( const stock::list < styling_point >& points, const stock::list < int32_t >& ends, const stock::list < uint8_t >& told, stock::list < styling_point >& moves );

	bool styling_moves ( styling& made, uint32_t glyph, const stock::list < styling_point >& points, const stock::list < int32_t >& ends, stock::list < styling_point >& moves );

	void styling_corner ( stock::list < uint8_t >& flags, stock::list < uint8_t >& out, int32_t step, uint32_t brief, uint32_t same );

	void styling_simple ( const glyf_shape& shape, stock::list < uint8_t >& out );

	bool styling_glyph ( styling& made, uint32_t glyph, stock::list < uint8_t >& out );

	bool styling_glyphs ( styling& made, stock::list < uint8_t >& glyf, stock::list < uint8_t >& loca );

	double styling_region ( const styling& made, const view& regions, int64_t region );

	double styling_stored ( const styling& made, const view& store, uint32_t outer, uint32_t inner );

	void styling_add ( stock::list < uint8_t >& bytes, int32_t at, double amount );

	void styling_measures ( const styling& made, uint32_t name, stock::list < uint8_t >& bytes );

	void styling_value ( const styling& made, const view& store, uint32_t form, int64_t base, int64_t at, stock::list < uint8_t >& bytes );

	bool styling_kerning ( styling& made, stock::list < uint8_t >& bytes );

	bool styling_dropped ( uint32_t name );

	bool styling_write ( const view& file, const stock::text& style, stock::list < uint8_t >& out, stock::text& why );

}