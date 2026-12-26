#include "code/compile/back/arm64/arm_listing/arm_listing.h"
#include "code/compile/back/arm64/arm_lane_words/arm_lane_words.h"
#include "stock/numbers/parsing/parsing.h"

constinit const char* const code::arm_listing_skipped [ ARM_LISTING_SKIPPED_COUNT ] = {

	".text", ".arch", ".arch_extension", ".cpu", ".type", ".size", ".global", ".globl", ".hidden", ".cfi_startproc", ".cfi_endproc", ".ltorg", ".file", ".loc"

};

bool code::arm_listing_assemble ( ir_module& module, const stock::text& letters, const stock::list < listing_binding >& bindings, bool bound, encode_output& out, stock::writer& why ) {

	arm_listing_state s;
	stock::writer filled;

	if ( !bound ) {

		filled.add ( letters );

	} else if ( !arm_listing_fill ( letters, bindings, filled ) ) {

		why.add ( "this asm names an operand it does not have" );

		return false;

	}

	const char* end = filled.get ( ) + filled.size ( );

	s.module = &module;
	s.out = &out;

	for ( const char* at = filled.get ( ); at < end; at = s.end + 1 ) {

		s.end = at;

		while ( s.end < end && *s.end != '\n' && *s.end != ';' && ( *s.end != '/' || s.end + 1 >= end || s.end [ 1 ] != '/' ) )
			s.end++;

		s.at = at;

		if ( !arm_listing_statement ( s ) ) {

			s.at = at;
			arm_listing_spaces ( s );
			why.add ( "cannot assemble " ).add ( s.at, static_cast < int32_t > ( s.end - s.at ) );

			return false;

		}

		while ( s.end < end && *s.end == '/' && s.end [ 1 ] != '\n' )
			while ( s.end < end && *s.end != '\n' )
				s.end++;

	}

	return arm_listing_aims ( s, why );

}

int32_t code::arm_listing_register ( const stock::text& given, uint8_t& width ) {

	stock::writer folded;

	for ( int32_t i = 0; i < given.size ( ); i++ )
		folded.letter ( stock::lower ( given [ i ] ) );

	stock::text name = folded.take ( );
	uint32_t number = 0;

	width = 8;

	if ( name == "sp" || name == "xzr" )
		return ARM_SP;

	if ( name == "lr" )
		return ARM_X30;

	if ( name == "fp" )
		return ARM_X29;

	if ( name == "wsp" || name == "wzr" ) {

		width = 4;

		return ARM_SP;

	}

	if ( name.size ( ) < 2 || name.size ( ) > 3 || ( name.size ( ) == 3 && name [ 1 ] == '0' ) )
		return -1;

	for ( int32_t i = 1; i < name.size ( ); i++ ) {

		if ( name [ i ] < '0' || name [ i ] > '9' )
			return -1;

		number = number * 10 + static_cast < uint32_t > ( name [ i ] - '0' );

	}

	switch ( name [ 0 ] ) {

		case 'x': case 'r': width = 8; return number < 31 ? static_cast < int32_t > ( number ) : -1;
		case 'w': width = 4; return number < 31 ? static_cast < int32_t > ( number ) : -1;
		case 'b': width = 1; break;
		case 'h': width = 2; break;
		case 's': width = 4; break;
		case 'd': width = 8; break;
		case 'q': case 'v': width = 16; break;
		default: return -1;

	}

	return number < 32 ? ARM_V0 + static_cast < int32_t > ( number ) : -1;

}

void code::arm_listing_write_operand ( const machine_operand& given, char modifier, stock::writer& out ) {

	if ( given.kind == machine_kind::IMMEDIATE ) {

		if ( modifier != 'c' )
			out.letter ( '#' );

		out.number ( given.value );

		return;

	}

	if ( given.kind == machine_kind::MEMORY || modifier == 'a' ) {

		out.add ( "[x" ).number ( given.reg ).letter ( ']' );

		return;

	}

	bool lanes = given.reg >= ARM_V0;

	out.letter ( modifier != 0 ? modifier : lanes ? 'v' : 'x' ).number ( lanes ? given.reg - ARM_V0 : given.reg );

}

