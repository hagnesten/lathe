#include "models/wires/weaving/weaving.h"
#include "models/wires/formulas/formulas.h"
#include "gpu/formats/formats.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

bool models::weaving_run ( const wire_graph& from, wire_use use, wire_reader reader, void* given, woven& out ) {

	wire_loom loom;
	const wire_node* end = nullptr;
	const char* wanted = kinds_end ( use );
	stock::writer whole;
	stock::writer numbers;

	out = woven ( );
	loom.use = use;
	loom.reader = reader;
	loom.given = given;
	loom.out = &out;

	wire_thread* thread = weaving_thread ( loom, nullptr, nullptr );

	thread->graph = from;

	for ( const wire_node& one : thread->graph.nodes )
		if ( one.kind == wanted )
			end = &one;

	bool fine = end ? weaving_end ( loom, *thread, *end ) : weaving_fail ( loom, *thread, 0, stock::writer ( ).add ( "it has no " ).add ( wanted ).add ( " node" ).take ( ).get ( ), stock::text ( ) );

	for ( wire_thread* one : loom.threads )
		stock::destroy ( one );

	if ( !fine )
		return false;

	for ( const wire_usual& one : out.usual )
		if ( one.count > 0 )
			numbers.add ( "\t" ).add ( weaving_type ( one.count ) ).letter ( ' ' ).add ( one.name ).add ( ";\n" );

	if ( !numbers.empty ( ) )
		whole.add ( "[material] uniform wires_values {\n" ).add ( numbers.take ( ) ).add ( "}\n\n" );

	for ( const wire_usual& one : out.usual )
		if ( one.count == 0 )
			whole.add ( "[material] texture2d " ).add ( one.name ).add ( ";\n\n" );

	for ( const stock::text& need : loom.needs )
		whole.add ( need );

	if ( use == wire_use::FILTER )
		whole.add ( "float3 filter ( float3 made, filter_place at ) {\n" );
	else if ( use == wire_use::LIVE )
		whole.add ( "float4 live ( float4 before, live_place at ) {\n\tfloat4 made = float4 ( 0, 0, 0, 1 );\n" );
	else
		whole.add ( "surface paint ( surface made, surface_place at ) {\n" );

	whole.add ( loom.body.take ( ) ).add ( "\treturn made;\n}\n" );
	out.source = whole.take ( );

	return true;

}

bool models::weaving_shape ( const wire_node& of, wire_reader reader, void* given, wire_shape& out, stock::text& why ) {

	out.kind = *kinds_find ( of.kind.get ( ) );

	if ( out.kind.setting == wire_setting::FORMULA )
		return weaving_shape_formula ( of, out, why );

	return out.kind.setting != wire_setting::FUNCTION || weaving_shape_function ( of, reader, given, out, why );

}

bool models::weaving_shape_formula ( const wire_node& of, wire_shape& out, stock::text& why ) {

	const wire_part* formula = wires_part ( of, "formula" );

	if ( !formula || formula->words.empty ( ) ) {

		why = stock::text ( "it has no formula" );

		return false;

	}

	if ( !formulas_names ( formula->words, out.words, why ) )
		return false;

	stock::writer form;
	int32_t names = out.words.count ( );

	out.formula = formula->words;
	form.add ( "{r}_formula (" );

	for ( int32_t i = 0; i < names; i++ )
		form.add ( i > 0 ? ", {r}_" : " {r}_" ).add ( out.words [ i ] );

	out.words.push ( form.add ( " )" ).take ( ) );

	for ( int32_t i = 0; i < names; i++ )
		out.kind.inputs [ i ] = wire_input { out.words [ i ].get ( ), WIRE_OWN };

	out.kind.outputs [ 0 ].name = "result";
	out.kind.outputs [ 0 ].form = out.words.back ( ).get ( );

	return true;

}

