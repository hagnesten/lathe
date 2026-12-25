#include "shade/processor/module/module.h"
#include "shade/processor/quick/quick.h"
#include "shade/spirv/words/words.h"
#include "stock/strings/writer/writer.h"

constinit const shade::processor_type shade::processor_no_type;

bool shade::processor_has_result ( uint32_t code ) {

	const uint32_t none [ ] = { 0u, 2u, 3u, 4u, 5u, 6u, 8u, 10u, 14u, 15u, 16u, 17u, 39u, 56u, 62u, 63u, 71u, 72u, 99u, 224u, 225u, 246u, 247u, 249u, 250u, 251u, 252u, 253u, 254u, 255u, 317u, 330u, 331u, 332u, 4416u, SPIRV_OP_DEMOTE, SPIRV_OP_RAY_QUERY_BEGIN };

	for ( uint32_t each : none )
		if ( each == code )
			return false;

	return true;

}

bool shade::processor_result_first ( uint32_t code ) {

	return code == 7u || code == SPIRV_OP_EXT_INST_IMPORT || code == SPIRV_OP_LABEL || processor_type_code ( code );

}

bool shade::processor_type_code ( uint32_t code ) {

	return ( code >= SPIRV_OP_TYPE_VOID && code <= 38u ) || code == SPIRV_OP_TYPE_RAY_QUERY || code == SPIRV_OP_TYPE_RAY_SCENE;

}

const shade::processor_type& shade::processor_type_at ( const processor_module& module, uint32_t id ) {

	if ( id >= module.bound || id >= static_cast < uint32_t > ( module.types.count ( ) ) )
		return processor_no_type;

	return module.types [ static_cast < int32_t > ( id ) ];

}

const shade::processor_type& shade::processor_value_type ( const processor_module& module, uint32_t id ) {

	if ( id >= module.bound )
		return processor_no_type;

	return processor_type_at ( module, module.type_of [ static_cast < int32_t > ( id ) ] );

}

