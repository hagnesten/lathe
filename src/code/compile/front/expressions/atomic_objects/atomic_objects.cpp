#include "code/compile/front/expressions/atomic_objects/atomic_objects.h"
#include "code/compile/front/expressions/atomics/atomics.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/fixed_calls/fixed_calls.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/types/types.h"

code::operand code::atomic_objects ( translation& t, const supplied_function& called, int32_t place ) {

	stock::list < operand > given;
	operand target = convert_value ( t, expressions_assignment ( t ) );

	if ( expressions_is_bad ( target ) )
		return target;

	int32_t type = types_is_pointer ( t.types, target.type ) ? types_unqualified ( t.types, types_at ( t.types, target.type ).base ) : 0;
	int64_t size = type != 0 && scopes_complete ( t, type, place ) ? scopes_size ( t, type ) : 0;

	if ( size <= 0 ) {

		stock::writer message;

		message.add ( called.name ).add ( " needs a pointer to an object" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	bool compares = called.op == ir_op::ATOMIC_CAS;
	int32_t number = types_builtin ( type_kind::INT );
	int32_t from = types_pointer ( t.types, types_qualified ( t.types, type, TYPES_CONST ) );
	int32_t to = types_pointer ( t.types, type );
	bool fine = true;

	given.push ( target );

	if ( called.op != ir_op::LOAD )
		fine = atomic_objects_given ( t, given, compares ? to : from );

	if ( fine && called.op != ir_op::STORE )
		fine = atomic_objects_given ( t, given, compares ? from : to );

	if ( fine && compares ) {

		fine = atomic_objects_given ( t, given, number );
		given.pop ( );

	}

	int32_t first = given.count ( );

	fine = fine && atomic_objects_given ( t, given, number ) && ( !compares || atomic_objects_given ( t, given, number ) );

	if ( !fine )
		return expressions_bad ( );

	if ( !atomic_objects_whole ( size ) )
		return atomic_objects_library ( t, called, size, given, place );

	const operand& order = given [ first ];
	operand made;

	made.type = types_builtin ( type_kind::VOID );
	atomic_objects_lower ( t, called, size == 1 ? ir_type::I8 : size == 2 ? ir_type::I16 : size == 4 ? ir_type::I32 : ir_type::I64, order.kind != operand_kind::CONSTANT || order.number == SUPPLIED_STRICT_ORDER, given, made );

	return made;

}

bool code::atomic_objects_given ( translation& t, stock::list < operand >& given, int32_t type ) {

	if ( !read_expect ( t, "," ) )
		return false;

	int32_t place = t.at;
	operand value = convert_to ( t, expressions_assignment ( t ), type, place, false );

	given.push ( value );

	return !expressions_is_bad ( value );

}

bool code::atomic_objects_whole ( int64_t size ) {

	return size == 1 || size == 2 || size == 4 || size == 8;

}

void code::atomic_objects_lower ( translation& t, const supplied_function& called, ir_type width, bool strict, const stock::list < operand >& given, operand& made ) {

	int32_t address = convert_materialize ( t, given [ 0 ] );
	int32_t first = convert_materialize ( t, given [ 1 ] );

	if ( called.op == ir_op::LOAD ) {

		lower_store ( t, first, expressions_atomic_load ( t, width, address ) );

		return;

	}

	if ( called.op == ir_op::ATOMIC_CAS ) {

		int32_t wanted = lower_load ( t, width, convert_materialize ( t, given [ 2 ] ) );

		made.kind = operand_kind::VALUE;
		made.type = types_builtin ( type_kind::BOOL );
		made.condition = true;
		made.value = expressions_atomic_compare ( t, width, address, first, wanted );

		return;

	}

	int32_t value = lower_load ( t, width, first );

	if ( called.op == ir_op::STORE && !strict ) {

		lower_store_ordered ( t, address, value );

		return;

	}

	int32_t before = lower_add ( t, ir_op::ATOMIC_SWAP, width, address, value );

	if ( called.op == ir_op::ATOMIC_SWAP )
		lower_store ( t, convert_materialize ( t, given [ 2 ] ), before );

}

code::operand code::atomic_objects_library ( translation& t, const supplied_function& called, int64_t size, const stock::list < operand >& given, int32_t place ) {

	const char* shape = called.shape;
	int32_t result = fixed_calls_type ( t, shape );
	stock::list < operand > passed;

	passed.push ( convert_constant ( fixed_calls_type ( t, shape ), size ) );

	for ( const operand& one : given )
		passed.push ( convert_to ( t, one, fixed_calls_type ( t, shape ), place, true ) );

	return fixed_calls_library ( t, called, result, passed, place );

}

code::operand code::atomic_objects_flag ( translation& t, const supplied_function& called, int32_t place ) {

	operand target = convert_to ( t, expressions_assignment ( t ), types_pointer ( t.types, types_qualified ( t.types, types_builtin ( type_kind::VOID ), TYPES_VOLATILE ) ), place, false );
	bool strict = true;
	bool sets = called.op == ir_op::ATOMIC_SWAP;

	if ( expressions_is_bad ( target ) || !expressions_atomic_order ( t, strict ) )
		return expressions_bad ( );

	int32_t address = convert_materialize ( t, target );
	int32_t value = lower_constant ( t, ir_type::I8, sets ? 1 : 0 );
	operand made;

	made.type = types_builtin ( sets ? type_kind::BOOL : type_kind::VOID );

	if ( !sets && !strict ) {

		lower_store_ordered ( t, address, value );

		return made;

	}

	int32_t before = lower_add ( t, ir_op::ATOMIC_SWAP, ir_type::I8, address, value );

	if ( !sets )
		return made;

	made.kind = operand_kind::VALUE;
	made.condition = true;
	made.value = lower_add ( t, ir_op::NE, ir_type::B, before, lower_constant ( t, ir_type::I8, 0 ) );

	return made;

}

code::operand code::atomic_objects_free ( translation& t, const supplied_function& called, int32_t place ) {

	operand size;
	stock::list < operand > given;

	if ( !expressions_constant ( t, size ) || !atomic_objects_given ( t, given, types_pointer ( t.types, types_qualified ( t.types, types_builtin ( type_kind::VOID ), TYPES_CONST | TYPES_VOLATILE ) ) ) )
		return expressions_bad ( );

	if ( called.shape [ 0 ] == 0 || atomic_objects_whole ( size.number ) )
		return convert_bool ( atomic_objects_whole ( size.number ) );

	return atomic_objects_library ( t, called, size.number, given, place );

}

code::operand code::atomic_objects_pair ( translation& t, const supplied_function& called, int32_t place ) {

	operand target = convert_value ( t, expressions_assignment ( t ) );
	stock::list < operand > given;

	if ( expressions_is_bad ( target ) )
		return target;

	int32_t type = types_is_pointer ( t.types, target.type ) ? types_unqualified ( t.types, types_at ( t.types, target.type ).base ) : 0;

	if ( !types_is_integer ( t.types, type ) && !types_is_pointer ( t.types, type ) ) {

		stock::writer message;

		message.add ( called.name ).add ( " needs a pointer to an integer or to a pointer" );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	if ( !atomic_objects_given ( t, given, type ) || !atomic_objects_given ( t, given, type ) )
		return expressions_bad ( );

	int32_t address = convert_materialize ( t, target );
	int32_t before = convert_materialize ( t, given [ 0 ] );
	int32_t wanted = convert_materialize ( t, given [ 1 ] );
	int32_t seen = lower_add ( t, ir_op::ATOMIC_CAS, lower_type ( t, type ), address, before, wanted );
	bool tells = called.op == ir_op::EQ;
	operand made;

	made.kind = operand_kind::VALUE;
	made.type = tells ? types_builtin ( type_kind::BOOL ) : type;
	made.condition = tells;
	made.value = tells ? lower_add ( t, ir_op::EQ, ir_type::B, seen, before ) : seen;

	return made;

}