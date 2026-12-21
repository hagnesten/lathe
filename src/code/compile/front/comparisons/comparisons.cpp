#include "code/compile/front/comparisons/comparisons.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/expressions/access/access.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/expressions/unary/unary.h"
#include "code/compile/front/initialize/initialize.h"

bool code::comparisons_is_defaulted_equal ( translation& t, int32_t function_index ) {

	const function& one = t.functions [ function_index ];

	return ( one.flags & FUNCTION_DEFAULTED ) && one.record >= 0 && one.name == names_intern ( t.names, "operator==" );

}

bool code::comparisons_part ( translation& t, int32_t type, int32_t left, int32_t right, int32_t place, int32_t& value, int32_t& known ) {

	operand a;
	operand b;

	a.kind = operand_kind::ADDRESS;
	a.lvalue = true;
	a.type = type;
	a.value = left;
	a.place = place;
	b = a;
	b.value = right;

	operand compared = expressions_combine ( t, mark_of ( "==" ), a, b, place );

	if ( expressions_is_bad ( compared ) )
		return false;

	return convert_condition ( t, compared, place, value, known );

}

code::operand code::comparisons_default_equal ( translation& t, int32_t record_index, int32_t left, int32_t right, int32_t place ) {

	stock::list < int64_t > offsets;
	stock::list < int32_t > types;
	stock::list < int64_t > flat_offsets;
	stock::list < int32_t > flat_types;

	initialize_parts ( t, record_index, offsets, types );

	for ( int32_t i = 0; i < offsets.count ( ); i++ ) {

		int64_t at = offsets [ i ];
		int32_t type = types [ i ];
		int64_t repeat = 1;

		while ( types_kind ( t.types, type ) == type_kind::ARRAY ) {

			repeat *= types_at ( t.types, type ).length;
			type = types_at ( t.types, type ).base;

		}

		int64_t size = scopes_size ( t, type );

		for ( int64_t k = 0; k < repeat; k++ ) {

			flat_offsets.push ( at + k * size );
			flat_types.push ( type );

		}

	}

	stock::list < int32_t > blocks;
	stock::list < int32_t > values;
	bool live = lower_live ( t );
	int32_t done = live ? lower_block ( t ) : -1;
	int32_t decided = flat_offsets.empty ( ) ? 1 : -1;

	for ( int32_t k = 0; k < flat_offsets.count ( ); k++ ) {

		int32_t value = -1;
		int32_t known = -1;
		bool last = k + 1 == flat_offsets.count ( );

		if ( !comparisons_part ( t, flat_types [ k ], lower_offset ( t, left, flat_offsets [ k ] ), lower_offset ( t, right, flat_offsets [ k ] ), place, value, known ) )
			return expressions_bad ( );

		if ( known == 0 || ( known > 0 && last ) ) {

			decided = known;

			break;

		}

		if ( known > 0 || !live )
			continue;

		if ( last ) {

			blocks.push ( lower_here ( t ) );
			values.push ( value );

			break;

		}

		int32_t next = lower_block ( t );

		blocks.push ( lower_here ( t ) );
		values.push ( lower_constant ( t, ir_type::B, 0 ) );
		lower_branch ( t, value, next, done );
		lower_enter ( t, next );

	}

	if ( !live || ( blocks.empty ( ) && decided >= 0 ) ) {

		if ( live && done >= 0 ) {

			lower_jump ( t, done );
			lower_enter ( t, done );

		}

		if ( decided >= 0 )
			return convert_bool ( decided != 0 );

		operand made;

		made.kind = operand_kind::VALUE;
		made.type = types_builtin ( type_kind::BOOL );

		return made;

	}

	if ( decided >= 0 ) {

		blocks.push ( lower_here ( t ) );
		values.push ( lower_constant ( t, ir_type::B, decided ) );

	}

	lower_jump ( t, done );
	lower_enter ( t, done );

	operand made;

	made.kind = operand_kind::VALUE;
	made.type = types_builtin ( type_kind::BOOL );
	made.condition = true;
	made.value = lower_phi ( t, ir_type::B );

	for ( int32_t k = 0; k < blocks.count ( ); k++ )
		lower_phi_add ( t, made.value, blocks [ k ], values [ k ] );

	return made;

}

code::operand code::comparisons_rewritten ( translation& t, uint32_t mark, const operand* operands, int32_t place, bool& found ) {

	found = false;

	if ( mark == mark_of ( "!=" ) ) {

		operand equal = expressions_overloaded ( t, mark_of ( "==" ), operands, 2, place, found );

		if ( !found || expressions_is_bad ( equal ) )
			return equal;

		return expressions_unary_operation ( t, mark_of ( "!" ), equal, place );

	}

	if ( mark != mark_of ( "<" ) && mark != mark_of ( ">" ) && mark != mark_of ( "<=" ) && mark != mark_of ( ">=" ) )
		return expressions_bad ( );

	operand ordered = expressions_overloaded ( t, mark_of ( "<=>" ), operands, 2, place, found );

	if ( !found || expressions_is_bad ( ordered ) )
		return ordered;

	return expressions_combine ( t, mark, ordered, convert_constant ( types_builtin ( type_kind::INT ), 0 ), place );

}