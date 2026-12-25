#include "shade/checker/checker.h"
#include "shade/expressions/expressions.h"
#include "shade/calls/calls.h"

void shade::checker_begin ( checker& state, store& memory, problems& report, const stock::list < option >* options ) {

	state.memory = &memory;
	state.report = &report;
	state.options = options;
	types_begin ( state.types, memory );

}

shade::variable* shade::variable_new ( checker& state, slice name, const type* of, variable_kind kind, spot where ) {

	variable* made = state.memory->make < variable > ( );

	made->name = name;
	made->of = of;
	made->kind = kind;
	made->where = where;

	return made;

}

void shade::scope_open ( checker& state, scope& frame ) {

	frame.outer = state.inner;
	frame.first = nullptr;
	state.inner = &frame;

}

void shade::scope_close ( checker& state ) {

	if ( state.inner )
		state.inner = state.inner->outer;

}

void shade::scope_add ( checker& state, variable* made ) {

	if ( !state.inner ) {

		made->next = state.globals;
		state.globals = made;

		return;

	}

	for ( variable* each = state.inner->first; each; each = each->next ) {

		if ( slice_same ( each->name, made->name ) ) {

			fail ( *state.report, made->where, "% is already declared here", made->name );

			return;

		}

	}

	made->next = state.inner->first;
	state.inner->first = made;

}

shade::variable* shade::global_find ( checker& state, slice name ) {

	for ( variable* each = state.globals; each; each = each->next )
		if ( slice_same ( each->name, name ) )
			return each;

	return nullptr;

}

shade::variable* shade::scope_find ( checker& state, slice name ) {

	for ( scope* frame = state.inner; frame; frame = frame->outer )
		for ( variable* each = frame->first; each; each = each->next )
			if ( slice_same ( each->name, name ) )
				return each;

	return global_find ( state, name );

}

shade::function* shade::function_find ( checker& state, slice name ) {

	for ( function* each = state.functions; each; each = each->next )
		if ( !each->entry && slice_same ( each->name, name ) )
			return each;

	return nullptr;

}

shade::built_in shade::built_in_named ( slice name ) {

	for ( int32_t i = 1; i < static_cast < int32_t > ( built_in::COUNT ); i++ )
		if ( slice_is ( name, built_in_name ( static_cast < built_in > ( i ) ) ) )
			return static_cast < built_in > ( i );

	return built_in::NONE;

}

int32_t shade::target_named ( slice name ) {

	if ( name.size == 7 && slice_is ( slice { name.letters, 6 }, "target" ) && name.letters [ 6 ] >= '0' && name.letters [ 6 ] <= '7' )
		return name.letters [ 6 ] - '0';

	return -1;

}

shade::frequency shade::frequency_named ( checker& state, slice tag, spot where ) {

	if ( tag.size == 0 || slice_is ( tag, "material" ) )
		return frequency::MATERIAL;

	if ( slice_is ( tag, "frame" ) )
		return frequency::FRAME;

	if ( slice_is ( tag, "pass" ) )
		return frequency::PASS;

	if ( slice_is ( tag, "draw" ) )
		return frequency::DRAW;

	fail ( *state.report, where, "unknown frequency %; use frame, pass, material or draw", tag );

	return frequency::MATERIAL;

}

bool shade::option_given ( checker& state, slice name, uint32_t& value ) {

	if ( !state.options )
		return false;

	for ( const option& each : *state.options ) {

		if ( each.name.size ( ) == name.size && slice_is ( name, each.name.get ( ) ) ) {

			value = static_cast < uint32_t > ( each.value );

			return true;

		}

	}

	return false;

}

int32_t shade::array_size ( checker& state, node* size ) {

	uint32_t bits = 0;
	const type* of = check_expression ( state, size );

	if ( of->kind == type_kind::BROKEN )
		return 0;

	if ( !type_is_whole ( of ) || of->kind != type_kind::SCALAR || !node_known ( size, bits ) || static_cast < int32_t > ( bits ) <= 0 ) {

		fail ( *state.report, size->where, "an array size must be a positive whole-number constant" );

		return 0;

	}

	return static_cast < int32_t > ( bits );

}

