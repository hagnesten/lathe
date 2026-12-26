#include "shade/spirv/emit/emit.h"
#include "shade/spirv/code/code.h"
#include "shade/layout/layout.h"
#include "shade/expressions/expressions.h"
#include "stock/memory/bytes/bytes.h"

uint32_t shade::emit_id ( emitter& out ) {

	return out.next++;

}

void shade::emit_member_layout ( emitter& out, uint32_t struct_id, const type* record, int32_t layout ) {

	bool packed = layout == EMIT_STD430;

	for ( int32_t i = 0; i < record->field_count; i++ ) {

		const type* member_type = record->fields [ i ].of;

		out.notes.op ( SPIRV_OP_MEMBER_DECORATE, struct_id, i, SPIRV_DECORATION_OFFSET, layout_offset ( record, i, packed ) );

		while ( member_type->kind == type_kind::ARRAY )
			member_type = member_type->element;

		if ( member_type->kind == type_kind::MATRIX ) {

			place spot_place = layout_place ( member_type, packed );

			out.notes.op ( SPIRV_OP_MEMBER_DECORATE, struct_id, i, spot_place.by_rows ? 4u : 5u );
			out.notes.op ( SPIRV_OP_MEMBER_DECORATE, struct_id, i, 7u, spot_place.matrix_stride );

		}

	}

}

