#include "models/mtlx/networks/networks.h"
#include "models/mtlx/steps/steps.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

constinit const models::mtlx_math_row models::mtlx_math_rows [ static_cast < int32_t > ( mtlx_math::COUNT ) ] = {
	{ "add", "a", "b", "sum" },
	{ "take", "a", "b", "rest" },
	{ "times", "a", "b", "product" },
	{ "over", "a", "b", "share" },
	{ "power", "a", "b", "power" },
	{ "least", "a", "b", "least" },
	{ "most", "a", "b", "most" },
	{ "above", "a", "edge", "above" },
	{ "whole", "a", nullptr, "whole" },
	{ "left", "a", nullptr, "left" },
	{ "size", "a", nullptr, "size" },
	{ "root", "a", nullptr, "root" },
	{ "sine", "a", nullptr, "wave" },
	{ "cosine", "a", nullptr, "wave" }
};

void models::mtlx_begin ( const mtlx_document& from, mtlx_weave& out ) {

	mtlx_frame top;

	out = mtlx_weave ( );
	out.from = &from;
	top.graph = &from.top;
	out.frames.push ( top );

}

void models::mtlx_note ( mtlx_weave& weave, const char* first, const stock::text& name, const char* last ) {

	stock::text said = stock::writer ( ).add ( first ).add ( name ).add ( last ).take ( );

	if ( weave.notes.count ( ) < MTLX_NOTES_MOST && weave.notes.find ( said ) < 0 )
		weave.notes.push ( said );

}

models::mtlx_value models::mtlx_number ( float value ) {

	mtlx_value made;

	made.numbers [ 0 ] = value;

	return made;

}

models::mtlx_value models::mtlx_numbers ( float x, float y, float z ) {

	mtlx_value made = mtlx_numbers ( x, y, z, 1.0f );

	made.count = 3;

	return made;

}

models::mtlx_value models::mtlx_numbers ( float x, float y, float z, float w ) {

	mtlx_value made;

	made.count = 4;
	made.numbers [ 0 ] = x;
	made.numbers [ 1 ] = y;
	made.numbers [ 2 ] = z;
	made.numbers [ 3 ] = w;

	return made;

}

models::mtlx_value models::mtlx_pair ( float x, float y ) {

	mtlx_value made = mtlx_numbers ( x, y, 0.0f );

	made.count = 2;

	return made;

}

float models::mtlx_at ( const mtlx_value& of, int32_t part ) {

	if ( of.count == 1 )
		return of.numbers [ 0 ];

	return part < of.count ? of.numbers [ part ] : part == 3 ? 1.0f : 0.0f;

}

bool models::mtlx_is_number ( const mtlx_value& of, float number ) {

	for ( int32_t i = 0; i < of.count; i++ )
		if ( !of.fixed || of.numbers [ i ] != number )
			return false;

	return true;

}

models::mtlx_value models::mtlx_emit ( mtlx_weave& weave, wire_node& node, const char* output, int32_t count ) {

	mtlx_value made;

	made.fixed = false;
	made.count = count;
	made.output = stock::text ( output );

	for ( const wire_node& known : weave.graph.nodes ) {

		bool same = known.kind == node.kind && known.parts.count ( ) == node.parts.count ( );

		for ( int32_t i = 0; same && i < node.parts.count ( ); i++ ) {

			const wire_part& a = known.parts [ i ];
			const wire_part& b = node.parts [ i ];

			same = a.name == b.name && a.value == b.value && a.count == b.count && a.from == b.from && a.words == b.words;

			for ( int32_t n = 0; same && n < a.count; n++ )
				same = a.numbers [ n ] == b.numbers [ n ];

		}

		if ( !same )
			continue;

		made.node = known.id;

		return made;

	}

	if ( weave.graph.nodes.count ( ) >= WIRES_NODES_MOST ) {

		weave.why = stock::text ( "it needs more nodes than a graph may have" );

		return mtlx_sized ( weave, mtlx_number ( 0.0f ), count );

	}

	node.id = static_cast < uint64_t > ( weave.graph.nodes.count ( ) ) + 1;
	made.node = node.id;
	weave.graph.nodes.push ( node );

	return made;

}