const shade::type* shade::type_named ( checker& state, slice name, node* inner, spot where ) {

	const type* plain = type_plain_named ( state.types, name );

	if ( plain ) {

		if ( inner )
			fail ( *state.report, where, "% takes no < >", name );

		return plain;

	}

	for ( type* each = state.structures; each; each = each->next )
		if ( slice_same ( each->name, name ) )
			return each;

	const char* shapes [ 6 ] = { "texture2d", "texture2d_array", "texture3d", "texture_cube", "texture_cube_array", "texture2d_samples" };
	const texture_shape kinds [ 6 ] = { texture_shape::TWO_D, texture_shape::TWO_D_ARRAY, texture_shape::THREE_D, texture_shape::CUBE, texture_shape::CUBE_ARRAY, texture_shape::TWO_D_SAMPLES };

	for ( int32_t i = 0; i < 6; i++ ) {

		if ( !slice_is ( name, shapes [ i ] ) )
			continue;

		scalar sampled = scalar::FLOAT;

		if ( inner ) {

			const type* given = type_plain_named ( state.types, inner->name );

			if ( !given || given->kind != type_kind::SCALAR || given->of == scalar::BOOL ) {

				fail ( *state.report, inner->where, "a texture holds float, int or uint" );

				return state.types.broken;

			}

			sampled = given->of;

		}

		return type_texture ( state.types, kinds [ i ], sampled, false );

	}

	const char* depths [ 3 ] = { "depth2d", "depth2d_array", "depth_cube" };
	const texture_shape depth_kinds [ 3 ] = { texture_shape::TWO_D, texture_shape::TWO_D_ARRAY, texture_shape::CUBE };

	for ( int32_t i = 0; i < 3; i++ )
		if ( slice_is ( name, depths [ i ] ) )
			return type_texture ( state.types, depth_kinds [ i ], scalar::FLOAT, true );

	if ( slice_is ( name, "image2d" ) || slice_is ( name, "image3d" ) ) {

		image_format format = inner ? image_format_named ( inner->name ) : image_format::NONE;

		if ( format == image_format::NONE ) {

			fail ( *state.report, where, "an image needs a format such as image2d < rgba8 >" );

			return state.types.broken;

		}

		return type_image ( state.types, slice_is ( name, "image2d" ) ? texture_shape::TWO_D : texture_shape::THREE_D, format );

	}

	if ( slice_is ( name, "sampler" ) )
		return type_sampler ( state.types, false );

	if ( slice_is ( name, "sampler_compare" ) )
		return type_sampler ( state.types, true );

	if ( slice_is ( name, "ray_scene" ) )
		return type_ray_scene ( state.types );

	if ( slice_is ( name, "buffer" ) || slice_is ( name, "rw_buffer" ) ) {

		if ( !inner ) {

			fail ( *state.report, where, "a buffer needs an element type, as in buffer < float4 >" );

			return state.types.broken;

		}

		const type* element = type_named ( state, inner->name, inner->first, inner->where );

		if ( type_is_opaque ( element ) || type_holds_truth ( element ) ) {

			fail ( *state.report, inner->where, "a buffer cannot hold %", element );

			return state.types.broken;

		}

		return type_buffer ( state.types, element, slice_is ( name, "rw_buffer" ) );

	}

	fail ( *state.report, where, "unknown type %", name );

	return state.types.broken;

}