uint32_t shade::emit_type_of ( emitter& out, const type* of, int32_t layout ) {

	bool plain = of->kind == type_kind::SCALAR || of->kind == type_kind::VECTOR || of->kind == type_kind::MATRIX || of->kind == type_kind::NOTHING;

	if ( plain || ( type_is_opaque ( of ) && of->kind != type_kind::BLOCK ) )
		layout = EMIT_PLAIN;

	for ( const emit_type& each : out.types ) {

		if ( each.layout != layout )
			continue;

		if ( each.of == of || ( of->kind == type_kind::SAMPLER && each.of->kind == type_kind::SAMPLER ) )
			return each.id;

		if ( of->kind != type_kind::STRUCTURE && of->kind != type_kind::BLOCK && types_same ( each.of, of ) )
			return each.id;

	}

	uint32_t made = 0;

	switch ( of->kind ) {

		case type_kind::NOTHING:

			made = emit_id ( out );
			out.globals.op ( SPIRV_OP_TYPE_VOID, made );

			break;

		case type_kind::SCALAR:

			made = emit_id ( out );

			if ( of->of == scalar::BOOL )
				out.globals.op ( SPIRV_OP_TYPE_BOOL, made );
			else if ( of->of == scalar::FLOAT )
				out.globals.op ( SPIRV_OP_TYPE_FLOAT, made, 32 );
			else
				out.globals.op ( SPIRV_OP_TYPE_INT, made, 32, of->of == scalar::INT ? 1 : 0 );

			break;

		case type_kind::VECTOR: {

			uint32_t component = emit_type_of ( out, type_number ( out.state->types, of->of, 1 ), EMIT_PLAIN );

			made = emit_id ( out );
			out.globals.op ( SPIRV_OP_TYPE_VECTOR, made, component, of->rows );

			break;

		}

		case type_kind::MATRIX: {

			uint32_t column = emit_type_of ( out, type_number ( out.state->types, scalar::FLOAT, of->rows ), EMIT_PLAIN );

			made = emit_id ( out );
			out.globals.op ( SPIRV_OP_TYPE_MATRIX, made, column, of->columns );

			break;

		}

		case type_kind::ARRAY: {

			uint32_t element = emit_type_of ( out, of->element, layout );
			uint32_t count = emit_natural ( out, static_cast < uint32_t > ( of->count ) );

			made = emit_id ( out );
			out.globals.op ( SPIRV_OP_TYPE_ARRAY, made, element, count );

			if ( layout != EMIT_PLAIN )
				out.notes.op ( SPIRV_OP_DECORATE, made, SPIRV_DECORATION_ARRAY_STRIDE, layout_place ( of, layout == EMIT_STD430 ).stride );

			break;

		}

		case type_kind::STRUCTURE:
		case type_kind::BLOCK: {

			uint32_t members [ 64 ] = { };
			int32_t count = of->field_count < 64 ? of->field_count : 64;

			for ( int32_t i = 0; i < count; i++ )
				members [ i ] = emit_type_of ( out, of->fields [ i ].of, layout );

			made = emit_id ( out );
			out.globals.begin ( SPIRV_OP_TYPE_STRUCT );
			out.globals.put ( made );

			for ( int32_t i = 0; i < count; i++ )
				out.globals.put ( members [ i ] );

			out.globals.end ( );

			if ( layout != EMIT_PLAIN )
				emit_member_layout ( out, made, of, layout );

			break;

		}

		case type_kind::TEXTURE:
		case type_kind::IMAGE: {

			bool image = of->kind == type_kind::IMAGE;
			scalar sampled = image ? image_format_scalar ( of->format ) : of->of;
			uint32_t component = emit_type_of ( out, type_number ( out.state->types, sampled, 1 ), EMIT_PLAIN );
			uint32_t dimension = of->shape == texture_shape::THREE_D ? 2u : ( of->shape == texture_shape::CUBE || of->shape == texture_shape::CUBE_ARRAY ) ? 3u : 1u;
			bool arrayed = of->shape == texture_shape::TWO_D_ARRAY || of->shape == texture_shape::CUBE_ARRAY;
			uint32_t format = image ? static_cast < uint32_t > ( of->format ) : 0u;
			const uint32_t formats [ static_cast < int32_t > ( image_format::COUNT ) ] = { 0, 1, 2, 3, 4, 5, 21, 22, 23, 24, 30, 31, 32, 33, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 25, 26, 27, 28, 29, 34, 35, 36, 37, 38, 39 };

			if ( image ) {

				format = formats [ static_cast < int32_t > ( of->format ) ];
				out.extended = out.extended || ( format >= 6 && format <= 20 ) || format >= 25;

			}

			made = emit_id ( out );
			out.globals.op ( SPIRV_OP_TYPE_IMAGE, made, component, dimension, of->depth ? 1 : 0, arrayed ? 1 : 0, of->shape == texture_shape::TWO_D_SAMPLES ? 1 : 0, image ? 2 : 1, format );

			break;

		}

		case type_kind::SAMPLER:

			made = emit_id ( out );
			out.globals.op ( SPIRV_OP_TYPE_SAMPLER, made );

			break;

		case type_kind::RAY_SCENE:

			made = emit_id ( out );
			out.globals.op ( SPIRV_OP_TYPE_RAY_SCENE, made );

			break;

		case type_kind::BUFFER: {

			uint32_t element = emit_type_of ( out, of->element, EMIT_STD430 );
			uint32_t runtime = emit_id ( out );

			out.globals.op ( SPIRV_OP_TYPE_RUNTIME_ARRAY, runtime, element );
			out.notes.op ( SPIRV_OP_DECORATE, runtime, SPIRV_DECORATION_ARRAY_STRIDE, layout_place ( type_array ( out.state->types, of->element, 1 ), true ).stride );
			made = emit_id ( out );
			out.globals.op ( SPIRV_OP_TYPE_STRUCT, made, runtime );
			out.notes.op ( SPIRV_OP_DECORATE, made, SPIRV_DECORATION_BLOCK );
			out.notes.op ( SPIRV_OP_MEMBER_DECORATE, made, 0, SPIRV_DECORATION_OFFSET, 0 );

			break;

		}

		default:

			return 0;

	}

	emit_type kept;

	kept.of = of;
	kept.layout = layout;
	kept.id = made;
	out.types.push ( kept );

	return made;

}

uint32_t shade::emit_pointer_of ( emitter& out, uint32_t storage, uint32_t pointee ) {

	for ( const emit_pointer& each : out.pointers )
		if ( each.storage == storage && each.pointee == pointee )
			return each.id;

	emit_pointer made;

	made.storage = storage;
	made.pointee = pointee;
	made.id = emit_id ( out );
	out.globals.op ( SPIRV_OP_TYPE_POINTER, made.id, storage, pointee );
	out.pointers.push ( made );

	return made.id;

}

