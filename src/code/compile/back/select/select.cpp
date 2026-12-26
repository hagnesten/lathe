#include "code/compile/back/select/select.h"
#include "code/compile/back/arm64/arm_select/arm_select.h"
#include "code/compile/back/x64/x64_select/x64_select.h"
#include "code/compile/middle/ssa/ssa.h"
#include "stock/strings/writer/writer.h"

uint8_t code::select_size ( ir_type type ) {

	switch ( type ) {

		case ir_type::B: return 1;
		case ir_type::I8: return 1;
		case ir_type::I16: return 2;
		case ir_type::I32: return 4;
		case ir_type::F32: return 4;
		case ir_type::V128: return 16;
		default: return 8;

	}

}

bool code::select_float ( ir_type type ) {

	return type == ir_type::F32 || type == ir_type::F64 || type == ir_type::V128;

}

uint8_t code::select_kind ( ir_type type ) {

	return type == ir_type::V128 ? MACHINE_LANES : select_float ( type ) ? MACHINE_SCALAR : MACHINE_GENERAL;

}

code::machine_instruction& code::select_emit ( select_state& s, machine_op op, uint8_t size, const machine_operand& a, const machine_operand& b ) {

	return machine_add ( *s.into, s.current, op, size, a, b );

}

int32_t code::select_vreg ( select_state& s, int32_t value ) {

	if ( s.vreg [ value ] < 0 )
		s.vreg [ value ] = machine_new_register ( *s.into, select_kind ( s.from->values [ value ].type ) );

	return s.vreg [ value ];

}