void models::mtlx_give ( mtlx_weave& weave, wire_node& node, const char* name, const mtlx_value& value ) {

	mtlx_value real = mtlx_real ( weave, value );
	wire_part made;

	made.name = stock::text ( name );

	if ( real.fixed ) {

		made.count = real.count;

		for ( int32_t i = 0; i < real.count; i++ )
			made.numbers [ i ] = stock::is_finite ( real.numbers [ i ] ) ? stock::clamp ( real.numbers [ i ], -1.0e9f, 1.0e9f ) : 0.0f;

	} else {

		made.value = wire_value::LINK;
		made.from = real.node;
		made.words = real.output;

	}

	wires_put ( node, made );

}

void models::mtlx_say ( wire_node& node, const char* name, const stock::text& words ) {

	wire_part made;

	made.name = stock::text ( name );
	made.value = wire_value::WORDS;
	made.words = words;
	wires_put ( node, made );

}

models::mtlx_value models::mtlx_real ( mtlx_weave& weave, const mtlx_value& of ) {

	if ( !of.placed )
		return of;

	wire_node node;

	node.kind = stock::text ( "move" );
	mtlx_give ( weave, node, "repeat", mtlx_pair ( of.numbers [ 0 ], -of.numbers [ 1 ] ) );
	mtlx_give ( weave, node, "shift", mtlx_pair ( of.numbers [ 2 ], of.numbers [ 1 ] + of.numbers [ 3 ] ) );

	return mtlx_emit ( weave, node, "uv", 2 );

}

double models::mtlx_count ( mtlx_math what, double a, double b ) {

	switch ( what ) {

		case mtlx_math::ADD:
			return a + b;

		case mtlx_math::TAKE:
			return a - b;

		case mtlx_math::TIMES:
			return a * b;

		case mtlx_math::OVER:
			return b == 0.0 ? 0.0 : a / b;

		case mtlx_math::POWER:
			return stock::pow ( stock::max ( a, 0.0 ), b );

		case mtlx_math::LEAST:
			return stock::min ( a, b );

		case mtlx_math::MOST:
			return stock::max ( a, b );

		case mtlx_math::ABOVE:
			return a >= b ? 1.0 : 0.0;

		case mtlx_math::WHOLE:
			return stock::floor ( a );

		case mtlx_math::LEFT:
			return a - stock::floor ( a );

		case mtlx_math::SIZE:
			return stock::abs ( a );

		case mtlx_math::ROOT:
			return stock::sqrt ( stock::max ( a, 0.0 ) );

		case mtlx_math::SINE:
			return stock::sin ( a * 6.283185307179586 );

		case mtlx_math::COSINE:
			return stock::cos ( a * 6.283185307179586 );

		default:
			return 0.0;

	}

}

bool models::mtlx_slide ( mtlx_math what, const mtlx_value& a, const mtlx_value& b, mtlx_value& out ) {

	if ( !a.placed || !b.fixed || b.placed || b.count > 2 )
		return false;

	out = a;

	for ( int32_t i = 0; i < 2; i++ ) {

		float by = mtlx_at ( b, i );

		if ( what == mtlx_math::ADD || what == mtlx_math::TAKE )
			out.numbers [ 2 + i ] += what == mtlx_math::ADD ? by : -by;
		else if ( what == mtlx_math::TIMES || ( what == mtlx_math::OVER && by != 0.0f ) )
			for ( int32_t part = i; part < 4; part += 2 )
				out.numbers [ part ] = what == mtlx_math::TIMES ? out.numbers [ part ] * by : out.numbers [ part ] / by;
		else
			return false;

	}

	return true;

}

