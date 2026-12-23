#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"

#define WIRES_ENDING ".wires"
#define WIRES_BYTES_MOST 262144
#define WIRES_NODES_MOST 512

namespace models {

	enum class wire_value : int32_t {

		NUMBERS,
		LINK,
		WORDS

	};

	struct wire_part {

		stock::text name;
		wire_value value = wire_value::NUMBERS;
		float numbers [ 4 ] = { };
		int32_t count = 0;
		uint64_t from = 0;
		stock::text words;

	};

	struct wire_node {

		uint64_t id = 0;
		stock::text kind;
		float place [ 2 ] = { };
		stock::list < wire_part > parts;

	};

	struct wire_graph {

		stock::list < wire_node > nodes;

	};

	bool wires_is ( const stock::text& path );

	const wire_node* wires_find ( const wire_graph& in, uint64_t id );

	wire_node* wires_find ( wire_graph& in, uint64_t id );

	const wire_part* wires_part ( const wire_node& of, const char* name );

	void wires_put ( wire_node& of, const wire_part& part );

	bool wires_clear ( wire_node& of, const char* name );

	uint64_t wires_free ( const wire_graph& in );

	bool wires_reaches ( const wire_graph& in, uint64_t from, uint64_t to );

	void wires_remove ( wire_graph& in, uint64_t id );

	bool wires_node_read ( const stock::lines_document& read, int32_t line, wire_graph& out, stock::text& why );

	bool wires_part_read ( const stock::lines_document& read, int32_t line, wire_part& out );

	bool wires_line_read ( const stock::lines_document& read, int32_t line, wire_graph& out, stock::text& why );

	bool wires_parse ( const char* letters, int32_t size, wire_graph& out, stock::text& why );

	stock::text wires_text ( const wire_graph& from );

}