bool models::weaving_shape_function ( const wire_node& of, wire_reader reader, void* given, wire_shape& out, stock::text& why ) {

	const wire_part* file = wires_part ( of, "file" );
	const wire_part* function = wires_part ( of, "function" );
	stock::text source;
	formula_shape read;
	stock::writer body;
	int32_t inputs = 0;
	int32_t outputs = 0;

	if ( !file || file->words.empty ( ) || !reader ( given, file->words, source ) ) {

		why = !file || file->words.empty ( ) ? stock::text ( "it names no .shade file" ) : stock::writer ( ).add ( "there is no code at " ).add ( file->words ).take ( );

		return false;

	}

	if ( !formulas_function ( source, function ? function->words : stock::text ( ), read, why ) ) {

		why = stock::writer ( ).add ( file->words ).add ( ", " ).add ( why ).take ( );

		return false;

	}

	out.import = stock::writer ( ).add ( "import \"" ).add ( file->words ).add ( "\";\n\n" ).take ( );

	for ( const formula_port& one : read.ports ) {

		out.words.push ( one.name );
		out.words.push ( stock::writer ( ).add ( "{r}_gives_" ).add ( one.name ).take ( ) );

		if ( !one.given )
			body.add ( weaving_type ( one.width ) ).add ( " {r}_gives_" ).add ( one.name ).add ( ";\n\t" );

	}

	body.add ( "{r}_gives_result = " ).add ( read.name ).add ( " (" );

	for ( int32_t i = 1; i < read.ports.count ( ); i++ )
		body.add ( i > 1 ? ", {r}_" : " {r}_" ).add ( read.ports [ i ].given ? "" : "gives_" ).add ( read.ports [ i ].name );

	out.words.push ( body.add ( " );" ).take ( ) );
	out.kind.body = out.words.back ( ).get ( );

	for ( int32_t i = 0; i < read.ports.count ( ); i++ ) {

		const formula_port& one = read.ports [ i ];
		const char* name = out.words [ i * 2 ].get ( );

		if ( one.given )
			out.kind.inputs [ inputs++ ] = wire_input { name, one.width };
		else if ( outputs < WIRE_OUTPUTS )
			out.kind.outputs [ outputs++ ] = wire_output { name, one.width, out.words [ i * 2 + 1 ].get ( ) };

	}

	return true;

}

void models::weaving_need ( wire_loom& loom, const stock::text& source ) {

	if ( loom.needs.find ( source ) < 0 )
		loom.needs.push ( source );

}

bool models::weaving_formula ( wire_loom& loom, const wire_thread& thread, const wire_node& of, const wire_shape& shape, const wire_words& words, wire_step& out ) {

	stock::list < stock::text > names;
	stock::text why;
	stock::writer made;

	for ( int32_t i = 0; i < kinds_inputs ( shape.kind ); i++ )
		names.push ( shape.words [ i ] );

	if ( !formulas_width ( shape.formula, names, words.widths, out.width, why ) )
		return weaving_fail ( loom, thread, of.id, why.get ( ), stock::text ( ) );

	made.add ( weaving_type ( out.width ) ).letter ( ' ' ).add ( words.result ).add ( "_formula (" );

	for ( int32_t i = 0; i < names.count ( ); i++ )
		made.add ( i > 0 ? ", " : " " ).add ( weaving_type ( words.widths [ i ] ) ).letter ( ' ' ).add ( names [ i ] );

	weaving_need ( loom, made.add ( " ) {\n\treturn " ).add ( weaving_type ( out.width ) ).add ( " ( " ).add ( shape.formula ).add ( " );\n}\n\n" ).take ( ) );

	return true;

}

bool models::weaving_sockets ( const wire_node& of, wire_reader reader, void* given, stock::list < wire_socket >& inputs, stock::list < wire_socket >& outputs ) {

	wire_shape shape;
	stock::text source;
	stock::text why;
	wire_graph read;

	inputs.clear ( );
	outputs.clear ( );

	if ( !weaving_shape ( of, reader, given, shape, why ) )
		return false;

	for ( int32_t i = 0; i < kinds_inputs ( shape.kind ); i++ )
		inputs.push ( wire_socket { stock::text ( shape.kind.inputs [ i ].name ), stock::max ( shape.kind.inputs [ i ].width, WIRE_ANY ) } );

	for ( int32_t i = 0; i < kinds_outputs ( shape.kind ); i++ )
		outputs.push ( wire_socket { stock::text ( shape.kind.outputs [ i ].name ), shape.kind.outputs [ i ].width } );

	if ( shape.kind.setting != wire_setting::FILE )
		return true;

	const wire_part* file = wires_part ( of, "file" );

	if ( !file || !reader ( given, file->words, source ) || !wires_parse ( source.get ( ), source.size ( ), read, why ) )
		return false;

	for ( const wire_node& one : read.nodes ) {

		const wire_part* name = wires_part ( one, "name" );

		if ( name && one.kind == "input" )
			inputs.push ( wire_socket { name->words, weaving_width ( one ) } );
		else if ( name && one.kind == "output" )
			outputs.push ( wire_socket { name->words, WIRE_ANY } );

	}

	return true;

}

