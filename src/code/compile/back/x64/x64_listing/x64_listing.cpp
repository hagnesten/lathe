#include "code/compile/back/x64/x64_listing/x64_listing.h"
#include "code/compile/back/x64/x64_packed/x64_packed.h"
#include "stock/memory/bytes/bytes.h"

constinit const code::x64_listing_form code::x64_listing_forms [ X64_LISTING_FORM_COUNT ] = {

	{ "mov", x64_listing_shape::MOVE },
	{ "movabs", x64_listing_shape::MOVE },
	{ "add", x64_listing_shape::GROUP, 0 },
	{ "or", x64_listing_shape::GROUP, 1 },
	{ "adc", x64_listing_shape::GROUP, 2 },
	{ "sbb", x64_listing_shape::GROUP, 3 },
	{ "and", x64_listing_shape::GROUP, 4 },
	{ "sub", x64_listing_shape::GROUP, 5 },
	{ "xor", x64_listing_shape::GROUP, 6 },
	{ "cmp", x64_listing_shape::GROUP, 7 },
	{ "test", x64_listing_shape::TEST },
	{ "lea", x64_listing_shape::LOAD_ADDRESS },
	{ "imul", x64_listing_shape::MULTIPLY },
	{ "inc", x64_listing_shape::SINGLE, 0xFE00 },
	{ "dec", x64_listing_shape::SINGLE, 0xFE01 },
	{ "not", x64_listing_shape::SINGLE, 0xF602 },
	{ "neg", x64_listing_shape::SINGLE, 0xF603 },
	{ "mul", x64_listing_shape::SINGLE, 0xF604 },
	{ "div", x64_listing_shape::SINGLE, 0xF606 },
	{ "idiv", x64_listing_shape::SINGLE, 0xF607 },
	{ "rol", x64_listing_shape::SHIFT, 0 },
	{ "ror", x64_listing_shape::SHIFT, 1 },
	{ "rcl", x64_listing_shape::SHIFT, 2 },
	{ "rcr", x64_listing_shape::SHIFT, 3 },
	{ "shl", x64_listing_shape::SHIFT, 4 },
	{ "sal", x64_listing_shape::SHIFT, 4 },
	{ "shr", x64_listing_shape::SHIFT, 5 },
	{ "sar", x64_listing_shape::SHIFT, 7 },
	{ "bsf", x64_listing_shape::SCAN, 0xBC },
	{ "bsr", x64_listing_shape::SCAN, 0xBD },
	{ "bswap", x64_listing_shape::SWAP_BYTES },
	{ "xchg", x64_listing_shape::EXCHANGE, 0x86 },
	{ "cmpxchg", x64_listing_shape::EXCHANGE, 0x0FB0 },
	{ "xadd", x64_listing_shape::EXCHANGE, 0x0FC0 },
	{ "movzbw", x64_listing_shape::EXTEND, 0x0FB6, 1, 2 },
	{ "movzbl", x64_listing_shape::EXTEND, 0x0FB6, 1, 4 },
	{ "movzbq", x64_listing_shape::EXTEND, 0x0FB6, 1, 8 },
	{ "movzwl", x64_listing_shape::EXTEND, 0x0FB7, 2, 4 },
	{ "movzwq", x64_listing_shape::EXTEND, 0x0FB7, 2, 8 },
	{ "movsbw", x64_listing_shape::EXTEND, 0x0FBE, 1, 2 },
	{ "movsbl", x64_listing_shape::EXTEND, 0x0FBE, 1, 4 },
	{ "movsbq", x64_listing_shape::EXTEND, 0x0FBE, 1, 8 },
	{ "movswl", x64_listing_shape::EXTEND, 0x0FBF, 2, 4 },
	{ "movswq", x64_listing_shape::EXTEND, 0x0FBF, 2, 8 },
	{ "movslq", x64_listing_shape::EXTEND, 0x63, 4, 8 },
	{ "jmp", x64_listing_shape::JUMP },
	{ "call", x64_listing_shape::CALL },
	{ "push", x64_listing_shape::PUSH },
	{ "pop", x64_listing_shape::POP },
	{ "set", x64_listing_shape::CONDITIONAL_SET },
	{ "cmov", x64_listing_shape::CONDITIONAL_MOVE },
	{ "j", x64_listing_shape::CONDITIONAL_JUMP }

};