bool code::arm_listing_fill ( const stock::text& letters, const stock::list < listing_binding >& bindings, stock::writer& out ) {

	int32_t size = letters.size ( );

	for ( int32_t i = 0; i < size; i++ ) {

		char modifier = 0;
		int32_t found = -1;

		if ( letters [ i ] != '%' ) {

			out.letter ( letters [ i ] );

			continue;

		}

		if ( ++i >= size )
			return false;

		if ( letters [ i ] == '%' ) {

			out.letter ( '%' );

			continue;

		}

		if ( letters [ i ] >= 'a' && letters [ i ] <= 'z' )
			modifier = letters [ i++ ];

		if ( i < size && letters [ i ] == '[' ) {

			int32_t close = letters.find ( "]", i );

			if ( close < 0 )
				return false;

			stock::text name = letters.part ( i + 1, close - i - 1 );

			for ( int32_t k = 0; k < bindings.count ( ) && found < 0; k++ )
				if ( bindings [ k ].name == name )
					found = k;

			i = close;

		} else {

			int32_t number = 0;
			int32_t start = i;

			while ( i < size && letters [ i ] >= '0' && letters [ i ] <= '9' && i < start + 3 )
				number = number * 10 + letters [ i++ ] - '0';

			found = i > start ? number : -1;
			i--;

		}

		if ( found < 0 || found >= bindings.count ( ) )
			return false;

		arm_listing_write_operand ( bindings [ found ].operand, modifier, out );

	}

	return true;

}

bool code::arm_listing_is_name ( char one ) {

	return ( one >= 'a' && one <= 'z' ) || ( one >= 'A' && one <= 'Z' ) || ( one >= '0' && one <= '9' ) || one == '_' || one == '.' || one == '$';

}

void code::arm_listing_spaces ( arm_listing_state& s ) {

	for ( ;; ) {

		while ( s.at < s.end && ( *s.at == ' ' || *s.at == '\t' || *s.at == '\r' ) )
			s.at++;

		if ( s.at + 1 >= s.end || s.at [ 0 ] != '/' || s.at [ 1 ] != '*' )
			return;

		s.at += 2;

		while ( s.at < s.end && ( s.at [ 0 ] != '/' || s.at [ -1 ] != '*' ) )
			s.at++;

		if ( s.at < s.end )
			s.at++;

	}

}

bool code::arm_listing_take ( arm_listing_state& s, char one ) {

	arm_listing_spaces ( s );

	if ( s.at >= s.end || *s.at != one )
		return false;

	s.at++;

	return true;

}

stock::text code::arm_listing_word ( arm_listing_state& s ) {

	arm_listing_spaces ( s );

	const char* start = s.at;

	while ( s.at < s.end && arm_listing_is_name ( *s.at ) )
		s.at++;

	return stock::text ( start, static_cast < int32_t > ( s.at - start ) );

}