bool models::weaving_fail ( wire_loom& loom, const wire_thread& thread, uint64_t node, const char* what, const stock::text& detail ) {

	const wire_thread* top = &thread;

	while ( top->outer ) {

		node = top->user->id;
		top = top->outer;

	}

	loom.out->at = node;
	loom.out->problem = stock::writer ( ).add ( what ).add ( detail ).take ( );

	return false;

}

models::wire_thread* models::weaving_thread ( wire_loom& loom, wire_thread* outer, const wire_node* user ) {

	wire_thread* made = stock::create < wire_thread > ( stock::memory_tag::SHADE );

	made->outer = outer;
	made->user = user;
	made->deep = outer ? outer->deep + 1 : 0;
	loom.threads.push ( made );

	if ( outer )
		outer->inner.push ( made );

	return made;

}

void models::weaving_convert ( const stock::text& from, int32_t have, int32_t want, stock::writer& out ) {

	const char* parts [ 4 ] = { ".x", ".xy", ".xyz", "" };

	if ( have == want ) {

		out.add ( from );

		return;

	}

	if ( have > want ) {

		out.add ( "( " ).add ( from ).add ( " )" ).add ( parts [ want - 1 ] );

		return;

	}

	out.add ( weaving_type ( want ) ).add ( " ( " ).add ( from );

	for ( int32_t i = have; have > 1 && i < want; i++ )
		out.add ( i == 3 ? ", 1.0" : ", 0.0" );

	out.add ( " )" );

}

void models::weaving_numbers ( const float* values, int32_t count, stock::writer& out ) {

	if ( count > 1 )
		out.add ( weaving_type ( count ) ).add ( " ( " );

	for ( int32_t i = 0; i < count; i++ )
		out.add ( i > 0 ? ", " : "" ).add ( values [ i ] < 0.0f ? "( " : "" ).fixed ( values [ i ], 7 ).add ( values [ i ] < 0.0f ? " )" : "" );

	if ( count > 1 )
		out.add ( " )" );

}

stock::text models::weaving_type ( int32_t width ) {

	return width == 1 ? stock::text ( "float" ) : stock::writer ( ).add ( "float" ).number ( width ).take ( );

}

stock::text models::weaving_name ( const wire_node& of, wire_setting setting ) {

	const wire_part* named = wires_part ( of, "name" );
	const char* ending = setting == wire_setting::COLOR ? "color" : setting == wire_setting::DATA ? "_data" : nullptr;

	if ( !named || named->words.empty ( ) )
		return stock::text ( );

	return ending && !named->words.ends ( ending ) ? stock::writer ( ).add ( named->words ).add ( setting == wire_setting::COLOR ? "_color" : ending ).take ( ) : named->words;

}

bool models::weaving_name_fits ( const stock::text& name ) {

	bool fits = !name.empty ( ) && name.size ( ) <= WEAVING_NAME_MOST && ( name [ 0 ] < '0' || name [ 0 ] > '9' ) && !name.starts ( WEAVING_PICTURE );

	for ( int32_t i = 0; fits && i < name.size ( ); i++ )
		fits = ( name [ i ] >= 'a' && name [ i ] <= 'z' ) || ( name [ i ] >= '0' && name [ i ] <= '9' ) || name [ i ] == '_';

	return fits;

}

int32_t models::weaving_width ( const wire_node& of ) {

	const wire_part* value = wires_part ( of, "value" );

	return value && value->value == wire_value::NUMBERS ? value->count : 1;

}