const shade::type* shade::type_from ( checker& state, node* written, node* sizes ) {

	if ( !written )
		return state.types.broken;

	const type* made = type_named ( state, written->name, written->first, written->where );
	int32_t counts [ 8 ] = { };
	int32_t count = 0;

	for ( node* size = sizes; size && count < 8; size = size->next )
		counts [ count++ ] = array_size ( state, size );

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		if ( counts [ i ] <= 0 )
			return state.types.broken;

		if ( type_is_opaque ( made ) ) {

			fail ( *state.report, written->where, "arrays of % are not supported", made );

			return state.types.broken;

		}

		made = type_array ( state.types, made, counts [ i ] );

	}

	return made;

}

void shade::declare_function ( checker& state, node* declared ) {

	function* made = state.memory->make < function > ( );

	made->name = declared->name;
	made->declared = declared;
	made->body = declared->third;
	made->where = declared->where;
	made->returns = type_from ( state, declared->first, nullptr );
	made->entry = declared->operation == token_kind::VERTEX || declared->operation == token_kind::PIXEL || declared->operation == token_kind::COMPUTE;
	made->of = declared->operation == token_kind::PIXEL ? stage::PIXEL : declared->operation == token_kind::COMPUTE ? stage::COMPUTE : stage::VERTEX;

	if ( declared->label.size > 0 ) {

		made->return_built = built_in_named ( declared->label );

		if ( made->return_built == built_in::NONE && target_named ( declared->label ) < 0 )
			fail ( *state.report, declared->where, "unknown built-in %", declared->label );

	}

	for ( node* parameter = declared->second; parameter; parameter = parameter->next ) {

		if ( made->parameter_count >= CHECKER_PARAMETERS_MOST ) {

			fail ( *state.report, parameter->where, "a function takes at most % parameters", CHECKER_PARAMETERS_MOST );

			break;

		}

		variable* each = variable_new ( state, parameter->name, type_from ( state, parameter->first, parameter->second ), variable_kind::PARAMETER, parameter->where );

		each->declared = parameter;
		each->mode = parameter->operation == token_kind::OUT ? passing::OUT : parameter->operation == token_kind::INOUT ? passing::INOUT : passing::IN;

		if ( parameter->label.size > 0 ) {

			each->built = built_in_named ( parameter->label );

			if ( each->built == built_in::NONE )
				fail ( *state.report, parameter->where, "unknown built-in %", parameter->label );

		}

		if ( !made->entry && type_is_opaque ( each->of ) )
			fail ( *state.report, parameter->where, "textures, samplers and buffers are used by name, not passed" );

		made->parameters [ made->parameter_count++ ] = each;

	}

	if ( made->entry && made->of == stage::COMPUTE ) {

		int32_t at = 0;

		for ( node** size = &declared->fourth; *size && at < 3; size = &( *size )->next ) {

			uint32_t bits = 0;
			const type* of = check_expression ( state, *size );

			if ( of->kind == type_kind::SCALAR && type_is_whole ( of ) && node_known ( *size, bits ) && static_cast < int32_t > ( bits ) > 0 )
				made->group [ at ] = static_cast < int32_t > ( bits );
			else if ( of->kind != type_kind::BROKEN )
				fail ( *state.report, ( *size )->where, "a group size must be a positive whole-number constant" );

			at++;

		}

	}

	for ( function* each = state.functions; each; each = each->next ) {

		if ( each->entry || made->entry || !slice_same ( each->name, made->name ) || each->parameter_count != made->parameter_count )
			continue;

		bool same = true;

		for ( int32_t i = 0; i < made->parameter_count && same; i++ )
			same = types_same ( each->parameters [ i ]->of, made->parameters [ i ]->of );

		if ( same )
			fail ( *state.report, made->where, "% is already declared with these parameters", made->name );

	}

	if ( made->entry ) {

		for ( function* each = state.functions; each; each = each->next )
			if ( each->entry && slice_same ( each->name, made->name ) )
				fail ( *state.report, made->where, "entry point % is already declared", made->name );

	}

	function** last = &state.functions;

	while ( *last )
		last = &( *last )->next;

	*last = made;

}