bool shade::processor_types_add ( processor_module& into, uint32_t id, const processor_instruction& at, stock::text& why ) {

	const uint32_t* operand = into.words.data ( ) + at.at;
	processor_type made;
	auto inner = [ & ] ( int32_t index ) -> const processor_type& { return processor_type_at ( into, operand [ index ] ); };

	switch ( at.code ) {

		case SPIRV_OP_TYPE_VOID:

			made.kind = processor_kind::VOID;

			break;

		case SPIRV_OP_TYPE_BOOL:

			made.kind = processor_kind::BOOL;
			made.scalar = processor_kind::BOOL;
			made.words = 1;

			break;

		case SPIRV_OP_TYPE_INT:
		case SPIRV_OP_TYPE_FLOAT:

			if ( operand [ 1 ] != 32 ) {

				why = stock::text ( "only 32-bit numbers are supported" );

				return false;

			}

			made.kind = at.code == SPIRV_OP_TYPE_FLOAT ? processor_kind::FLOAT : operand [ 2 ] ? processor_kind::INT : processor_kind::UINT;
			made.scalar = made.kind;
			made.words = 1;

			break;

		case SPIRV_OP_TYPE_VECTOR:

			made.kind = processor_kind::VECTOR;
			made.element = operand [ 1 ];
			made.count = static_cast < int32_t > ( operand [ 2 ] );
			made.rows = made.count;
			made.scalar = inner ( 1 ).kind;
			made.words = made.count;

			break;

		case SPIRV_OP_TYPE_MATRIX:

			made.kind = processor_kind::MATRIX;
			made.element = operand [ 1 ];
			made.count = static_cast < int32_t > ( operand [ 2 ] );
			made.columns = made.count;
			made.rows = inner ( 1 ).rows;
			made.scalar = processor_kind::FLOAT;
			made.words = made.rows * made.columns;

			break;

		case SPIRV_OP_TYPE_IMAGE:

			made.kind = processor_kind::IMAGE;
			made.element = operand [ 1 ];
			made.dimension = static_cast < int32_t > ( operand [ 2 ] );
			made.depth = static_cast < int32_t > ( operand [ 3 ] );
			made.arrayed = operand [ 4 ] != 0;
			made.sampled = static_cast < int32_t > ( operand [ 6 ] );
			made.format = static_cast < int32_t > ( operand [ 7 ] );
			made.scalar = inner ( 1 ).kind;
			made.words = PROCESSOR_HANDLE_WORDS;

			break;

		case SPIRV_OP_TYPE_SAMPLER:

			made.kind = processor_kind::SAMPLER;
			made.words = PROCESSOR_HANDLE_WORDS;

			break;

		case SPIRV_OP_TYPE_RAY_SCENE:

			made.kind = processor_kind::RAY_SCENE;
			made.words = PROCESSOR_HANDLE_WORDS;

			break;

		case SPIRV_OP_TYPE_RAY_QUERY:

			made.kind = processor_kind::RAY_QUERY;
			made.words = PROCESSOR_QUERY_WORDS;

			break;

		case SPIRV_OP_TYPE_SAMPLED_IMAGE:

			made.kind = processor_kind::SAMPLED_IMAGE;
			made.element = operand [ 1 ];
			made.words = PROCESSOR_HANDLE_WORDS;

			break;

		case SPIRV_OP_TYPE_ARRAY:

			made.kind = processor_kind::ARRAY;
			made.element = operand [ 1 ];
			made.count = operand [ 2 ] < into.bound ? static_cast < int32_t > ( into.literal [ static_cast < int32_t > ( operand [ 2 ] ) ] ) : 0;
			made.words = made.count * inner ( 1 ).words;

			break;

		case SPIRV_OP_TYPE_RUNTIME_ARRAY:

			made.kind = processor_kind::RUNTIME_ARRAY;
			made.element = operand [ 1 ];

			break;

		case SPIRV_OP_TYPE_STRUCT:

			made.kind = processor_kind::STRUCTURE;
			made.count = at.count - 1;
			made.first_member = into.members.count ( );

			for ( int32_t i = 1; i < at.count; i++ ) {

				processor_member member;

				member.type = operand [ i ];
				member.plain = made.words;
				made.words += inner ( i ).words;
				into.members.push ( member );

			}

			break;

		case 32u:

			made.kind = processor_kind::POINTER;
			made.storage = operand [ 1 ];
			made.element = operand [ 2 ];
			made.words = PROCESSOR_POINTER_WORDS;

			break;

		case SPIRV_OP_TYPE_FUNCTION:

			made.kind = processor_kind::FUNCTION;
			made.element = operand [ 1 ];

			break;

		default: {

			stock::writer line;

			line.add ( "type instruction " ).natural ( at.code ).add ( " is not supported" );
			why = stock::text ( line.get ( ) );

			return false;

		}

	}

	into.types [ static_cast < int32_t > ( id ) ] = made;

	return true;

}

void shade::processor_decorate ( processor_module& into, const processor_instruction& at ) {

	const uint32_t* operand = into.words.data ( ) + at.at;
	uint32_t target = operand [ 0 ];

	if ( target >= into.bound )
		return;

	int32_t index = static_cast < int32_t > ( target );

	if ( at.code == SPIRV_OP_MEMBER_DECORATE ) {

		processor_type& record = into.types [ index ];
		int32_t member = static_cast < int32_t > ( operand [ 1 ] );

		if ( record.kind != processor_kind::STRUCTURE || member < 0 || member >= record.count || at.count < 3 )
			return;

		processor_member& field = into.members [ record.first_member + member ];

		if ( operand [ 2 ] == SPIRV_DECORATION_OFFSET && at.count > 3 )
			field.offset = static_cast < int32_t > ( operand [ 3 ] );
		else if ( operand [ 2 ] == 7u && at.count > 3 )
			field.matrix_stride = static_cast < int32_t > ( operand [ 3 ] );
		else if ( operand [ 2 ] == 4u )
			field.row_major = true;
		else if ( operand [ 2 ] == 5u )
			field.row_major = false;
		else if ( operand [ 2 ] == SPIRV_DECORATION_BUILT_IN && at.count > 3 )
			field.built = static_cast < int32_t > ( operand [ 3 ] );

		return;

	}

	if ( at.count < 2 )
		return;

	uint32_t decoration = operand [ 1 ];
	uint32_t value = at.count > 2 ? operand [ 2 ] : 0;

	if ( decoration == SPIRV_DECORATION_ARRAY_STRIDE )
		into.types [ index ].stride = static_cast < int32_t > ( value );
	else if ( decoration == SPIRV_DECORATION_BLOCK )
		into.types [ index ].block = true;

	int32_t variable = into.variable_at [ index ];

	if ( variable < 0 )
		return;

	processor_variable& record = into.variables [ variable ];

	if ( decoration == SPIRV_DECORATION_SET )
		record.set = static_cast < int32_t > ( value );
	else if ( decoration == SPIRV_DECORATION_BINDING )
		record.binding = static_cast < int32_t > ( value );
	else if ( decoration == SPIRV_DECORATION_LOCATION )
		record.location = static_cast < int32_t > ( value );
	else if ( decoration == SPIRV_DECORATION_BUILT_IN )
		record.built = static_cast < int32_t > ( value );
	else if ( decoration == 14u )
		record.flat = true;

}