bool models::weaving_value ( wire_loom& loom, const wire_thread& thread, const wire_node& of, wire_setting setting, stock::text& out, int32_t& width ) {

	const wire_part* value = wires_part ( of, "value" );
	stock::text name = loom.use == wire_use::LIVE ? stock::text ( ) : weaving_name ( of, setting );
	float values [ 4 ] = { };

	width = setting == wire_setting::COLOR ? 4 : setting == wire_setting::NUMBER ? 1 : weaving_width ( of );

	if ( setting == wire_setting::COLOR )
		for ( float& one : values )
			one = 1.0f;

	for ( int32_t i = 0; value && i < value->count; i++ )
		values [ i ] = value->numbers [ i ];

	if ( !name.empty ( ) && !weaving_name_fits ( name ) )
		return weaving_fail ( loom, thread, of.id, "a name is lowercase letters, digits and underscores, not ", name );

	if ( !name.empty ( ) ) {

		for ( const wire_usual& one : loom.out->usual )
			if ( one.name == name && ( one.setting != setting || one.count != width ) )
				return weaving_fail ( loom, thread, of.id, "two nodes are named ", name );

		for ( const wire_usual& one : loom.out->usual ) {

			if ( !( one.name == name ) )
				continue;

			out = stock::writer ( ).add ( "wires_values." ).add ( name ).take ( );

			return true;

		}

		wire_usual made;

		made.name = name;
		made.setting = setting;
		made.count = width;
		stock::bytes_copy ( made.values, values, 16 );
		loom.out->usual.push ( made );
		out = stock::writer ( ).add ( "wires_values." ).add ( name ).take ( );

		return true;

	}

	stock::writer said;

	if ( setting == wire_setting::COLOR )
		for ( int32_t i = 0; i < 3; i++ )
			values [ i ] = gpu::format_srgb_decode ( values [ i ] );

	weaving_numbers ( values, width, said );
	out = said.take ( );

	return true;

}

bool models::weaving_picture ( wire_loom& loom, const wire_thread& thread, const wire_node& of, wire_setting setting, stock::text& out ) {

	const wire_part* file = wires_part ( of, "picture" );
	stock::text name = weaving_name ( of, setting );
	stock::text path = file ? file->words : stock::text ( );

	if ( !name.empty ( ) && !weaving_name_fits ( name ) )
		return weaving_fail ( loom, thread, of.id, "a name is lowercase letters, digits and underscores, not ", name );

	if ( name.empty ( ) )
		for ( const wire_usual& one : loom.out->usual )
			if ( one.count == 0 && one.setting == setting && one.picture == path && one.name.starts ( WEAVING_PICTURE ) )
				name = one.name;

	if ( name.empty ( ) )
		name = stock::writer ( ).add ( WEAVING_PICTURE ).number ( loom.out->usual.count ( ) ).add ( setting == wire_setting::DATA ? "_data" : "" ).take ( );

	out = name;

	for ( const wire_usual& one : loom.out->usual )
		if ( one.name == name )
			return one.count == 0 && one.setting == setting ? true : weaving_fail ( loom, thread, of.id, "two nodes are named ", name );

	wire_usual made;

	made.name = name;
	made.setting = setting;
	made.picture = path;
	loom.out->usual.push ( made );

	return true;

}

bool models::weaving_input ( wire_loom& loom, wire_thread& thread, const wire_node& of, const wire_input& input, stock::text& out, int32_t& width ) {

	const wire_part* part = wires_part ( of, input.name );
	stock::writer said;

	if ( part && part->value == wire_value::LINK )
		return weaving_output ( loom, thread, part->from, part->words, out, width );

	if ( part && part->value == wire_value::NUMBERS ) {

		width = part->count;
		weaving_numbers ( part->numbers, part->count, said );

	} else if ( input.otherwise ) {

		width = input.width;
		said.add ( loom.use != wire_use::MATERIAL && stock::text ( input.otherwise ) == "at.world" ? "float3 ( at.uv, 0.0 )" : input.otherwise );

	} else {

		width = 1;
		weaving_numbers ( &input.usual, 1, said );

	}

	out = said.take ( );

	return true;

}

void models::weaving_steps ( const wire_loom& loom, const stock::text& place, wire_words& words ) {

	bool carved = loom.carved.find ( place ) >= 0;
	stock::writer steps;

	if ( carved ) {

		stock::text from = place.part ( 0, place.find ( "_out_" ) );

		steps.add ( from ).add ( "_right * exp2 ( mesh_finer ( ) ), " ).add ( from ).add ( "_down * exp2 ( mesh_finer ( ) )" );

	} else {

		steps.add ( "mesh_finer ( )" );

	}

	words.names.push ( stock::text ( "by" ) );
	words.values.push ( stock::text ( carved ? "_grad" : "_bias" ) );
	words.names.push ( stock::text ( "steps" ) );
	words.values.push ( steps.take ( ) );

}

