#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/formats/xml/xml.h"
#include "stock/strings/text/text.h"

#define MTLX_ENDING ".mtlx"
#define MTLX_BYTES_MOST 67108864
#define MTLX_NODES_MOST 65536
#define MTLX_INPUTS_MOST 256
#define MTLX_INCLUDES_MOST 32
#define MTLX_DEEP_MOST 64

namespace models {

	typedef bool ( *mtlx_reader ) ( void* given, const stock::text& path, stock::list < char >& out );

	struct mtlx_input {

		stock::text name;
		stock::text type;
		stock::text value;
		stock::text node;
		stock::text graph;
		stock::text output;
		stock::text outer;
		stock::text channels;
		stock::text space;
		bool given = false;

	};

	struct mtlx_node {

		stock::text name;
		stock::text kind;
		stock::text type;
		stock::text definition;
		stock::list < mtlx_input > inputs;

	};

	struct mtlx_graph {

		stock::text name;
		stock::text definition;
		stock::list < mtlx_input > inputs;
		stock::list < mtlx_input > outputs;
		stock::list < mtlx_node > nodes;

	};

	struct mtlx_definition {

		stock::text name;
		stock::text node;
		stock::text type;
		stock::text graph;
		stock::list < mtlx_input > inputs;

	};

	struct mtlx_scope {

		stock::text prefix;
		stock::text space;
		stock::text home;

	};

	struct mtlx_document {

		mtlx_graph top;
		stock::list < mtlx_graph > graphs;
		stock::list < mtlx_definition > definitions;
		stock::list < stock::text > files;
		stock::list < stock::text > missing;
		int32_t count = 0;

	};

	bool mtlx_is ( const stock::text& path );

	bool mtlx_read ( const stock::text& path, mtlx_reader reader, void* given, mtlx_document& out, stock::text& why );

	bool mtlx_file ( const stock::text& path, const mtlx_scope& around, mtlx_reader reader, void* given, int32_t deep, mtlx_document& out, stock::text& why );

	bool mtlx_graph_read ( const stock::xml_document& from, int32_t node, const mtlx_scope& around, mtlx_graph& into, mtlx_document& out, stock::text& why );

	bool mtlx_node_read ( const stock::xml_document& from, int32_t node, const mtlx_scope& around, mtlx_graph& into, mtlx_document& out, stock::text& why );

	bool mtlx_inputs_read ( const stock::xml_document& from, int32_t node, const mtlx_scope& around, stock::list < mtlx_input >& out, stock::text& why );

	mtlx_input mtlx_input_read ( const stock::xml_document& from, int32_t node, const mtlx_scope& around );

	mtlx_scope mtlx_scope_of ( const stock::xml_document& from, int32_t node, const mtlx_scope& around );

	stock::text mtlx_word ( const stock::xml_document& from, int32_t node, const char* name );

	stock::text mtlx_plain ( const stock::text& name );

	bool mtlx_skipped ( const stock::text& kind );

	const mtlx_input* mtlx_input_find ( const stock::list < mtlx_input >& in, const char* name );

	const mtlx_node* mtlx_node_find ( const mtlx_graph& in, const stock::text& name );

	const mtlx_graph* mtlx_graph_find ( const mtlx_document& in, const stock::text& name );

	const mtlx_definition* mtlx_definition_find ( const mtlx_document& in, const mtlx_node& of );

	const mtlx_graph* mtlx_body ( const mtlx_document& in, const mtlx_definition& of );

}