bool code::arm_listing_number ( arm_listing_state& s, arm_words_operand& out ) {

	bool negative = arm_listing_take ( s, '-' );
	bool inverted = !negative && arm_listing_take ( s, '~' );

	if ( !negative )
		arm_listing_take ( s, '+' );

	arm_listing_spaces ( s );

	if ( arm_listing_take ( s, '(' ) ) {

		if ( !arm_listing_number ( s, out ) || !arm_listing_take ( s, ')' ) )
			return false;

	} else {

		stock::text word = arm_listing_word ( s );
		uint64_t made = 0;

		if ( word.empty ( ) || word [ 0 ] < '0' || word [ 0 ] > '9' )
			return false;

		if ( word.starts ( "0x" ) || word.starts ( "0X" ) ) {

			stock::scanned read = stock::scan_hex ( word.get ( ) + 2, word.size ( ) - 2, made );

			if ( !read.fine || read.used != word.size ( ) - 2 )
				return false;

		} else if ( word.find ( "." ) >= 0 || word.find ( "e" ) >= 0 ) {

			stock::scanned read = stock::scan_real ( word.get ( ), word.size ( ), out.real );

			out.kind = arm_words_kind::REAL;
			out.real = negative ? -out.real : out.real;

			return read.fine && read.used == word.size ( );

		} else {

			stock::scanned read = stock::scan_natural ( word.get ( ), word.size ( ), made );

			if ( !read.fine || read.used != word.size ( ) )
				return false;

		}

		out.kind = arm_words_kind::NUMBER;
		out.number = static_cast < int64_t > ( made );

	}

	if ( out.kind == arm_words_kind::NUMBER )
		out.number = negative ? static_cast < int64_t > ( 0ull - static_cast < uint64_t > ( out.number ) ) : inverted ? ~out.number : out.number;

	for ( ;; ) {

		arm_words_operand more;
		arm_listing_spaces ( s );

		char way = s.at < s.end ? *s.at : 0;
		bool shifts = ( way == '<' || way == '>' ) && s.at + 1 < s.end && s.at [ 1 ] == way;

		if ( out.kind != arm_words_kind::NUMBER || ( way != '+' && way != '-' && way != '*' && way != '|' && !shifts ) )
			return true;

		s.at += shifts ? 2 : 1;

		if ( !arm_listing_number ( s, more ) || more.kind != arm_words_kind::NUMBER )
			return false;

		switch ( way ) {

			case '+': out.number += more.number; break;
			case '-': out.number -= more.number; break;
			case '*': out.number *= more.number; break;
			case '|': out.number |= more.number; break;
			case '<': out.number = static_cast < int64_t > ( static_cast < uint64_t > ( out.number ) << ( more.number & 63 ) ); break;
			default: out.number = static_cast < int64_t > ( static_cast < uint64_t > ( out.number ) >> ( more.number & 63 ) ); break;

		}

	}

}

bool code::arm_listing_name ( arm_listing_state& s, arm_words_operand& out ) {

	out.kind = arm_words_kind::NAME;

	if ( arm_listing_take ( s, ':' ) ) {

		stock::text part = arm_listing_word ( s );

		out.part = part == "lo12" ? arm_words_part::LOW : part == "got" ? arm_words_part::SLOT : arm_words_part::SLOT_LOW;

		if ( ( out.part == arm_words_part::SLOT_LOW && part != "got_lo12" ) || !arm_listing_take ( s, ':' ) )
			return false;

	}

	out.name = arm_listing_word ( s );
	arm_listing_spaces ( s );

	if ( s.at < s.end && ( *s.at == '+' || *s.at == '-' ) ) {

		arm_words_operand more;

		if ( !arm_listing_number ( s, more ) || more.kind != arm_words_kind::NUMBER )
			return false;

		out.number = more.number;

	}

	return !out.name.empty ( );

}

bool code::arm_listing_lanes ( const stock::text& word, arm_words_operand& out ) {

	int32_t dot = word.find ( "." );
	uint8_t width = 0;

	if ( dot < 0 || dot + 1 >= word.size ( ) )
		return false;

	out.reg = arm_listing_register ( word.part ( 0, dot ), width );

	if ( out.reg < ARM_V0 || width != 16 )
		return false;

	int32_t count = 0;
	int32_t at = dot + 1;

	while ( at < word.size ( ) && word [ at ] >= '0' && word [ at ] <= '9' )
		count = count * 10 + word [ at++ ] - '0';

	if ( at != word.size ( ) - 1 )
		return false;

	switch ( stock::lower ( word [ at ] ) ) {

		case 'b': out.lane_size = 1; break;
		case 'h': out.lane_size = 2; break;
		case 's': out.lane_size = 4; break;
		case 'd': out.lane_size = 8; break;
		case 'q': out.lane_size = 16; break;
		default: return false;

	}

	out.kind = arm_words_kind::LANES;
	out.size = static_cast < uint8_t > ( count == 0 ? 16 : count * out.lane_size );

	return count == 0 || out.size == 16 || out.size == 8;

}