void models::weaving_fill ( const char* form, const stock::text& type, const stock::text& result, const stock::list < stock::text >& names, const stock::list < stock::text >& values, stock::writer& out ) {

	for ( const char* at = form; *at; at++ ) {

		const char* end = at + 1;

		while ( ( *end >= 'a' && *end <= 'z' ) || *end == '_' )
			end++;

		if ( *at != '{' || *end != '}' ) {

			out.letter ( *at );

			continue;

		}

		stock::text word ( at + 1, static_cast < int32_t > ( end - at ) - 1 );
		int32_t found = names.find ( word );

		out.add ( word == "r" ? result : found < 0 ? type : values [ found ] );
		at = end;

	}

}
bool models::weaving_inputs ( wire_loom& loom, wire_thread& thread, const wire_node& of, const wire_kind& kind, wire_step& out, wire_words& words ) {

	int32_t inputs = kinds_inputs ( kind );

	for ( int32_t i = 0; i < inputs; i++ ) {

		stock::text value;
		int32_t width = 1;

		if ( !weaving_input ( loom, thread, of, kind.inputs [ i ], value, width ) )
			return false;

		words.names.push ( stock::text ( kind.inputs [ i ].name ) );
		words.values.push ( stock::move ( value ) );
		words.widths.push ( width );

		if ( kind.inputs [ i ].width == WIRE_ANY )
			out.width = stock::max ( out.width, width );

	}

	if ( kind.setting == wire_setting::PICTURE || kind.setting == wire_setting::DATA )
		weaving_steps ( loom, words.values [ 0 ], words );

	for ( int32_t i = 0; i < inputs; i++ ) {

		int32_t want = kind.inputs [ i ].width == WIRE_ANY ? out.width : kind.inputs [ i ].width == WIRE_OWN ? words.widths [ i ] : kind.inputs [ i ].width;
		stock::text name = stock::writer ( ).add ( words.result ).letter ( '_' ).add ( words.names [ i ] ).take ( );

		loom.body.letter ( '\t' ).add ( weaving_type ( want ) ).letter ( ' ' ).add ( name ).add ( " = " );
		weaving_convert ( words.values [ i ], words.widths [ i ], want, loom.body );
		loom.body.add ( ";\n" );
		words.values [ i ] = name;

	}

	return true;

}

bool models::weaving_setting ( wire_loom& loom, wire_thread& thread, const wire_node& of, wire_setting setting, wire_step& out, wire_words& words ) {

	bool pictured = setting == wire_setting::PICTURE || setting == wire_setting::DATA;
	stock::text own;

	if ( !pictured && setting != wire_setting::NUMBER && setting != wire_setting::NUMBERS && setting != wire_setting::COLOR )
		return true;

	if ( pictured ? !weaving_picture ( loom, thread, of, setting, own ) : !weaving_value ( loom, thread, of, setting, own, out.width ) )
		return false;

	words.names.push ( stock::text ( pictured ? "picture" : "value" ) );
	words.values.push ( own );

	return true;

}

void models::weaving_write ( wire_loom& loom, const wire_kind& kind, int32_t width, const wire_words& words ) {

	stock::text type = weaving_type ( width );

	if ( kind.needs )
		weaving_need ( loom, stock::text ( stock::text ( kind.needs ) == "noise" ? wire_noise_source : wire_cells_source ) );

	if ( kind.body ) {

		loom.body.letter ( '\t' );
		weaving_fill ( kind.body, type, words.result, words.names, words.values, loom.body );
		loom.body.letter ( '\n' );

	}

	for ( int32_t i = 0; i < kinds_outputs ( kind ); i++ ) {

		const wire_output& one = kind.outputs [ i ];

		loom.body.letter ( '\t' ).add ( weaving_type ( one.width == WIRE_ANY ? width : one.width ) ).letter ( ' ' ).add ( words.result ).add ( "_out_" ).add ( one.name ).add ( " = " );
		weaving_fill ( one.form, type, words.result, words.names, words.values, loom.body );
		loom.body.add ( ";\n" );

	}

}