models::mtlx_value models::mtlx_do ( mtlx_weave& weave, mtlx_math what, const mtlx_value& a, const mtlx_value& b ) {

	const mtlx_math_row& row = mtlx_math_rows [ static_cast < int32_t > ( what ) ];
	mtlx_value made;
	bool both = what == mtlx_math::ADD || what == mtlx_math::TIMES;

	if ( mtlx_slide ( what, a, b, made ) || ( both && mtlx_slide ( what, b, a, made ) ) )
		return made;

	made.count = row.second ? stock::max ( a.count, b.count ) : a.count;

	if ( a.fixed && !a.placed && ( !row.second || ( b.fixed && !b.placed ) ) ) {

		for ( int32_t i = 0; i < made.count; i++ ) {

			double counted = mtlx_count ( what, mtlx_at ( a, i ), mtlx_at ( b, i ) );

			made.numbers [ i ] = stock::is_finite ( counted ) ? static_cast < float > ( counted ) : 0.0f;

		}

		return made;

	}

	float idle = what == mtlx_math::ADD || what == mtlx_math::TAKE ? 0.0f : 1.0f;

	if ( row.second && what <= mtlx_math::POWER && b.count <= a.count && mtlx_is_number ( b, idle ) )
		return a;

	if ( both && a.count <= b.count && mtlx_is_number ( a, idle ) )
		return b;

	if ( what == mtlx_math::TIMES && ( mtlx_is_number ( a, 0.0f ) || mtlx_is_number ( b, 0.0f ) ) )
		return mtlx_sized ( weave, mtlx_number ( 0.0f ), made.count );

	wire_node node;
	bool bump = a.bump || ( row.second && b.bump );

	node.kind = stock::text ( row.kind );
	mtlx_give ( weave, node, row.first, a );

	if ( row.second )
		mtlx_give ( weave, node, row.second, b );

	made = mtlx_emit ( weave, node, row.output, made.count );
	made.bump = bump;

	return made;

}

models::mtlx_value models::mtlx_mix ( mtlx_weave& weave, const mtlx_value& from, const mtlx_value& to, const mtlx_value& share ) {

	int32_t count = stock::max ( from.count, to.count );

	if ( mtlx_is_number ( share, 0.0f ) && from.count == count )
		return from;

	if ( mtlx_is_number ( share, 1.0f ) && to.count == count )
		return to;

	if ( share.count > 1 || ( from.fixed && to.fixed && share.fixed && !from.placed && !to.placed ) )
		return mtlx_do ( weave, mtlx_math::ADD, from, mtlx_do ( weave, mtlx_math::TIMES, mtlx_do ( weave, mtlx_math::TAKE, to, from ), share ) );

	wire_node node;

	node.kind = stock::text ( "mix" );
	mtlx_give ( weave, node, "a", from );
	mtlx_give ( weave, node, "b", to );
	mtlx_give ( weave, node, "share", share );

	mtlx_value made = mtlx_emit ( weave, node, "mixed", count );

	made.bump = from.bump || to.bump;

	return made;

}

models::mtlx_value models::mtlx_hold ( mtlx_weave& weave, const mtlx_value& a, const mtlx_value& least, const mtlx_value& most ) {

	if ( ( a.fixed && !a.placed ) || least.count > 1 || most.count > 1 )
		return mtlx_do ( weave, mtlx_math::LEAST, mtlx_do ( weave, mtlx_math::MOST, a, least ), most );

	wire_node node;

	node.kind = stock::text ( "hold" );
	mtlx_give ( weave, node, "a", a );
	mtlx_give ( weave, node, "least", least );
	mtlx_give ( weave, node, "most", most );

	return mtlx_emit ( weave, node, "held", a.count );

}

models::mtlx_value models::mtlx_dot ( mtlx_weave& weave, const mtlx_value& a, const mtlx_value& b ) {

	if ( a.fixed && b.fixed && !a.placed && !b.placed ) {

		float sum = 0.0f;

		for ( int32_t i = 0; i < 3; i++ )
			sum += mtlx_at ( a, i ) * mtlx_at ( b, i );

		return mtlx_number ( sum );

	}

	wire_node node;

	node.kind = stock::text ( "dot" );
	mtlx_give ( weave, node, "a", a );
	mtlx_give ( weave, node, "b", b );

	return mtlx_emit ( weave, node, "agree", 1 );

}

models::mtlx_value models::mtlx_part ( mtlx_weave& weave, const mtlx_value& of, int32_t part ) {

	const char* names [ ] = { "x", "y", "z", "w" };

	if ( of.fixed && !of.placed )
		return mtlx_number ( mtlx_at ( of, part ) );

	if ( of.count == 1 )
		return of;

	if ( part >= of.count )
		return mtlx_number ( part == 3 ? 1.0f : 0.0f );

	wire_node node;

	node.kind = stock::text ( "split" );
	mtlx_give ( weave, node, "all", of );

	return mtlx_emit ( weave, node, names [ part ], 1 );

}