constinit const code::x64_listing_fixed code::x64_listing_fixeds [ X64_LISTING_FIXED_COUNT ] = {

	{ "nop", 1, { 0x90 } },
	{ "pause", 2, { 0xF3, 0x90 } },
	{ "ret", 1, { 0xC3 } },
	{ "retq", 1, { 0xC3 } },
	{ "leave", 1, { 0xC9 } },
	{ "leaveq", 1, { 0xC9 } },
	{ "ud2", 2, { 0x0F, 0x0B } },
	{ "int3", 1, { 0xCC } },
	{ "hlt", 1, { 0xF4 } },
	{ "cli", 1, { 0xFA } },
	{ "sti", 1, { 0xFB } },
	{ "cld", 1, { 0xFC } },
	{ "std", 1, { 0xFD } },
	{ "clc", 1, { 0xF8 } },
	{ "stc", 1, { 0xF9 } },
	{ "cltd", 1, { 0x99 } },
	{ "cqto", 2, { 0x48, 0x99 } },
	{ "cwtl", 1, { 0x98 } },
	{ "cltq", 2, { 0x48, 0x98 } },
	{ "pushf", 1, { 0x9C } },
	{ "pushfq", 1, { 0x9C } },
	{ "popf", 1, { 0x9D } },
	{ "popfq", 1, { 0x9D } },
	{ "cpuid", 2, { 0x0F, 0xA2 } },
	{ "rdtsc", 2, { 0x0F, 0x31 } },
	{ "rdtscp", 3, { 0x0F, 0x01, 0xF9 } },
	{ "xgetbv", 3, { 0x0F, 0x01, 0xD0 } },
	{ "syscall", 2, { 0x0F, 0x05 } },
	{ "mfence", 3, { 0x0F, 0xAE, 0xF0 } },
	{ "lfence", 3, { 0x0F, 0xAE, 0xE8 } },
	{ "sfence", 3, { 0x0F, 0xAE, 0xF8 } },
	{ "movsb", 1, { 0xA4 } },
	{ "movsl", 1, { 0xA5 } },
	{ "movsq", 2, { 0x48, 0xA5 } },
	{ "stosb", 1, { 0xAA } },
	{ "stosl", 1, { 0xAB } },
	{ "stosq", 2, { 0x48, 0xAB } },
	{ "scasb", 1, { 0xAE } },
	{ "scasl", 1, { 0xAF } },
	{ "scasq", 2, { 0x48, 0xAF } },
	{ "scasw", 2, { 0x66, 0xAF } },
	{ "movsw", 2, { 0x66, 0xA5 } },
	{ "stosw", 2, { 0x66, 0xAB } },
	{ "cmpsb", 1, { 0xA6 } },
	{ "cmpsw", 2, { 0x66, 0xA7 } },
	{ "cmpsl", 1, { 0xA7 } },
	{ "cmpsq", 2, { 0x48, 0xA7 } },
	{ "lodsb", 1, { 0xAC } },
	{ "lodsw", 2, { 0x66, 0xAD } },
	{ "lodsl", 1, { 0xAD } },
	{ "lodsq", 2, { 0x48, 0xAD } },
	{ "cbtw", 2, { 0x66, 0x98 } },
	{ "cwtd", 2, { 0x66, 0x99 } },
	{ "cmc", 1, { 0xF5 } },
	{ "lahf", 1, { 0x9F } },
	{ "sahf", 1, { 0x9E } },
	{ "xlatb", 1, { 0xD7 } },
	{ "clts", 2, { 0x0F, 0x06 } },
	{ "rdpmc", 2, { 0x0F, 0x33 } },
	{ "rdmsr", 2, { 0x0F, 0x32 } },
	{ "wrmsr", 2, { 0x0F, 0x30 } },
	{ "invd", 2, { 0x0F, 0x08 } },
	{ "wbinvd", 2, { 0x0F, 0x09 } },
	{ "iretq", 2, { 0x48, 0xCF } },
	{ "sysretq", 3, { 0x48, 0x0F, 0x07 } },
	{ "xsetbv", 3, { 0x0F, 0x01, 0xD1 } },
	{ "swapgs", 3, { 0x0F, 0x01, 0xF8 } },
	{ "monitor", 3, { 0x0F, 0x01, 0xC8 } },
	{ "mwait", 3, { 0x0F, 0x01, 0xC9 } },
	{ "xend", 3, { 0x0F, 0x01, 0xD5 } },
	{ "xtest", 3, { 0x0F, 0x01, 0xD6 } },
	{ "emms", 2, { 0x0F, 0x77 } },
	{ "vzeroupper", 3, { 0xC5, 0xF8, 0x77 } },
	{ "vzeroall", 3, { 0xC5, 0xFC, 0x77 } },
	{ "endbr64", 4, { 0xF3, 0x0F, 0x1E, 0xFA } },
	{ "fwait", 1, { 0x9B } },
	{ "fninit", 2, { 0xDB, 0xE3 } },
	{ "fnclex", 2, { 0xDB, 0xE2 } },
	{ "fnop", 2, { 0xD9, 0xD0 } },
	{ "fchs", 2, { 0xD9, 0xE0 } },
	{ "fabs", 2, { 0xD9, 0xE1 } },
	{ "ftst", 2, { 0xD9, 0xE4 } },
	{ "fxam", 2, { 0xD9, 0xE5 } },
	{ "fld1", 2, { 0xD9, 0xE8 } },
	{ "fldl2t", 2, { 0xD9, 0xE9 } },
	{ "fldl2e", 2, { 0xD9, 0xEA } },
	{ "fldpi", 2, { 0xD9, 0xEB } },
	{ "fldlg2", 2, { 0xD9, 0xEC } },
	{ "fldln2", 2, { 0xD9, 0xED } },
	{ "fldz", 2, { 0xD9, 0xEE } },
	{ "f2xm1", 2, { 0xD9, 0xF0 } },
	{ "fyl2x", 2, { 0xD9, 0xF1 } },
	{ "fptan", 2, { 0xD9, 0xF2 } },
	{ "fpatan", 2, { 0xD9, 0xF3 } },
	{ "fprem1", 2, { 0xD9, 0xF5 } },
	{ "fprem", 2, { 0xD9, 0xF8 } },
	{ "fsqrt", 2, { 0xD9, 0xFA } },
	{ "fsincos", 2, { 0xD9, 0xFB } },
	{ "frndint", 2, { 0xD9, 0xFC } },
	{ "fscale", 2, { 0xD9, 0xFD } },
	{ "fsin", 2, { 0xD9, 0xFE } },
	{ "fcos", 2, { 0xD9, 0xFF } }

};