void shade::declare_top ( checker& state, node* top ) {

	switch ( top->kind ) {

		case node_kind::STRUCTURE:
		case node_kind::UNIFORM: declare_record ( state, top ); return;
		case node_kind::RESOURCE: declare_resource ( state, top ); return;
		case node_kind::CONSTANT:
		case node_kind::OPTION: declare_constant ( state, top ); return;
		case node_kind::FUNCTION: declare_function ( state, top ); return;
		default: return;

	}

}

void shade::declare_global ( checker& state, variable* made ) {

	if ( global_find ( state, made->name ) )
		fail ( *state.report, made->where, "% is already declared", made->name );

	scope_add ( state, made );

}

void shade::declare_record ( checker& state, node* top ) {

	bool block = top->kind == node_kind::UNIFORM;
	type* made = type_record ( state.types, block ? type_kind::BLOCK : type_kind::STRUCTURE, top->name, top->where );

	declare_fields ( state, top, *made );

	if ( !block ) {

		for ( type* each = state.structures; each; each = each->next )
			if ( slice_same ( each->name, made->name ) )
				fail ( *state.report, top->where, "struct % is already declared", top->name );

		made->next = state.structures;
		state.structures = made;

		return;

	}

	variable* resource = variable_new ( state, top->name, made, variable_kind::RESOURCE, top->where );

	resource->declared = top;
	resource->resource = resource_kind::UNIFORM;
	resource->tag = frequency_named ( state, top->label, top->where );
	declare_global ( state, resource );

}

void shade::declare_fields ( checker& state, node* top, type& into ) {

	int32_t count = nodes_count ( top->first );
	int32_t index = 0;

	into.fields = state.memory->many < field > ( count > 0 ? count : 1 );
	into.field_count = count;

	for ( node* member = top->first; member; member = member->next ) {

		field& each = into.fields [ index ];

		each.name = member->name;
		each.where = member->where;
		each.index = index;
		each.of = type_from ( state, member->first, member->second );

		for ( int32_t i = 0; i < index; i++ )
			if ( slice_same ( into.fields [ i ].name, each.name ) )
				fail ( *state.report, member->where, "% already has a member %", top->name, each.name );

		if ( type_is_opaque ( each.of ) )
			fail ( *state.report, member->where, "a member cannot be %", each.of );

		if ( top->kind == node_kind::UNIFORM && type_holds_truth ( each.of ) )
			fail ( *state.report, member->where, "bool has no layout in a uniform; use uint" );

		if ( member->label.size > 0 ) {

			each.built = built_in_named ( member->label );
			each.target = target_named ( member->label );

			if ( each.built == built_in::NONE && each.target < 0 )
				fail ( *state.report, member->where, "unknown built-in %", member->label );

		}

		index++;

	}

}

void shade::declare_own ( checker& state, node* top ) {

	const type* of = type_from ( state, top->first, top->second );

	if ( of->kind == type_kind::BROKEN )
		return;

	if ( type_is_opaque ( of ) ) {

		fail ( *state.report, top->where, "% cannot be a variable of its own for each vertex or pixel", of );

		return;

	}

	variable* made = variable_new ( state, top->name, of, variable_kind::OWN, top->where );

	made->declared = top;
	declare_global ( state, made );

}

