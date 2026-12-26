#include "code/compile/front/statements/assembly/assembly.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/scopes/scopes.h"
#include "code/compile/front/vectors/vectors.h"
#include "code/compile/back/x64/x64_packed/x64_packed.h"

void code::assembly_statement ( translation& t ) {

	assembly_parts parts;

	t.at++;

	while ( read_is ( t, KEYWORD_VOLATILE ) || read_is ( t, KEYWORD_INLINE ) )
		t.at++;

	int32_t place = t.at + 1;

	if ( !read_expect ( t, "(" ) || !assembly_read ( t, parts ) || !read_expect ( t, ")" ) ) {

		read_skip_statement ( t );

		return;

	}

	read_expect ( t, ";" );

	if ( !lower_live ( t ) )
		return;

	if ( assembly_naked ( t ) && !parts.operands.empty ( ) ) {

		read_problem ( t, place, "asm in a naked function takes no operands" );

		return;

	}

	if ( !assembly_assign ( t.module.processor, parts ) ) {

		read_problem ( t, place, "this asm needs more registers than there are" );

		return;

	}

	stock::list < listing_binding > bindings;
	encode_output made;
	stock::writer why;

	for ( const assembly_operand& one : parts.operands ) {

		listing_binding& bound = bindings.emplace ( );

		bound.name = one.name;

		switch ( one.kind ) {

			case assembly_kind::REGISTER: bound.operand = machine_register ( one.reg, static_cast < uint8_t > ( t.module.processor != os::processor_kind::ARM64 && one.reg >= MACHINE_XMM0 ? ( one.wide ? ASSEMBLY_WIDE_SIZE : VECTORS_BYTES ) : one.size ) ); break;
			case assembly_kind::MEMORY: bound.operand = machine_memory ( one.reg, 0, 0 ); break;
			case assembly_kind::VALUE: bound.operand = machine_immediate ( one.value.number, 0 ); break;

		}

	}

	if ( listing_assemble ( t.module, parts.letters, bindings, parts.bound, made, why ) )
		assembly_lower ( t, parts, made );
	else
		read_problem ( t, place, why );

}

bool code::assembly_naked ( const translation& t ) {

	return t.emit >= 0 && ( t.functions [ t.emissions [ t.emit ].function ].flags & FUNCTION_NAKED ) != 0;

}

bool code::assembly_text ( translation& t, stock::text& out ) {

	stock::writer joined;

	if ( read_peek ( t ).kind != token_kind::STRING ) {

		read_problem ( t, t.at, "asm needs a string here" );

		return false;

	}

	for ( ; read_peek ( t ).kind == token_kind::STRING; t.at++ ) {

		stock::text part;

		if ( !string_value ( read_peek ( t ).letters, read_peek ( t ).size, part ) ) {

			read_problem ( t, t.at, "this string cannot be read" );

			return false;

		}

		joined.add ( part );

	}

	out = joined.take ( );

	return true;

}

bool code::assembly_read ( translation& t, assembly_parts& out ) {

	int32_t section = 0;

	if ( !assembly_text ( t, out.letters ) )
		return false;

	while ( !read_mark ( t, ")" ) ) {

		if ( read_mark ( t, ":" ) || read_mark ( t, "::" ) ) {

			section += read_mark ( t, "::" ) ? 2 : 1;
			out.bound = true;
			t.at++;

			if ( read_mark ( t, ")" ) || read_mark ( t, ":" ) || read_mark ( t, "::" ) )
				continue;

		} else if ( !read_expect ( t, section == 0 ? ")" : "," ) ) {

			return false;

		}

		if ( section > 3 ) {

			read_problem ( t, t.at, "asm has outputs, inputs and clobbers, and nothing after them" );

			return false;

		}

		if ( section == 3 ? !assembly_clobber ( t, out ) : !assembly_read_operand ( t, out, section == 1 ) )
			return false;

	}

	return true;

}

