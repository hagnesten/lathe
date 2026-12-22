#include "code/compile/front/expressions/rest/rest.h"
#include "code/compile/front/declarations/declarators/declarators.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

int32_t code::expressions_rest_list ( translation& t, int32_t place ) {

	operand list = expressions_assignment ( t );

	if ( list.kind == operand_kind::ADDRESS && list.lvalue && types_is_pointer ( t.types, list.type ) )
		return list.value;

	operand pointer = convert_value ( t, list );

	if ( types_is_pointer ( t.types, pointer.type ) && types_is_pointer ( t.types, types_at ( t.types, pointer.type ).base ) )
		return convert_materialize ( t, pointer );

	if ( !expressions_is_bad ( list ) )
		read_problem ( t, place, "this built-in function needs a va_list variable" );

	return -1;

}

code::operand code::expressions_rest_start ( translation& t, int32_t place ) {

	int32_t failures = t.errors + t.quiet_failures;
	int32_t list = expressions_rest_list ( t, place );
	operand made;

	if ( t.errors + t.quiet_failures != failures )
		return made;

	if ( read_take_mark ( t, "," ) && expressions_is_bad ( expressions_assignment ( t ) ) )
		return made;

	if ( t.emit < 0 || !types_at ( t.types, t.functions [ t.emissions [ t.emit ].function ].type ).variadic ) {

		read_problem ( t, place, "only a function whose parameters end with ... can start a va_list" );

		return made;

	}

	lower_store ( t, list, lower_add ( t, ir_op::REST_ADDRESS, ir_type::I64 ) );
	made.type = types_builtin ( type_kind::VOID );

	return made;

}

code::operand code::expressions_rest_next ( translation& t, int32_t place ) {

	int32_t list = expressions_rest_list ( t, place );
	int32_t type = read_expect ( t, "," ) ? declarations_type_id ( t ) : 0;
	operand made;

	if ( type == 0 || !scopes_complete ( t, type, place ) )
		return made;

	int32_t here = lower_load ( t, ir_type::I64, list );

	lower_store ( t, list, lower_offset ( t, here, 8 ) );
	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = type;
	made.value = calls_by_address ( t, type ) ? lower_load ( t, ir_type::I64, here ) : here;

	return made;

}

code::operand code::expressions_rest_copy ( translation& t, int32_t place ) {

	int32_t to = expressions_rest_list ( t, place );
	int32_t from = read_expect ( t, "," ) ? expressions_rest_list ( t, place ) : -1;
	operand made;

	lower_store ( t, to, lower_load ( t, ir_type::I64, from ) );
	made.type = types_builtin ( type_kind::VOID );

	return made;

}