void shade::declare_resource ( checker& state, node* top ) {

	if ( slice_is ( top->label, CHECKER_OWN_TAG ) ) {

		declare_own ( state, top );

		return;

	}

	const type* of = type_from ( state, top->first, nullptr );

	if ( of->kind != type_kind::BROKEN && !type_is_opaque ( of ) ) {

		fail ( *state.report, top->where, "a variable outside functions must be a resource; use const for a constant, or [own] for one that each vertex or pixel writes" );

		return;

	}

	const type* holds = of;

	if ( top->second && of->kind != type_kind::BROKEN ) {

		int32_t count = array_size ( state, top->second );

		if ( of->kind != type_kind::TEXTURE || top->second->next ) {

			fail ( *state.report, top->where, "a table holds one row of textures, as in texture2d pictures [ 1024 ]" );

			return;

		}

		if ( count <= 0 )
			return;

		holds = type_array ( state.types, of, count );

	}

	variable* made = variable_new ( state, top->name, holds, variable_kind::RESOURCE, top->where );

	made->declared = top;
	made->tag = frequency_named ( state, top->label, top->where );

	switch ( of->kind ) {

		case type_kind::TEXTURE: made->resource = of->depth ? resource_kind::DEPTH_TEXTURE : resource_kind::TEXTURE; break;
		case type_kind::IMAGE: made->resource = resource_kind::IMAGE; break;
		case type_kind::SAMPLER: made->resource = of->compare ? resource_kind::SAMPLER_COMPARE : resource_kind::SAMPLER; break;
		case type_kind::RAY_SCENE: made->resource = resource_kind::RAY_SCENE; break;
		case type_kind::BUFFER: made->resource = of->writable ? resource_kind::RW_BUFFER : resource_kind::BUFFER; break;
		default: break;

	}

	declare_global ( state, made );

}

void shade::declare_constant ( checker& state, node* top ) {

	bool option = top->kind == node_kind::OPTION;
	const type* of = type_from ( state, top->first, top->second );
	variable* made = variable_new ( state, top->name, of, option ? variable_kind::OPTION : variable_kind::CONSTANT, top->where );
	uint32_t given = 0;

	made->declared = top;
	made->constant = true;

	if ( option && of->kind != type_kind::BROKEN && ( of->kind != type_kind::SCALAR || ( of->of != scalar::BOOL && of->of != scalar::INT ) ) )
		fail ( *state.report, top->where, "an option is a bool or an int, not %", of );

	if ( top->third ) {

		check_initial ( state, top->third, of );
		made->known = node_known ( top->third, made->value );

		if ( !made->known && ( option || of->kind == type_kind::SCALAR ) )
			fail ( *state.report, top->third->where, "% needs a value known when the shader is compiled", top->name );

	}

	if ( option && option_given ( state, top->name, given ) ) {

		made->known = true;
		made->value = of->of == scalar::BOOL ? ( given != 0 ? 1u : 0u ) : given;

	}

	declare_global ( state, made );

}

void shade::check_initial ( checker& state, node*& slot, const type* of ) {

	if ( slot->kind == node_kind::LIST )
		check_list ( state, slot, of );
	else if ( check_expression ( state, slot )->kind != type_kind::BROKEN )
		convert_to ( state, slot, of, false );

}

void shade::check_declare ( checker& state, node* declared ) {

	for ( node* each = declared->first; each; each = each->next ) {

		const type* of = type_from ( state, each->first, each->second );
		variable* made = variable_new ( state, each->name, of, variable_kind::LOCAL, each->where );

		made->declared = each;
		made->constant = declared->constant;
		each->refers = made;

		if ( type_is_opaque ( of ) )
			fail ( *state.report, each->where, "textures, samplers and buffers are declared outside functions" );

		if ( of->kind == type_kind::NOTHING )
			fail ( *state.report, each->where, "a variable cannot be void" );

		if ( each->third ) {

			check_initial ( state, each->third, of );
			made->known = declared->constant && node_known ( each->third, made->value );

		} else if ( declared->constant ) {

			fail ( *state.report, each->where, "const % needs a value", each->name );

		}

		scope_add ( state, made );

	}

}

