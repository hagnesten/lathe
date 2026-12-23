#include "models/mtlx/documents/documents.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::mtlx_is ( const stock::text& path ) {

	return stock::equal_folded ( stock::path_extension ( path ).get ( ), "mtlx" );

}

bool models::mtlx_read ( const stock::text& path, mtlx_reader reader, void* given, mtlx_document& out, stock::text& why ) {

	out = mtlx_document ( );

	return mtlx_file ( path, mtlx_scope ( ), reader, given, 0, out, why );

}

bool models::mtlx_file ( const stock::text& path, const mtlx_scope& around, mtlx_reader reader, void* given, int32_t deep, mtlx_document& out, stock::text& why ) {

	stock::list < char > letters;
	stock::xml_document read;

	for ( const stock::text& known : out.files )
		if ( known == path )
			return true;

	if ( out.files.count ( ) >= MTLX_INCLUDES_MOST || deep > MTLX_INCLUDES_MOST ) {

		why = stock::text ( "it includes too many other files" );

		return false;

	}

	if ( !reader ( given, path, letters ) ) {

		if ( deep == 0 )
			why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );
		else
			out.missing.push ( path );

		return deep > 0;

	}

	out.files.push ( path );

	if ( !stock::xml_read ( letters.data ( ), letters.count ( ), read ) ) {

		why = stock::writer ( ).add ( stock::path_name ( path ) ).add ( ", line " ).number ( read.line ).add ( ": " ).add ( read.problem ).take ( );

		return false;

	}

	if ( read.nodes.empty ( ) || !( mtlx_plain ( stock::text ( stock::xml_name_of ( read, 0 ) ) ) == "materialx" ) ) {

		why = stock::writer ( ).add ( stock::path_name ( path ) ).add ( " is not a MaterialX document" ).take ( );

		return false;

	}

	mtlx_scope scope = mtlx_scope_of ( read, 0, around );

	scope.home = stock::path_parent ( path );

	for ( int32_t node = read.nodes [ 0 ].first; node != XML_NO_NODE; node = read.nodes [ node ].next ) {

		if ( read.nodes [ node ].kind != stock::xml_kind::ELEMENT )
			continue;

		stock::text kind = mtlx_plain ( stock::text ( stock::xml_name_of ( read, node ) ) );

		if ( kind == "include" ) {

			stock::text other = stock::path_normalize ( stock::path_join ( scope.home, mtlx_word ( read, node, "href" ) ) );

			if ( !mtlx_file ( other, scope, reader, given, deep + 1, out, why ) )
				return false;

		} else if ( kind == "nodedef" ) {

			mtlx_definition& made = out.definitions.emplace ( );

			made.name = mtlx_plain ( mtlx_word ( read, node, "name" ) );
			made.node = mtlx_plain ( mtlx_word ( read, node, "node" ) );
			made.type = mtlx_word ( read, node, "type" );

			if ( !mtlx_inputs_read ( read, node, mtlx_scope_of ( read, node, scope ), made.inputs, why ) )
				return false;

			for ( int32_t inner = read.nodes [ node ].first; inner != XML_NO_NODE; inner = read.nodes [ inner ].next )
				if ( read.nodes [ inner ].kind == stock::xml_kind::ELEMENT && made.type.empty ( ) && mtlx_plain ( stock::text ( stock::xml_name_of ( read, inner ) ) ) == "output" )
					made.type = mtlx_word ( read, inner, "type" );

		} else if ( kind == "implementation" ) {

			mtlx_definition& made = out.definitions.emplace ( );

			made.name = mtlx_plain ( mtlx_word ( read, node, "nodedef" ) );
			made.graph = mtlx_plain ( mtlx_word ( read, node, "nodegraph" ) );

		} else if ( kind == "nodegraph" ) {

			if ( ++out.count > MTLX_NODES_MOST ) {

				why = stock::text ( "it holds too many nodes" );

				return false;

			}

			mtlx_graph made;

			made.name = mtlx_plain ( mtlx_word ( read, node, "name" ) );
			made.definition = mtlx_plain ( mtlx_word ( read, node, "nodedef" ) );

			if ( !mtlx_graph_read ( read, node, mtlx_scope_of ( read, node, scope ), made, out, why ) )
				return false;

			out.graphs.push ( stock::move ( made ) );

		} else if ( !mtlx_skipped ( kind ) && !mtlx_node_read ( read, node, scope, out.top, out, why ) ) {

			return false;

		}

	}

	return true;

}

bool models::mtlx_graph_read ( const stock::xml_document& from, int32_t node, const mtlx_scope& around, mtlx_graph& into, mtlx_document& out, stock::text& why ) {

	if ( !mtlx_inputs_read ( from, node, around, into.inputs, why ) )
		return false;

	for ( int32_t inner = from.nodes [ node ].first; inner != XML_NO_NODE; inner = from.nodes [ inner ].next )
		if ( from.nodes [ inner ].kind == stock::xml_kind::ELEMENT && !mtlx_skipped ( mtlx_plain ( stock::text ( stock::xml_name_of ( from, inner ) ) ) ) && !mtlx_node_read ( from, inner, around, into, out, why ) )
			return false;

	return true;

}

