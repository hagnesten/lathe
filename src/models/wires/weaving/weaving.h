#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "models/wires/files/files.h"
#include "models/wires/kinds/kinds.h"

#define WEAVING_DEEP_MOST 8
#define WEAVING_STEPS_MOST 4096
#define WEAVING_NAME_MOST 48
#define WEAVING_PICTURE "wires_picture"

namespace models {

	typedef bool ( *wire_reader ) ( void* given, const stock::text& path, stock::text& out );

	struct wire_usual {

		stock::text name;
		wire_setting setting = wire_setting::NONE;
		float values [ 4 ] = { };
		int32_t count = 0;
		stock::text picture;

	};

	struct woven {

		stock::text source;
		stock::list < wire_usual > usual;
		stock::text problem;
		uint64_t at = 0;

	};

	struct wire_step {

		uint64_t node = 0;
		int32_t number = -1;
		int32_t width = 1;

	};

	struct wire_shape {

		wire_kind kind;
		stock::list < stock::text > words;
		stock::text formula;
		stock::text import;

	};

	struct wire_words {

		stock::text result;
		stock::list < stock::text > names;
		stock::list < stock::text > values;
		stock::list < int32_t > widths;

	};

	struct wire_thread {

		wire_graph graph;
		const wire_node* user = nullptr;
		wire_thread* outer = nullptr;
		int32_t deep = 0;
		stock::list < wire_step > steps;
		stock::list < wire_thread* > inner;

	};

	struct wire_loom {

		wire_use use = wire_use::MATERIAL;
		wire_reader reader = nullptr;
		void* given = nullptr;
		stock::writer body;
		stock::list < wire_thread* > threads;
		stock::list < stock::text > needs;
		stock::list < stock::text > carved;
		int32_t steps = 0;
		woven* out = nullptr;

	};

	struct wire_socket {

		stock::text name;
		int32_t width = 1;

	};

	bool weaving_run ( const wire_graph& from, wire_use use, wire_reader reader, void* given, woven& out );

	bool weaving_shape ( const wire_node& of, wire_reader reader, void* given, wire_shape& out, stock::text& why );

	bool weaving_shape_formula ( const wire_node& of, wire_shape& out, stock::text& why );

	bool weaving_shape_function ( const wire_node& of, wire_reader reader, void* given, wire_shape& out, stock::text& why );

	bool weaving_formula ( wire_loom& loom, const wire_thread& thread, const wire_node& of, const wire_shape& shape, const wire_words& words, wire_step& out );

	void weaving_need ( wire_loom& loom, const stock::text& source );

	bool weaving_sockets ( const wire_node& of, wire_reader reader, void* given, stock::list < wire_socket >& inputs, stock::list < wire_socket >& outputs );

	bool weaving_fail ( wire_loom& loom, const wire_thread& thread, uint64_t node, const char* what, const stock::text& detail );

	wire_thread* weaving_thread ( wire_loom& loom, wire_thread* outer, const wire_node* user );

	void weaving_convert ( const stock::text& from, int32_t have, int32_t want, stock::writer& out );

	void weaving_numbers ( const float* values, int32_t count, stock::writer& out );

	stock::text weaving_type ( int32_t width );

	stock::text weaving_name ( const wire_node& of, wire_setting setting );

	bool weaving_name_fits ( const stock::text& name );

	int32_t weaving_width ( const wire_node& of );

	bool weaving_value ( wire_loom& loom, const wire_thread& thread, const wire_node& of, wire_setting setting, stock::text& out, int32_t& width );

	bool weaving_picture ( wire_loom& loom, const wire_thread& thread, const wire_node& of, wire_setting setting, stock::text& out );

	void weaving_steps ( const wire_loom& loom, const stock::text& place, wire_words& words );

	bool weaving_input ( wire_loom& loom, wire_thread& thread, const wire_node& of, const wire_input& input, stock::text& out, int32_t& width );

	bool weaving_output ( wire_loom& loom, wire_thread& thread, uint64_t node, const stock::text& output, stock::text& out, int32_t& width );

	bool weaving_part ( wire_loom& loom, wire_thread& thread, const wire_node& of, const stock::text& output, stock::text& out, int32_t& width );

	bool weaving_given ( wire_loom& loom, wire_thread& thread, const wire_node& of, stock::text& out, int32_t& width );

	bool weaving_inputs ( wire_loom& loom, wire_thread& thread, const wire_node& of, const wire_kind& kind, wire_step& out, wire_words& words );

	bool weaving_setting ( wire_loom& loom, wire_thread& thread, const wire_node& of, wire_setting setting, wire_step& out, wire_words& words );

	void weaving_write ( wire_loom& loom, const wire_kind& kind, int32_t width, const wire_words& words );

	bool weaving_levels ( wire_loom& loom, wire_thread& thread, const wire_node& of, const wire_kind& kind, const wire_words& words, wire_step& out );

	bool weaving_step ( wire_loom& loom, wire_thread& thread, const wire_node& of, const wire_shape& shape, wire_step& out );

	void weaving_fill ( const char* form, const stock::text& type, const stock::text& result, const stock::list < stock::text >& names, const stock::list < stock::text >& values, stock::writer& out );

	stock::text weaving_into ( wire_use use, const stock::text& input );

	bool weaving_end ( wire_loom& loom, wire_thread& thread, const wire_node& of );

}