constinit const code::x64_listing_condition code::x64_listing_conditions [ X64_LISTING_CONDITION_COUNT ] = {

	{ "o", MACHINE_CC_O }, { "no", MACHINE_CC_NO }, { "b", MACHINE_CC_B }, { "c", MACHINE_CC_B }, { "nae", MACHINE_CC_B },
	{ "ae", MACHINE_CC_AE }, { "nb", MACHINE_CC_AE }, { "nc", MACHINE_CC_AE }, { "e", MACHINE_CC_E }, { "z", MACHINE_CC_E },
	{ "ne", MACHINE_CC_NE }, { "nz", MACHINE_CC_NE }, { "be", MACHINE_CC_BE }, { "na", MACHINE_CC_BE }, { "a", MACHINE_CC_A },
	{ "nbe", MACHINE_CC_A }, { "s", MACHINE_CC_S }, { "ns", MACHINE_CC_NS }, { "p", MACHINE_CC_P }, { "pe", MACHINE_CC_P },
	{ "np", MACHINE_CC_NP }, { "po", MACHINE_CC_NP }, { "l", MACHINE_CC_L }, { "nge", MACHINE_CC_L }, { "ge", MACHINE_CC_GE },
	{ "nl", MACHINE_CC_GE }, { "le", MACHINE_CC_LE }, { "ng", MACHINE_CC_LE }, { "g", MACHINE_CC_G }, { "nle", MACHINE_CC_G }

};

bool code::x64_listing_assemble ( ir_module& module, const stock::text& letters, const stock::list < listing_binding >& bindings, bool bound, encode_output& out, stock::writer& why ) {

	x64_listing_state s;
	const char* end = letters.get ( ) + letters.size ( );

	s.module = &module;
	s.bindings = bindings.data ( );
	s.binding_count = bindings.count ( );
	s.bound = bound;

	for ( const char* at = letters.get ( ); at < end; at = s.end + 1 ) {

		s.end = at;

		while ( s.end < end && *s.end != '\n' && *s.end != ';' )
			s.end++;

		s.at = at;

		if ( x64_listing_statement ( s ) )
			continue;

		s.at = at;
		x64_listing_spaces ( s );
		why.add ( "cannot assemble " ).add ( s.at, static_cast < int32_t > ( s.end - s.at ) );

		return false;

	}

	if ( !x64_listing_aim ( s, why ) )
		return false;

	x64_listing_place ( s, x64_listing_settle ( s ), out );

	return true;

}

int32_t code::x64_listing_register ( const stock::text& name, uint8_t& width ) {

	const char* words [ 8 ] = { "ax", "cx", "dx", "bx", "sp", "bp", "si", "di" };
	const char* bytes [ 8 ] = { "al", "cl", "dl", "bl", "spl", "bpl", "sil", "dil" };
	int32_t size = name.size ( );
	char first = name [ 0 ];

	for ( int32_t i = 0; i < 8; i++ ) {

		if ( name == bytes [ i ] ) {

			width = 1;

			return i;

		}

		if ( name.ends ( words [ i ] ) && ( size == 2 || ( size == 3 && ( first == 'r' || first == 'e' ) ) ) ) {

			width = size == 2 ? 2 : first == 'r' ? 8 : 4;

			return i;

		}

	}

	int32_t number = 0;
	int32_t at = 1;

	for ( int32_t i = MACHINE_XMM0; i <= MACHINE_XMM15 && name.size ( ) > 3 && name.part ( 1, 2 ) == "mm"; i++ ) {

		width = first == 'x' ? 16 : first == 'y' ? 32 : 0;

		if ( width != 0 && stock::writer ( ).letter ( first ).add ( "mm" ).number ( i - MACHINE_XMM0 ).take ( ) == name )
			return i;

	}

	while ( at < size && at < 3 && name [ at ] >= '0' && name [ at ] <= '9' )
		number = number * 10 + name [ at++ ] - '0';

	char last = at < size ? name [ at ] : 'q';

	width = last == 'q' ? 8 : last == 'd' ? 4 : last == 'w' ? 2 : last == 'b' ? 1 : 0;

	return first == 'r' && number >= 8 && number <= 15 && size <= at + 1 && width != 0 ? number : -1;

}

bool code::x64_listing_is_name ( char one ) {

	return ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' ) || ( one >= '0' && one <= '9' ) || one == '_' || one == '.' || one == '@' || one == '?';

}

void code::x64_listing_spaces ( x64_listing_state& s ) {

	while ( s.at < s.end && ( *s.at == ' ' || *s.at == '\t' || *s.at == '\r' ) )
		s.at++;

}