uint32_t shade::emit_constant_of ( emitter& out, const type* of, uint32_t bits ) {

	uint32_t type_id = emit_type_of ( out, of, EMIT_PLAIN );
	uint32_t single = of->kind == type_kind::VECTOR ? emit_constant_of ( out, type_number ( out.state->types, of->of, 1 ), bits ) : 0;

	for ( const emit_constant& each : out.constants )
		if ( each.type_id == type_id && each.bits == bits )
			return each.id;

	emit_constant made;

	made.type_id = type_id;
	made.bits = bits;
	made.id = emit_id ( out );

	if ( of->kind == type_kind::VECTOR ) {

		out.globals.begin ( SPIRV_OP_CONSTANT_COMPOSITE );
		out.globals.put ( type_id );
		out.globals.put ( made.id );

		for ( int32_t i = 0; i < of->rows; i++ )
			out.globals.put ( single );

		out.globals.end ( );

	} else if ( of->of == scalar::BOOL )
		out.globals.op ( bits ? 41u : 42u, type_id, made.id );
	else
		out.globals.op ( SPIRV_OP_CONSTANT, type_id, made.id, bits );

	out.constants.push ( made );

	return made.id;

}

uint32_t shade::emit_whole ( emitter& out, int32_t value ) {

	return emit_constant_of ( out, type_number ( out.state->types, scalar::INT, 1 ), static_cast < uint32_t > ( value ) );

}

uint32_t shade::emit_natural ( emitter& out, uint32_t value ) {

	return emit_constant_of ( out, type_number ( out.state->types, scalar::UINT, 1 ), value );

}

uint32_t shade::emit_real ( emitter& out, float value ) {

	return emit_constant_of ( out, type_number ( out.state->types, scalar::FLOAT, 1 ), float_bits_of ( value ) );

}

uint32_t shade::emit_spread ( emitter& out, const type* of, uint32_t scalar_id ) {

	if ( of->kind != type_kind::VECTOR )
		return scalar_id;

	uint32_t type_id = emit_type_of ( out, of, EMIT_PLAIN );
	uint32_t made = emit_id ( out );

	out.code.begin ( SPIRV_OP_COMPOSITE_CONSTRUCT );
	out.code.put ( type_id );
	out.code.put ( made );

	for ( int32_t i = 0; i < of->rows; i++ )
		out.code.put ( scalar_id );

	out.code.end ( );

	return made;

}

uint32_t shade::emit_sampled_image_type ( emitter& out, uint32_t image_type ) {

	for ( int32_t i = 0; i < out.sampled_of.count ( ); i++ )
		if ( out.sampled_of [ i ] == image_type )
			return out.sampled_images [ i ];

	uint32_t made = emit_id ( out );

	out.globals.op ( SPIRV_OP_TYPE_SAMPLED_IMAGE, made, image_type );
	out.sampled_of.push ( image_type );
	out.sampled_images.push ( made );

	return made;

}

shade::emit_place* shade::emit_place_of ( emitter& out, variable* of ) {

	for ( emit_place& each : out.places )
		if ( each.of == of )
			return &each;

	if ( of->kind == variable_kind::RESOURCE || of->kind == variable_kind::CONSTANT || of->kind == variable_kind::OWN )
		return emit_global ( out, of );

	return nullptr;

}

