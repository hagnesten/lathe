#include "code/compile/front/broad_vectors/broad_vectors.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/expressions/arithmetic/arithmetic.h"
#include "code/compile/front/expressions/casts/casts.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"
#include "code/compile/front/vectors/vectors.h"

int32_t code::broad_vectors_of ( translation& t, int32_t element, int32_t bytes ) {

	stock::writer spelled;

	spelled.add ( "vector_size " ).number ( bytes ).letter ( ' ' );
	scopes_write_type ( t, element, spelled );

	int32_t name = names_intern ( t.names, spelled.get ( ), spelled.size ( ) );
	int32_t known = scopes_find_here ( t, ENTITIES_GLOBAL_SCOPE, name );

	if ( known >= 0 )
		return t.symbols [ known ].type;

	int32_t index = t.records.count ( );
	int32_t members = scopes_add ( t, scope_kind::RECORD, ENTITIES_GLOBAL_SCOPE, name, index );
	int32_t type = types_record ( t.types, index );
	int32_t align = t.module.processor == os::processor_kind::ARM64 ? VECTORS_BYTES : bytes;
	record& made = t.records.emplace ( );
	field& lanes = t.fields.emplace ( );

	made.name = name;
	made.scope = ENTITIES_GLOBAL_SCOPE;
	made.members = members;
	made.type = type;
	made.complete = true;
	made.data_size = bytes;
	made.size = bytes;
	made.nv_size = bytes;
	made.align = align;
	made.nv_align = align;
	made.vector_part = vectors_of ( t, element, VECTORS_BYTES, -1 );
	lanes.name = names_intern ( t.names, "__lanes" );
	lanes.type = types_array ( t.types, element, bytes / types_builtin_size ( t.types, element ) );
	lanes.record = index;
	made.fields.push ( t.fields.count ( ) - 1 );
	t.symbols [ scopes_declare ( t, ENTITIES_GLOBAL_SCOPE, name, symbol_kind::TYPE ) ].type = type;

	return type;

}

int32_t code::broad_vectors_part ( const translation& t, int32_t type ) {

	const type_entry& one = types_at ( t.types, type );

	return one.kind == type_kind::RECORD ? t.records [ one.entity ].vector_part : 0;

}

bool code::broad_vectors_is ( const translation& t, int32_t type ) {

	return broad_vectors_part ( t, type ) != 0;

}

bool code::broad_vectors_as_value ( const translation& t, int32_t type ) {

	return broad_vectors_is ( t, type ) || complex_part ( t, type ) != 0;

}

bool code::broad_vectors_any ( const translation& t, int32_t type ) {

	return broad_vectors_is ( t, type ) || vectors_is ( t, type );

}

int32_t code::broad_vectors_element ( const translation& t, int32_t type ) {

	int32_t part = broad_vectors_part ( t, type );

	return types_at ( t.types, part != 0 ? part : type ).base;

}

int32_t code::broad_vectors_count ( const translation& t, int32_t type ) {

	int64_t size = broad_vectors_is ( t, type ) ? t.records [ types_at ( t.types, type ).entity ].size : types_builtin_size ( t.types, type );

	return static_cast < int32_t > ( size / types_builtin_size ( t.types, broad_vectors_element ( t, type ) ) );

}

code::type_entry code::broad_vectors_shape ( const translation& t, int32_t type ) {

	type_entry shape = types_at ( t.types, broad_vectors_part ( t, type ) );

	shape.length = broad_vectors_count ( t, type );

	return shape;

}

int32_t code::broad_vectors_like ( translation& t, int32_t part, int32_t bytes ) {

	return broad_vectors_of ( t, types_at ( t.types, part ).base, bytes );

}

bool code::broad_vectors_match ( translation& t, int32_t from, int32_t to, bool cast ) {

	if ( !broad_vectors_is ( t, from ) || !broad_vectors_is ( t, to ) || scopes_size ( t, from ) != scopes_size ( t, to ) )
		return false;

	int32_t source = broad_vectors_element ( t, from );
	int32_t target = broad_vectors_element ( t, to );

	return cast || source == target || ( types_is_integer ( t.types, source ) && types_is_integer ( t.types, target ) );

}

