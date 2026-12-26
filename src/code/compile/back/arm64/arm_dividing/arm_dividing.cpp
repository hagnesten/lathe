#include "code/compile/back/arm64/arm_dividing/arm_dividing.h"
#include "stock/essentials/bits/bits.h"

int64_t code::arm_dividing_factor ( int64_t divisor, int32_t power ) {

	uint64_t by = static_cast < uint64_t > ( divisor );
	uint64_t left = 1;
	uint64_t made = 0;

	for ( int32_t i = 0; i < power; i++ ) {

		left *= 2;
		made = made * 2 + ( left >= by ? 1 : 0 );
		left -= left >= by ? by : 0;

	}

	return static_cast < int64_t > ( made + 1 );

}

uint32_t code::arm_dividing_moved ( uint32_t word, uint8_t width, uint32_t kind, int32_t amount ) {

	return arm_select_wide ( word, width ) | kind << 22 | static_cast < uint32_t > ( amount ) << 10;

}

int32_t code::arm_dividing_power ( select_state& s, bool is_signed, uint8_t width, int32_t value, int32_t shift ) {

	int32_t last = width * 8 - 1;

	if ( !is_signed )
		return arm_select_made ( s, arm_select_bits ( false, width, shift, last ), value );

	int32_t sign = shift == 1 ? value : arm_select_made ( s, arm_select_bits ( true, width, last, last ), value );
	int32_t biased = arm_select_made ( s, arm_dividing_moved ( ARM_ADD, width, 1, last + 1 - shift ), value, sign );

	return arm_select_made ( s, arm_select_bits ( true, width, shift, last ), biased );

}

int32_t code::arm_dividing_quotient ( select_state& s, bool is_signed, uint8_t width, int32_t value, int64_t divisor ) {

	int32_t length = stock::bit_width ( static_cast < uint64_t > ( divisor ) );

	if ( !is_signed ) {

		int32_t whole = arm_select_made ( s, ARM_ORR, ARM_SELECT_ZERO, value );
		int32_t factor = arm_select_loaded ( s, static_cast < uint64_t > ( arm_dividing_factor ( divisor, 64 ) ), 8 );

		return arm_select_made ( s, ARM_MULTIPLY_HIGH_UNSIGNED, whole, factor );

	}

	if ( width == 8 ) {

		int32_t factor = arm_select_loaded ( s, static_cast < uint64_t > ( arm_dividing_factor ( divisor, 63 + length ) ), 8 );
		int32_t high = arm_select_made ( s, ARM_MULTIPLY_HIGH_SIGNED, value, factor );
		int32_t moved = arm_select_made ( s, arm_select_wide ( ARM_ADD, 8 ), high, value );
		int32_t shifted = length > 1 ? arm_select_made ( s, arm_select_bits ( true, 8, length - 1, 63 ), moved ) : moved;

		return arm_select_made ( s, arm_dividing_moved ( ARM_ADD, 8, 1, 63 ), shifted, value );

	}

	int32_t whole = arm_select_made ( s, arm_select_bits ( true, 8, 0, 31 ), value );
	int32_t factor = arm_select_loaded ( s, static_cast < uint64_t > ( arm_dividing_factor ( divisor, 31 + length ) ), 8 );
	int32_t product = arm_select_made ( s, arm_select_wide ( ARM_MULTIPLY_ADD | ARM_ENCODE_THIRD_ZERO, 8 ), whole, factor );
	int32_t shifted = arm_select_made ( s, arm_select_bits ( true, 8, 31 + length, 63 ), product );

	return arm_select_made ( s, arm_dividing_moved ( ARM_ADD, 4, 1, 31 ), shifted, value );

}

bool code::arm_dividing_known ( select_state& s, const ir_instruction& one, uint8_t width, int32_t made ) {

	bool is_signed = one.op == ir_op::DIV_S || one.op == ir_op::REM_S;
	bool quotient = one.op == ir_op::DIV_S || one.op == ir_op::DIV_U;
	uint8_t size = select_size ( one.type );
	int64_t divisor = 0;

	if ( !s.module->optimize || !arm_select_number ( s, one.b, divisor ) )
		return false;

	if ( !is_signed && size < 8 )
		divisor &= ( 1ll << ( size * 8 ) ) - 1;

	uint64_t bits = static_cast < uint64_t > ( divisor );
	bool power = stock::bit_count ( bits ) == 1;
	int32_t shift = stock::trailing_zeros ( bits );
	uint32_t field = 0;

	if ( divisor < 2 || ( !power && width == 8 && !is_signed ) )
		return false;

	int32_t value = arm_select_extended ( s, one.a, is_signed );

	if ( value < 0 )
		value = arm_select_loaded ( s, 0, 4 );

	if ( power && !is_signed && !quotient && arm_encode_logical ( bits - 1, width, field ) ) {

		arm_select_form ( s, arm_select_wide ( ARM_AND_NUMBER, width ) | field << 10, made, value );

		return true;

	}

	int32_t given = power ? arm_dividing_power ( s, is_signed, width, value, shift ) : arm_dividing_quotient ( s, is_signed, width, value, divisor );

	if ( quotient )
		arm_select_copy ( s, made, given, 8 );
	else if ( power )
		arm_select_form ( s, arm_dividing_moved ( ARM_SUB, width, 0, shift ), made, value, given );
	else
		arm_select_form ( s, arm_select_wide ( ARM_MULTIPLY_SUB, width ), made, given, arm_select_loaded ( s, bits, width ), value );

	return true;

}

void code::arm_dividing_run ( select_state& s, const ir_instruction& one, int32_t made ) {

	bool is_signed = one.op == ir_op::DIV_S || one.op == ir_op::REM_S;
	bool quotient = one.op == ir_op::DIV_S || one.op == ir_op::DIV_U;
	uint8_t width = select_size ( one.type ) == 8 ? 8 : 4;

	if ( arm_dividing_known ( s, one, width, made ) )
		return;

	uint32_t word = arm_select_wide ( is_signed ? ARM_DIVIDE_SIGNED : ARM_DIVIDE_UNSIGNED, width );
	int32_t left = arm_select_extended ( s, one.a, is_signed );
	int32_t right = arm_select_extended ( s, one.b, is_signed );

	if ( quotient ) {

		arm_select_form ( s, word, made, left, right );

		return;

	}

	arm_select_form ( s, arm_select_wide ( ARM_MULTIPLY_SUB, width ), made, arm_select_made ( s, word, left, right ), right, left );

}