bool shade::processor_constant_fill ( processor_module& into, const processor_instruction& at, stock::text& why ) {

	const uint32_t* operand = into.words.data ( ) + at.at;
	uint32_t id = operand [ 1 ];
	int32_t place = into.value_at [ static_cast < int32_t > ( id ) ];
	int32_t size = processor_value_type ( into, id ).words;
	uint32_t* out = into.defaults.data ( ) + place;

	switch ( at.code ) {

		case 41u:
		case 48u:

			out [ 0 ] = 1;

			return true;

		case 42u:
		case 49u:

			out [ 0 ] = 0;

			return true;

		case SPIRV_OP_CONSTANT:
		case 50u:

			out [ 0 ] = at.count > 2 ? operand [ 2 ] : 0;

			return true;

		case SPIRV_OP_CONSTANT_COMPOSITE:
		case 51u: {

			int32_t filled = 0;

			for ( int32_t i = 2; i < at.count; i++ ) {

				uint32_t part = operand [ i ];

				if ( part >= into.bound ) {

					why = stock::text ( "a constant composite names an unknown id" );

					return false;

				}

				int32_t part_words = processor_value_type ( into, part ).words;
				const uint32_t* from = into.defaults.data ( ) + into.value_at [ static_cast < int32_t > ( part ) ];

				for ( int32_t w = 0; w < part_words && filled < size; w++ )
					out [ filled++ ] = from [ w ];

			}

			return true;

		}

		default:

			for ( int32_t w = 0; w < size; w++ )
				out [ w ] = 0;

			return true;

	}

}

void shade::processor_lay_values ( processor_module& into, const stock::list < int32_t >& owner, const stock::list < uint8_t >& fixed ) {

	int32_t ids = static_cast < int32_t > ( into.bound );

	for ( int32_t i = 0; i < ids; i++ ) {

		int32_t size = processor_type_at ( into, into.type_of [ i ] ).words;

		if ( into.type_of [ i ] == 0 )
			continue;

		if ( owner [ i ] >= 0 && !fixed [ i ] ) {

			into.functions [ owner [ i ] ].value_words += size;

			continue;

		}

		into.value_at [ i ] = into.value_words;
		into.value_words += size;

	}

	stock::list < int32_t > next;

	for ( processor_function& function : into.functions ) {

		function.value_first = into.value_words;
		into.value_words += function.value_words;
		next.push ( function.value_first );

	}

	for ( int32_t i = 0; i < ids; i++ ) {

		if ( into.type_of [ i ] == 0 || owner [ i ] < 0 || fixed [ i ] )
			continue;

		into.value_at [ i ] = next [ owner [ i ] ];
		next [ owner [ i ] ] += processor_type_at ( into, into.type_of [ i ] ).words;

	}

}

