#include "code/compile/back/arm64/arm_fields/arm_fields.h"
#include "stock/essentials/bits/bits.h"

int32_t code::arm_fields_length ( uint64_t bits, uint8_t width ) {

	uint64_t kept = width == 8 ? bits : static_cast < uint32_t > ( bits );

	return kept != 0 && ( kept & ( kept + 1 ) ) == 0 ? stock::bit_width ( kept ) : 0;

}

int32_t code::arm_fields_shift ( const ir_function& from, const ir_instruction& one ) {

	return static_cast < int32_t > ( from.values [ one.b ].number ) & ( select_size ( one.type ) * 8 - 1 );

}

int32_t code::arm_fields_plain ( const select_state& s, int32_t value, const ir_instruction& user, stock::list < int32_t >& passed ) {

	int64_t most = select_size ( user.type ) * 8 - 1;
	int64_t number = 0;

	for ( ;; ) {

		const ir_instruction& one = s.from->values [ value ];
		bool masks = one.op == ir_op::AND && arm_select_number ( s, one.b, number ) && ( number & most ) == most;
		bool extends = ( one.op == ir_op::EXTEND_S || one.op == ir_op::EXTEND_U ) && s.from->values [ one.a ].type != ir_type::B;

		if ( ( !masks && !extends ) || !arm_select_near ( s, value, user ) )
			return value;

		passed.push ( value );
		value = one.a;

	}

}

bool code::arm_fields_opposite ( const select_state& s, const ir_instruction& up, const ir_instruction& down, select_rotation& out, stock::list < int32_t >& folds ) {

	int64_t bits = select_size ( up.type ) * 8;
	int64_t number = 0;

	folds.clear ( );

	int32_t first = arm_fields_plain ( s, up.b, up, folds );
	int32_t second = arm_fields_plain ( s, down.b, down, folds );
	const ir_instruction& rest = s.from->values [ second ];
	bool takes = rest.op == ir_op::SUB && arm_select_number ( s, rest.a, number ) && ( number & ( bits - 1 ) ) == 0;

	if ( ( !takes && rest.op != ir_op::NEG ) || select_size ( rest.type ) < 4 || s.from->values [ first ].op == ir_op::CONSTANT )
		return false;

	if ( arm_fields_plain ( s, takes ? rest.b : rest.a, down, folds ) != first )
		return false;

	if ( !arm_select_near ( s, second, down ) )
		return false;

	folds.push ( second );
	out.amount = first;

	return true;

}

bool code::arm_fields_rotates ( const select_state& s, const ir_instruction& one, select_rotation& out, stock::list < int32_t >& folds ) {

	const ir_function& from = *s.from;

	if ( select_size ( one.type ) < 4 || ( one.op != ir_op::OR && one.op != ir_op::XOR && one.op != ir_op::ADD ) )
		return false;

	bool turned = from.values [ one.a ].op == ir_op::SHR_U;
	int32_t left = turned ? one.b : one.a;
	int32_t right = turned ? one.a : one.b;
	const ir_instruction& up = from.values [ left ];
	const ir_instruction& down = from.values [ right ];

	if ( up.op != ir_op::SHL || down.op != ir_op::SHR_U || up.a != down.a || up.type != one.type || down.type != one.type || !arm_select_near ( s, left, one ) || !arm_select_near ( s, right, one ) )
		return false;

	out.value = up.a;

	if ( from.values [ up.b ].op == ir_op::CONSTANT && from.values [ down.b ].op == ir_op::CONSTANT ) {

		out.fixed = arm_fields_shift ( from, down );
		folds.push ( left );
		folds.push ( right );

		return out.fixed > 0 && out.fixed + arm_fields_shift ( from, up ) == select_size ( one.type ) * 8;

	}

	if ( one.op != ir_op::OR )
		return false;

	if ( arm_fields_opposite ( s, up, down, out, folds ) )
		out.backward = true;
	else if ( !arm_fields_opposite ( s, down, up, out, folds ) )
		return false;

	folds.push ( left );
	folds.push ( right );

	return true;

}