void shade::check_statement ( checker& state, node* statement ) {

	if ( !statement )
		return;

	scope frame;
	uint32_t bits = 0;

	switch ( statement->kind ) {

		case node_kind::BLOCK:

			scope_open ( state, frame );

			for ( node* each = statement->first; each; each = each->next )
				check_statement ( state, each );

			scope_close ( state );

			return;

		case node_kind::DECLARE:

			check_declare ( state, statement );

			return;

		case node_kind::EXPRESSION:

			check_expression ( state, statement->first );

			return;

		case node_kind::IF:

			check_test ( state, statement->first, "if needs a bool, not %" );

			if ( node_known ( statement->first, bits ) ) {

				statement->constant = true;
				statement->bits = bits;

			}

			check_statement ( state, statement->second );
			check_statement ( state, statement->third );

			return;

		case node_kind::FOR:

			scope_open ( state, frame );
			check_statement ( state, statement->first );

			if ( statement->second )
				check_test ( state, statement->second, "a loop test must be a bool, not %" );

			if ( statement->third )
				check_expression ( state, statement->third );

			state.loops++;
			check_statement ( state, statement->fourth );
			state.loops--;
			scope_close ( state );

			return;

		case node_kind::WHILE:
		case node_kind::DO:

			check_test ( state, statement->first, "a loop test must be a bool, not %" );
			state.loops++;
			check_statement ( state, statement->fourth );
			state.loops--;

			return;

		case node_kind::BREAK:
		case node_kind::CONTINUE:

			if ( state.loops == 0 )
				fail ( *state.report, statement->where, "% outside a loop", statement->kind == node_kind::BREAK ? "break" : "continue" );

			return;

		case node_kind::RETURN:

			check_return ( state, statement );

			return;

		case node_kind::DISCARD:

			if ( state.current )
				state.current->pixel_only = true;

			return;

		default:

			return;

	}

}

void shade::check_test ( checker& state, node*& slot, const char* problem ) {

	const type* test = check_expression ( state, slot );

	if ( test->kind != type_kind::BROKEN && ( test->kind != type_kind::SCALAR || test->of != scalar::BOOL ) )
		fail ( *state.report, slot->where, problem, test );

}

void shade::check_return ( checker& state, node* statement ) {

	const type* wanted = state.current ? state.current->returns : state.types.nothing;

	if ( statement->first ) {

		if ( check_expression ( state, statement->first )->kind == type_kind::BROKEN )
			return;

		if ( wanted->kind == type_kind::NOTHING )
			fail ( *state.report, statement->where, "% returns nothing", state.current->name );
		else
			convert_to ( state, statement->first, wanted, false );

	} else if ( wanted->kind != type_kind::NOTHING && wanted->kind != type_kind::BROKEN ) {

		fail ( *state.report, statement->where, "% must return %", state.current->name, wanted );

	}

}

void shade::check_function ( checker& state, function* each ) {

	scope frame;

	state.current = each;
	state.loops = 0;
	scope_open ( state, frame );

	for ( int32_t i = 0; i < each->parameter_count; i++ )
		scope_add ( state, each->parameters [ i ] );

	for ( node* one = each->body ? each->body->first : nullptr; one; one = one->next )
		check_statement ( state, one );

	scope_close ( state );
	state.current = nullptr;
	each->done = true;

}