bool code::arm_listing_memory ( arm_listing_state& s, arm_words_operand& out ) {

	stock::text base = arm_listing_word ( s );
	uint8_t width = 0;

	out.kind = arm_words_kind::MEMORY;
	out.reg = arm_listing_register ( base, width );

	if ( base.empty ( ) || out.reg < 0 || out.reg > ARM_SP || width != 8 || base == "xzr" )
		return false;

	if ( arm_listing_take ( s, ',' ) ) {

		arm_words_operand more;

		if ( !arm_listing_operand ( s, more ) )
			return false;

		if ( more.kind == arm_words_kind::NUMBER ) {

			out.number = more.number;

		} else if ( more.kind == arm_words_kind::NAME && more.part != arm_words_part::WHOLE ) {

			out.part = more.part;
			out.name = more.name;
			out.number = more.number;

		} else if ( more.kind == arm_words_kind::REGISTER && more.reg <= ARM_SP && !more.stack ) {

			out.index = more.reg;
			out.index_wide = more.size == 8;

			if ( arm_listing_take ( s, ',' ) ) {

				arm_words_operand shift;

				if ( !arm_listing_operand ( s, shift ) || shift.kind != arm_words_kind::SHIFT )
					return false;

				out.shift = shift.shift;
				out.amount = shift.amount;

			}

		} else {

			return false;

		}

	}

	if ( !arm_listing_take ( s, ']' ) )
		return false;

	if ( arm_listing_take ( s, '!' ) )
		out.mode = arm_words_mode::BEFORE;

	return true;

}

bool code::arm_listing_block ( arm_listing_state& s, arm_words_operand& out ) {

	arm_words_operand one;

	do {

		if ( !arm_listing_lanes ( arm_listing_word ( s ), one ) )
			return false;

		if ( out.count == 0 )
			out = one;
		else if ( ( one.reg - out.reg - out.count ) % 32 != 0 || one.size != out.size || one.lane_size != out.lane_size )
			return false;

		out.count++;

	} while ( arm_listing_take ( s, ',' ) );

	if ( arm_listing_take ( s, '-' ) ) {

		if ( !arm_listing_lanes ( arm_listing_word ( s ), one ) )
			return false;

		out.count = ( ( one.reg - out.reg ) & 31 ) + 1;

	}

	out.kind = arm_words_kind::LIST;

	if ( !arm_listing_take ( s, '}' ) || out.count > 4 )
		return false;

	if ( arm_listing_take ( s, '[' ) ) {

		arm_words_operand lane;

		if ( !arm_listing_number ( s, lane ) || lane.kind != arm_words_kind::NUMBER || !arm_listing_take ( s, ']' ) )
			return false;

		out.lane = static_cast < int32_t > ( lane.number );

		return out.lane >= 0 && out.lane < 16 / out.lane_size;

	}

	return true;

}

bool code::arm_listing_operand ( arm_listing_state& s, arm_words_operand& out ) {

	if ( arm_listing_take ( s, '[' ) )
		return arm_listing_memory ( s, out );

	if ( arm_listing_take ( s, '{' ) )
		return arm_listing_block ( s, out );

	bool marked = arm_listing_take ( s, '#' );

	arm_listing_spaces ( s );

	if ( s.at >= s.end )
		return false;

	if ( *s.at == ':' )
		return arm_listing_name ( s, out );

	const char* back = s.at;
	stock::text word = arm_listing_word ( s );
	bool local = word.size ( ) >= 2 && ( word.ends ( "f" ) || word.ends ( "b" ) ) && !word.starts ( "0x" );

	for ( int32_t i = 0; i < word.size ( ) - 1; i++ )
		local = local && word [ i ] >= '0' && word [ i ] <= '9';

	if ( local && !marked ) {

		out.kind = arm_words_kind::NAME;
		out.name = word;

		return true;

	}

	if ( marked || word.empty ( ) || ( word [ 0 ] >= '0' && word [ 0 ] <= '9' ) ) {

		s.at = back;

		return arm_listing_number ( s, out );

	}

	uint8_t width = 0;
	int32_t reg = arm_listing_register ( word, width );

	if ( reg >= 0 ) {

		out.kind = arm_words_kind::REGISTER;
		out.reg = reg;
		out.size = width;
		out.stack = word.ends ( "sp" ) || word.ends ( "SP" );

		return true;

	}

	if ( arm_listing_lanes ( word, out ) ) {

		if ( !arm_listing_take ( s, '[' ) )
			return out.size == 8 || word.find ( "." ) + 2 < word.size ( );

		arm_words_operand lane;

		if ( !arm_listing_number ( s, lane ) || lane.kind != arm_words_kind::NUMBER || !arm_listing_take ( s, ']' ) )
			return false;

		out.lane = static_cast < int32_t > ( lane.number );

		return out.lane >= 0 && out.lane < 16 / out.lane_size;

	}

	if ( arm_words_find ( arm_words_shifts, ARM_WORDS_SHIFT_COUNT, word, out.shift ) ) {

		out.kind = arm_words_kind::SHIFT;
		arm_listing_spaces ( s );

		if ( s.at >= s.end || *s.at == ',' || *s.at == ']' )
			return true;

		arm_words_operand amount;

		arm_listing_take ( s, '#' );

		if ( !arm_listing_number ( s, amount ) || amount.kind != arm_words_kind::NUMBER )
			return false;

		out.amount = static_cast < int32_t > ( amount.number );

		return amount.number >= 0 && amount.number < 64;

	}

	s.at = back;

	return arm_listing_name ( s, out );

}