models::mtlx_value models::mtlx_join ( mtlx_weave& weave, const mtlx_value* parts, int32_t count ) {

	const char* names [ ] = { "x", "y", "z", "w" };
	const char* outputs [ ] = { "two", "two", "three", "all" };
	mtlx_value made;
	wire_node node;
	bool fixed = true;

	made.count = count;
	node.kind = stock::text ( "join" );

	for ( int32_t i = 0; i < count; i++ ) {

		fixed = fixed && parts [ i ].fixed;
		made.numbers [ i ] = parts [ i ].numbers [ 0 ];

	}

	if ( fixed )
		return made;

	for ( int32_t i = 0; i < count; i++ )
		mtlx_give ( weave, node, names [ i ], parts [ i ] );

	return mtlx_emit ( weave, node, outputs [ count - 1 ], count );

}

models::mtlx_value models::mtlx_sized ( mtlx_weave& weave, const mtlx_value& of, int32_t count ) {

	if ( of.count == count )
		return of;

	if ( of.fixed && !of.placed ) {

		mtlx_value made = of;

		for ( int32_t i = 0; i < count; i++ )
			made.numbers [ i ] = mtlx_at ( of, i );

		made.count = count;

		return made;

	}

	if ( count == 1 )
		return mtlx_part ( weave, of, 0 );

	if ( count < of.count ) {

		mtlx_value made = of;

		made.count = count;

		return made;

	}

	mtlx_value parts [ 4 ];

	for ( int32_t i = 0; i < count; i++ )
		parts [ i ] = of.count == 1 ? of : mtlx_part ( weave, of, i );

	return mtlx_join ( weave, parts, count );

}

models::mtlx_value models::mtlx_swizzle ( mtlx_weave& weave, const mtlx_value& of, const stock::text& letters ) {

	const char* known = "rgbaxyzw";
	mtlx_value parts [ 4 ];
	int32_t count = stock::min ( letters.size ( ), 4 );

	if ( count == 0 )
		return of;

	for ( int32_t i = 0; i < count; i++ ) {

		parts [ i ] = mtlx_number ( letters [ i ] == '1' ? 1.0f : 0.0f );

		for ( int32_t k = 0; k < 8; k++ )
			if ( known [ k ] == letters [ i ] )
				parts [ i ] = mtlx_part ( weave, of, k & 3 );

	}

	return count == 1 ? parts [ 0 ] : mtlx_join ( weave, parts, count );

}

int32_t models::mtlx_width ( const stock::text& type ) {

	if ( type == "vector2" )
		return 2;

	if ( type == "color3" || type == "vector3" )
		return 3;

	return type == "color4" || type == "vector4" ? 4 : 1;

}

models::mtlx_value models::mtlx_parse ( mtlx_weave& weave, const mtlx_input& from ) {

	mtlx_value made;
	const char* letters = from.value.get ( );
	int32_t size = from.value.size ( );
	int32_t at = 0;
	int32_t read = 0;

	made.count = mtlx_width ( from.type );

	if ( from.type == "boolean" )
		return mtlx_number ( from.value == "true" ? 1.0f : 0.0f );

	while ( read < 4 && at < size ) {

		while ( at < size && ( letters [ at ] == ' ' || letters [ at ] == ',' || letters [ at ] == '\t' || letters [ at ] == '\n' ) )
			at++;

		double value = 0.0;
		stock::scanned found = stock::scan_real ( letters + at, size - at, value );

		if ( !found.fine || found.used <= 0 )
			break;

		made.numbers [ read++ ] = stock::is_finite ( value ) ? static_cast < float > ( stock::clamp ( value, -1.0e30, 1.0e30 ) ) : 0.0f;
		at += found.used;

	}

	if ( read == 1 )
		for ( int32_t i = 1; i < made.count; i++ )
			made.numbers [ i ] = made.numbers [ 0 ];

	return from.type.starts ( "color" ) ? mtlx_colored ( weave, made, from.space, false ) : made;

}