shade::emit_place* shade::emit_global ( emitter& out, variable* of ) {

	emit_place made;
	const type* holds = of->of;
	uint32_t storage = 0;
	uint32_t pointee = 0;

	made.of = of;
	made.holds = holds;

	if ( of->kind == variable_kind::CONSTANT ) {

		pointee = emit_type_of ( out, holds, EMIT_PLAIN );
		storage = SPIRV_STORAGE_PRIVATE;

		uint32_t initial = of->declared && of->declared->third ? emit_list ( out, of->declared->third, holds ) : 0;

		made.pointer = emit_id ( out );

		if ( initial )
			out.globals.op ( SPIRV_OP_VARIABLE, emit_pointer_of ( out, storage, pointee ), made.pointer, storage, initial );
		else
			out.globals.op ( SPIRV_OP_VARIABLE, emit_pointer_of ( out, storage, pointee ), made.pointer, storage );

	} else if ( of->kind == variable_kind::OWN ) {

		uint32_t nothing = emit_id ( out );

		pointee = emit_type_of ( out, holds, EMIT_PLAIN );
		storage = SPIRV_STORAGE_PRIVATE;
		out.globals.op ( SPIRV_OP_CONSTANT_NULL, pointee, nothing );
		made.pointer = emit_id ( out );
		out.globals.op ( SPIRV_OP_VARIABLE, emit_pointer_of ( out, storage, pointee ), made.pointer, storage, nothing );

	} else {

		switch ( of->resource ) {

			case resource_kind::UNIFORM:

				storage = SPIRV_STORAGE_UNIFORM;
				pointee = emit_type_of ( out, holds, EMIT_STD140 );
				out.notes.op ( SPIRV_OP_DECORATE, pointee, SPIRV_DECORATION_BLOCK );

				break;

			case resource_kind::DRAW_CONSTANTS:

				storage = SPIRV_STORAGE_PUSH_CONSTANT;
				pointee = emit_type_of ( out, holds, EMIT_STD140 );
				out.notes.op ( SPIRV_OP_DECORATE, pointee, SPIRV_DECORATION_BLOCK );

				break;

			case resource_kind::BUFFER:
			case resource_kind::RW_BUFFER:

				storage = SPIRV_STORAGE_STORAGE_BUFFER;
				pointee = emit_type_of ( out, holds, EMIT_STD430 );

				break;

			default:

				storage = SPIRV_STORAGE_UNIFORM_CONSTANT;
				pointee = emit_type_of ( out, holds, EMIT_PLAIN );
				made.handle = holds->kind != type_kind::ARRAY;
				out.tables = out.tables || !made.handle;

				break;

		}

		made.pointer = emit_id ( out );
		out.globals.op ( SPIRV_OP_VARIABLE, emit_pointer_of ( out, storage, pointee ), made.pointer, storage );

		if ( of->resource != resource_kind::DRAW_CONSTANTS ) {

			out.notes.op ( SPIRV_OP_DECORATE, made.pointer, SPIRV_DECORATION_SET, of->set );
			out.notes.op ( SPIRV_OP_DECORATE, made.pointer, SPIRV_DECORATION_BINDING, of->binding );

		}

		if ( of->resource == resource_kind::BUFFER )
			out.notes.op ( SPIRV_OP_DECORATE, made.pointer, 24u );

	}

	made.storage = storage;
	made.type_id = pointee;
	out.interface.push ( made.pointer );
	out.places.push ( made );

	return &out.places.back ( );

}

uint32_t shade::emit_shape_of ( emitter& out, uint32_t returns, const uint32_t* kinds, int32_t count ) {

	emit_shape made;

	made.words [ made.count++ ] = returns;

	for ( int32_t i = 0; i < count; i++ )
		made.words [ made.count++ ] = kinds [ i ];

	for ( const emit_shape& each : out.shapes )
		if ( each.count == made.count && stock::bytes_equal ( each.words, made.words, sizeof ( made.words ) ) )
			return each.id;

	made.id = emit_id ( out );
	out.globals.begin ( SPIRV_OP_TYPE_FUNCTION );
	out.globals.put ( made.id );

	for ( int32_t i = 0; i < made.count; i++ )
		out.globals.put ( made.words [ i ] );

	out.globals.end ( );
	out.shapes.push ( made );

	return made.id;

}

uint32_t shade::emit_function_id ( emitter& out, function* of ) {

	for ( const emit_function& each : out.functions )
		if ( each.of == of )
			return each.id;

	emit_function made;

	made.of = of;
	made.id = emit_id ( out );
	out.functions.push ( made );

	return made.id;

}