bool code::x64_listing_take ( x64_listing_state& s, char one ) {

	x64_listing_spaces ( s );

	if ( s.at >= s.end || *s.at != one )
		return false;

	s.at++;

	return true;

}

stock::text code::x64_listing_word ( x64_listing_state& s ) {

	x64_listing_spaces ( s );

	const char* start = s.at;

	while ( s.at < s.end && x64_listing_is_name ( *s.at ) )
		s.at++;

	return stock::text ( start, static_cast < int32_t > ( s.at - start ) );

}

bool code::x64_listing_number ( x64_listing_state& s, int64_t& out ) {

	bool negative = x64_listing_take ( s, '-' );
	stock::text word = x64_listing_word ( s );
	bool hex = word.starts ( "0x" ) || word.starts ( "0X" );
	uint64_t base = hex ? 16 : 10;
	uint64_t made = 0;

	if ( word.size ( ) <= ( hex ? 2 : 0 ) )
		return false;

	for ( int32_t i = hex ? 2 : 0; i < word.size ( ); i++ ) {

		char one = stock::lower ( word [ i ] );
		uint64_t digit = static_cast < uint64_t > ( one >= '0' && one <= '9' ? one - '0' : one >= 'a' && one <= 'f' ? one - 'a' + 10 : 16 );

		if ( digit >= base )
			return false;

		made = made * base + digit;

	}

	out = static_cast < int64_t > ( negative ? 0ull - made : made );

	return true;

}

bool code::x64_listing_reads_number ( const x64_listing_state& s ) {

	return s.at < s.end && ( *s.at == '-' || ( *s.at >= '0' && *s.at <= '9' ) );

}

bool code::x64_listing_bound ( x64_listing_state& s, machine_operand& out ) {

	char modifier = 0;
	int32_t found = -1;

	if ( s.at < s.end && ( ( *s.at >= 'a' && *s.at <= 'z' ) || *s.at == 'P' ) )
		modifier = *s.at++;

	if ( x64_listing_take ( s, '[' ) ) {

		stock::text name = x64_listing_word ( s );

		for ( int32_t i = 0; i < s.binding_count && found < 0; i++ )
			if ( s.bindings [ i ].name == name )
				found = i;

		if ( !x64_listing_take ( s, ']' ) )
			return false;

	} else {

		int64_t number = 0;

		if ( !x64_listing_reads_number ( s ) || !x64_listing_number ( s, number ) || number < 0 || number >= s.binding_count )
			return false;

		found = static_cast < int32_t > ( number );

	}

	if ( found < 0 )
		return false;

	out = s.bindings [ found ].operand;

	bool value = out.kind == machine_kind::IMMEDIATE;

	switch ( modifier ) {

		case 0: return true;
		case 'b': out.size = 1; return !value;
		case 'w': out.size = 2; return !value;
		case 'k': out.size = 4; return !value;
		case 'q': out.size = 8; return !value;
		case 'x': out.size = 16; return !value;
		case 't': out.size = 32; return !value;
		case 'c':
		case 'P': return value;
		default: return false;

	}

}

bool code::x64_listing_displacement ( x64_listing_state& s, machine_operand& out ) {

	int64_t number = 0;

	x64_listing_spaces ( s );

	if ( s.at < s.end && *s.at == '(' ) {

		out = machine_memory ( -1, 0, 0 );

		return true;

	}

	if ( s.at < s.end && *s.at == '%' ) {

		machine_operand value;

		s.at++;

		if ( !x64_listing_bound ( s, value ) || value.kind != machine_kind::IMMEDIATE )
			return false;

		out = machine_memory ( -1, value.value, 0 );

		return true;

	}

	if ( x64_listing_reads_number ( s ) ) {

		if ( !x64_listing_number ( s, number ) )
			return false;

		out = machine_memory ( -1, number, 0 );

		return true;

	}

	stock::text name = x64_listing_word ( s );

	if ( name.empty ( ) || ( x64_listing_take ( s, '+' ) && !x64_listing_number ( s, number ) ) )
		return false;

	out = machine_symbol_memory ( x64_listing_symbol ( *s.module, name ), number, 0 );

	return true;

}

bool code::x64_listing_memory ( x64_listing_state& s, machine_operand& out ) {

	if ( !x64_listing_displacement ( s, out ) )
		return false;

	if ( !x64_listing_take ( s, '(' ) )
		return out.symbol < 0;

	if ( out.symbol >= 0 )
		return x64_listing_take ( s, '%' ) && ( !s.bound || x64_listing_take ( s, '%' ) ) && x64_listing_word ( s ) == "rip" && x64_listing_take ( s, ')' );

	for ( int32_t part = 0; part < 2; part++ ) {

		machine_operand reg;

		x64_listing_spaces ( s );

		if ( s.at < s.end && *s.at == '%' ) {

			bool lanes = part == 1 && x64_listing_operand ( s, reg ) && reg.size > 8;

			if ( ( part == 0 && !x64_listing_operand ( s, reg ) ) || reg.kind != machine_kind::REGISTER || reg.size < 4 || ( !lanes && ( reg.size > 8 || ( s.address != 0 && s.address != reg.size ) ) ) )
				return false;

			s.address = lanes ? s.address : reg.size;
			( part == 0 ? out.reg : out.index ) = reg.reg;

		} else if ( part == 1 ) {

			return false;

		}

		if ( !x64_listing_take ( s, ',' ) )
			return x64_listing_take ( s, ')' ) && out.index != MACHINE_RSP;

	}

	int64_t scale = 0;

	if ( !x64_listing_number ( s, scale ) || ( scale != 1 && scale != 2 && scale != 4 && scale != 8 ) )
		return false;

	out.scale = static_cast < uint8_t > ( scale );

	return x64_listing_take ( s, ')' ) && out.index != MACHINE_RSP;

}