bool models::mtlx_curved ( const stock::text& space ) {

	return space.starts ( "srgb" ) || space.starts ( "g22" ) || space.starts ( "g18" ) || space.starts ( "adobergb" );

}

models::mtlx_value models::mtlx_colored ( mtlx_weave& weave, const mtlx_value& of, const stock::text& space, bool decoded ) {

	const float cinema [ 9 ] = { 1.70505f, -0.62179f, -0.08326f, -0.13026f, 1.1408f, -0.01055f, -0.024f, -0.12897f, 1.15297f };
	const float broad [ 9 ] = { 1.66049f, -0.58764f, -0.07285f, -0.12455f, 1.1329f, -0.00835f, -0.01815f, -0.10058f, 1.11873f };
	const float phone [ 9 ] = { 1.22494f, -0.22494f, 0.0f, -0.04206f, 1.04206f, 0.0f, -0.01964f, -0.07864f, 1.09827f };
	const float* turn = space == "acescg" || space.find ( "ap1" ) >= 0 ? cinema : space.find ( "2020" ) >= 0 ? broad : space.find ( "p3" ) >= 0 ? phone : nullptr;
	mtlx_value made = of;

	if ( of.fixed && !decoded && mtlx_curved ( space ) ) {

		double power = space.starts ( "g18" ) ? 1.8 : 2.2;

		for ( int32_t i = 0; i < 3 && i < of.count; i++ ) {

			double value = stock::max ( static_cast < double > ( of.numbers [ i ] ), 0.0 );

			if ( space.starts ( "srgb" ) )
				made.numbers [ i ] = static_cast < float > ( value <= 0.04045 ? value / 12.92 : stock::pow ( ( value + 0.055 ) / 1.055, 2.4 ) );
			else
				made.numbers [ i ] = static_cast < float > ( stock::pow ( value, power ) );

		}

	}

	if ( !turn || made.count < 3 )
		return made;

	mtlx_value parts [ 4 ];

	for ( int32_t i = 0; i < 3; i++ )
		parts [ i ] = mtlx_dot ( weave, made, mtlx_numbers ( turn [ i * 3 ], turn [ i * 3 + 1 ], turn [ i * 3 + 2 ] ) );

	parts [ 3 ] = mtlx_part ( weave, made, 3 );

	return mtlx_join ( weave, parts, made.count );

}

int32_t models::mtlx_frame_of ( mtlx_weave& weave, const mtlx_frame& wanted ) {

	for ( int32_t i = 0; i < weave.frames.count ( ); i++ )
		if ( weave.frames [ i ].graph == wanted.graph && weave.frames [ i ].user == wanted.user && weave.frames [ i ].outer == wanted.outer )
			return i;

	if ( weave.frames.count ( ) >= MTLX_FRAMES_MOST ) {

		weave.why = stock::text ( "its graphs use each other too often" );

		return 0;

	}

	weave.frames.push ( wanted );

	return weave.frames.count ( ) - 1;

}

models::mtlx_input models::mtlx_settle ( const mtlx_weave& weave, int32_t frame, const mtlx_node& of, const char* name ) {

	const mtlx_input* found = mtlx_input_find ( of.inputs, name );

	while ( found && !found->outer.empty ( ) && frame >= 0 ) {

		const mtlx_frame& at = weave.frames [ frame ];
		const mtlx_input* given = at.user ? mtlx_input_find ( at.user->inputs, found->outer.get ( ) ) : nullptr;

		if ( !given ) {

			const mtlx_input* usual = at.definition ? mtlx_input_find ( at.definition->inputs, found->outer.get ( ) ) : nullptr;

			found = usual ? usual : mtlx_input_find ( at.graph->inputs, found->outer.get ( ) );

			break;

		}

		found = given;
		frame = at.outer;

	}

	return found ? *found : mtlx_input ( );

}

models::mtlx_value models::mtlx_body_value ( mtlx_weave& weave, int32_t frame, const stock::text& output, const mtlx_value& fallback ) {

	const mtlx_graph& graph = *weave.frames [ frame ].graph;

	for ( const mtlx_input& one : graph.outputs )
		if ( output.empty ( ) || one.name == output || graph.outputs.count ( ) == 1 )
			return mtlx_follow ( weave, frame, one, fallback );

	mtlx_note ( weave, "the graph ", graph.name, " has no such output" );

	return fallback;

}