bool code::assembly_clobber ( translation& t, assembly_parts& out ) {

	int32_t place = t.at;
	stock::text letters;

	if ( !assembly_text ( t, letters ) )
		return false;

	stock::text name = letters.starts ( "%" ) ? letters.part ( 1, letters.size ( ) - 1 ) : letters;

	if ( name == "memory" || name == "cc" || name == "flags" || name == "dirflag" || name == "fpcr" || name == "nzcv" || name == "ffr" || name == "fpsr" )
		return true;

	uint8_t width = 0;
	int32_t reg = name.empty ( ) ? -1 : listing_register ( t.module.processor, name, width );

	if ( reg < 0 || reg == ( t.module.processor == os::processor_kind::ARM64 ? ARM_SP : MACHINE_RSP ) ) {

		stock::writer message;

		message.add ( "asm cannot clobber " ).add ( letters );
		read_problem ( t, place, message );

		return false;

	}

	out.clobbers |= 1ull << reg;

	return true;

}

bool code::assembly_read_operand ( translation& t, assembly_parts& out, bool stores ) {

	assembly_operand one;
	stock::text constraint;

	one.stores = stores;

	if ( read_mark ( t, "[" ) ) {

		t.at++;

		int32_t name = read_name ( t );

		if ( name < 0 || !read_expect ( t, "]" ) )
			return false;

		one.name = stock::text ( names_letters ( t.names, name ) );

	}

	int32_t place = t.at;

	if ( !assembly_text ( t, constraint ) || !read_expect ( t, "(" ) )
		return false;

	one.place = t.at;
	one.value = expressions_parse ( t );

	if ( expressions_is_bad ( one.value ) || !read_expect ( t, ")" ) )
		return false;

	bool constant = one.value.kind == operand_kind::CONSTANT && one.value.global < 0;

	if ( t.module.processor == os::processor_kind::ARM64 ? !assembly_arm_constraint ( constraint, constant, one.value.number, one ) : !assembly_constraint ( constraint, constant, one ) ) {

		stock::writer message;

		message.add ( "the asm constraint " ).add ( constraint ).add ( " is not supported here" );
		read_problem ( t, place, message );

		return false;

	}

	for ( const variable& named : t.variables )
		if ( named.reg >= 0 && named.emission == t.emit && one.kind == assembly_kind::REGISTER && one.value.kind == operand_kind::ADDRESS && named.address == one.value.value )
			one.reg = named.reg;

	if ( !assembly_check ( t, out, one ) )
		return false;

	out.operands.push ( one );

	return true;

}

bool code::assembly_constraint ( const stock::text& letters, bool constant, assembly_operand& out ) {

	const char* fixed = "abcdSD";
	const int32_t registers [ 6 ] = { MACHINE_RAX, MACHINE_RBX, MACHINE_RCX, MACHINE_RDX, MACHINE_RSI, MACHINE_RDI };
	bool memory = false;
	bool value = false;
	bool reg = false;
	bool marked = false;

	out.loads = !out.stores;

	for ( int32_t i = 0; i < letters.size ( ); i++ ) {

		char one = letters [ i ];

		for ( int32_t k = 0; k < 6; k++ )
			if ( fixed [ k ] == one )
				out.reg = registers [ k ];

		switch ( one ) {

			case '&': case '%': break;
			case '=': marked = true; break;
			case '+': marked = true; out.loads = true; break;
			case 'a': case 'b': case 'c': case 'd': case 'S': case 'D': case 'r': case 'q': case 'R': reg = true; break;
			case 'x': case 'v': reg = true; out.lanes = true; break;
			case 'm': case 'o': case 'V': memory = true; break;
			case 'i': case 'n': case 'e': case 's': case 'I': case 'J': case 'K': case 'L': case 'M': case 'N': case 'O': case 'Z': value = true; break;
			case 'g': case 'X': reg = true; value = true; break;

			default:

				if ( one < '0' || one > '9' || out.stores )
					return false;

				out.same = one - '0';
				reg = true;

				break;

		}

	}

	if ( marked != out.stores )
		return false;

	out.kind = value && constant && !out.stores ? assembly_kind::VALUE : reg ? assembly_kind::REGISTER : assembly_kind::MEMORY;

	return out.kind != assembly_kind::MEMORY || memory;

}