bool code::arm_listing_after ( arm_listing_state& s, arm_words_operand& at ) {

	arm_words_operand more;

	if ( at.kind != arm_words_kind::MEMORY || at.mode != arm_words_mode::PLAIN || at.number != 0 || at.index >= 0 || !arm_listing_operand ( s, more ) )
		return false;

	at.mode = arm_words_mode::AFTER;

	if ( more.kind == arm_words_kind::REGISTER && more.reg <= ARM_SP ) {

		at.index = more.reg;

		return true;

	}

	at.number = more.number;

	return more.kind == arm_words_kind::NUMBER;

}

bool code::arm_listing_data ( arm_listing_state& s, const stock::text& word, bool& known ) {

	int32_t size = word == ".byte" ? 1 : word == ".hword" || word == ".short" || word == ".2byte" ? 2 : word == ".word" || word == ".long" || word == ".inst" || word == ".4byte" ? 4 : word == ".xword" || word == ".quad" || word == ".8byte" ? 8 : 0;
	bool power = word == ".p2align" || word == ".align";

	known = size > 0 || power || word == ".balign";

	for ( const char* one : arm_listing_skipped ) {

		if ( word != one )
			continue;

		known = true;
		s.at = s.end;

		return true;

	}

	if ( !known )
		return false;

	do {

		arm_words_operand value;

		if ( !arm_listing_number ( s, value ) || value.kind != arm_words_kind::NUMBER )
			return false;

		if ( size > 0 ) {

			encode_value ( *s.out, value.number, size );

			continue;

		}

		int64_t align = power ? 1ll << ( value.number & 63 ) : value.number;

		if ( align < 1 || align > 16 )
			return false;

		while ( s.out->bytes.count ( ) % 4 != 0 )
			encode_byte ( *s.out, 0 );

		while ( s.out->bytes.count ( ) % align != 0 )
			arm_encode_word ( *s.out, ARM_NOTHING );

	} while ( arm_listing_take ( s, ',' ) );

	return true;

}

bool code::arm_listing_statement ( arm_listing_state& s ) {

	stock::text word;

	for ( ;; ) {

		word = arm_listing_word ( s );

		if ( word.empty ( ) || !arm_listing_take ( s, ':' ) )
			break;

		s.labels.push ( { stock::move ( word ), s.out->bytes.count ( ) } );

	}

	bool known = false;

	arm_listing_spaces ( s );

	if ( word.empty ( ) )
		return s.at >= s.end;

	if ( word [ 0 ] == '.' )
		return arm_listing_data ( s, word, known );

	stock::list < arm_words_operand > given;
	stock::writer folded;
	arm_words_made made;

	for ( int32_t i = 0; i < word.size ( ); i++ )
		folded.letter ( stock::lower ( word [ i ] ) );

	word = folded.take ( );

	while ( s.at < s.end ) {

		if ( !given.empty ( ) && given.back ( ).kind == arm_words_kind::MEMORY ) {

			if ( !arm_listing_after ( s, given.back ( ) ) )
				return false;

		} else if ( !arm_listing_operand ( s, given.emplace ( ) ) ) {

			return false;

		}

		if ( !arm_listing_take ( s, ',' ) )
			break;

	}

	arm_listing_spaces ( s );

	if ( s.at < s.end || ( !arm_lane_words_encode ( word, given, made ) && !arm_words_encode ( word, given, made ) ) )
		return false;

	if ( made.aim != 0 )
		s.aims.push ( { made.name, s.out->bytes.count ( ), made.addend, made.aim } );

	arm_encode_word ( *s.out, made.word );

	return true;

}