void shade::emit_function_body ( emitter& out, function* of, uint32_t id ) {

	uint32_t returns = emit_type_of ( out, of->returns, EMIT_PLAIN );
	uint32_t kinds [ CHECKER_PARAMETERS_MOST ] = { };
	uint32_t values [ CHECKER_PARAMETERS_MOST ] = { };

	for ( int32_t i = 0; i < of->parameter_count; i++ ) {

		uint32_t holds = emit_type_of ( out, of->parameters [ i ]->of, EMIT_PLAIN );

		kinds [ i ] = of->parameters [ i ]->mode == passing::IN ? holds : emit_pointer_of ( out, SPIRV_STORAGE_FUNCTION, holds );

	}

	uint32_t shape = emit_shape_of ( out, returns, kinds, of->parameter_count );

	spirv_words saved_code = stock::move ( out.code );
	spirv_words saved_locals = stock::move ( out.locals );
	function* saved_current = out.current;
	uint32_t saved_block = out.block;
	bool saved_open = out.open;

	out.code = spirv_words ( );
	out.locals = spirv_words ( );
	out.current = of;

	for ( int32_t i = 0; i < of->parameter_count; i++ )
		values [ i ] = emit_id ( out );

	uint32_t first = emit_id ( out );

	out.block = first;
	out.open = true;

	for ( int32_t i = 0; i < of->parameter_count; i++ ) {

		variable* parameter = of->parameters [ i ];
		emit_place place_made;

		place_made.of = parameter;
		place_made.holds = parameter->of;
		place_made.storage = SPIRV_STORAGE_FUNCTION;
		place_made.type_id = emit_type_of ( out, parameter->of, EMIT_PLAIN );

		if ( parameter->mode == passing::IN ) {

			place_made.pointer = emit_temporary ( out, parameter->of );
			out.code.op ( SPIRV_OP_STORE, place_made.pointer, values [ i ] );

		} else {

			place_made.pointer = values [ i ];

		}

		out.places.push ( place_made );

	}

	emit_statement ( out, of->body );

	if ( out.open ) {

		if ( of->returns->kind == type_kind::NOTHING ) {

			out.code.op ( SPIRV_OP_RETURN );

		} else {

			uint32_t nothing = emit_id ( out );

			out.globals.op ( SPIRV_OP_CONSTANT_NULL, returns, nothing );
			out.code.op ( SPIRV_OP_RETURN_VALUE, nothing );

		}

	}

	spirv_words function_words;

	function_words.op ( SPIRV_OP_FUNCTION, returns, id, SPIRV_FUNCTION_NONE, shape );

	for ( int32_t i = 0; i < of->parameter_count; i++ )
		function_words.op ( SPIRV_OP_FUNCTION_PARAMETER, kinds [ i ], values [ i ] );

	function_words.op ( SPIRV_OP_LABEL, first );

	for ( uint32_t word : out.locals.words )
		function_words.words.push ( word );

	for ( uint32_t word : out.code.words )
		function_words.words.push ( word );

	function_words.op ( SPIRV_OP_FUNCTION_END );
	out.code = stock::move ( saved_code );
	out.locals = stock::move ( saved_locals );
	out.current = saved_current;
	out.block = saved_block;
	out.open = saved_open;

	for ( uint32_t word : function_words.words )
		out.code.words.push ( word );

}