bool code::x64_listing_operand ( x64_listing_state& s, machine_operand& out ) {

	if ( x64_listing_take ( s, '$' ) ) {

		if ( s.bound && x64_listing_take ( s, '%' ) )
			return x64_listing_bound ( s, out ) && out.kind == machine_kind::IMMEDIATE;

		out = machine_immediate ( 0, 0 );

		return x64_listing_number ( s, out.value );

	}

	bool more = s.end - s.at > 1;

	if ( s.at >= s.end || *s.at != '%' || ( s.bound && more && ( s.at [ 1 ] == 'c' || s.at [ 1 ] == 'P' ) ) )
		return x64_listing_memory ( s, out );

	s.at++;

	if ( s.bound && !x64_listing_take ( s, '%' ) )
		return x64_listing_bound ( s, out );

	stock::text name = x64_listing_word ( s );

	if ( ( name == "gs" || name == "fs" ) && x64_listing_take ( s, ':' ) ) {

		s.segment = name == "gs" ? 0x65 : 0x64;

		return x64_listing_memory ( s, out );

	}

	uint8_t width = 0;
	int32_t found = name.empty ( ) ? -1 : x64_listing_register ( name, width );

	out = machine_register ( found, width );

	return found >= 0;

}

int32_t code::x64_listing_symbol ( ir_module& module, const stock::text& name ) {

	int32_t found = ir_symbol_find ( module, name.get ( ), name.size ( ) );

	return found >= 0 ? found : ir_symbol_add ( module, name.get ( ), name.size ( ), ir_symbol_kind::FUNCTION );

}

void code::x64_listing_take_labels ( x64_listing_state& s ) {

	for ( ;; ) {

		const char* back = s.at;
		stock::text name = x64_listing_word ( s );

		if ( name.empty ( ) || !x64_listing_take ( s, ':' ) ) {

			s.at = back;

			return;

		}

		x64_listing_label& made = s.labels.emplace ( );

		made.name = stock::move ( name );
		made.line = s.lines.count ( );

	}

}

bool code::x64_listing_statement ( x64_listing_state& s ) {

	x64_listing_take_labels ( s );

	x64_listing_line line;
	stock::text word = x64_listing_word ( s );

	if ( word.empty ( ) ) {

		x64_listing_spaces ( s );

		return s.at >= s.end;

	}

	if ( word == "lock" || word.starts ( "rep" ) ) {

		if ( word != "lock" && word != "rep" && word != "repe" && word != "repz" && word != "repne" && word != "repnz" )
			return false;

		encode_byte ( line.made, word == "lock" ? 0xF0 : word.starts ( "repn" ) ? 0xF2 : 0xF3 );
		word = x64_listing_word ( s );

	}

	x64_listing_form form;
	uint8_t size = 0;

	if ( word.empty ( ) ) {

		x64_listing_spaces ( s );
		s.lines.push ( stock::move ( line ) );

		return s.at >= s.end;

	}

	if ( word == ".byte" ) {

		do {

			int64_t value = 0;

			if ( !x64_listing_number ( s, value ) )
				return false;

			encode_byte ( line.made, static_cast < uint8_t > ( value ) );

		} while ( x64_listing_take ( s, ',' ) );

	} else if ( !x64_listing_find_fixed ( word, line.made ) ) {

		bool packed = x64_packed_known ( word );
		bool plain = x64_listing_find_form ( word, form, size );

		if ( !packed && !plain )
			return false;

		bool jumps = form.shape == x64_listing_shape::JUMP || form.shape == x64_listing_shape::CALL;
		bool indirect = jumps && x64_listing_take ( s, '*' );

		if ( form.shape == x64_listing_shape::CONDITIONAL_JUMP || ( jumps && !indirect ) ) {

			if ( !x64_listing_jump ( s, form, line ) )
				return false;

		} else {

			stock::list < machine_operand > given;

			s.segment = 0;
			s.address = 0;

			do {

				if ( !x64_listing_operand ( s, given.emplace ( ) ) )
					return false;

			} while ( x64_listing_take ( s, ',' ) );

			if ( s.segment != 0 )
				encode_byte ( line.made, s.segment );

			if ( s.address == 4 )
				encode_byte ( line.made, 0x67 );

			if ( !( packed && x64_packed_encode ( word, given, line.made ) ) && !( plain && x64_listing_encode ( form, size, given, line.made ) ) )
				return false;

		}

	}

	x64_listing_spaces ( s );
	s.lines.push ( stock::move ( line ) );

	return s.at >= s.end;

}