int32_t code::arm_listing_find ( const arm_listing_state& s, const stock::text& name, int32_t from ) {

	bool number = name.size ( ) >= 2 && name [ 0 ] >= '0' && name [ 0 ] <= '9';
	bool back = number && name.ends ( "b" );
	stock::text plain = number ? name.part ( 0, name.size ( ) - 1 ) : name;
	int32_t found = -1;

	for ( const arm_listing_label& one : s.labels ) {

		if ( one.name != plain )
			continue;

		if ( !number || ( !back && one.offset > from ) )
			return one.offset;

		if ( back && one.offset <= from )
			found = one.offset;

	}

	return found;

}

bool code::arm_listing_aims ( arm_listing_state& s, stock::writer& why ) {

	for ( const arm_listing_aim& one : s.aims ) {

		int32_t found = arm_listing_find ( s, one.name, one.offset );
		bool local = one.name [ 0 ] >= '0' && one.name [ 0 ] <= '9';

		if ( found < 0 && ( local || ( one.kind != ARM_ENCODE_BRANCH && one.kind != ARM_ENCODE_PAGE && one.kind != ARM_ENCODE_PAGE_ADD && one.kind != ARM_ENCODE_PAGE_LOAD && one.kind != ARM_ENCODE_SLOT_PAGE && one.kind != ARM_ENCODE_SLOT_LOAD && one.kind != ARM_ENCODE_NEAR ) ) ) {

			why.add ( "this asm has no label " ).add ( one.name );

			return false;

		}

		if ( found < 0 ) {

			encode_fixup& made = s.out->fixups.emplace ( );
			int32_t known = ir_symbol_find ( *s.module, one.name.get ( ), one.name.size ( ) );

			made.offset = one.offset;
			made.symbol = known >= 0 ? known : ir_symbol_add ( *s.module, one.name.get ( ), one.name.size ( ), ir_symbol_kind::FUNCTION );
			made.addend = one.addend;
			made.kind = one.kind;

			continue;

		}

		int64_t distance = found + one.addend - one.offset;
		int64_t most = one.kind == ARM_ENCODE_BRANCH ? 1ll << 27 : one.kind == ARM_ENCODE_BRANCH_TEST ? 1ll << 15 : 1ll << 20;
		uint32_t steps = static_cast < uint32_t > ( distance / 4 );
		uint32_t field = one.kind == ARM_ENCODE_BRANCH ? steps & 0x03FFFFFFu : one.kind == ARM_ENCODE_BRANCH_SHORT ? ( steps & 0x7FFFFu ) << 5 : one.kind == ARM_ENCODE_BRANCH_TEST ? ( steps & 0x3FFFu ) << 5 : static_cast < uint32_t > ( distance & 3 ) << 29 | ( steps & 0x7FFFFu ) << 5;

		if ( distance < -most || distance >= most || ( one.kind != ARM_ENCODE_NEAR && distance % 4 != 0 ) || ( one.kind != ARM_ENCODE_BRANCH && one.kind != ARM_ENCODE_BRANCH_SHORT && one.kind != ARM_ENCODE_BRANCH_TEST && one.kind != ARM_ENCODE_NEAR ) ) {

			why.add ( "this asm cannot reach the label " ).add ( one.name );

			return false;

		}

		for ( int32_t k = 0; k < 4; k++ )
			s.out->bytes [ one.offset + k ] |= static_cast < uint8_t > ( field >> ( k * 8 ) );

	}

	return true;

}