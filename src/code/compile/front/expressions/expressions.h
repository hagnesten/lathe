#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/qualify/qualify.h"
#include "code/compile/front/literals/literals.h"

#define EXPRESSIONS_STATIC 0
#define EXPRESSIONS_REINTERPRET 1
#define EXPRESSIONS_CONST 2
#define EXPRESSIONS_STYLE_C 3

namespace code {

	operand expressions_parse ( translation& t );

	operand expressions_assignment ( translation& t );

	operand expressions_conditional ( translation& t );

	bool expressions_constant ( translation& t, operand& out );

	operand expressions_binary ( translation& t, int32_t least );

	operand expressions_combine ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place );

	bool expressions_fold_operator ( const translation& t, int32_t at );

	operand expressions_fold_operand ( translation& t, int32_t first, int32_t end, int32_t pack, int32_t index );

	operand expressions_fold ( translation& t, int32_t open, int32_t dots, int32_t close );

	operand expressions_fold_logical ( translation& t, bool is_and, const stock::list < int32_t >& firsts, const stock::list < int32_t >& ends, const stock::list < int32_t >& indexes, int32_t pack, int32_t place );

	int32_t expressions_precedence ( const translation& t, uint32_t& mark );

	operand expressions_unary ( translation& t );

	operand expressions_postfix ( translation& t, operand base );

	operand expressions_primary ( translation& t );

	operand expressions_resolved ( translation& t, resolved& found );

	operand expressions_variable ( translation& t, int32_t index, int32_t place );

	bool expressions_current_this ( translation& t, int32_t place, int32_t& value, int32_t& type );

	operand expressions_this ( translation& t, int32_t place );

	operand expressions_member ( translation& t, const operand& object, bool arrow, int32_t place );

	operand expressions_field ( translation& t, const operand& object, int32_t field_index, int32_t place );

	operand expressions_index ( translation& t, const operand& base, const operand& index, int32_t place );

	operand expressions_dereference ( translation& t, const operand& pointer, int32_t place );

	operand expressions_address_of ( translation& t, const operand& target, int32_t place );

	operand expressions_arithmetic ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place );

	operand expressions_compare ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place );

	operand expressions_logical ( translation& t, bool is_and, const operand& left, int32_t least, int32_t place );

	operand expressions_assign ( translation& t, uint32_t mark, const operand& left, const operand& right, int32_t place );

	operand expressions_increment ( translation& t, const operand& target, bool up, bool post, int32_t place );

	operand expressions_unary_operation ( translation& t, uint32_t mark, const operand& value, int32_t place );

	operand expressions_converted ( translation& t, const operand& value, int32_t place );

	bool expressions_store ( translation& t, int32_t address, int32_t type, const operand& value, int32_t place );

	operand expressions_cast ( translation& t, int32_t type, const operand& value, int32_t place, int32_t how );

	operand expressions_named_cast ( translation& t, int32_t how );

	operand expressions_functional_cast ( translation& t, int32_t type, int32_t place );

	operand expressions_number ( translation& t );

	operand expressions_character ( translation& t );

	operand expressions_string ( translation& t );

	operand expressions_sizeof ( translation& t );

	operand expressions_builtin ( translation& t );

	operand expressions_lambda ( translation& t );

	operand expressions_closure ( translation& t, int32_t record_index, int32_t function_index, const stock::list < int32_t >& explicit_captures, int32_t this_capture, int32_t this_place, int32_t capture_default, int32_t place, int32_t parameters_at, int32_t body, int32_t result );

	int32_t expressions_closure_field ( translation& t, int32_t record_index, int32_t name, int32_t type, int32_t place );

	operand expressions_overloaded ( translation& t, uint32_t mark, const operand* operands, int32_t count, int32_t place, bool& found );

	operand expressions_temporary ( translation& t, int32_t type, int32_t place );

	int32_t expressions_string_symbol ( translation& t, const char* bytes, int32_t size, int32_t align );

	operand expressions_wide_string ( translation& t, literal_encoding encoding, int32_t place );

	bool expressions_arguments ( translation& t, stock::list < operand >& out );

	bool expressions_expand ( translation& t, int32_t start, int32_t end, stock::list < operand >& out );

	operand expressions_bad ( );

	bool expressions_is_bad ( const operand& value );

	void expressions_mark_text ( uint32_t mark, stock::writer& out );

	int64_t expressions_fold ( translation& t, ir_op op, int64_t a, int64_t b, int32_t type, int32_t place );

	double expressions_fold_real ( ir_op op, double a, double b, bool single );

}