bool models::weaving_levels ( wire_loom& loom, wire_thread& thread, const wire_node& of, const wire_kind& kind, const wire_words& words, wire_step& out ) {

	stock::text before = loom.body.take ( );
	stock::text bodies [ 3 ];
	stock::text values [ 3 ];
	int32_t widths [ 3 ] = { };

	loom.body.clear ( );

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::list < int32_t > known;

		if ( i < 2 && ( loom.use == wire_use::LIVE || !wires_part ( of, kind.inputs [ i ].name ) ) )
			continue;

		for ( const wire_thread* one : loom.threads )
			known.push ( one->steps.count ( ) );

		if ( !weaving_input ( loom, thread, of, kind.inputs [ i ], values [ i ], widths [ i ] ) )
			return false;

		for ( int32_t t = 0; t < loom.threads.count ( ); t++ )
			loom.threads [ t ]->steps.cut ( t < known.count ( ) ? known [ t ] : 0 );

		bodies [ i ] = loom.body.take ( );
		loom.body.clear ( );
		out.width = stock::max ( out.width, widths [ i ] );

	}

	loom.body.add ( before ).letter ( '\t' ).add ( weaving_type ( out.width ) ).letter ( ' ' ).add ( words.result ).add ( "_out_result;\n\t" );

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( widths [ i ] == 0 )
			continue;

		if ( i < 2 )
			loom.body.add ( "if ( at.quality < " ).number ( i ).add ( ".5 ) " );

		loom.body.add ( "{\n" ).add ( bodies [ i ] ).letter ( '\t' ).add ( words.result ).add ( "_out_result = " );
		weaving_convert ( values [ i ], widths [ i ], out.width, loom.body );
		loom.body.add ( i < 2 ? ";\n\t} else " : ";\n\t}\n" );

	}

	return true;

}

bool models::weaving_step ( wire_loom& loom, wire_thread& thread, const wire_node& of, const wire_shape& shape, wire_step& out ) {

	for ( const wire_step& one : thread.steps ) {

		if ( one.node != of.id )
			continue;

		out = one;

		return one.number >= 0 || weaving_fail ( loom, thread, of.id, "its wires go round in a circle", stock::text ( ) );

	}

	int32_t number = ++loom.steps;

	if ( number > WEAVING_STEPS_MOST )
		return weaving_fail ( loom, thread, of.id, "the graph is too big", stock::text ( ) );

	int32_t place = thread.steps.count ( );
	wire_words words;

	out.node = of.id;
	out.width = 1;
	thread.steps.push ( out );
	words.result = stock::writer ( ).add ( "w" ).number ( number ).take ( );

	if ( shape.kind.setting == wire_setting::LEVELS ) {

		if ( !weaving_levels ( loom, thread, of, shape.kind, words, out ) )
			return false;

		out.number = number;
		thread.steps [ place ] = out;

		return true;

	}

	if ( !weaving_inputs ( loom, thread, of, shape.kind, out, words ) || !weaving_setting ( loom, thread, of, shape.kind.setting, out, words ) )
		return false;

	if ( !shape.formula.empty ( ) && !weaving_formula ( loom, thread, of, shape, words, out ) )
		return false;

	if ( !shape.import.empty ( ) )
		weaving_need ( loom, shape.import );

	weaving_write ( loom, shape.kind, out.width, words );

	if ( of.kind == "deepen" )
		loom.carved.push ( stock::writer ( ).add ( words.result ).add ( "_out_uv" ).take ( ) );

	out.number = number;
	thread.steps [ place ] = out;

	return true;

}

bool models::weaving_output ( wire_loom& loom, wire_thread& thread, uint64_t node, const stock::text& output, stock::text& out, int32_t& width ) {

	const wire_node* of = wires_find ( thread.graph, node );
	wire_shape shape;
	stock::text why;
	wire_step step;

	if ( !of )
		return weaving_fail ( loom, thread, node, "a wire comes from a node that is not there", stock::text ( ) );

	if ( !weaving_shape ( *of, loom.reader, loom.given, shape, why ) )
		return weaving_fail ( loom, thread, node, why.get ( ), stock::text ( ) );

	if ( shape.kind.use != wire_use::ANY && shape.kind.use != loom.use )
		return weaving_fail ( loom, thread, node, shape.kind.use == wire_use::MATERIAL ? "it works in materials only" : shape.kind.use == wire_use::FILTER ? "it works in filters only" : "it works in live pictures only", stock::text ( ) );

	if ( shape.kind.setting == wire_setting::FILE )
		return weaving_part ( loom, thread, *of, output, out, width );

	if ( of->kind == "input" )
		return weaving_given ( loom, thread, *of, out, width );

	int32_t which = output.empty ( ) && kinds_outputs ( shape.kind ) > 0 ? 0 : -1;

	for ( int32_t i = 0; i < kinds_outputs ( shape.kind ); i++ )
		if ( output == shape.kind.outputs [ i ].name )
			which = i;

	if ( which < 0 )
		return weaving_fail ( loom, thread, node, "it gives nothing named ", output );

	if ( !weaving_step ( loom, thread, *of, shape, step ) )
		return false;

	out = stock::writer ( ).add ( "w" ).number ( step.number ).add ( "_out_" ).add ( shape.kind.outputs [ which ].name ).take ( );
	width = shape.kind.outputs [ which ].width == WIRE_ANY ? step.width : shape.kind.outputs [ which ].width;

	return true;

}

