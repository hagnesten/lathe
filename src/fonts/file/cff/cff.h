#pragma once

#include "stock/essentials/integers/integers.h"
#include "fonts/file/view/view.h"
#include "fonts/outline/path/path.h"

#define CFF_STACK_MOST 513
#define CFF_CALLS_DEEPEST 10
#define CFF_STEMS_MOST 96
#define CFF_NEWER 2
#define CFF_STORE_SIZE 32
#define CFF_ESCAPE 1200
#define CFF_CHARSET 15
#define CFF_CHAR_STRINGS 17
#define CFF_PRIVATE 18
#define CFF_SUBRS 19
#define CFF_DEFAULT_WIDTH 20
#define CFF_NOMINAL_WIDTH 21
#define CFF_CHOICE 22
#define CFF_BLEND 23
#define CFF_STORE 24
#define CFF_CHAR_STRING_TYPE 1206
#define CFF_ROS 1230
#define CFF_FONT_DICTS 1236
#define CFF_FONT_SELECT 1237
#define CFF_FONT_DICTS_MOST 256

namespace fonts {

	struct cff_index {

		view whole;
		int32_t count = 0;
		int32_t offset_size = 0;
		int32_t head = 2;
		int64_t data_at = 0;
		int64_t size = 0;

	};

	struct cff_private {

		cff_index subrs;
		float default_width = 0.0f;
		float nominal_width = 0.0f;
		int32_t choice = 0;

	};

	struct cff_font {

		view table;
		cff_index global_subrs;
		cff_index char_strings;
		cff_index font_dicts;
		cff_private main;
		view font_select;
		view store;
		const float* shares = nullptr;
		int32_t share_count = 0;
		bool cid = false;
		bool newer = false;

	};

	struct cff_run {

		const cff_font* font = nullptr;
		const cff_private* local = nullptr;
		outline* out = nullptr;
		float stack [ CFF_STACK_MOST ] = { };
		float store [ CFF_STORE_SIZE ] = { };
		int32_t depth = 0;
		int32_t stems = 0;
		int32_t choice = 0;
		uint32_t seed = 0;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		bool width_done = false;
		bool open = false;
		bool ended = false;

	};

	bool cff_index_read ( const view& table, int64_t at, cff_index& out, bool newer = false );

	view cff_index_item ( const cff_index& index, int32_t item );

	uint32_t cff_offset ( const view& bytes, int64_t at, int32_t size );

	double cff_real ( const view& bytes, int64_t& at );

	int32_t cff_dict_find ( const view& dict, int32_t wanted, double* operands );

	bool cff_private_read ( const view& table, const view& dict, cff_private& out, bool newer = false );

	bool cff_open ( const view& table, cff_font& out );

	bool cff_open_newer ( const view& table, cff_font& out );

	int32_t cff_bias ( int32_t count );

	int32_t cff_font_dict ( const cff_font& font, uint32_t glyph );

	void cff_take_width ( cff_run& run, bool extra );

	void cff_move ( cff_run& run, float dx, float dy );

	void cff_line ( cff_run& run, float dx, float dy );

	void cff_curve ( cff_run& run, float dx1, float dy1, float dx2, float dy2, float dx3, float dy3 );

	bool cff_curves ( cff_run& run, int32_t op );

	bool cff_flex ( cff_run& run, int32_t op );

	bool cff_arithmetic ( cff_run& run, int32_t op );

	bool cff_blend ( cff_run& run );

	bool cff_execute ( cff_run& run, const view& code, int32_t depth );

	bool cff_outline ( const cff_font& font, uint32_t glyph, outline& out, float& width );

}