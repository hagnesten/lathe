#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/mtlx/documents/documents.h"
#include "models/wires/files/files.h"

#define MTLX_STEPS_MOST 32768
#define MTLX_CHAIN_MOST 160
#define MTLX_NOTES_MOST 32
#define MTLX_FRAMES_MOST 1024

namespace models {

	enum class mtlx_math : int32_t {

		ADD,
		TAKE,
		TIMES,
		OVER,
		POWER,
		LEAST,
		MOST,
		ABOVE,
		WHOLE,
		LEFT,
		SIZE,
		ROOT,
		SINE,
		COSINE,
		COUNT

	};

	struct mtlx_math_row {

		const char* kind = nullptr;
		const char* first = nullptr;
		const char* second = nullptr;
		const char* output = nullptr;

	};

	struct mtlx_value {

		bool fixed = true;
		bool placed = false;
		bool bump = false;
		int32_t count = 1;
		float numbers [ 4 ] = { };
		uint64_t node = 0;
		stock::text output;

	};

	struct mtlx_frame {

		const mtlx_graph* graph = nullptr;
		const mtlx_node* user = nullptr;
		const mtlx_definition* definition = nullptr;
		int32_t outer = -1;

	};

	struct mtlx_known {

		int32_t frame = 0;
		const mtlx_node* node = nullptr;
		stock::text output;
		mtlx_value value;
		bool working = true;

	};

	struct mtlx_weave {

		const mtlx_document* from = nullptr;
		wire_graph graph;
		stock::list < mtlx_frame > frames;
		stock::list < mtlx_known > known;
		stock::list < stock::text > notes;
		stock::list < stock::text > pictures;
		int32_t steps = 0;
		int32_t chain = 0;
		bool clamped = false;
		stock::text why;

	};

	extern const mtlx_math_row mtlx_math_rows [ static_cast < int32_t > ( mtlx_math::COUNT ) ];

	void mtlx_begin ( const mtlx_document& from, mtlx_weave& out );

	void mtlx_note ( mtlx_weave& weave, const char* first, const stock::text& name, const char* last = "" );

	mtlx_value mtlx_number ( float value );

	mtlx_value mtlx_numbers ( float x, float y, float z );

	mtlx_value mtlx_numbers ( float x, float y, float z, float w );

	mtlx_value mtlx_pair ( float x, float y );

	float mtlx_at ( const mtlx_value& of, int32_t part );

	bool mtlx_is_number ( const mtlx_value& of, float number );

	mtlx_value mtlx_emit ( mtlx_weave& weave, wire_node& node, const char* output, int32_t count );

	void mtlx_give ( mtlx_weave& weave, wire_node& node, const char* name, const mtlx_value& value );

	void mtlx_say ( wire_node& node, const char* name, const stock::text& words );

	mtlx_value mtlx_real ( mtlx_weave& weave, const mtlx_value& of );

	mtlx_value mtlx_do ( mtlx_weave& weave, mtlx_math what, const mtlx_value& a, const mtlx_value& b = mtlx_value ( ) );

	double mtlx_count ( mtlx_math what, double a, double b );

	bool mtlx_slide ( mtlx_math what, const mtlx_value& a, const mtlx_value& b, mtlx_value& out );

	mtlx_value mtlx_mix ( mtlx_weave& weave, const mtlx_value& from, const mtlx_value& to, const mtlx_value& share );

	mtlx_value mtlx_hold ( mtlx_weave& weave, const mtlx_value& a, const mtlx_value& least, const mtlx_value& most );

	mtlx_value mtlx_dot ( mtlx_weave& weave, const mtlx_value& a, const mtlx_value& b );

	mtlx_value mtlx_part ( mtlx_weave& weave, const mtlx_value& of, int32_t part );

	mtlx_value mtlx_join ( mtlx_weave& weave, const mtlx_value* parts, int32_t count );

	mtlx_value mtlx_sized ( mtlx_weave& weave, const mtlx_value& of, int32_t count );

	mtlx_value mtlx_swizzle ( mtlx_weave& weave, const mtlx_value& of, const stock::text& letters );

	int32_t mtlx_width ( const stock::text& type );

	mtlx_value mtlx_parse ( mtlx_weave& weave, const mtlx_input& from );

	mtlx_value mtlx_colored ( mtlx_weave& weave, const mtlx_value& of, const stock::text& space, bool decoded );

	bool mtlx_curved ( const stock::text& space );

	int32_t mtlx_frame_of ( mtlx_weave& weave, const mtlx_frame& wanted );

	mtlx_value mtlx_follow ( mtlx_weave& weave, int32_t frame, const mtlx_input& from, const mtlx_value& fallback );

	mtlx_value mtlx_ask ( mtlx_weave& weave, int32_t frame, const mtlx_node& of, const char* name, const mtlx_value& fallback );

	mtlx_input mtlx_settle ( const mtlx_weave& weave, int32_t frame, const mtlx_node& of, const char* name );

	mtlx_value mtlx_body_value ( mtlx_weave& weave, int32_t frame, const stock::text& output, const mtlx_value& fallback );

	mtlx_value mtlx_node_value ( mtlx_weave& weave, int32_t frame, const mtlx_node& of, const stock::text& output );

}