code::operand code::broad_vectors_piece ( translation& t, const operand& whole, int32_t part, int32_t at ) {

	operand made = whole;

	made.type = part;
	made.global = -1;
	made.lvalue = true;
	made.value = lower_offset ( t, whole.value, at );

	return made;

}

code::operand code::broad_vectors_binary ( translation& t, uint32_t mark, const operand& given_left, const operand& given_right, bool compare, int32_t place ) {

	operand sides [ 2 ] = { given_left, given_right };
	int32_t type = types_unqualified ( t.types, broad_vectors_is ( t, given_left.type ) ? given_left.type : given_right.type );
	int32_t bytes = static_cast < int32_t > ( scopes_size ( t, type ) );
	int32_t part = broad_vectors_part ( t, type );

	for ( operand& side : sides ) {

		bool whole = broad_vectors_is ( t, side.type );

		if ( whole && broad_vectors_match ( t, side.type, type, false ) )
			side = convert_address ( t, side );
		else if ( !whole && types_is_arithmetic ( t.types, types_unqualified ( t.types, side.type ) ) )
			side = vectors_made ( types_at ( t.types, part ).base, convert_materialize ( t, convert_to ( t, side, types_at ( t.types, part ).base, place, false ) ) );
		else {

			stock::writer message;

			message.add ( "these vectors differ: " );
			scopes_write_type ( t, given_left.type, message );
			message.add ( " and " );
			scopes_write_type ( t, given_right.type, message );
			read_problem ( t, place, message );

			return expressions_bad ( );

		}

	}

	operand made = expressions_temporary ( t, compare ? broad_vectors_like ( t, vectors_mask ( t, part ), bytes ) : type, place );

	for ( int32_t at = 0; at < bytes; at += VECTORS_BYTES ) {

		operand pieces [ 2 ];

		for ( int32_t i = 0; i < 2; i++ )
			pieces [ i ] = broad_vectors_is ( t, sides [ i ].type ) ? broad_vectors_piece ( t, sides [ i ], broad_vectors_part ( t, sides [ i ].type ), at ) : sides [ i ];

		operand piece = vectors_binary ( t, mark, pieces [ 0 ], pieces [ 1 ], compare, place );

		if ( expressions_is_bad ( piece ) )
			return piece;

		lower_store ( t, lower_offset ( t, made.value, at ), convert_materialize ( t, piece ) );

	}

	return made;

}

code::operand code::broad_vectors_unary ( translation& t, uint32_t mark, const operand& value, int32_t place ) {

	int32_t type = types_unqualified ( t.types, value.type );
	int32_t bytes = static_cast < int32_t > ( scopes_size ( t, type ) );
	int32_t part = broad_vectors_part ( t, type );
	operand whole = convert_address ( t, value );
	operand made = expressions_temporary ( t, mark == mark_of ( "!" ) ? broad_vectors_like ( t, vectors_mask ( t, part ), bytes ) : type, place );

	for ( int32_t at = 0; at < bytes; at += VECTORS_BYTES ) {

		operand piece = vectors_unary ( t, mark, broad_vectors_piece ( t, whole, part, at ), place );

		if ( expressions_is_bad ( piece ) )
			return piece;

		lower_store ( t, lower_offset ( t, made.value, at ), convert_materialize ( t, piece ) );

	}

	return made;

}

code::operand code::broad_vectors_shuffle ( translation& t, const operand& a, const operand& b, const int64_t* lanes, int32_t count, int32_t place ) {

	int32_t element = broad_vectors_element ( t, a.type );
	int32_t size = types_builtin_size ( t.types, element );
	int32_t given = broad_vectors_count ( t, a.type );
	int32_t type = vectors_of ( t, element, count * size, place );
	operand from [ 2 ] = { convert_address ( t, a ), convert_address ( t, b ) };

	if ( type == element )
		return expressions_bad ( );

	operand made = expressions_temporary ( t, type, place );

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t lane = lanes [ i ] < 0 ? 0 : lanes [ i ];
		int32_t held = lower_load ( t, lower_type ( t, element ), lower_offset ( t, from [ lane / given ].value, lane % given * size ) );

		lower_store ( t, lower_offset ( t, made.value, i * size ), held );

	}

	return broad_vectors_is ( t, type ) ? made : convert_value ( t, made );

}

