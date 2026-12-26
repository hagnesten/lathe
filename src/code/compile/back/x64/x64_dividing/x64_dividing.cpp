#include "code/compile/back/x64/x64_dividing/x64_dividing.h"
#include "stock/essentials/bits/bits.h"

int64_t code::x64_dividing_factor ( int64_t divisor, int32_t power ) {

	uint64_t left = 1;
	uint64_t made = 0;

	for ( int32_t i = 0; i < power; i++ ) {

		left *= 2;
		made = made * 2 + ( left >= static_cast < uint64_t > ( divisor ) ? 1 : 0 );
		left -= left >= static_cast < uint64_t > ( divisor ) ? static_cast < uint64_t > ( divisor ) : 0;

	}

	return static_cast < int64_t > ( made + 1 );

}

int32_t code::x64_dividing_apply ( select_state& s, machine_op op, uint8_t width, int32_t left, const machine_operand& right ) {

	int32_t made = machine_new_register ( *s.into, MACHINE_GENERAL );

	select_emit ( s, machine_op::COPY, width, machine_register ( made, width ), machine_register ( left, width ) );
	select_emit ( s, op, width, machine_register ( made, width ), right );

	return made;

}

int32_t code::x64_dividing_high ( select_state& s, machine_op op, int32_t value, int64_t factor ) {

	int32_t made = machine_new_register ( *s.into, MACHINE_GENERAL );

	select_emit ( s, machine_op::MOV, 8, machine_register ( MACHINE_RAX, 8 ), machine_immediate ( factor, 8 ) );

	machine_instruction& multiply = select_emit ( s, op, 8, machine_register ( value, 8 ), machine_operand ( ) );

	multiply.reads = 1u << MACHINE_RAX;
	multiply.clobbers = ( 1u << MACHINE_RAX ) | ( 1u << MACHINE_RDX );
	select_emit ( s, machine_op::COPY, 8, machine_register ( made, 8 ), machine_register ( MACHINE_RDX, 8 ) );

	return made;

}

int32_t code::x64_dividing_bias ( select_state& s, uint8_t width, int32_t value, int32_t shift ) {

	int32_t bits = width * 8;
	int32_t sign = shift == 1 ? value : x64_dividing_apply ( s, machine_op::SAR, width, value, machine_immediate ( bits - 1, 1 ) );
	int32_t bias = x64_dividing_apply ( s, machine_op::SHR, width, sign, machine_immediate ( bits - shift, 1 ) );

	return x64_dividing_apply ( s, machine_op::ADD, width, bias, machine_register ( value, width ) );

}

int32_t code::x64_dividing_quotient ( select_state& s, const ir_instruction& one, uint8_t width, int32_t value, int64_t divisor ) {

	bool is_signed = one.op == ir_op::DIV_S || one.op == ir_op::REM_S;
	int32_t length = stock::bit_width ( static_cast < uint64_t > ( divisor ) );
	int32_t sign = is_signed ? x64_dividing_apply ( s, machine_op::SAR, width, value, machine_immediate ( width * 8 - 1, 1 ) ) : -1;
	int32_t made = -1;

	if ( width == 8 ) {

		int32_t high = x64_dividing_high ( s, machine_op::IMUL_WIDE, value, x64_dividing_factor ( divisor, 63 + length ) );

		made = x64_dividing_apply ( s, machine_op::ADD, 8, high, machine_register ( value, 8 ) );
		made = x64_dividing_apply ( s, machine_op::SAR, 8, made, machine_immediate ( length - 1, 1 ) );

	} else {

		int32_t whole = machine_new_register ( *s.into, MACHINE_GENERAL );

		if ( !is_signed ) {

			select_emit ( s, machine_op::MOV, 4, machine_register ( whole, 4 ), machine_register ( value, 4 ) );

			return x64_dividing_high ( s, machine_op::MUL_WIDE, whole, x64_dividing_factor ( divisor, 64 ) );

		}

		int32_t factor = machine_new_register ( *s.into, MACHINE_GENERAL );

		select_emit ( s, machine_op::MOVSX, 8, machine_register ( whole, 8 ), machine_register ( value, 4 ) );
		select_emit ( s, machine_op::MOV, 8, machine_register ( factor, 8 ), machine_immediate ( x64_dividing_factor ( divisor, 31 + length ), 8 ) );
		made = x64_dividing_apply ( s, machine_op::IMUL, 8, factor, machine_register ( whole, 8 ) );
		made = x64_dividing_apply ( s, machine_op::SAR, 8, made, machine_immediate ( 31 + length, 1 ) );

	}

	return x64_dividing_apply ( s, machine_op::SUB, width, made, machine_register ( sign, width ) );

}

bool code::x64_dividing_run ( select_state& s, const ir_instruction& one, int32_t made ) {

	const ir_instruction& right = s.from->values [ one.b ];
	uint8_t width = select_size ( one.type );
	bool is_signed = one.op == ir_op::DIV_S || one.op == ir_op::REM_S;
	bool quotient = one.op == ir_op::DIV_S || one.op == ir_op::DIV_U;

	if ( right.op != ir_op::CONSTANT || width < 4 || !s.module->optimize )
		return false;

	int64_t divisor = width == 8 ? right.number : is_signed ? static_cast < int32_t > ( right.number ) : static_cast < int64_t > ( static_cast < uint32_t > ( right.number ) );
	bool power = stock::bit_count ( static_cast < uint64_t > ( divisor ) ) == 1;
	int32_t shift = stock::trailing_zeros ( static_cast < uint64_t > ( divisor ) );

	if ( divisor < 2 || ( power && !quotient && shift > 31 ) || ( !power && width == 8 && !is_signed ) )
		return false;

	int32_t value = x64_select_register ( s, one.a );
	int32_t given = -1;

	if ( power && !is_signed )
		given = x64_dividing_apply ( s, quotient ? machine_op::SHR : machine_op::AND, width, value, quotient ? machine_immediate ( shift, 1 ) : machine_immediate ( divisor - 1, width ) );
	else if ( power )
		given = x64_dividing_apply ( s, quotient ? machine_op::SAR : machine_op::AND, width, x64_dividing_bias ( s, width, value, shift ), quotient ? machine_immediate ( shift, 1 ) : machine_immediate ( -divisor, width ) );
	else
		given = x64_dividing_quotient ( s, one, width, value, divisor );

	if ( !quotient && !power ) {

		int32_t factor = machine_new_register ( *s.into, MACHINE_GENERAL );

		select_emit ( s, machine_op::MOV, width, machine_register ( factor, width ), machine_immediate ( divisor, width ) );
		given = x64_dividing_apply ( s, machine_op::IMUL, width, factor, machine_register ( given, width ) );

	}

	if ( !quotient && ( is_signed || !power ) )
		given = x64_dividing_apply ( s, machine_op::SUB, width, value, machine_register ( given, width ) );

	select_emit ( s, machine_op::COPY, width, machine_register ( made, width ), machine_register ( given, width ) );

	return true;

}