void code::arm_fields_rotate ( select_state& s, const ir_instruction& one, int32_t made ) {

	uint8_t width = select_size ( one.type );
	select_rotation turn = s.rotations [ s.rotation_of [ one.a ] ];
	int32_t value = arm_select_register ( s, turn.value );

	if ( turn.fixed >= 0 ) {

		uint32_t word = ARM_EXTRACT | static_cast < uint32_t > ( turn.fixed ) << 10;

		arm_select_form ( s, width == 8 ? word | ARM_ENCODE_WIDE | ARM_BITS_NUMBER : word, made, value, value );

		return;

	}

	int32_t amount = arm_select_register ( s, turn.amount );

	if ( turn.backward )
		amount = arm_select_made ( s, ARM_SUB, ARM_SELECT_ZERO, amount );

	arm_select_form ( s, arm_select_wide ( ARM_SHIFT_AROUND, width ), made, value, amount );

}

bool code::arm_fields_turns ( select_state& s, int32_t value ) {

	const ir_instruction& one = s.from->values [ value ];
	select_rotation turn;
	stock::list < int32_t > folds;

	if ( !arm_fields_rotates ( s, one, turn, folds ) )
		return false;

	for ( int32_t fold : folds )
		s.folded [ fold ] = 1;

	if ( s.rotation_of.empty ( ) )
		s.rotation_of.fill ( s.from->values.count ( ), -1 );

	s.rotation_of [ one.a ] = s.rotations.count ( );
	s.rotations.push ( turn );

	return true;

}

bool code::arm_fields_combine ( select_state& s, int32_t value ) {

	const ir_function& from = *s.from;
	const ir_instruction& one = from.values [ value ];
	int64_t number = 0;

	if ( s.folded [ value ] )
		return false;

	if ( arm_fields_turns ( s, value ) )
		return true;

	if ( one.op == ir_op::MUL && arm_fields_widens ( s, one ) ) {

		s.folded [ one.a ] = 1;

		if ( from.values [ one.b ].op != ir_op::CONSTANT )
			s.folded [ one.b ] = 1;

		return true;

	}

	if ( one.a < 0 || !arm_select_near ( s, one.a, one ) )
		return false;

	const ir_instruction& given = from.values [ one.a ];
	bool shifts = arm_select_is_shift ( from, given ) && !s.folded [ given.a ] && from.values [ given.a ].op != ir_op::CONSTANT;
	int32_t width = select_size ( given.type ) * 8;
	bool takes = false;

	if ( one.op == ir_op::AND && shifts && given.op != ir_op::SHL && arm_select_number ( s, one.b, number ) ) {

		int32_t length = arm_fields_length ( static_cast < uint64_t > ( number ), select_size ( one.type ) );

		takes = length > 0 && length + arm_fields_shift ( from, given ) <= width;

	} else if ( ( one.op == ir_op::SHR_S || one.op == ir_op::SHR_U ) && arm_select_is_shift ( from, one ) && given.type == one.type ) {

		takes = shifts && given.op == ir_op::SHL;

	} else if ( one.op == ir_op::NEG && select_size ( one.type ) >= 4 ) {

		takes = shifts;

	} else if ( one.op == ir_op::SHL && one.type == ir_type::I64 && arm_select_is_shift ( from, one ) ) {

		takes = ( given.op == ir_op::EXTEND_S || given.op == ir_op::EXTEND_U ) && from.values [ given.a ].type != ir_type::B && from.values [ given.a ].op != ir_op::CONSTANT;

	} else if ( ( one.op == ir_op::EXTEND_S || one.op == ir_op::EXTEND_U ) && given.op == ir_op::TRUNCATE && given.type != ir_type::B && select_size ( given.type ) < 4 && arm_select_near ( s, given.a, given ) ) {

		const ir_instruction& moved = from.values [ given.a ];

		takes = arm_select_is_shift ( from, moved ) && moved.op != ir_op::SHL && !s.folded [ moved.a ] && from.values [ moved.a ].op != ir_op::CONSTANT && arm_fields_shift ( from, moved ) + width <= select_size ( moved.type ) * 8;

		if ( takes )
			s.folded [ given.a ] = 1;

	}

	if ( takes )
		s.folded [ one.a ] = 1;

	return takes;

}