uint32_t shade::emit_entry_input ( emitter& out, const type* of, built_in built, int32_t location, stage of_stage, bool flat ) {

	const type* stored = of;

	if ( built == built_in::VERTEX_INDEX || built == built_in::INSTANCE_INDEX )
		stored = type_number ( out.state->types, scalar::INT, 1 );

	uint32_t holds = emit_type_of ( out, stored, EMIT_PLAIN );
	uint32_t pointer = emit_id ( out );

	out.globals.op ( SPIRV_OP_VARIABLE, emit_pointer_of ( out, SPIRV_STORAGE_INPUT, holds ), pointer, SPIRV_STORAGE_INPUT );
	out.interface.push ( pointer );

	if ( built != built_in::NONE ) {

		uint32_t names [ static_cast < int32_t > ( built_in::COUNT ) ] = { 0, of_stage == stage::PIXEL ? 15u : 0u, SPIRV_BUILT_IN_VERTEX_INDEX, SPIRV_BUILT_IN_INSTANCE_INDEX, 17u, 22u, 28u, 26u, 27u };

		out.notes.op ( SPIRV_OP_DECORATE, pointer, SPIRV_DECORATION_BUILT_IN, names [ static_cast < int32_t > ( built ) ] );

	} else {

		out.notes.op ( SPIRV_OP_DECORATE, pointer, SPIRV_DECORATION_LOCATION, location );

		if ( flat )
			out.notes.op ( SPIRV_OP_DECORATE, pointer, 14u );

	}

	uint32_t value = emit_load ( out, stored, pointer );

	if ( stored != of ) {

		uint32_t cast = emit_id ( out );

		out.code.op ( 124u, emit_type_of ( out, of, EMIT_PLAIN ), cast, value );
		value = cast;

	}

	return value;

}

void shade::emit_entry_output ( emitter& out, uint32_t value, const type* of, built_in built, int32_t location, stage of_stage ) {

	uint32_t holds = emit_type_of ( out, of, EMIT_PLAIN );

	if ( built == built_in::POSITION && of_stage == stage::VERTEX ) {

		uint32_t block = emit_id ( out );
		uint32_t pointer = emit_id ( out );
		uint32_t member = emit_id ( out );

		out.globals.op ( SPIRV_OP_TYPE_STRUCT, block, holds );
		out.notes.op ( SPIRV_OP_DECORATE, block, SPIRV_DECORATION_BLOCK );
		out.notes.op ( SPIRV_OP_MEMBER_DECORATE, block, 0, SPIRV_DECORATION_BUILT_IN, SPIRV_BUILT_IN_POSITION );
		out.notes.op ( SPIRV_OP_MEMBER_DECORATE, block, 0, SPIRV_DECORATION_INVARIANT );
		out.globals.op ( SPIRV_OP_VARIABLE, emit_pointer_of ( out, SPIRV_STORAGE_OUTPUT, block ), pointer, SPIRV_STORAGE_OUTPUT );
		out.code.op ( SPIRV_OP_ACCESS_CHAIN, emit_pointer_of ( out, SPIRV_STORAGE_OUTPUT, holds ), member, pointer, emit_whole ( out, 0 ) );
		out.code.op ( SPIRV_OP_STORE, member, value );
		out.interface.push ( pointer );

		return;

	}

	if ( built == built_in::COVERAGE ) {

		uint32_t count = emit_natural ( out, 1u );
		uint32_t masks = emit_id ( out );
		uint32_t pointer = emit_id ( out );
		uint32_t first = emit_id ( out );

		out.globals.op ( SPIRV_OP_TYPE_ARRAY, masks, holds, count );
		out.globals.op ( SPIRV_OP_VARIABLE, emit_pointer_of ( out, SPIRV_STORAGE_OUTPUT, masks ), pointer, SPIRV_STORAGE_OUTPUT );
		out.notes.op ( SPIRV_OP_DECORATE, pointer, SPIRV_DECORATION_BUILT_IN, SPIRV_BUILT_IN_SAMPLE_MASK );
		out.code.op ( SPIRV_OP_ACCESS_CHAIN, emit_pointer_of ( out, SPIRV_STORAGE_OUTPUT, holds ), first, pointer, emit_whole ( out, 0 ) );
		out.code.op ( SPIRV_OP_STORE, first, value );
		out.interface.push ( pointer );

		return;

	}

	uint32_t pointer = emit_id ( out );

	out.globals.op ( SPIRV_OP_VARIABLE, emit_pointer_of ( out, SPIRV_STORAGE_OUTPUT, holds ), pointer, SPIRV_STORAGE_OUTPUT );
	out.interface.push ( pointer );

	if ( built == built_in::DEPTH ) {

		out.notes.op ( SPIRV_OP_DECORATE, pointer, SPIRV_DECORATION_BUILT_IN, 22u );
		out.depth_written = true;

	} else {

		out.notes.op ( SPIRV_OP_DECORATE, pointer, SPIRV_DECORATION_LOCATION, location );

		if ( of_stage == stage::VERTEX && ( of->of == scalar::INT || of->of == scalar::UINT ) )
			out.notes.op ( SPIRV_OP_DECORATE, pointer, 14u );

	}

	out.code.op ( SPIRV_OP_STORE, pointer, value );

}