code::operand code::broad_vectors_lanes ( translation& t, supplied_kind kind, const operand& value, int32_t type, int32_t place ) {

	int32_t from = broad_vectors_element ( t, value.type );
	int32_t to = broad_vectors_element ( t, type );
	int32_t count = broad_vectors_count ( t, type );
	operand whole = convert_address ( t, value );
	operand made = expressions_temporary ( t, type, place );

	for ( int32_t i = 0; i < count; i++ ) {

		operand lane = vectors_made ( from, lower_load ( t, lower_type ( t, from ), lower_offset ( t, whole.value, i * types_builtin_size ( t.types, from ) ) ) );
		operand kept = kind == supplied_kind::LANES_CONVERTED ? convert_arithmetic ( t, lane, to ) : vectors_made ( to, lower_add ( t, ir_op::FSQRT, lower_type ( t, to ), lane.value ) );

		lower_store ( t, lower_offset ( t, made.value, i * types_builtin_size ( t.types, to ) ), convert_materialize ( t, kept ) );

	}

	return broad_vectors_is ( t, type ) ? made : convert_value ( t, made );

}

code::operand code::broad_vectors_choose ( translation& t, const operand& mask, const operand& yes, const operand& no, int32_t place ) {

	int32_t type = types_unqualified ( t.types, broad_vectors_any ( t, yes.type ) ? yes.type : no.type );
	int32_t given = types_unqualified ( t.types, mask.type );
	int32_t element = broad_vectors_any ( t, type ) ? broad_vectors_element ( t, type ) : types_unqualified ( t.types, convert_common ( t, yes.type, no.type ) );
	int32_t bytes = static_cast < int32_t > ( scopes_size ( t, given ) );

	if ( !broad_vectors_any ( t, type ) )
		type = vectors_of ( t, element, bytes, place );

	if ( !types_is_integer ( t.types, broad_vectors_element ( t, given ) ) || broad_vectors_count ( t, given ) != broad_vectors_count ( t, type ) || scopes_size ( t, type ) != bytes ) {

		read_problem ( t, place, "a vector before ? needs integer lanes, as many and as large as those of the values" );

		return expressions_bad ( );

	}

	operand sides [ 2 ] = { yes, no };
	operand zero = convert_constant ( types_builtin ( type_kind::INT ), 0 );
	operand chosen = convert_to ( t, expressions_compare ( t, mark_of ( "!=" ), mask, zero, place ), given, place, true );

	for ( operand& side : sides ) {

		if ( broad_vectors_any ( t, side.type ) ) {

			side = convert_to ( t, side, given, place, true );

			continue;

		}

		operand lane = convert_to ( t, side, element, place, false );
		operand spread = expressions_temporary ( t, type, place );
		int32_t held = convert_materialize ( t, lane );

		for ( int32_t at = 0; at < bytes; at += types_builtin_size ( t.types, element ) )
			lower_store ( t, lower_offset ( t, spread.value, at ), held );

		side = convert_to ( t, broad_vectors_is ( t, type ) ? spread : convert_value ( t, spread ), given, place, true );

	}

	if ( expressions_is_bad ( chosen ) || expressions_is_bad ( sides [ 0 ] ) || expressions_is_bad ( sides [ 1 ] ) )
		return expressions_bad ( );

	operand first = expressions_arithmetic ( t, mark_of ( "&" ), chosen, sides [ 0 ], place );
	operand second = expressions_arithmetic ( t, mark_of ( "&" ), expressions_unary_operation ( t, mark_of ( "~" ), chosen, place ), sides [ 1 ], place );

	return convert_to ( t, expressions_arithmetic ( t, mark_of ( "|" ), first, second, place ), type, place, true );

}