void code::arm_fields_up ( select_state& s, int32_t value, uint8_t width, int32_t shift, int32_t made ) {

	const ir_instruction& one = s.from->values [ value ];
	int32_t last = width * 8 - 1;

	if ( s.folded [ value ] && ( one.op == ir_op::EXTEND_S || one.op == ir_op::EXTEND_U ) ) {

		int32_t given = arm_select_register ( s, one.a );
		int32_t length = stock::min ( select_size ( s.from->values [ one.a ].type ) * 8, last + 1 - shift );

		arm_select_form ( s, arm_select_bits ( one.op == ir_op::EXTEND_S, width, -shift & last, length - 1 ), made, given );

		return;

	}

	arm_select_form ( s, arm_select_bits ( false, width, -shift & last, last - shift ), made, arm_select_given ( s, value ) );

}

bool code::arm_fields_extend ( select_state& s, const ir_instruction& one, int32_t made ) {

	const ir_instruction& source = s.from->values [ one.a ];

	if ( !s.folded [ one.a ] || source.op != ir_op::TRUNCATE )
		return false;

	const ir_instruction& moved = s.from->values [ source.a ];
	int32_t shift = arm_fields_shift ( *s.from, moved );
	int32_t given = arm_select_register ( s, moved.a );
	bool is_signed = one.op == ir_op::EXTEND_S;
	bool wide = moved.type == ir_type::I64 || ( is_signed && one.type == ir_type::I64 );

	arm_select_form ( s, arm_select_bits ( is_signed, wide ? 8 : 4, shift, shift + select_size ( source.type ) * 8 - 1 ), made, given );

	return true;

}

bool code::arm_fields_widens ( const select_state& s, const ir_instruction& one ) {

	const ir_instruction& left = s.from->values [ one.a ];
	const ir_instruction& right = s.from->values [ one.b ];
	bool is_signed = left.op == ir_op::EXTEND_S;
	int64_t number = 0;

	if ( one.type != ir_type::I64 || ( !is_signed && left.op != ir_op::EXTEND_U ) || s.from->values [ left.a ].type != ir_type::I32 || !arm_select_near ( s, one.a, one ) )
		return false;

	if ( arm_select_number ( s, one.b, number ) ) {

		uint64_t bits = static_cast < uint64_t > ( number );

		return stock::bit_count ( bits ) > 1 && stock::bit_count ( bits - 1 ) != 1 && ( is_signed ? number == static_cast < int32_t > ( number ) : bits >> 32 == 0 );

	}

	return right.op == left.op && s.from->values [ right.a ].type == ir_type::I32 && arm_select_near ( s, one.b, one );

}

void code::arm_fields_multiply ( select_state& s, const ir_instruction& one, int32_t made, bool subtracts, int32_t third ) {

	uint32_t word = arm_select_wide ( ARM_MULTIPLY_ADD, select_size ( one.type ) == 8 ? 8 : 4 );
	const ir_instruction& left = s.from->values [ one.a ];
	const ir_instruction& right = s.from->values [ one.b ];
	int32_t first = one.a;
	int32_t second = one.b;
	int64_t number = 0;

	if ( s.folded [ first ] && ( left.op == ir_op::EXTEND_S || left.op == ir_op::EXTEND_U ) ) {

		word = left.op == ir_op::EXTEND_S ? ARM_MULTIPLY_LONG_SIGNED : ARM_MULTIPLY_LONG_UNSIGNED;
		first = left.a;
		second = right.op == ir_op::CONSTANT ? -1 : right.a;

	}

	int32_t by = second >= 0 ? arm_select_given ( s, second ) : arm_select_number ( s, one.b, number ) ? arm_select_loaded ( s, static_cast < uint32_t > ( number ), 4 ) : -1;

	arm_select_form ( s, subtracts ? word | ( ARM_MULTIPLY_SUB ^ ARM_MULTIPLY_ADD ) : word, made, arm_select_given ( s, first ), by, third );

}