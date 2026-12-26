#include "code/compile/front/system_names/shapes/shapes.h"
#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/fixed/names/names.h"
#include "code/compile/front/member_pointers/member_pointers.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/system_names/entities/entities.h"
#include "code/compile/front/types/types.h"
#include "stock/memory/bytes/bytes.h"

const char* code::shape_builtin ( type_kind kind ) {

	const shape_code codes [ 24 ] = {
		{ type_kind::VOID, "v" }, { type_kind::BOOL, "b" }, { type_kind::CHAR, "c" }, { type_kind::SCHAR, "a" }, { type_kind::UCHAR, "h" }, { type_kind::WCHAR, "w" },
		{ type_kind::CHAR8, "Du" }, { type_kind::CHAR16, "Ds" }, { type_kind::CHAR32, "Di" }, { type_kind::SHORT, "s" }, { type_kind::USHORT, "t" }, { type_kind::INT, "i" },
		{ type_kind::UINT, "j" }, { type_kind::LONG, "l" }, { type_kind::ULONG, "m" }, { type_kind::LLONG, "x" }, { type_kind::ULLONG, "y" }, { type_kind::INT128, "n" },
		{ type_kind::UINT128, "o" }, { type_kind::FLOAT, "f" }, { type_kind::DOUBLE, "d" }, { type_kind::LDOUBLE, "e" }, { type_kind::FLOAT128, "g" }, { type_kind::NULLPTR, "Dn" }
	};

	for ( const shape_code& one : codes )
		if ( one.kind == kind )
			return one.code;

	return nullptr;

}

int32_t code::shape_type ( translation& t, name_tree& tree, int32_t type ) {

	const type_entry one = types_at ( t.types, type );
	const char* builtin = shape_builtin ( one.kind );
	uint8_t qualifiers = one.kind == type_kind::FUNCTION ? 0 : one.qualifiers & ( TYPES_CONST | TYPES_VOLATILE );
	int32_t before = stock::lookup_find ( tree.types, static_cast < uint64_t > ( type ) );

	if ( before >= 0 )
		return before;

	int32_t part = complex_part ( t, type );

	if ( qualifiers == 0 && one.kind == type_kind::RECORD && !broad_vectors_as_value ( t, type ) )
		return entity_record ( t, tree, one.entity );

	int32_t node = name_add ( tree, true );

	stock::lookup_set ( tree.types, static_cast < uint64_t > ( type ), node );

	if ( qualifiers != 0 ) {

		shape_qualifiers ( tree, node, qualifiers );
		name_child ( tree, node, shape_type ( t, tree, types_unqualified ( t.types, type ) ) );

		return node;

	}

	if ( broad_vectors_is ( t, type ) ) {

		type_entry shape = broad_vectors_shape ( t, type );

		name_letters ( tree, node, stock::writer ( ).add ( "Dv" ).number ( shape.length ).letter ( '_' ) );
		name_child ( tree, node, shape_type ( t, tree, shape.base ) );

		return node;

	}

	if ( part != 0 ) {

		name_letters ( tree, node, "C" );
		name_child ( tree, node, shape_type ( t, tree, part ) );

		return node;

	}

	if ( builtin ) {

		tree.nodes [ node ].kept = false;
		name_letters ( tree, node, builtin );

		return node;

	}

	switch ( one.kind ) {

		case type_kind::POINTER:
		case type_kind::REFERENCE:
		case type_kind::RVALUE:

			name_letters ( tree, node, one.kind == type_kind::POINTER ? "P" : one.kind == type_kind::REFERENCE ? "R" : "O" );
			name_child ( tree, node, shape_type ( t, tree, one.base ) );

			break;

		case type_kind::MEMBER:

			name_letters ( tree, node, "M" );
			name_child ( tree, node, shape_type ( t, tree, one.entity ) );
			name_child ( tree, node, types_kind ( t.types, one.base ) == type_kind::FUNCTION ? shape_member ( t, tree, type ) : shape_type ( t, tree, one.base ) );

			break;

		case type_kind::SIZED:

			name_letters ( tree, node, types_is_signed ( t.types, type ) ? "DB" : "DU" );
			shape_length ( tree, node, one.length );
			name_letters ( tree, node, "_" );

			break;

		case type_kind::VECTOR:

			name_letters ( tree, node, stock::writer ( ).add ( "Dv" ).number ( one.length ).letter ( '_' ) );
			name_child ( tree, node, shape_type ( t, tree, one.base ) );

			break;

		case type_kind::ARRAY:

			name_letters ( tree, node, "A" );

			shape_length ( tree, node, one.length );

			name_letters ( tree, node, "_" );
			name_child ( tree, node, shape_type ( t, tree, one.base ) );

			break;

		case type_kind::FUNCTION:

			shape_function ( t, tree, node, type );

			break;

		case type_kind::ENUM:

			entity_enum ( t, tree, node, one.entity );

			break;

		case type_kind::PARAM:

			name_letters ( tree, node, shape_parameter ( one.entity ).get ( ) );

			break;

		case type_kind::TEMPLATE_ID:

			entity_instance ( t, tree, node, one.entity, t.types.arguments.data ( ) + one.first, one.count );

			break;

		case type_kind::AUTO:

			tree.nodes [ node ].kept = false;
			name_letters ( tree, node, one.entity == TYPES_AUTO_EXACT ? "Dc" : "Da" );

			break;

		default:

			name_letters ( tree, node, SHAPES_VAGUE );

			break;

	}

	return node;

}