bool code::assembly_arm_constraint ( const stock::text& letters, bool constant, int64_t number, assembly_operand& out ) {

	uint32_t field = 0;
	bool memory = false;
	bool value = false;
	bool reg = false;
	bool marked = false;

	out.loads = !out.stores;

	for ( int32_t i = 0; i < letters.size ( ); i++ ) {

		char one = letters [ i ];

		switch ( one ) {

			case '&': case '%': break;
			case '=': marked = true; break;
			case '+': marked = true; out.loads = true; break;
			case 'r': reg = true; break;
			case 'w': case 'x': case 'y': reg = true; out.lanes = true; break;
			case 'm': case 'o': case 'Q': memory = true; break;
			case 'U': memory = true; i += 2; break;
			case 'i': case 'n': value = true; break;
			case 'I': value = value || arm_encode_is_sum ( number ); break;
			case 'J': value = value || ( number < 0 && arm_encode_is_sum ( -number ) ); break;
			case 'K': value = value || arm_encode_logical ( static_cast < uint64_t > ( number ), 4, field ); break;
			case 'L': value = value || arm_encode_logical ( static_cast < uint64_t > ( number ), 8, field ); break;
			case 'M': value = value || arm_encode_steps ( static_cast < uint64_t > ( number ) & 0xFFFFFFFFull, 4 ) == 1; break;
			case 'N': value = value || arm_encode_steps ( static_cast < uint64_t > ( number ), 8 ) == 1; break;
			case 'Z': value = value || number == 0; break;
			case 'g': reg = true; value = true; memory = true; break;

			default:

				if ( one < '0' || one > '9' || out.stores )
					return false;

				out.same = one - '0';
				reg = true;

				break;

		}

	}

	if ( marked != out.stores )
		return false;

	out.kind = value && constant && !out.stores ? assembly_kind::VALUE : reg ? assembly_kind::REGISTER : assembly_kind::MEMORY;

	return out.kind != assembly_kind::MEMORY || memory;

}

bool code::assembly_check ( translation& t, const assembly_parts& parts, assembly_operand& one ) {

	if ( one.value.named >= 0 && ( one.stores || one.kind == assembly_kind::MEMORY ) )
		one.value = convert_address ( t, one.value );

	bool place = one.value.kind == operand_kind::ADDRESS && one.value.lvalue;

	if ( ( one.stores || one.kind == assembly_kind::MEMORY ) && !place ) {

		read_problem ( t, one.place, "asm needs a variable here" );

		return false;

	}

	if ( one.stores && types_is_const ( t.types, one.value.type ) ) {

		read_problem ( t, one.place, "asm cannot store into a const variable" );

		return false;

	}

	if ( one.kind != assembly_kind::REGISTER )
		return true;

	bool in_lanes = one.lanes || ( one.same >= 0 && one.same < parts.operands.count ( ) && parts.operands [ one.same ].lanes );

	one.wide = in_lanes && t.module.processor != os::processor_kind::ARM64 && types_is_record ( t.types, one.value.type ) && scopes_size ( t, one.value.type ) == ASSEMBLY_WIDE_SIZE;

	if ( !one.stores )
		one.value = one.wide ? convert_address ( t, one.value ) : convert_value ( t, one.value );

	one.size = static_cast < int32_t > ( scopes_size ( t, one.value.type ) );

	bool vector = in_lanes && vectors_is ( t, one.value.type );

	if ( !vector && !one.wide && ( !types_is_scalar ( t.types, one.value.type ) || ( types_is_floating ( t.types, one.value.type ) && !in_lanes ) || one.size > 8 ) ) {

		stock::writer message;

		message.add ( "a general register cannot hold " );
		scopes_write_type ( t, one.value.type, message );
		read_problem ( t, one.place, message );

		return false;

	}

	if ( one.same >= 0 && ( one.same >= parts.operands.count ( ) || !parts.operands [ one.same ].stores || parts.operands [ one.same ].kind != assembly_kind::REGISTER ) ) {

		read_problem ( t, one.place, "this asm input shares the register of an output that does not exist" );

		return false;

	}

	return true;

}