void shade::emit_entry ( emitter& out, function* entry ) {

	uint32_t main = emit_id ( out );
	uint32_t nothing = emit_type_of ( out, out.state->types.nothing, EMIT_PLAIN );
	uint32_t shape = emit_shape_of ( out, nothing, nullptr, 0 );
	uint32_t label = emit_id ( out );
	uint32_t arguments [ CHECKER_PARAMETERS_MOST ] = { };
	int32_t input = 0;

	out.code = spirv_words ( );
	out.block = label;
	out.open = true;

	for ( int32_t i = 0; i < entry->parameter_count; i++ ) {

		const type* of = entry->parameters [ i ]->of;

		if ( of->kind == type_kind::STRUCTURE ) {

			uint32_t parts [ 64 ] = { };

			for ( int32_t f = 0; f < of->field_count && f < 64; f++ ) {

				const stage_value& value = out.reflect->inputs [ input++ ];
				bool flat = entry->of == stage::PIXEL && of->fields [ f ].of->of != scalar::FLOAT;

				parts [ f ] = emit_entry_input ( out, of->fields [ f ].of, value.built, value.location, entry->of, flat );

			}

			arguments [ i ] = emit_id ( out );
			out.code.begin ( SPIRV_OP_COMPOSITE_CONSTRUCT );
			out.code.put ( emit_type_of ( out, of, EMIT_PLAIN ) );
			out.code.put ( arguments [ i ] );

			for ( int32_t f = 0; f < of->field_count && f < 64; f++ )
				out.code.put ( parts [ f ] );

			out.code.end ( );

		} else {

			const stage_value& value = out.reflect->inputs [ input++ ];

			arguments [ i ] = emit_entry_input ( out, of, value.built, value.location, entry->of, entry->of == stage::PIXEL && of->of != scalar::FLOAT );

		}

	}

	uint32_t called = emit_function_id ( out, entry );
	uint32_t result = emit_id ( out );

	out.code.begin ( SPIRV_OP_FUNCTION_CALL );
	out.code.put ( emit_type_of ( out, entry->returns, EMIT_PLAIN ) );
	out.code.put ( result );
	out.code.put ( called );

	for ( int32_t i = 0; i < entry->parameter_count; i++ )
		out.code.put ( arguments [ i ] );

	out.code.end ( );

	const type* returns = entry->returns;
	int32_t output = 0;

	if ( returns->kind == type_kind::STRUCTURE ) {

		for ( int32_t f = 0; f < returns->field_count; f++ ) {

			const stage_value& value = out.reflect->outputs [ output++ ];
			uint32_t part = emit_id ( out );

			out.code.op ( SPIRV_OP_COMPOSITE_EXTRACT, emit_type_of ( out, returns->fields [ f ].of, EMIT_PLAIN ), part, result, f );
			emit_entry_output ( out, part, returns->fields [ f ].of, value.built, value.location, entry->of );

		}

	} else if ( returns->kind != type_kind::NOTHING ) {

		const stage_value& value = out.reflect->outputs [ 0 ];

		emit_entry_output ( out, result, returns, value.built, value.location, entry->of );

	}

	out.code.op ( SPIRV_OP_RETURN );

	spirv_words wrapper = stock::move ( out.code );

	out.code = spirv_words ( );

	for ( int32_t i = 0; i < out.functions.count ( ); i++ ) {

		if ( out.functions [ i ].written )
			continue;

		out.functions [ i ].written = true;
		emit_function_body ( out, out.functions [ i ].of, out.functions [ i ].id );

	}

	spirv_words functions = stock::move ( out.code );

	out.code = spirv_words ( );
	out.code.op ( SPIRV_OP_FUNCTION, nothing, main, SPIRV_FUNCTION_NONE, shape );
	out.code.op ( SPIRV_OP_LABEL, label );

	for ( uint32_t word : wrapper.words )
		out.code.words.push ( word );

	out.code.op ( SPIRV_OP_FUNCTION_END );

	for ( uint32_t word : functions.words )
		out.code.words.push ( word );

	uint32_t models [ 3 ] = { SPIRV_MODEL_VERTEX, SPIRV_MODEL_FRAGMENT, SPIRV_MODEL_COMPUTE };

	out.head.begin ( SPIRV_OP_ENTRY_POINT );
	out.head.put ( models [ static_cast < int32_t > ( entry->of ) ] );
	out.head.put ( main );
	out.head.put_text ( "main" );

	for ( uint32_t each : out.interface )
		out.head.put ( each );

	out.head.end ( );

	if ( entry->of == stage::PIXEL )
		out.head.op ( SPIRV_OP_EXECUTION_MODE, main, SPIRV_MODE_ORIGIN_UPPER_LEFT );

	if ( entry->of == stage::PIXEL && out.depth_written )
		out.head.op ( SPIRV_OP_EXECUTION_MODE, main, 12u );

	if ( entry->of == stage::COMPUTE )
		out.head.op ( SPIRV_OP_EXECUTION_MODE, main, SPIRV_MODE_LOCAL_SIZE, entry->group [ 0 ], entry->group [ 1 ], entry->group [ 2 ] );

}