bool models::mtlx_node_read ( const stock::xml_document& from, int32_t node, const mtlx_scope& around, mtlx_graph& into, mtlx_document& out, stock::text& why ) {

	stock::text kind = mtlx_plain ( stock::text ( stock::xml_name_of ( from, node ) ) );
	mtlx_scope scope = mtlx_scope_of ( from, node, around );

	if ( kind == "input" || kind == "parameter" )
		return true;

	if ( kind == "output" ) {

		if ( into.outputs.count ( ) < MTLX_INPUTS_MOST )
			into.outputs.push ( mtlx_input_read ( from, node, scope ) );

		return true;

	}

	if ( ++out.count > MTLX_NODES_MOST ) {

		why = stock::text ( "it holds too many nodes" );

		return false;

	}

	mtlx_node made;

	made.name = mtlx_plain ( mtlx_word ( from, node, "name" ) );
	made.kind = kind;
	made.type = mtlx_word ( from, node, "type" );
	made.definition = mtlx_plain ( mtlx_word ( from, node, "nodedef" ) );

	if ( !mtlx_inputs_read ( from, node, scope, made.inputs, why ) )
		return false;

	into.nodes.push ( stock::move ( made ) );

	return true;

}

bool models::mtlx_inputs_read ( const stock::xml_document& from, int32_t node, const mtlx_scope& around, stock::list < mtlx_input >& out, stock::text& why ) {

	for ( int32_t inner = from.nodes [ node ].first; inner != XML_NO_NODE; inner = from.nodes [ inner ].next ) {

		if ( from.nodes [ inner ].kind != stock::xml_kind::ELEMENT )
			continue;

		stock::text kind = mtlx_plain ( stock::text ( stock::xml_name_of ( from, inner ) ) );

		if ( !( kind == "input" ) && !( kind == "parameter" ) )
			continue;

		if ( out.count ( ) >= MTLX_INPUTS_MOST ) {

			why = stock::writer ( ).add ( "line " ).number ( from.nodes [ inner ].line ).add ( ": a node has too many inputs" ).take ( );

			return false;

		}

		out.push ( mtlx_input_read ( from, inner, mtlx_scope_of ( from, inner, around ) ) );

	}

	return true;

}

models::mtlx_input models::mtlx_input_read ( const stock::xml_document& from, int32_t node, const mtlx_scope& around ) {

	mtlx_input made;

	made.name = mtlx_word ( from, node, "name" );
	made.type = mtlx_word ( from, node, "type" );
	made.value = mtlx_word ( from, node, "value" );
	made.node = mtlx_plain ( mtlx_word ( from, node, "nodename" ) );
	made.graph = mtlx_plain ( mtlx_word ( from, node, "nodegraph" ) );
	made.output = mtlx_word ( from, node, "output" );
	made.outer = mtlx_word ( from, node, "interfacename" );
	made.channels = mtlx_word ( from, node, "channels" );
	made.space = around.space;
	made.given = stock::xml_attribute_of ( from, node, "value" ) != nullptr;

	if ( made.type == "filename" && !made.value.empty ( ) )
		made.value = stock::path_normalize ( stock::path_join ( around.home, stock::writer ( ).add ( around.prefix ).add ( made.value ).take ( ) ) );

	return made;

}

models::mtlx_scope models::mtlx_scope_of ( const stock::xml_document& from, int32_t node, const mtlx_scope& around ) {

	mtlx_scope made = around;

	if ( stock::xml_attribute_of ( from, node, "fileprefix" ) )
		made.prefix = mtlx_word ( from, node, "fileprefix" );

	if ( stock::xml_attribute_of ( from, node, "colorspace" ) )
		made.space = mtlx_word ( from, node, "colorspace" );

	return made;

}

stock::text models::mtlx_word ( const stock::xml_document& from, int32_t node, const char* name ) {

	const char* found = stock::xml_attribute_of ( from, node, name );

	return stock::text ( found ? found : "" );

}

stock::text models::mtlx_plain ( const stock::text& name ) {

	int32_t from = 0;

	for ( int32_t i = 0; i < name.size ( ); i++ )
		if ( name [ i ] == ':' )
			from = i + 1;

	return name.part ( from, name.size ( ) - from );

}

bool models::mtlx_skipped ( const stock::text& kind ) {

	const char* names [ ] = { "typedef", "geompropdef", "look", "lookgroup", "collection", "geominfo", "propertyset", "variantset", "backdrop", "unitdef", "unittypedef", "targetdef", "attributedef", "token", "comment", "displacement" };

	for ( const char* one : names )
		if ( kind == one )
			return true;

	return false;

}

const models::mtlx_input* models::mtlx_input_find ( const stock::list < mtlx_input >& in, const char* name ) {

	for ( const mtlx_input& one : in )
		if ( one.name == name )
			return &one;

	return nullptr;

}

const models::mtlx_node* models::mtlx_node_find ( const mtlx_graph& in, const stock::text& name ) {

	for ( const mtlx_node& one : in.nodes )
		if ( one.name == name )
			return &one;

	return nullptr;

}

const models::mtlx_graph* models::mtlx_graph_find ( const mtlx_document& in, const stock::text& name ) {

	for ( const mtlx_graph& one : in.graphs )
		if ( one.name == name )
			return &one;

	return nullptr;

}

const models::mtlx_definition* models::mtlx_definition_find ( const mtlx_document& in, const mtlx_node& of ) {

	for ( const mtlx_definition& one : in.definitions ) {

		if ( one.node.empty ( ) )
			continue;

		if ( of.definition.empty ( ) ? one.node == of.kind && ( of.type.empty ( ) || one.type.empty ( ) || of.type == "multioutput" || one.type == of.type ) : one.name == of.definition )
			return &one;

	}

	return nullptr;

}

const models::mtlx_graph* models::mtlx_body ( const mtlx_document& in, const mtlx_definition& of ) {

	for ( const mtlx_graph& one : in.graphs )
		if ( one.definition == of.name )
			return &one;

	for ( const mtlx_definition& one : in.definitions )
		if ( one.node.empty ( ) && one.name == of.name && !one.graph.empty ( ) )
			return mtlx_graph_find ( in, one.graph );

	return nullptr;

}