bool models::weaving_given ( wire_loom& loom, wire_thread& thread, const wire_node& of, stock::text& out, int32_t& width ) {

	const wire_part* name = wires_part ( of, "name" );
	const wire_part* asked = thread.outer && name ? wires_part ( *thread.user, name->words.get ( ) ) : nullptr;
	stock::writer said;
	stock::writer fitted;
	int32_t have = 1;

	width = weaving_width ( of );

	if ( !asked ) {

		const wire_part* value = wires_part ( of, "value" );
		const float nothing = 0.0f;

		weaving_numbers ( value ? value->numbers : &nothing, width, said );
		out = said.take ( );

		return true;

	}

	if ( asked->value == wire_value::LINK ) {

		if ( !weaving_output ( loom, *thread.outer, asked->from, asked->words, out, have ) )
			return false;

	} else {

		have = asked->count;
		weaving_numbers ( asked->numbers, asked->count, said );
		out = said.take ( );

	}

	weaving_convert ( out, have, width, fitted );
	out = fitted.take ( );

	return true;

}

bool models::weaving_part ( wire_loom& loom, wire_thread& thread, const wire_node& of, const stock::text& output, stock::text& out, int32_t& width ) {

	const wire_part* file = wires_part ( of, "file" );
	wire_thread* inner = nullptr;
	const wire_node* found = nullptr;
	const wire_input value = { "value" };

	for ( wire_thread* one : thread.inner )
		if ( one->user->id == of.id )
			inner = one;

	if ( !inner ) {

		stock::text source;
		stock::text why;

		if ( thread.deep >= WEAVING_DEEP_MOST )
			return weaving_fail ( loom, thread, of.id, "parts are inside each other more than eight deep", stock::text ( ) );

		if ( !file || file->words.empty ( ) )
			return weaving_fail ( loom, thread, of.id, "it names no graph", stock::text ( ) );

		inner = weaving_thread ( loom, &thread, &of );

		if ( !loom.reader ( loom.given, file->words, source ) )
			return weaving_fail ( loom, thread, of.id, "there is no graph at ", file->words );

		if ( !wires_parse ( source.get ( ), source.size ( ), inner->graph, why ) )
			return weaving_fail ( loom, thread, of.id, stock::writer ( ).add ( file->words ).add ( ", " ).take ( ).get ( ), why );

	}

	for ( const wire_node& one : inner->graph.nodes ) {

		const wire_part* name = wires_part ( one, "name" );

		if ( !found && one.kind == "output" && ( output.empty ( ) || ( name && name->words == output ) ) )
			found = &one;

	}

	return found ? weaving_input ( loom, *inner, *found, value, out, width ) : weaving_fail ( loom, thread, of.id, "it gives nothing named ", output );

}

stock::text models::weaving_into ( wire_use use, const stock::text& input ) {

	if ( use == wire_use::FILTER )
		return stock::text ( );

	if ( use == wire_use::LIVE )
		return stock::text ( input == "alpha" ? ".a" : ".rgb" );

	if ( input == "color" )
		return stock::text ( ".color.rgb" );

	if ( input == "opacity" )
		return stock::text ( ".color.a" );

	return stock::writer ( ).add ( "." ).add ( input ).take ( );

}

bool models::weaving_end ( wire_loom& loom, wire_thread& thread, const wire_node& of ) {

	const wire_kind* kind = kinds_find ( of.kind.get ( ) );

	for ( int32_t i = 0; i < kinds_inputs ( *kind ); i++ ) {

		const wire_input& input = kind->inputs [ i ];
		stock::text value;
		int32_t width = 1;

		if ( !wires_part ( of, input.name ) )
			continue;

		if ( !weaving_input ( loom, thread, of, input, value, width ) )
			return false;

		loom.body.add ( "\tmade" ).add ( weaving_into ( loom.use, stock::text ( input.name ) ) ).add ( " = " );
		weaving_convert ( value, width, input.width, loom.body );
		loom.body.add ( ";\n" );

	}

	return true;

}