int32_t code::shape_member ( translation& t, name_tree& tree, int32_t type ) {

	const type_entry one = types_at ( t.types, type );
	int32_t node = name_add ( tree, true );
	int32_t holder = shape_type ( t, tree, one.entity );

	shape_function ( t, tree, node, one.base );

	stock::text alone = name_whole ( tree, node );

	tree.nodes [ node ].whole = stock::writer ( ).add ( name_whole ( tree, holder ) ).add ( alone ).take ( );

	return node;

}

void code::shape_qualifiers ( name_tree& tree, int32_t node, uint8_t qualifiers ) {

	if ( qualifiers & TYPES_VOLATILE )
		name_letters ( tree, node, "V" );

	if ( qualifiers & TYPES_CONST )
		name_letters ( tree, node, "K" );

}

void code::shape_length ( name_tree& tree, int32_t node, int64_t length ) {

	if ( length >= 0 )
		name_letters ( tree, node, stock::writer ( ).number ( length ) );
	else if ( length <= TYPES_LENGTH_PARAM )
		name_letters ( tree, node, shape_parameter ( TYPES_LENGTH_PARAM - length ).get ( ) );
	else if ( length == TYPES_LENGTH_DEPENDENT )
		name_letters ( tree, node, SHAPES_VAGUE );

}

stock::text code::shape_parameter ( int64_t index ) {

	stock::writer spelled;

	spelled.letter ( 'T' );

	if ( index > 0 )
		spelled.number ( index - 1 );

	return spelled.letter ( '_' ).take ( );

}

void code::shape_function ( translation& t, name_tree& tree, int32_t node, int32_t type ) {

	const type_entry one = types_at ( t.types, type );

	shape_qualifiers ( tree, node, one.qualifiers );

	if ( one.qualifiers & TYPES_NOEXCEPT )
		name_letters ( tree, node, "Do" );
	else if ( one.length <= TYPES_LENGTH_PARAM )
		name_letters ( tree, node, stock::writer ( ).add ( "DO" ).add ( shape_parameter ( TYPES_LENGTH_PARAM - one.length ) ).letter ( 'E' ).get ( ) );

	name_letters ( tree, node, "F" );
	name_child ( tree, node, shape_type ( t, tree, one.base ) );
	shape_parameters ( t, tree, node, type, -1 );

	if ( one.qualifiers & ( TYPES_ON_LVALUE | TYPES_ON_TEMPORARY ) )
		name_letters ( tree, node, ( one.qualifiers & TYPES_ON_LVALUE ) ? "R" : "O" );

	name_letters ( tree, node, "E" );

}

void code::shape_parameters ( translation& t, name_tree& tree, int32_t node, int32_t type, int32_t pack ) {

	const type_entry one = types_at ( t.types, type );

	for ( int32_t i = 0; i < one.count; i++ ) {

		int32_t given = t.types.lists [ one.first + i ];
		bool expands = !tree.expanding && ( i == pack || shape_expands ( t, given ) );

		tree.expanding = tree.expanding || i == pack;

		int32_t inner = shape_type ( t, tree, given );

		name_child ( tree, node, expands ? shape_expansion ( tree, inner ) : inner );
		tree.expanding = tree.expanding && i != pack;

	}

	if ( one.variadic || one.count == 0 )
		name_letters ( tree, node, one.variadic ? "z" : "v" );

}