bool shade::processor_load ( const uint32_t* words, int32_t count, processor_module& into, stock::text& why ) {

	into = processor_module ( );

	if ( !words || count < SPIRV_HEADER_WORDS || words [ 0 ] != SPIRV_MAGIC ) {

		why = stock::text ( "these words are not a SPIR-V module" );

		return false;

	}

	into.bound = words [ 3 ];

	if ( into.bound == 0 || into.bound > 4000000u ) {

		why = stock::text ( "the module's id bound is out of range" );

		return false;

	}

	const uint32_t beyond [ PROCESSOR_WORDS_BEYOND ] = { };

	into.words.add ( words, count );
	into.words.add ( beyond, PROCESSOR_WORDS_BEYOND );

	int32_t ids = static_cast < int32_t > ( into.bound );
	int32_t at = SPIRV_HEADER_WORDS;

	while ( at < count ) {

		uint32_t size = words [ at ] >> 16;
		processor_instruction made;

		if ( size == 0 || at + static_cast < int32_t > ( size ) > count ) {

			why = stock::text ( "an instruction runs past the end of the module" );

			return false;

		}

		made.code = words [ at ] & 0xFFFFu;
		made.at = at + 1;
		made.count = static_cast < int32_t > ( size ) - 1;
		into.code.push ( made );
		at += static_cast < int32_t > ( size );

	}

	into.types.resize ( ids );
	into.type_of.fill ( ids, 0 );
	into.value_at.fill ( ids, -1 );
	into.label_at.fill ( ids, -1 );
	into.function_at.fill ( ids, -1 );
	into.variable_at.fill ( ids, -1 );
	into.literal.fill ( ids, 0 );

	processor_function* current = nullptr;
	stock::list < int32_t > constants;
	stock::list < int32_t > decorations;
	stock::list < int32_t > owner;

	owner.fill ( ids, -1 );

	for ( int32_t i = 0; i < into.code.count ( ); i++ ) {

		const processor_instruction& each = into.code [ i ];
		const uint32_t* operand = into.words.data ( ) + each.at;
		bool result = processor_has_result ( each.code );
		bool first = processor_result_first ( each.code );
		int32_t needed = result ? ( first ? 1 : 2 ) : 0;

		if ( each.count < needed ) {

			why = stock::text ( "an instruction is missing its result" );

			return false;

		}

		uint32_t id = result ? operand [ first ? 0 : 1 ] : 0;

		if ( result && ( id == 0 || id >= into.bound ) ) {

			why = stock::text ( "a result id is outside the bound" );

			return false;

		}

		if ( result && !first )
			into.type_of [ static_cast < int32_t > ( id ) ] = operand [ 0 ];

		if ( result && current )
			owner [ static_cast < int32_t > ( id ) ] = into.functions.count ( ) - 1;

		if ( processor_type_code ( each.code ) ) {

			if ( !processor_types_add ( into, id, each, why ) )
				return false;

			continue;

		}

		switch ( each.code ) {

			case SPIRV_OP_EXT_INST_IMPORT: {

				const char* name = reinterpret_cast < const char* > ( operand + 1 );

				if ( each.count > 4 && name [ 0 ] == 'G' && name [ 1 ] == 'L' && name [ 2 ] == 'S' && name [ 3 ] == 'L' )
					into.glsl = id;

				break;

			}

			case SPIRV_OP_ENTRY_POINT:

				if ( into.entry == 0 && each.count >= 2 ) {

					into.model = static_cast < int32_t > ( operand [ 0 ] );
					into.entry = operand [ 1 ];

				}

				break;

			case SPIRV_OP_EXECUTION_MODE:

				if ( each.count >= 2 && operand [ 1 ] == SPIRV_MODE_ORIGIN_UPPER_LEFT )
					into.upper_left = true;
				else if ( each.count >= 2 && operand [ 1 ] == 12u )
					into.depth_replacing = true;
				else if ( each.count >= 5 && operand [ 1 ] == SPIRV_MODE_LOCAL_SIZE )
					for ( int32_t g = 0; g < 3; g++ )
						into.group [ g ] = static_cast < int32_t > ( operand [ 2 + g ] );

				break;

			case SPIRV_OP_DECORATE:
			case SPIRV_OP_MEMBER_DECORATE:

				decorations.push ( i );

				break;

			case SPIRV_OP_CONSTANT:
			case 50u:

				into.literal [ static_cast < int32_t > ( id ) ] = each.count > 2 ? operand [ 2 ] : 0;
				constants.push ( i );

				break;

			case 1u:
			case 41u:
			case 42u:
			case SPIRV_OP_CONSTANT_COMPOSITE:
			case 46u:
			case 48u:
			case 49u:
			case 51u:

				constants.push ( i );

				break;

			case SPIRV_OP_VARIABLE: {

				processor_variable made;

				made.id = id;
				made.type = processor_type_at ( into, operand [ 0 ] ).element;
				made.storage = each.count > 2 ? operand [ 2 ] : 0;
				made.initial = each.count > 3 ? operand [ 3 ] : 0;
				made.global = current == nullptr;
				into.variable_at [ static_cast < int32_t > ( id ) ] = into.variables.count ( );
				into.variables.push ( made );

				break;

			}

			case SPIRV_OP_FUNCTION: {

				processor_function made;

				made.id = id;
				made.returns = operand [ 0 ];
				into.function_at [ static_cast < int32_t > ( id ) ] = into.functions.count ( );
				into.functions.push ( made );
				current = &into.functions.back ( );

				break;

			}

			case SPIRV_OP_FUNCTION_PARAMETER:

				if ( !current || current->parameter_count >= PROCESSOR_PARAMETERS_MOST ) {

					why = stock::text ( "a function parameter is out of place" );

					return false;

				}

				current->parameters [ current->parameter_count++ ] = id;

				break;

			case SPIRV_OP_LABEL:

				if ( current && current->first == 0 )
					current->first = i;

				into.label_at [ static_cast < int32_t > ( id ) ] = i;

				break;

			case SPIRV_OP_FUNCTION_END:

				current = nullptr;

				break;

			default:

				break;

		}

	}

	for ( int32_t i : decorations )
		processor_decorate ( into, into.code [ i ] );

	stock::list < uint8_t > fixed;

	processor_find_fixed ( into, constants, fixed );
	processor_lay_values ( into, owner, fixed );
	into.defaults.fill ( into.value_words + PROCESSOR_SCRATCH_WORDS, 0 );

	for ( int32_t i : constants )
		if ( !processor_constant_fill ( into, into.code [ i ], why ) )
			return false;

	for ( int32_t i = 0; i < into.variables.count ( ); i++ ) {

		processor_variable& each = into.variables [ i ];
		bool lane = each.storage == SPIRV_STORAGE_INPUT || each.storage == SPIRV_STORAGE_OUTPUT || each.storage == SPIRV_STORAGE_PRIVATE || each.storage == SPIRV_STORAGE_FUNCTION || each.storage == 4u;
		uint32_t* pointer = into.defaults.data ( ) + into.value_at [ static_cast < int32_t > ( each.id ) ];

		if ( lane ) {

			int32_t size = processor_type_at ( into, each.type ).words;
			int32_t holder = owner [ static_cast < int32_t > ( each.id ) ];

			each.memory = into.memory_words;
			into.memory_words += size;

			if ( holder < 0 ) {

				into.shared_memory = into.memory_words;

			} else {

				processor_function& function = into.functions [ holder ];

				function.memory_first = function.memory_words > 0 ? function.memory_first : each.memory;
				function.memory_words += size;

			}

		}

		pointer [ 0 ] = lane ? PROCESSOR_SPACE_LANE : static_cast < uint32_t > ( i + 1 );
		pointer [ 1 ] = lane ? static_cast < uint32_t > ( each.memory ) : 0u;
		pointer [ 2 ] = each.type;
		pointer [ 3 ] = 0;
		pointer [ 4 ] = 0;

	}

	if ( into.entry == 0 || into.function_at [ static_cast < int32_t > ( into.entry ) ] < 0 ) {

		why = stock::text ( "the module has no entry point" );

		return false;

	}

	processor_decode ( into, fixed );

	return true;

}