void shade::check_entry_shape ( checker& state, function* each ) {

	auto allowed = [ & ] ( built_in which, bool output, spot where ) {

		bool fine = false;

		switch ( which ) {

			case built_in::NONE: fine = each->of != stage::COMPUTE; break;
			case built_in::POSITION: fine = ( each->of == stage::VERTEX && output ) || ( each->of == stage::PIXEL && !output ); break;
			case built_in::VERTEX_INDEX:
			case built_in::INSTANCE_INDEX: fine = each->of == stage::VERTEX && !output; break;
			case built_in::FRONT_FACING: fine = each->of == stage::PIXEL && !output; break;
			case built_in::DEPTH:
			case built_in::COVERAGE: fine = each->of == stage::PIXEL && output; break;
			case built_in::THREAD_ID:
			case built_in::GROUP_ID:
			case built_in::LOCAL_ID: fine = each->of == stage::COMPUTE && !output; break;
			default: break;

		}

		if ( !fine )
			fail ( *state.report, where, "% is not a % % here", which == built_in::NONE ? "a plain value" : built_in_name ( which ), stage_name ( each->of ), output ? "output" : "input" );

	};

	for ( int32_t i = 0; i < each->parameter_count; i++ ) {

		variable* parameter = each->parameters [ i ];
		const type* of = parameter->of;

		if ( parameter->mode != passing::IN )
			fail ( *state.report, parameter->where, "an entry point's parameters are inputs" );

		if ( of->kind == type_kind::STRUCTURE ) {

			for ( int32_t f = 0; f < of->field_count; f++ )
				allowed ( of->fields [ f ].built, false, of->fields [ f ].where );

		} else if ( of->kind != type_kind::BROKEN ) {

			allowed ( parameter->built, false, parameter->where );

		}

	}

	const type* returns = each->returns;

	if ( each->of == stage::COMPUTE ) {

		if ( returns->kind != type_kind::NOTHING )
			fail ( *state.report, each->where, "a compute entry point returns nothing" );

		return;

	}

	if ( returns->kind == type_kind::STRUCTURE ) {

		bool position = false;

		for ( int32_t f = 0; f < returns->field_count; f++ ) {

			const field& out = returns->fields [ f ];

			if ( out.target >= 0 && each->of != stage::PIXEL )
				fail ( *state.report, out.where, "color targets are pixel outputs" );
			else if ( out.target < 0 )
				allowed ( out.built, true, out.where );

			if ( out.built == built_in::COVERAGE && out.of->kind != type_kind::BROKEN && ( out.of->kind != type_kind::SCALAR || out.of->of != scalar::UINT ) )
				fail ( *state.report, out.where, "coverage is a uint with one bit for each sample" );

			position = position || out.built == built_in::POSITION;

		}

		if ( each->of == stage::VERTEX && !position )
			fail ( *state.report, each->where, "a vertex entry point must give a member marked : position" );

	} else if ( each->of == stage::VERTEX ) {

		if ( returns->kind != type_kind::BROKEN && ( returns->kind != type_kind::VECTOR || returns->of != scalar::FLOAT || returns->rows != 4 ) )
			fail ( *state.report, each->where, "a vertex entry point returns a struct or the clip position as a float4" );

	} else if ( returns->kind != type_kind::BROKEN && returns->kind != type_kind::NOTHING ) {

		bool depth = each->return_built == built_in::DEPTH;

		if ( depth && ( returns->kind != type_kind::SCALAR || returns->of != scalar::FLOAT ) )
			fail ( *state.report, each->where, "depth is a float" );

		if ( !depth && returns->kind != type_kind::VECTOR && returns->kind != type_kind::SCALAR )
			fail ( *state.report, each->where, "a pixel entry point returns a struct, a color or : depth" );

	}

}

void shade::spread_pixel_only ( checker& state, function* each ) {

	if ( each->busy ) {

		fail ( *state.report, each->where, "% calls itself; shaders cannot recurse", each->name );

		return;

	}

	each->busy = true;

	for ( int32_t i = 0; i < state.calls_from.count ( ); i++ ) {

		if ( state.calls_from [ i ] != each )
			continue;

		function* callee = state.calls_to [ i ];

		if ( !callee->busy )
			spread_pixel_only ( state, callee );
		else
			fail ( *state.report, callee->where, "% calls itself; shaders cannot recurse", callee->name );

		if ( callee->pixel_only )
			each->pixel_only = true;

	}

	each->busy = false;

}

bool shade::check_program ( checker& state, node* tree ) {

	for ( node* top = tree; top; top = top->next )
		declare_top ( state, top );

	for ( function* each = state.functions; each; each = each->next )
		check_function ( state, each );

	for ( function* each = state.functions; each; each = each->next ) {

		spread_pixel_only ( state, each );

		if ( each->entry ) {

			check_entry_shape ( state, each );

			if ( each->of != stage::PIXEL && each->pixel_only )
				fail ( *state.report, each->where, "% uses discard, a derivative or sample, which only pixel entry points may", each->name );

		}

	}

	return state.report->spots.count ( ) == 0;

}