int32_t code::select_constant_symbol ( select_state& s, const uint8_t* bytes, int32_t size, int32_t align ) {

	stock::writer name;

	name.add ( "@constant_" ).number ( size ).letter ( '_' );

	for ( int32_t i = size - 1; i >= 0; i-- )
		name.hex ( bytes [ i ], 2 );

	int32_t found = ir_symbol_find ( *s.module, name.get ( ), name.size ( ) );

	if ( found >= 0 )
		return found;

	int32_t made = ir_symbol_add ( *s.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
	ir_symbol& data = s.module->symbols [ made ];

	data.local = true;
	data.defined = true;
	data.align = align;
	data.size = size;
	data.bytes.add ( bytes, size );

	return made;

}

bool code::select_is_place ( ir_op op ) {

	return op == ir_op::SLOT || op == ir_op::INCOMING || op == ir_op::OUTGOING;

}

code::machine_operand code::select_incoming ( int64_t offset, uint8_t size ) {

	machine_operand made;

	made.kind = machine_kind::MEMORY;
	made.incoming = offset;
	made.size = size;

	return made;

}

int32_t code::select_split ( select_state& s ) {

	s.into->blocks.emplace ( ).guard = s.into->blocks [ s.current ].guard;

	return s.into->blocks.count ( ) - 1;

}

void code::select_unwind ( select_state& s, machine_instruction& from, int32_t block ) {

	from.unwind = s.first_block [ block ];

	while ( s.from->pads [ ++from.pad ].block != block )
		;

}

bool code::select_is_compare_folded ( select_state& s, int32_t branch_value ) {

	const ir_instruction& branch = s.from->values [ branch_value ];

	if ( branch.a < 0 )
		return false;

	const ir_instruction& condition = s.from->values [ branch.a ];

	return ir_is_compare ( condition.op ) && condition.block == branch.block && s.uses [ branch.a ] == 1;

}

void code::select_phis ( select_state& s ) {

	const ir_function& from = *s.from;
	bool arm = s.module->processor == os::processor_kind::ARM64;

	for ( int32_t b = 0; b < from.blocks.count ( ); b++ ) {

		if ( !from.blocks [ b ].alive )
			continue;

		stock::list < int32_t > phis;

		for ( int32_t at : from.blocks [ b ].code )
			if ( from.values [ at ].op == ir_op::PHI )
				phis.push ( at );

		if ( phis.empty ( ) )
			continue;

		stock::list < machine_instruction > entry;

		for ( int32_t phi : phis ) {

			bool is_float = select_float ( from.values [ phi ].type );
			int32_t temporary = machine_new_register ( *s.into, select_kind ( from.values [ phi ].type ) );
			int32_t result = select_vreg ( s, phi );

			s.phi_temp [ phi ] = temporary;

			machine_instruction copy;

			copy.op = machine_op::COPY;
			copy.size = is_float ? 16 : 8;
			copy.a = machine_register ( result, copy.size );
			copy.b = machine_register ( temporary, copy.size );
			entry.push ( copy );

		}

		machine_block& target = s.into->blocks [ s.first_block [ b ] ];

		for ( int32_t i = entry.count ( ) - 1; i >= 0; i-- )
			target.code.insert ( 0, entry [ i ] );

		if ( s.last_block [ b ] == s.first_block [ b ] && s.terminator [ b ] >= 0 )
			s.terminator [ b ] += entry.count ( );

		stock::list < int32_t > preds;

		for ( int32_t i = 0; i < from.values [ phis [ 0 ] ].count; i++ )
			preds.push ( from.operands [ from.values [ phis [ 0 ] ].first + i * 2 ] );

		for ( int32_t pred : preds ) {

			int32_t next [ 2 ];
			int32_t count = 0;

			ir_successors ( from, pred, next, count );

			int32_t holder = s.into->blocks.count ( );

			s.into->blocks.emplace ( );
			s.current = holder;

			for ( int32_t phi : phis ) {

				const ir_instruction& one = from.values [ phi ];
				int32_t value = -1;

				for ( int32_t i = 0; i < one.count; i++ )
					if ( from.operands [ one.first + i * 2 ] == pred )
						value = from.operands [ one.first + i * 2 + 1 ];

				if ( value < 0 )
					continue;

				bool is_float = select_float ( one.type );
				int32_t source = arm ? arm_select_register ( s, value ) : x64_select_register ( s, value );

				select_emit ( s, machine_op::COPY, is_float ? 16 : 8, machine_register ( s.phi_temp [ phi ], is_float ? 16 : 8 ), machine_register ( source, is_float ? 16 : 8 ) );

			}

			stock::list < machine_instruction > copies = s.into->blocks [ holder ].code;

			if ( count > 1 ) {

				s.into->blocks [ holder ].code.clear ( );
				s.into->blocks [ holder ].code = copies;
				s.current = holder;
				select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = s.first_block [ b ];

				machine_block& last = s.into->blocks [ s.last_block [ pred ] ];

				for ( machine_instruction& one : last.code ) {

					if ( ( one.op == machine_op::JCC || one.op == machine_op::JMP ) && one.target == s.first_block [ b ] )
						one.target = holder;

					if ( one.unwind == s.first_block [ b ] )
						one.unwind = holder;

				}

				continue;

			}

			s.into->blocks [ holder ].code.clear ( );

			machine_block& last = s.into->blocks [ s.last_block [ pred ] ];
			int32_t at = s.terminator [ pred ] >= 0 ? s.terminator [ pred ] : last.code.count ( );

			for ( int32_t i = 0; i < copies.count ( ); i++ )
				last.code.insert ( at + i, copies [ i ] );

			s.terminator [ pred ] = at + copies.count ( );

		}

	}

}

void code::select_landings ( select_state& s ) {

	stock::list < int32_t > targets;
	int32_t blocks = s.into->blocks.count ( );

	for ( int32_t b = 0; b < blocks; b++ ) {

		for ( machine_instruction& one : s.into->blocks [ b ].code ) {

			if ( one.unwind < 0 )
				continue;

			int32_t known = targets.find ( one.unwind );

			if ( known < 0 ) {

				known = targets.count ( );
				targets.push ( one.unwind );

			}

			one.unwind = blocks + known;

		}

	}

	for ( int32_t target : targets ) {

		s.current = s.into->blocks.count ( );
		s.into->blocks.emplace ( );

		if ( s.module->processor == os::processor_kind::ARM64 )
			arm_select_landing ( s );
		else
			x64_select_landing ( s );

		select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = target;

	}

}

bool code::select_function ( ir_module& module, int32_t function_index, machine_function& out, stock::writer& why ) {

	select_state s;
	const ir_function& from = module.functions [ function_index ];
	bool arm = module.processor == os::processor_kind::ARM64;

	s.module = &module;
	s.from = &from;
	s.into = &out;
	s.vreg.fill ( from.values.count ( ), -1 );
	s.folded.fill ( from.values.count ( ), 0 );
	s.slot_of.fill ( from.values.count ( ), -1 );
	s.phi_temp.fill ( from.values.count ( ), -1 );
	s.first_block.fill ( from.blocks.count ( ), -1 );
	s.last_block.fill ( from.blocks.count ( ), -1 );
	s.terminator.fill ( from.blocks.count ( ), -1 );
	ssa_uses ( from, s.uses );
	out.rules = machine_rules_of ( module.system, module.processor );
	out.parameters = from.parameters.count ( );
	out.place = from.start;

	for ( int32_t v = 0; v < from.values.count ( ); v++ ) {

		const ir_instruction& one = from.values [ v ];

		if ( one.op == ir_op::OUTGOING && one.extra > out.outgoing )
			out.outgoing = one.extra;

		out.takes_stack = out.takes_stack || one.op == ir_op::TAKE_STACK;

		if ( one.op != ir_op::SLOT || ( s.uses [ v ] == 0 && v != from.exception_slot ) )
			continue;

		machine_slot& slot = out.slots.emplace ( );

		slot.size = one.number;
		slot.align = static_cast < int32_t > ( one.extra );
		s.slot_of [ v ] = out.slots.count ( ) - 1;

	}

	for ( const ir_home& one : from.homes )
		out.homes.push ( s.uses [ one.value ] > 0 ? s.slot_of [ one.value ] : -1 );

	out.exception_slot = from.exception_slot >= 0 ? s.slot_of [ from.exception_slot ] : -1;
	out.based = out.exception_slot >= 0 || out.takes_stack;
	out.coded = arm && module.system == os::system_kind::WINDOWS;

	stock::list < int32_t > order;

	order.push ( from.entry );

	for ( int32_t i = 0; i < from.blocks.count ( ); i++ ) {

		int32_t b = from.layout.empty ( ) ? i : from.layout [ i ];

		if ( b != from.entry && from.blocks [ b ].alive )
			order.push ( b );

	}

	for ( int32_t b : order ) {

		s.first_block [ b ] = out.blocks.count ( );
		out.blocks.emplace ( ).source = b;
		out.blocks.back ( ).guard = from.blocks [ b ].guard;

	}

	for ( int32_t b : order ) {

		for ( int32_t at : from.blocks [ b ].code ) {

			const ir_instruction& one = from.values [ at ];

			bool chooses = one.op == ir_op::SELECT && module.optimize && ( arm ? one.type != ir_type::V128 : !select_float ( one.type ) && from.values [ one.a ].op != ir_op::FEQ && from.values [ one.a ].op != ir_op::FNE );

			if ( ( chooses || one.op == ir_op::BRANCH ) && select_is_compare_folded ( s, at ) )
				s.folded [ one.a ] = 1;

		}

	}

	if ( module.optimize && arm ) {

		arm_select_addresses ( s );
		arm_select_combine ( s );
		arm_select_loads ( s );

	} else if ( module.optimize ) {

		x64_select_addresses ( s );
		x64_select_loads ( s );

	}

	s.current = s.first_block [ from.entry ];

	if ( arm )
		arm_select_arguments ( s );
	else
		x64_select_arguments ( s );

	for ( int32_t b : order ) {

		s.current = s.first_block [ b ];

		for ( int32_t at : from.blocks [ b ].code ) {

			out.place = from.values [ at ].place;

			if ( arm )
				arm_select_instruction ( s, at );
			else
				x64_select_instruction ( s, at );

		}

		s.last_block [ b ] = s.current;

	}

	select_phis ( s );

	if ( module.system == os::system_kind::LINUX )
		select_landings ( s );

	for ( const machine_block& block : out.blocks ) {

		for ( const machine_instruction& one : block.code ) {

			if ( ( one.op == machine_op::JCC || one.op == machine_op::JMP ) && ( one.target < 0 || one.target >= out.blocks.count ( ) ) ) {

				why.add ( "a jump in the machine code has no target" );

				return false;

			}

		}

	}

	return true;

}