bool shade::emit_spirv ( checker& state, function* entry, reflection& reflect, stock::list < uint32_t >& words, problems& report ) {

	emitter out;

	out.state = &state;
	out.report = &report;
	out.reflect = &reflect;
	out.glsl = emit_id ( out );
	emit_entry ( out, entry );

	spirv_words start;

	start.op ( SPIRV_OP_CAPABILITY, SPIRV_CAPABILITY_SHADER );

	if ( out.query )
		start.op ( SPIRV_OP_CAPABILITY, 50u );

	if ( out.extended )
		start.op ( SPIRV_OP_CAPABILITY, 49u );

	if ( out.tables ) {

		start.op ( SPIRV_OP_CAPABILITY, SPIRV_CAPABILITY_NON_UNIFORM );
		start.op ( SPIRV_OP_CAPABILITY, SPIRV_CAPABILITY_NON_UNIFORM_TEXTURES );

	}

	if ( out.ray_query )
		start.op ( SPIRV_OP_CAPABILITY, SPIRV_CAPABILITY_RAY_QUERY );

	if ( out.demotes )
		start.op ( SPIRV_OP_CAPABILITY, SPIRV_CAPABILITY_DEMOTE );

	if ( out.ray_query ) {

		start.begin ( SPIRV_OP_EXTENSION );
		start.put_text ( "SPV_KHR_ray_query" );
		start.end ( );

	}

	if ( out.demotes ) {

		start.begin ( SPIRV_OP_EXTENSION );
		start.put_text ( "SPV_EXT_demote_to_helper_invocation" );
		start.end ( );

	}

	start.begin ( SPIRV_OP_EXT_INST_IMPORT );
	start.put ( out.glsl );
	start.put_text ( "GLSL.std.450" );
	start.end ( );
	start.op ( SPIRV_OP_MEMORY_MODEL, SPIRV_ADDRESSING_LOGICAL, SPIRV_MEMORY_GLSL450 );

	words.clear ( );
	words.push ( SPIRV_MAGIC );
	words.push ( SPIRV_VERSION_1_5 );
	words.push ( 0 );
	words.push ( out.next );
	words.push ( 0 );

	const spirv_words* parts [ 5 ] = { &start, &out.head, &out.notes, &out.globals, &out.code };

	for ( const spirv_words* part : parts )
		for ( uint32_t word : part->words )
			words.push ( word );

	return report.spots.count ( ) == 0;

}