models::mtlx_value models::mtlx_follow ( mtlx_weave& weave, int32_t frame, const mtlx_input& from, const mtlx_value& fallback ) {

	mtlx_value made = fallback;

	if ( !weave.why.empty ( ) )
		return fallback;

	if ( ++weave.steps > MTLX_STEPS_MOST || weave.chain >= MTLX_CHAIN_MOST ) {

		weave.why = stock::text ( "its nodes are chained too deep" );

		return fallback;

	}

	weave.chain++;

	const mtlx_frame at = weave.frames [ frame ];

	if ( !from.outer.empty ( ) ) {

		const mtlx_input* given = at.user ? mtlx_input_find ( at.user->inputs, from.outer.get ( ) ) : nullptr;
		const mtlx_input* usual = at.definition ? mtlx_input_find ( at.definition->inputs, from.outer.get ( ) ) : nullptr;

		if ( !usual )
			usual = mtlx_input_find ( at.graph->inputs, from.outer.get ( ) );

		if ( given && at.outer >= 0 )
			made = mtlx_follow ( weave, at.outer, *given, fallback );
		else if ( usual && usual->outer.empty ( ) )
			made = mtlx_follow ( weave, stock::max ( at.outer, 0 ), *usual, fallback );

	} else if ( !from.graph.empty ( ) ) {

		mtlx_frame inner;

		inner.graph = mtlx_graph_find ( *weave.from, from.graph );
		inner.outer = 0;

		if ( inner.graph )
			made = mtlx_body_value ( weave, mtlx_frame_of ( weave, inner ), from.output, fallback );
		else
			mtlx_note ( weave, "there is no graph named ", from.graph );

	} else if ( !from.node.empty ( ) ) {

		const mtlx_node* found = mtlx_node_find ( *at.graph, from.node );

		if ( found )
			made = mtlx_node_value ( weave, frame, *found, from.output );
		else
			mtlx_note ( weave, "there is no node named ", from.node );

	} else if ( from.given ) {

		made = mtlx_parse ( weave, from );

	}

	if ( !from.channels.empty ( ) )
		made = mtlx_swizzle ( weave, made, from.channels );

	weave.chain--;

	return made;

}

models::mtlx_value models::mtlx_ask ( mtlx_weave& weave, int32_t frame, const mtlx_node& of, const char* name, const mtlx_value& fallback ) {

	const mtlx_input* found = mtlx_input_find ( of.inputs, name );

	return found ? mtlx_follow ( weave, frame, *found, fallback ) : fallback;

}

models::mtlx_value models::mtlx_node_value ( mtlx_weave& weave, int32_t frame, const mtlx_node& of, const stock::text& output ) {

	for ( const mtlx_known& one : weave.known ) {

		if ( one.node != &of || one.frame != frame || !( one.output == output ) )
			continue;

		if ( one.working )
			weave.why = stock::writer ( ).add ( "the node " ).add ( of.name ).add ( " leads back to itself" ).take ( );

		return one.value;

	}

	const mtlx_definition* definition = mtlx_definition_find ( *weave.from, of );
	const mtlx_graph* body = definition ? mtlx_body ( *weave.from, *definition ) : nullptr;
	int32_t place = weave.known.count ( );
	mtlx_known& begun = weave.known.emplace ( );

	begun.frame = frame;
	begun.node = &of;
	begun.output = output;

	mtlx_value made = mtlx_sized ( weave, mtlx_number ( 0.0f ), mtlx_width ( of.type ) );

	if ( body ) {

		mtlx_frame inner;

		inner.graph = body;
		inner.user = &of;
		inner.definition = definition;
		inner.outer = frame;
		made = mtlx_body_value ( weave, mtlx_frame_of ( weave, inner ), output, made );

	} else {

		made = mtlx_step_value ( weave, frame, of, output );

	}

	weave.known [ place ].value = made;
	weave.known [ place ].working = false;

	return made;

}