bool code::x64_listing_find_fixed ( const stock::text& word, encode_output& out ) {

	for ( const x64_listing_fixed& one : x64_listing_fixeds ) {

		if ( word != one.name )
			continue;

		out.bytes.add ( one.bytes, one.count );

		return true;

	}

	return false;

}

bool code::x64_listing_find_form ( const stock::text& word, x64_listing_form& out, uint8_t& size ) {

	char last = word [ word.size ( ) - 1 ];
	uint8_t width = last == 'q' ? 8 : last == 'l' ? 4 : last == 'w' ? 2 : last == 'b' ? 1 : 0;

	for ( int32_t cut = 0; cut <= ( width != 0 ? 1 : 0 ); cut++ ) {

		for ( const x64_listing_form& one : x64_listing_forms ) {

			int32_t rest = word.size ( ) - cut - stock::length ( one.name );
			bool conditional = one.shape == x64_listing_shape::CONDITIONAL_SET || one.shape == x64_listing_shape::CONDITIONAL_MOVE || one.shape == x64_listing_shape::CONDITIONAL_JUMP;
			uint8_t code = 0;

			if ( rest < 0 || !word.starts ( one.name ) )
				continue;

			if ( conditional ? !x64_listing_condition_of ( word.get ( ) + stock::length ( one.name ), rest, code ) : rest != 0 )
				continue;

			out = one;
			out.opcode += code;
			size = cut != 0 ? width : 0;

			return true;

		}

	}

	return false;

}

bool code::x64_listing_condition_of ( const char* name, int32_t size, uint8_t& code ) {

	for ( const x64_listing_condition& one : x64_listing_conditions ) {

		if ( stock::length ( one.name ) != size || !stock::bytes_equal ( one.name, name, size ) )
			continue;

		code = one.code;

		return true;

	}

	return false;

}

bool code::x64_listing_jump ( x64_listing_state& s, const x64_listing_form& form, x64_listing_line& line ) {

	line.label = x64_listing_word ( s );
	line.condition = form.shape == x64_listing_shape::CONDITIONAL_JUMP ? form.opcode : -1;
	line.jumps = form.shape != x64_listing_shape::CALL;

	if ( line.label.empty ( ) )
		return false;

	if ( line.jumps )
		return true;

	machine_instruction call;

	call.op = machine_op::CALL;
	call.condition = 1;
	call.a = machine_symbol_memory ( x64_listing_symbol ( *s.module, line.label ), 0, 8 );

	return x64_encode_one ( line.made, call, false );

}

bool code::x64_listing_extend ( const x64_listing_form& form, const stock::list < machine_operand >& given, encode_output& out ) {

	uint8_t opcode [ 2 ] = { static_cast < uint8_t > ( form.opcode >> 8 ), static_cast < uint8_t > ( form.opcode & 0xFF ) };
	int32_t skipped = opcode [ 0 ] == 0 ? 1 : 0;

	if ( given.count ( ) != 2 || given [ 1 ].kind != machine_kind::REGISTER || given [ 1 ].size != form.to )
		return false;

	if ( given [ 0 ].kind == machine_kind::IMMEDIATE || ( given [ 0 ].kind == machine_kind::REGISTER && given [ 0 ].size != form.from ) )
		return false;

	return x64_encode_form ( out, form.to == 2 ? 0x66 : 0, form.to == 8, opcode + skipped, 2 - skipped, given [ 1 ].reg, given [ 0 ], form.from == 1, 0 );

}

bool code::x64_listing_sized ( const x64_listing_form& form, uint8_t& size, stock::list < machine_operand >& given ) {

	bool stack = form.shape == x64_listing_shape::PUSH || form.shape == x64_listing_shape::POP || form.shape == x64_listing_shape::JUMP || form.shape == x64_listing_shape::CALL;
	int32_t first = form.shape == x64_listing_shape::SHIFT && given.count ( ) == 2 ? 1 : 0;

	if ( size == 0 && ( stack || form.shape == x64_listing_shape::CONDITIONAL_SET ) )
		size = stack ? 8 : 1;

	for ( int32_t i = given.count ( ) - 1; i >= first && size == 0; i-- )
		if ( given [ i ].kind == machine_kind::REGISTER )
			size = given [ i ].size;

	for ( int32_t i = first; i < given.count ( ); i++ ) {

		machine_operand& one = given [ i ];

		if ( one.kind == machine_kind::REGISTER && one.size != size )
			return false;

		if ( one.kind == machine_kind::IMMEDIATE && size < 8 )
			one.value = size == 4 ? static_cast < int32_t > ( one.value ) : size == 2 ? static_cast < int16_t > ( one.value ) : static_cast < int8_t > ( one.value );

		one.size = size;

	}

	return size != 0;

}

