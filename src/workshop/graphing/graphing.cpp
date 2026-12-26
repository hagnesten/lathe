#include "workshop/graphing/graphing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/docking/docking.h"
#include "workshop/journal/journal.h"
#include "workshop/mixing/mixing.h"
#include "workshop/rigging/rigging.h"
#include "content/packs/mounting/mounting.h"
#include "graphics/filters/filters.h"
#include "graphics/living/living.h"
#include "models/wires/formulas/formulas.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::graphing_register ( action_registry& registry ) {

	stock::writer kinds;

	for ( const models::wire_kind& one : models::wire_kinds )
		kinds.add ( kinds.empty ( ) ? "" : " " ).add ( one.name );

	const uint32_t edits = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT;
	const argument_row path = { .name = "path", .tip = "The .wires file in the game's folder", .required = true };
	const argument_row node = { .name = "node", .kind = argument_kind::WHOLE, .tip = "The node's number in the file", .required = true };
	const action_row rows [ ] = {
		{
			.name = "graph_new",
			.title = "New material graph",
			.description = "Writes a new .wires file, a graph of nodes that paints a material, filters the whole picture or makes a live picture, and shows it in the Material Graph view.",
			.menu = "Game/New/New material graph",
			.keywords = "material shader graph nodes visual wires",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = graphing_new,
			.arguments = { { .name = "path", .tip = "Where it goes in the game's folder, ending .wires", .required = true }, { .name = "for", .kind = argument_kind::CHOICE, .tip = "What it paints; a material when left out", .choices = "material filter live" } }
		},
		{
			.name = "graph_open",
			.title = "Open material graph",
			.description = "Shows a graph in the Material Graph view.",
			.menu = "Game/Open/Open material graph",
			.keywords = "material shader graph nodes view edit show",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = graphing_show,
			.arguments = { path }
		},
		{
			.name = "graph_add",
			.title = "Add node",
			.description = "Puts a new node in a material graph. Its result is the node's number. It is one step.",
			.keywords = "material graph node create",
			.needs = edits,
			.run = graphing_add,
			.arguments = { path, { .name = "kind", .kind = argument_kind::CHOICE, .tip = "What the node does", .required = true, .choices = kinds.get ( ) }, { .name = "x", .kind = argument_kind::NUMBER, .tip = "How far right it sits" }, { .name = "y", .kind = argument_kind::NUMBER, .tip = "How far down it sits" } }
		},
		{
			.name = "graph_remove",
			.title = "Remove node",
			.description = "Takes a node and every wire that comes from it out of a material graph. It is one step.",
			.keywords = "material graph node delete",
			.needs = edits,
			.run = graphing_remove,
			.arguments = { path, node }
		},
		{
			.name = "graph_move",
			.title = "Move node",
			.description = "Puts a node of a material graph somewhere else. It is one step.",
			.keywords = "material graph node place",
			.needs = edits,
			.run = graphing_move,
			.arguments = { path, node, { .name = "x", .kind = argument_kind::NUMBER, .tip = "How far right it sits", .required = true }, { .name = "y", .kind = argument_kind::NUMBER, .tip = "How far down it sits", .required = true } }
		},
		{
			.name = "graph_set",
			.title = "Change node",
			.description = "Sets one input of a node to numbers, or its value, name, picture, file, function or formula. An empty value takes it out, a wire too. It is one step.",
			.keywords = "material graph node value name picture unlink",
			.needs = edits,
			.run = graphing_set,
			.arguments = { path, node, { .name = "part", .tip = "The input, or value, name, picture or file", .required = true }, { .name = "value", .tip = "Up to four numbers separated by spaces, or words; none takes it out" } }
		},
		{
			.name = "graph_link",
			.title = "Connect nodes",
			.description = "Runs a wire from one node's output to another's input, in place of what the input had. It is one step.",
			.keywords = "material graph node wire connect",
			.needs = edits,
			.run = graphing_link,
			.arguments = { path, { .name = "from", .kind = argument_kind::WHOLE, .tip = "The node the wire comes from", .required = true }, { .name = "output", .tip = "Which of its outputs; none for the first" }, { .name = "to", .kind = argument_kind::WHOLE, .tip = "The node the wire goes to", .required = true }, { .name = "input", .tip = "Which of its inputs", .required = true } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::graphing_open ( const action_context& at, const action_values& given, graphing_edit& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	out.path = stock::text ( given.get ( "path" ) );
	out.file = browsing_place ( *at.game, out.path );

	if ( !models::wires_is ( out.path ) ) {

		why = stock::text ( "a graph's path ends in .wires" );

		return false;

	}

	if ( !os::file_exists ( out.file ) ) {

		why = stock::writer ( ).add ( "there is no graph at " ).add ( out.path ).add ( "; graph_new makes one" ).take ( );

		return false;

	}

	if ( !content::mounting_fetch ( out.file, "a graph", WIRES_BYTES_MOST, bytes, why, out.path.get ( ) ) )
		return false;

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return models::wires_parse ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::graphing_store ( action_context& at, const graphing_edit& edit, const char* title, action_result& out ) {

	stock::text after = models::wires_text ( edit.made );

	if ( after == edit.before || journal_file ( *at.doc, edit.file.get ( ), edit.before, after, mixing_write, title ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

models::wire_node* workshop::graphing_node ( graphing_edit& edit, const action_values& given, const char* argument, stock::text& why ) {

	int64_t id = static_cast < int64_t > ( rigging_number ( given, argument, 0.0 ) );
	models::wire_node* found = models::wires_find ( edit.made, static_cast < uint64_t > ( id ) );

	if ( !found )
		why = stock::writer ( ).add ( edit.path ).add ( " has no node " ).number ( id ).take ( );

	return found;

}

bool workshop::graphing_ports_of ( const action_context& at, const models::wire_node& of, graphing_ports& out, stock::text& why ) {

	graphics::paint_program read;

	read.root = browsing_root ( *at.game );
	out.id = of.id;

	if ( models::weaving_sockets ( of, graphics::paints_part, &read, out.inputs, out.outputs ) )
		return true;

	why = stock::text ( "its file or formula cannot be read" );

	return false;

}

bool workshop::graphing_has ( const stock::list < models::wire_socket >& sockets, const stock::text& name ) {

	for ( const models::wire_socket& one : sockets )
		if ( one.name == name )
			return true;

	return false;

}

bool workshop::graphing_setting ( const models::wire_kind& kind, const stock::text& part ) {

	const models::wire_setting is = kind.setting;
	bool picture = is == models::wire_setting::PICTURE || is == models::wire_setting::DATA;
	bool file = is == models::wire_setting::FILE || is == models::wire_setting::FUNCTION;
	bool formula = is == models::wire_setting::FORMULA;
	bool valued = is != models::wire_setting::NONE && is != models::wire_setting::LEVELS && !file && !formula;

	if ( part == "picture" )
		return picture;

	if ( part == "file" )
		return file;

	if ( part == "function" )
		return is == models::wire_setting::FUNCTION;

	if ( part == "formula" )
		return formula;

	if ( part == "name" )
		return valued;

	return part == "value" && valued && !picture;

}

bool workshop::graphing_new ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path ( given.get ( "path" ) );
	stock::text file = browsing_place ( *at.game, path );

	if ( !models::wires_is ( path ) || os::file_exists ( file ) ) {

		out.message = models::wires_is ( path ) ? stock::writer ( ).add ( "there is already a " ).add ( path ).take ( ) : stock::text ( "a graph's path ends in .wires" );

		return false;

	}

	stock::text use ( given.get ( "for" ) );
	const char* made = "lathe wires 1\n@1 surface 400.0 0.0\n@1 color from @2\n@2 color 0.0 0.0\n@2 name \"main\"\n@2 value 0.8 0.8 0.8 1.0\n";

	if ( use == "filter" )
		made = "lathe wires 1\n@1 filter 400.0 0.0\n@1 color from @2\n@2 seen 0.0 0.0\n";
	else if ( use == "live" )
		made = "lathe wires 1\n@1 live 600.0 0.0\n@1 color from @2\n@2 noise 300.0 0.0\n@2 place from @3 three\n@2 size 0.2\n@3 join 0.0 0.0\n@3 x from @4 x\n@3 y from @4 y\n@3 z from @6\n@4 split -260.0 0.0\n@4 all from @5\n@5 spot -520.0 0.0\n@6 times -260.0 240.0\n@6 a from @7\n@6 b 0.2\n@7 time -520.0 240.0\n";

	os::folder_create ( stock::path_parent ( file ) );

	if ( !mixing_write ( file, stock::text ( made ), out.message ) || !graphing_show ( at, given, out ) )
		return false;

	out.message = stock::writer ( ).add ( "made " ).add ( path ).take ( );

	return true;

}

bool workshop::graphing_show ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path ( given.get ( "path" ) );
	stock::text within;

	if ( !models::wires_is ( path ) ) {

		out.message = stock::text ( "a graph's path ends in .wires" );

		return false;

	}

	if ( stock::path_is_absolute ( path ) && stock::path_within ( stock::path_normalize ( path ), browsing_root ( *at.game ), within ) )
		path = within;

	if ( at.graphing )
		at.graphing->path = path;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::GRAPH ) );

	out.value = path;
	out.message = stock::writer ( ).add ( "showing " ).add ( path ).take ( );

	return true;

}

bool workshop::graphing_add ( action_context& at, const action_values& given, action_result& out ) {

	graphing_edit edit;
	models::wire_node made;

	if ( !graphing_open ( at, given, edit, out.message ) )
		return false;

	made.kind = stock::text ( given.get ( "kind" ) );

	if ( edit.made.nodes.count ( ) >= WIRES_NODES_MOST ) {

		out.message = stock::writer ( ).add ( edit.path ).add ( " is full, at " ).number ( WIRES_NODES_MOST ).add ( " nodes" ).take ( );

		return false;

	}

	for ( const models::wire_node& one : edit.made.nodes ) {

		if ( !models::kinds_ends ( made.kind.get ( ) ) || !models::kinds_ends ( one.kind.get ( ) ) )
			continue;

		out.message = stock::writer ( ).add ( edit.path ).add ( " already has its " ).add ( one.kind ).add ( " node" ).take ( );

		return false;

	}

	made.id = models::wires_free ( edit.made );
	made.place [ 0 ] = static_cast < float > ( rigging_number ( given, "x", 0.0 ) );
	made.place [ 1 ] = static_cast < float > ( rigging_number ( given, "y", 0.0 ) );
	edit.made.nodes.push ( made );
	out.value = stock::writer ( ).natural ( made.id ).take ( );
	out.message = stock::writer ( ).add ( "added " ).add ( models::kinds_find ( made.kind.get ( ) )->title ).take ( );

	if ( !graphing_store ( at, edit, "Add node", out ) )
		return false;

	graphing_pick ( at, edit, made.id );

	return true;

}

bool workshop::graphing_remove ( action_context& at, const action_values& given, action_result& out ) {

	graphing_edit edit;
	const models::wire_node* node = graphing_open ( at, given, edit, out.message ) ? graphing_node ( edit, given, "node", out.message ) : nullptr;

	if ( !node )
		return false;

	if ( models::kinds_ends ( node->kind.get ( ) ) ) {

		out.message = stock::writer ( ).add ( "a graph keeps its " ).add ( node->kind ).add ( " node" ).take ( );

		return false;

	}

	out.message = stock::writer ( ).add ( "removed " ).add ( models::kinds_find ( node->kind.get ( ) )->title ).take ( );
	models::wires_remove ( edit.made, node->id );

	return graphing_store ( at, edit, "Remove node", out );

}

bool workshop::graphing_move ( action_context& at, const action_values& given, action_result& out ) {

	graphing_edit edit;
	models::wire_node* node = graphing_open ( at, given, edit, out.message ) ? graphing_node ( edit, given, "node", out.message ) : nullptr;

	if ( !node )
		return false;

	node->place [ 0 ] = static_cast < float > ( rigging_number ( given, "x", 0.0 ) );
	node->place [ 1 ] = static_cast < float > ( rigging_number ( given, "y", 0.0 ) );
	out.message = stock::writer ( ).add ( "moved " ).add ( models::kinds_find ( node->kind.get ( ) )->title ).take ( );

	return graphing_store ( at, edit, "Move node", out );

}

bool workshop::graphing_fit ( models::wire_node& node, const stock::text& formula, stock::text& why ) {

	stock::list < stock::text > names;

	if ( !models::formulas_names ( formula, names, why ) )
		return false;

	for ( int32_t i = node.parts.count ( ) - 1; i >= 0; i-- )
		if ( names.find ( node.parts [ i ].name ) < 0 )
			node.parts.remove ( i );

	return true;

}

bool workshop::graphing_set ( action_context& at, const action_values& given, action_result& out ) {

	graphing_edit edit;
	graphing_ports ports;
	models::wire_graph read;
	stock::text part ( given.get ( "part" ) );
	stock::text value ( given.get ( "value" ) );
	models::wire_node* node = graphing_open ( at, given, edit, out.message ) ? graphing_node ( edit, given, "node", out.message ) : nullptr;

	if ( !node )
		return false;

	const models::wire_kind& kind = *models::kinds_find ( node->kind.get ( ) );
	bool own = graphing_setting ( kind, part );
	bool words = own && !( part == "value" );

	if ( !own && value.size ( ) > 0 && ( !graphing_ports_of ( at, *node, ports, out.message ) || !graphing_has ( ports.inputs, part ) ) ) {

		if ( out.message.empty ( ) )
			out.message = stock::writer ( ).add ( kind.title ).add ( " has no " ).add ( part ).take ( );

		return false;

	}

	out.message = stock::writer ( ).add ( value.empty ( ) ? "cleared " : "changed " ).add ( part ).add ( " of " ).add ( kind.title ).take ( );
	graphing_pick ( at, edit, node->id );

	if ( value.empty ( ) ) {

		models::wires_clear ( *node, part.get ( ) );

		return graphing_store ( at, edit, "Change node", out );

	}

	stock::lines_writer line;

	line.out.add ( "lathe wires 1\n@1 surface 0 0\n@1 part" );
	line.started = true;

	if ( words )
		stock::lines_text ( line, value.get ( ), value.size ( ) );
	else
		line.out.letter ( ' ' ).add ( value );

	stock::lines_end ( line );

	stock::text why;
	bool fine = value.find ( "\n" ) < 0 && models::wires_parse ( line.out.get ( ), line.out.size ( ), read, why );
	const models::wire_part* made = fine ? models::wires_part ( read.nodes [ 0 ], "part" ) : nullptr;

	if ( !made || made->value != ( words ? models::wire_value::WORDS : models::wire_value::NUMBERS ) || ( part == "name" && !models::weaving_name_fits ( value ) ) ) {

		out.message = stock::writer ( ).add ( part ).add ( " cannot be " ).add ( value ).add ( part == "name" ? "; a name is lowercase letters, digits and underscores" : "" ).take ( );

		return false;

	}

	models::wire_part put = *made;

	if ( part == "formula" && !graphing_fit ( *node, value, why ) ) {

		out.message = stock::writer ( ).add ( "formula cannot be " ).add ( value ).add ( ": " ).add ( why ).take ( );

		return false;

	}

	put.name = part;
	models::wires_put ( *node, put );

	return graphing_store ( at, edit, "Change node", out );

}

void workshop::graphing_pick ( const action_context& at, const graphing_edit& edit, uint64_t node ) {

	if ( at.graphing && at.graphing->path == edit.path )
		at.graphing->picked = node;

}

bool workshop::graphing_link ( action_context& at, const action_values& given, action_result& out ) {

	graphing_edit edit;
	graphing_ports from;
	graphing_ports to;
	models::wire_part made;
	stock::text output ( given.get ( "output" ) );

	if ( !graphing_open ( at, given, edit, out.message ) )
		return false;

	const models::wire_node* source = graphing_node ( edit, given, "from", out.message );
	models::wire_node* target = source ? graphing_node ( edit, given, "to", out.message ) : nullptr;

	if ( !target || !graphing_ports_of ( at, *source, from, out.message ) || !graphing_ports_of ( at, *target, to, out.message ) )
		return false;

	const char* source_title = models::kinds_find ( source->kind.get ( ) )->title;
	const char* target_title = models::kinds_find ( target->kind.get ( ) )->title;

	made.name = stock::text ( given.get ( "input" ) );
	made.value = models::wire_value::LINK;
	made.from = source->id;
	made.words = from.outputs.count ( ) < 2 ? stock::text ( ) : output.empty ( ) ? from.outputs [ 0 ].name : output;

	if ( from.outputs.empty ( ) || ( !output.empty ( ) && !graphing_has ( from.outputs, output ) ) ) {

		out.message = stock::writer ( ).add ( source_title ).add ( " gives no " ).add ( output.empty ( ) ? stock::text ( "output" ) : output ).take ( );

		return false;

	}

	if ( !graphing_has ( to.inputs, made.name ) ) {

		out.message = stock::writer ( ).add ( target_title ).add ( " has no " ).add ( made.name ).take ( );

		return false;

	}

	if ( models::wires_reaches ( edit.made, source->id, target->id ) ) {

		out.message = stock::text ( "that wire would go round in a circle" );

		return false;

	}

	models::wires_put ( *target, made );
	out.message = stock::writer ( ).add ( "connected " ).add ( source_title ).add ( " to " ).add ( made.name ).add ( " of " ).add ( target_title ).take ( );

	return graphing_store ( at, edit, "Connect nodes", out );

}

int32_t workshop::graphing_cost ( const stock::list < uint32_t >& words ) {

	int32_t count = 0;
	bool inside = false;

	for ( int32_t at = GRAPHING_SPIRV_HEAD; at < words.count ( ) && words [ at ] >> 16 > 0; at += static_cast < int32_t > ( words [ at ] >> 16 ) ) {

		uint32_t what = words [ at ] & 0xffff;

		inside = what == GRAPHING_SPIRV_FUNCTION || ( inside && what != GRAPHING_SPIRV_FUNCTION_END );
		count += inside && what != GRAPHING_SPIRV_FUNCTION && what != GRAPHING_SPIRV_PARAMETER && what != GRAPHING_SPIRV_VARIABLE && what != GRAPHING_SPIRV_LABEL ? 1 : 0;

	}

	return count;

}

int64_t workshop::graphing_stamp ( const graphing_sheet& sheet ) {

	int64_t sum = 0;

	for ( const stock::text& file : sheet.files ) {

		os::file_facts facts;

		if ( os::file_look ( file, facts ) == os::file_error::NONE )
			sum = sum * 31 + facts.modified + facts.size;

	}

	return sum;

}

void workshop::graphing_look ( graphing_sheet& sheet, const project* game ) {

	if ( !game || sheet.path.empty ( ) )
		return;

	if ( sheet.path != sheet.shown || graphing_stamp ( sheet ) != sheet.stamp )
		graphing_load ( sheet, *game );

	if ( !compiling_take ( sheet.bench, sheet.paint ) )
		return;

	sheet.cost = graphing_cost ( sheet.paint.made.words );

	for ( const stock::text& one : sheet.paint.files )
		if ( sheet.files.find ( one ) < 0 )
			sheet.files.push ( one );

	sheet.stamp = graphing_stamp ( sheet );

}

void workshop::graphing_load ( graphing_sheet& sheet, const project& game ) {

	stock::list < uint8_t > bytes;
	stock::text file = browsing_place ( game, sheet.path );
	bool other = sheet.path != sheet.shown;

	sheet.shown = sheet.path;
	sheet.files.clear ( );
	sheet.files.push ( file );
	sheet.problem = stock::text ( );
	sheet.ports.clear ( );
	sheet.graph = models::wire_graph ( );
	sheet.whole = false;
	sheet.use = models::wire_use::MATERIAL;
	compiling_drop ( sheet.bench );

	if ( content::mounting_fetch ( file, "a graph", WIRES_BYTES_MOST, bytes, sheet.problem, sheet.path.get ( ) ) && !models::wires_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), sheet.graph, sheet.problem ) )
		sheet.graph = models::wire_graph ( );

	for ( const models::wire_node& one : sheet.graph.nodes ) {

		graphics::paint_program read;

		read.root = browsing_root ( game );
		sheet.ports.emplace ( ).id = one.id;
		models::weaving_sockets ( one, graphics::paints_part, &read, sheet.ports.back ( ).inputs, sheet.ports.back ( ).outputs );

		if ( !models::kinds_ends ( one.kind.get ( ) ) )
			continue;

		sheet.whole = true;
		sheet.use = models::kinds_use ( one.kind.get ( ) );

	}

	bool coded = sheet.problem.empty ( ) && sheet.whole;

	if ( other || !coded ) {

		sheet.paint = graphics::paint_program ( );
		sheet.cost = 0;

	}

	if ( coded )
		compiling_ask ( sheet.bench, { browsing_root ( game ), graphics::paint_ask { sheet.path }, stock::text ( ), sheet.use } );

	sheet.stamp = graphing_stamp ( sheet );

}