bool code::shape_expands ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	switch ( one.kind ) {

		case type_kind::PARAM:
			return one.variadic;

		case type_kind::POINTER:
		case type_kind::REFERENCE:
		case type_kind::RVALUE:
		case type_kind::ARRAY:
		case type_kind::FUNCTION:
			return shape_expands ( t, one.base );

		case type_kind::MEMBER:
			return shape_expands ( t, one.entity ) || shape_expands ( t, one.base );

		case type_kind::TEMPLATE_ID:

			if ( t.templates [ one.entity ].variadic )
				return true;

			for ( int32_t i = 0; i < one.count; i++ ) {

				const template_argument& given = t.types.arguments [ one.first + i ];

				if ( given.kind == argument_kind::TYPE && !given.expands && shape_expands ( t, given.type ) )
					return true;

			}

			return false;

		default:
			return false;

	}

}

int32_t code::shape_expansion ( name_tree& tree, int32_t inner ) {

	int32_t node = name_add ( tree, true );

	name_letters ( tree, node, "Dp" );
	name_child ( tree, node, inner );

	return node;

}

void code::shape_arguments ( translation& t, name_tree& tree, int32_t node, const template_argument* arguments, int32_t count ) {

	stock::list < template_argument > given;

	given.add ( arguments, count );

	for ( const template_argument& one : given )
		shape_argument ( t, tree, node, one );

}

void code::shape_argument ( translation& t, name_tree& tree, int32_t node, const template_argument& argument ) {

	switch ( argument.kind ) {

		case argument_kind::TYPE: {

			int32_t inner = shape_type ( t, tree, argument.type );

			name_child ( tree, node, argument.expands ? shape_expansion ( tree, inner ) : inner );

			return;

		}

		case argument_kind::VALUE:

			shape_number ( t, tree, node, argument.type, argument.value );

			return;

		case argument_kind::OBJECT:

			shape_object ( t, tree, node, fixed_value ( t.fixed_values [ static_cast < int32_t > ( argument.value ) ] ), true );

			return;

		case argument_kind::PACK:

			name_letters ( tree, node, "J" );
			shape_arguments ( t, tree, node, t.types.arguments.data ( ) + argument.first, argument.count );
			name_letters ( tree, node, "E" );

			return;

		case argument_kind::TEMPLATE:

			name_child ( tree, node, entity_template ( t, tree, static_cast < int32_t > ( argument.value ) ) );

			return;

		case argument_kind::VALUE_PARAM:

			name_letters ( tree, node, argument.expands ? "Xsp" : "X" );
			name_letters ( tree, node, shape_parameter ( argument.value ).get ( ) );
			name_letters ( tree, node, "E" );

			return;

		default:

			name_letters ( tree, node, "X" SHAPES_VAGUE "EE" );

			return;

	}

}

void code::shape_number ( translation& t, name_tree& tree, int32_t node, int32_t type, int64_t value ) {

	const type_entry one = types_at ( t.types, type );
	bool null = one.kind == type_kind::MEMBER && value == member_pointers_null ( t, type ).number;
	int32_t member = one.kind == type_kind::MEMBER && !null ? fixed_names_field ( t, type, value ) : -1;
	stock::writer spelled;

	if ( member >= 0 ) {

		name_letters ( tree, node, "XadL_Z" );
		name_child ( tree, node, entity_field ( t, tree, member ) );
		name_letters ( tree, node, "EE" );

		return;

	}

	name_letters ( tree, node, "L" );
	name_child ( tree, node, shape_type ( t, tree, types_unqualified ( t.types, type ) ) );

	if ( types_is_signed ( t.types, type ) && value < 0 && !null )
		spelled.letter ( 'n' ).natural ( 0 - static_cast < uint64_t > ( value ) );
	else
		spelled.natural ( null ? 0 : static_cast < uint64_t > ( value ) );

	name_letters ( tree, node, spelled.letter ( 'E' ) );

}