bool code::x64_listing_encode ( const x64_listing_form& form, uint8_t size, stock::list < machine_operand >& given, encode_output& out ) {

	if ( form.shape == x64_listing_shape::EXTEND )
		return x64_listing_extend ( form, given, out );

	if ( !x64_listing_sized ( form, size, given ) )
		return false;

	const machine_operand& from = given [ 0 ];
	const machine_operand& to = given.back ( );

	if ( size > 8 )
		return false;

	bool single = given.count ( ) == 1 && from.kind != machine_kind::IMMEDIATE;
	bool pair = given.count ( ) == 2 && to.kind != machine_kind::IMMEDIATE && !( from.kind == machine_kind::MEMORY && to.kind == machine_kind::MEMORY );
	bool into_register = pair && to.kind == machine_kind::REGISTER && from.kind != machine_kind::IMMEDIATE && size > 1;
	uint8_t prefix = size == 2 ? 0x66 : 0;
	uint8_t opcode [ 2 ] = { 0x0F, static_cast < uint8_t > ( form.opcode & 0xFF ) };
	machine_instruction one;

	one.size = size;
	one.a = to;
	one.b = from;

	switch ( form.shape ) {

		case x64_listing_shape::MOVE:

			return pair && x64_encode_move ( out, one );

		case x64_listing_shape::GROUP:

			return pair && x64_encode_alu ( out, form.opcode, one );

		case x64_listing_shape::TEST:

			one.op = machine_op::TEST;

			if ( from.kind == machine_kind::MEMORY ) {

				one.a = from;
				one.b = to;

			}

			return pair && x64_encode_one ( out, one, false );

		case x64_listing_shape::LOAD_ADDRESS:

			one.op = machine_op::LEA;

			return pair && size >= 4 && x64_encode_one ( out, one, false );

		case x64_listing_shape::MULTIPLY:

			return single ? x64_listing_encode_single ( 0xF605, size, from, out ) : x64_listing_encode_multiply ( size, given, out );

		case x64_listing_shape::SINGLE:

			return single && x64_listing_encode_single ( form.opcode, size, from, out );

		case x64_listing_shape::SHIFT:

			return x64_listing_encode_shift ( form.opcode, size, given, out );

		case x64_listing_shape::SCAN:

			return into_register && x64_encode_form ( out, prefix, size == 8, opcode, 2, to.reg, from, false, 0 );

		case x64_listing_shape::SWAP_BYTES:

			one.op = machine_op::BSWAP;

			return single && size >= 4 && x64_encode_one ( out, one, false );

		case x64_listing_shape::EXCHANGE: {

			int32_t skipped = form.opcode < 0x100 ? 1 : 0;
			bool turned = skipped == 1 && from.kind == machine_kind::MEMORY;
			const machine_operand& reg = turned ? to : from;

			opcode [ 1 ] = static_cast < uint8_t > ( opcode [ 1 ] + ( size == 1 ? 0 : 1 ) );

			return pair && reg.kind == machine_kind::REGISTER && x64_encode_form ( out, prefix, size == 8, opcode + skipped, 2 - skipped, reg.reg, turned ? from : to, size == 1, 0 );

		}

		case x64_listing_shape::CONDITIONAL_SET:

			opcode [ 1 ] = static_cast < uint8_t > ( 0x90 + form.opcode );

			return single && size == 1 && x64_encode_form ( out, 0, false, opcode, 2, 0, from, true, 0 );

		case x64_listing_shape::CONDITIONAL_MOVE:

			opcode [ 1 ] = static_cast < uint8_t > ( 0x40 + form.opcode );

			return into_register && x64_encode_form ( out, prefix, size == 8, opcode, 2, to.reg, from, false, 0 );

		case x64_listing_shape::JUMP:
		case x64_listing_shape::CALL:

			opcode [ 0 ] = 0xFF;

			return single && size == 8 && x64_encode_form ( out, 0, false, opcode, 1, form.shape == x64_listing_shape::CALL ? 2 : 4, from, false, 0 );

		case x64_listing_shape::PUSH:
		case x64_listing_shape::POP:

			return given.count ( ) == 1 && size == 8 && x64_listing_encode_stack ( form.shape == x64_listing_shape::PUSH, from, out );

		default:

			return false;

	}

}

bool code::x64_listing_encode_single ( int32_t opcode, uint8_t size, const machine_operand& given, encode_output& out ) {

	uint8_t first = static_cast < uint8_t > ( ( opcode >> 8 ) + ( size == 1 ? 0 : 1 ) );

	return x64_encode_form ( out, size == 2 ? 0x66 : 0, size == 8, &first, 1, opcode & 0xFF, given, size == 1, 0 );

}

bool code::x64_listing_encode_multiply ( uint8_t size, const stock::list < machine_operand >& given, encode_output& out ) {

	int32_t count = given.count ( );
	bool by_number = given [ 0 ].kind == machine_kind::IMMEDIATE;
	machine_instruction one;

	if ( size < 4 || count < 2 || count > 3 || by_number != ( count == 3 ) || given [ count - 2 ].kind == machine_kind::IMMEDIATE )
		return false;

	if ( by_number && !machine_fits_32 ( given [ 0 ].value ) )
		return false;

	one.op = by_number ? machine_op::IMUL3 : machine_op::IMUL;
	one.size = size;
	one.a = given.back ( );
	one.b = given [ count - 2 ];
	one.target = static_cast < int32_t > ( given [ 0 ].value );

	return x64_encode_one ( out, one, false );

}