int32_t code::assembly_pick ( os::processor_kind processor, bool lanes, uint64_t taken ) {

	const int32_t pool [ ASSEMBLY_POOL_COUNT ] = { MACHINE_RAX, MACHINE_RCX, MACHINE_RDX, MACHINE_R8, MACHINE_R9, MACHINE_RSI, MACHINE_RDI, MACHINE_RBX, MACHINE_R12, MACHINE_R13, MACHINE_R14, MACHINE_R15 };
	const int32_t starts [ 3 ] = { ARM_X8, ARM_X0, ARM_X19 };
	const int32_t ends [ 3 ] = { ARM_X15, ARM_X0 + 7, ARM_X28 };

	if ( processor != os::processor_kind::ARM64 ) {

		for ( int32_t reg = MACHINE_XMM0; reg <= MACHINE_XMM15 && lanes; reg++ )
			if ( ( taken & ( 1ull << reg ) ) == 0 )
				return reg;

		for ( int32_t reg : pool )
			if ( !lanes && ( taken & ( 1ull << reg ) ) == 0 )
				return reg;

		return -1;

	}

	for ( int32_t i = 0; i < ASSEMBLY_LANE_COUNT && lanes; i++ ) {

		int32_t reg = ARM_V0 + ( i + 16 ) % ASSEMBLY_LANE_COUNT;

		if ( ( taken & ( 1ull << reg ) ) == 0 )
			return reg;

	}

	for ( int32_t i = 0; i < 3 && !lanes; i++ )
		for ( int32_t reg = starts [ i ]; reg <= ends [ i ]; reg++ )
			if ( ( taken & ( 1ull << reg ) ) == 0 )
				return reg;

	return -1;

}

bool code::assembly_assign ( os::processor_kind processor, assembly_parts& parts ) {

	uint64_t taken = parts.clobbers;

	for ( const assembly_operand& one : parts.operands )
		if ( one.reg >= 0 )
			taken |= 1ull << one.reg;

	for ( assembly_operand& one : parts.operands ) {

		if ( one.same >= 0 )
			one.reg = parts.operands [ one.same ].reg;

		if ( one.kind == assembly_kind::VALUE )
			continue;

		if ( one.reg < 0 )
			one.reg = assembly_pick ( processor, one.lanes, taken );

		if ( one.reg < 0 )
			return false;

		taken |= 1ull << one.reg;

		if ( !one.wide )
			continue;

		one.room = assembly_pick ( processor, false, taken );

		if ( one.room < 0 )
			return false;

		taken |= 1ull << one.room;

	}

	return true;

}

void code::assembly_move_wide ( const assembly_operand& one, bool stores, encode_output& out ) {

	stock::list < machine_operand > given;

	given.push ( machine_register ( one.reg, ASSEMBLY_WIDE_SIZE ) );
	given.insert ( stores ? 1 : 0, machine_memory ( one.room, 0, 0 ) );
	x64_packed_encode ( "vmovups", given, out );

}

void code::assembly_lower ( translation& t, const assembly_parts& parts, const encode_output& made ) {

	stock::list < int32_t > values;
	stock::list < int32_t > targets;
	ir_listing listing;

	encode_output whole;

	for ( const assembly_operand& one : parts.operands )
		if ( one.wide && one.loads )
			assembly_move_wide ( one, false, whole );

	int32_t moved_by = whole.bytes.count ( );

	whole.bytes.add ( made.bytes.data ( ), made.bytes.count ( ) );

	for ( const assembly_operand& one : parts.operands )
		if ( one.wide && one.stores )
			assembly_move_wide ( one, true, whole );

	listing.bytes = whole.bytes;
	listing.clobbers = parts.clobbers;

	for ( const encode_fixup& one : made.fixups ) {

		ir_relocation& moved = listing.relocations.emplace ( );

		moved.offset = one.offset + moved_by;
		moved.symbol = one.symbol;
		moved.addend = one.addend;
		moved.kind = one.kind;

	}

	for ( const assembly_operand& one : parts.operands ) {

		bool memory = one.kind == assembly_kind::MEMORY;

		if ( one.kind == assembly_kind::VALUE )
			continue;

		if ( one.wide ) {

			values.push ( one.value.value );
			listing.inputs.push ( one.room );
			listing.clobbers |= 1ull << one.reg;

			continue;

		}

		if ( memory || one.loads ) {

			values.push ( memory ? one.value.value : convert_materialize ( t, one.value ) );
			listing.inputs.push ( one.reg );

		}

		if ( !memory && one.stores ) {

			targets.push ( one.value.value );
			listing.outputs.push ( one.reg );
			listing.stored.push ( lower_type ( t, one.value.type ) );

		}

	}

	values.add ( targets.data ( ), targets.count ( ) );
	ir_list ( *lower_function ( t ), stock::move ( listing ), values );

}