void code::shape_object ( translation& t, name_tree& tree, int32_t node, const fixed_value& value, bool top ) {

	const type_entry one = types_at ( t.types, value.type );
	stock::writer spelled;

	if ( one.kind == type_kind::RECORD || one.kind == type_kind::ARRAY ) {

		stock::list < object_part > parts;

		fixed_names_parts ( t, value.type, parts );
		name_letters ( tree, node, top ? "Xtl" : "tl" );
		name_child ( tree, node, shape_type ( t, tree, types_unqualified ( t.types, value.type ) ) );

		while ( !parts.empty ( ) && shape_empty ( fixed_names_part ( t, value, parts.back ( ) ) ) )
			parts.remove ( parts.count ( ) - 1 );

		for ( const object_part& part : parts )
			shape_object ( t, tree, node, fixed_names_part ( t, value, part ), false );

		name_letters ( tree, node, top ? "EE" : "E" );

		return;

	}

	if ( value.global >= 0 ) {

		shape_aimed ( t, tree, node, value, top );

		return;

	}

	if ( !types_is_floating ( t.types, value.type ) ) {

		shape_number ( t, tree, node, value.type, value.number );

		return;

	}

	double real = 0.0;
	uint64_t bits = static_cast < uint64_t > ( value.number );

	if ( one.kind == type_kind::FLOAT ) {

		stock::bytes_copy ( &real, &value.number, 8 );

		float narrow = static_cast < float > ( real );

		bits = 0;
		stock::bytes_copy ( &bits, &narrow, 4 );

	}

	name_letters ( tree, node, "L" );
	name_child ( tree, node, shape_type ( t, tree, value.type ) );

	for ( int32_t shift = !longs_is ( t, value.type ) ? -1 : lower_type ( t, types_unqualified ( t.types, value.type ) ) == ir_type::F80 ? 12 : 60; shift >= 0; shift -= 4 )
		spelled.letter ( "0123456789abcdef" [ static_cast < uint64_t > ( value.high ) >> shift & 15 ] );

	for ( int32_t shift = one.kind == type_kind::FLOAT ? 28 : 60; shift >= 0; shift -= 4 )
		spelled.letter ( "0123456789abcdef" [ bits >> shift & 15 ] );

	name_letters ( tree, node, spelled.letter ( 'E' ) );

}

void code::shape_aimed ( translation& t, name_tree& tree, int32_t node, const fixed_value& value, bool top ) {

	bool pointer = !types_is_reference ( t.types, value.type );
	int32_t aimed = types_at ( t.types, value.type ).base;
	int32_t variable_index = fixed_names_variable ( t, value.global );
	bool part = variable_index >= 0 && types_unqualified ( t.types, t.variables [ variable_index ].type ) != types_unqualified ( t.types, aimed );

	if ( top && ( pointer || part ) )
		name_letters ( tree, node, "X" );

	if ( pointer )
		name_letters ( tree, node, "ad" );

	if ( part ) {

		name_letters ( tree, node, "so" );
		name_child ( tree, node, shape_type ( t, tree, aimed ) );

	}

	name_letters ( tree, node, "L_Z" );
	shape_owner ( t, tree, node, value.global );
	name_letters ( tree, node, "E" );

	if ( part )
		name_letters ( tree, node, stock::writer ( ).add ( value.number == 0 ? "" : stock::writer ( ).number ( value.number ).get ( ) ).letter ( 'E' ) );

	if ( top && ( pointer || part ) )
		name_letters ( tree, node, "E" );

}

void code::shape_owner ( translation& t, name_tree& tree, int32_t node, int32_t symbol ) {

	int32_t variable_index = fixed_names_variable ( t, symbol );

	if ( variable_index >= 0 ) {

		name_child ( tree, node, entity_variable ( t, tree, variable_index ) );

		return;

	}

	int32_t function_index = fixed_names_function ( t, symbol );

	if ( t.functions [ function_index ].made == function_made::VIRTUAL_ENTRY )
		function_index = t.functions [ function_index ].target;

	name_child ( tree, node, entity_function ( t, tree, function_index, structor_form::WHOLE ) );

}

bool code::shape_empty ( const fixed_value& value ) {

	for ( uint8_t byte : value.bytes )
		if ( byte != 0 )
			return false;

	return value.relocations.empty ( );

}