bool code::x64_listing_encode_shift ( int32_t field, uint8_t size, const stock::list < machine_operand >& given, encode_output& out ) {

	const machine_operand& to = given.back ( );
	bool once = given.count ( ) == 1;
	bool by_number = !once && given [ 0 ].kind == machine_kind::IMMEDIATE;
	bool by_register = !once && given [ 0 ].kind == machine_kind::REGISTER && given [ 0 ].reg == MACHINE_RCX && given [ 0 ].size == 1;
	uint8_t opcode = static_cast < uint8_t > ( ( by_number ? 0xC0 : by_register ? 0xD2 : 0xD0 ) + ( size == 1 ? 0 : 1 ) );

	if ( given.count ( ) > 2 || to.kind == machine_kind::IMMEDIATE || !( once || by_number || by_register ) )
		return false;

	if ( !x64_encode_form ( out, size == 2 ? 0x66 : 0, size == 8, &opcode, 1, field, to, size == 1, by_number ? 1 : 0 ) )
		return false;

	if ( by_number )
		encode_value ( out, given [ 0 ].value, 1 );

	return true;

}

bool code::x64_listing_encode_stack ( bool push, const machine_operand& given, encode_output& out ) {

	uint8_t opcode = push ? 0xFF : 0x8F;
	machine_instruction one;

	if ( given.kind == machine_kind::MEMORY )
		return x64_encode_form ( out, 0, false, &opcode, 1, push ? 6 : 0, given, false, 0 );

	if ( given.kind == machine_kind::IMMEDIATE ) {

		bool small = static_cast < int8_t > ( given.value ) == given.value;

		encode_byte ( out, small ? 0x6A : 0x68 );
		encode_value ( out, given.value, small ? 1 : 4 );

		return push && machine_fits_32 ( given.value );

	}

	one.op = push ? machine_op::PUSH : machine_op::POP;
	one.a = given;

	return x64_encode_one ( out, one, false );

}

int32_t code::x64_listing_target ( const x64_listing_state& s, int32_t line ) {

	const stock::text& wanted = s.lines [ line ].label;
	bool numbered = wanted [ 0 ] >= '0' && wanted [ 0 ] <= '9';
	bool forward = numbered && wanted.ends ( "f" );
	stock::text name = numbered ? wanted.part ( 0, wanted.size ( ) - 1 ) : wanted;
	int32_t before = -1;

	for ( const x64_listing_label& one : s.labels ) {

		if ( one.name != name )
			continue;

		if ( !numbered || ( forward && one.line > line ) )
			return one.line;

		if ( !forward && one.line <= line )
			before = one.line;

	}

	return before;

}

bool code::x64_listing_aim ( x64_listing_state& s, stock::writer& why ) {

	for ( int32_t i = 0; i < s.lines.count ( ); i++ ) {

		x64_listing_line& one = s.lines [ i ];

		if ( !one.jumps )
			continue;

		one.target = x64_listing_target ( s, i );
		one.far = one.target < 0;

		if ( one.target < 0 && one.label [ 0 ] >= '0' && one.label [ 0 ] <= '9' ) {

			why.add ( "no label for the jump to " ).add ( one.label );

			return false;

		}

	}

	return true;

}

int32_t code::x64_listing_settle ( x64_listing_state& s ) {

	for ( ;; ) {

		int32_t end = 0;
		bool settled = true;

		for ( x64_listing_line& one : s.lines ) {

			one.offset = end;
			end += !one.jumps ? one.made.bytes.count ( ) : !one.far ? 2 : one.condition >= 0 ? 6 : 5;

		}

		for ( x64_listing_line& one : s.lines ) {

			if ( !one.jumps || one.far )
				continue;

			int32_t distance = x64_listing_distance ( s, one, end, 2 );

			one.far = distance < -128 || distance > 127;
			settled = settled && !one.far;

		}

		if ( settled )
			return end;

	}

}

int32_t code::x64_listing_distance ( const x64_listing_state& s, const x64_listing_line& from, int32_t end, int32_t size ) {

	return ( from.target < s.lines.count ( ) ? s.lines [ from.target ].offset : end ) - from.offset - size;

}

void code::x64_listing_place ( x64_listing_state& s, int32_t end, encode_output& out ) {

	for ( x64_listing_line& one : s.lines ) {

		if ( one.jumps ) {

			machine_instruction jump;

			jump.op = one.condition >= 0 ? machine_op::JCC : machine_op::JMP;
			jump.condition = static_cast < uint8_t > ( one.condition >= 0 ? one.condition : 0 );
			x64_encode_one ( one.made, jump, !one.far );

			encode_fixup& fixup = one.made.fixups [ 0 ];

			if ( one.target >= 0 ) {

				int32_t size = one.made.bytes.count ( );
				uint32_t distance = static_cast < uint32_t > ( x64_listing_distance ( s, one, end, size ) );

				for ( int32_t at = fixup.offset; at < size; at++ )
					one.made.bytes [ at ] = static_cast < uint8_t > ( distance >> ( ( at - fixup.offset ) * 8 ) );

				one.made.fixups.clear ( );

			} else {

				fixup.symbol = x64_listing_symbol ( *s.module, one.label );

			}

		}

		for ( encode_fixup fixup : one.made.fixups ) {

			fixup.offset += out.bytes.count ( );
			out.fixups.push ( fixup );

		}

		out.bytes.add ( one.made.bytes.data ( ), one.made.bytes.count ( ) );

	}

}