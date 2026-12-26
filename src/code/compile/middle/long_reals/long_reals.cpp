#include "code/compile/middle/long_reals/long_reals.h"
#include "stock/memory/bytes/bytes.h"

code::long_form code::long_reals_form ( ir_type type ) {

	switch ( type ) {

		case ir_type::F32: return { 24, 127, 32 };
		case ir_type::F64: return { 53, 1023, 64 };
		case ir_type::F80: return { 64, 16383, 80 };
		default: return { 113, 16383, 128 };

	}

}

code::long_real code::long_reals_settle ( uint64_t low, uint64_t high, int32_t exponent, bool negative, bool rest ) {

	long_real made;

	made.negative = negative;
	made.rest = rest;

	if ( low == 0 && high == 0 )
		return made;

	int32_t shift = high != 0 ? __builtin_clzll ( high ) : 64 + __builtin_clzll ( low );
	unsigned __int128 whole = ( static_cast < unsigned __int128 > ( high ) << 64 | low ) << shift;

	made.kind = long_real_kind::NUMBER;
	made.low = static_cast < uint64_t > ( whole );
	made.high = static_cast < uint64_t > ( whole >> 64 );
	made.exponent = exponent - shift;

	return made;

}

code::long_real code::long_reals_read ( ir_type type, int64_t low, int64_t high ) {

	const long_form form = long_reals_form ( type );
	unsigned __int128 bits = static_cast < unsigned __int128 > ( static_cast < uint64_t > ( high ) ) << 64 | static_cast < uint64_t > ( low );
	bool explicit_top = type == ir_type::F80;
	int32_t held = explicit_top ? form.digits : form.digits - 1;
	int32_t biased = static_cast < int32_t > ( bits >> held ) & ( form.most * 2 + 1 );
	unsigned __int128 digits = bits & ( ( static_cast < unsigned __int128 > ( 1 ) << held ) - 1 );
	bool negative = ( bits >> ( form.width - 1 ) & 1 ) != 0;
	unsigned __int128 top = static_cast < unsigned __int128 > ( 1 ) << ( form.digits - 1 );

	if ( biased == form.most * 2 + 1 ) {

		long_real made;

		made.kind = ( digits & ~top ) == 0 ? long_real_kind::INFINITE : long_real_kind::NONE;
		made.negative = negative;
		digits = digits << ( LONG_REALS_WIDTH - form.digits );
		made.low = static_cast < uint64_t > ( digits );
		made.high = static_cast < uint64_t > ( digits >> 64 );

		return made;

	}

	if ( biased != 0 && !explicit_top )
		digits |= top;

	int32_t exponent = ( biased == 0 ? 1 : biased ) - form.most + LONG_REALS_WIDTH - form.digits;

	return long_reals_settle ( static_cast < uint64_t > ( digits ), static_cast < uint64_t > ( digits >> 64 ), exponent, negative, false );

}

void code::long_reals_write ( ir_type type, const long_real& value, int64_t& low, int64_t& high ) {

	const long_form form = long_reals_form ( type );
	bool explicit_top = type == ir_type::F80;
	unsigned __int128 one = 1;
	unsigned __int128 top = one << ( form.digits - 1 );
	unsigned __int128 digits = 0;
	int32_t biased = 0;

	if ( value.kind == long_real_kind::NUMBER ) {

		int32_t least = 1 - form.most;
		int32_t drop = LONG_REALS_WIDTH - form.digits + ( value.exponent < least ? least - value.exponent : 0 );
		unsigned __int128 whole = static_cast < unsigned __int128 > ( value.high ) << 64 | value.low;

		biased = value.exponent < least ? 1 : value.exponent + form.most;

		if ( drop <= LONG_REALS_WIDTH ) {

			unsigned __int128 half = one << ( drop - 1 );
			unsigned __int128 below = whole & ( half - 1 );

			digits = drop == LONG_REALS_WIDTH ? 0 : whole >> drop;

			if ( ( whole & half ) != 0 && ( below != 0 || value.rest || ( digits & 1 ) != 0 ) )
				digits++;

		}

		if ( digits == top << 1 ) {

			digits = top;
			biased++;

		}

		if ( ( digits & top ) == 0 )
			biased = 0;

	}

	if ( value.kind == long_real_kind::INFINITE || value.kind == long_real_kind::NONE || biased > form.most * 2 ) {

		biased = form.most * 2 + 1;
		digits = top;

		if ( value.kind == long_real_kind::NONE )
			digits |= top >> 1 | ( static_cast < unsigned __int128 > ( value.high ) << 64 | value.low ) >> ( LONG_REALS_WIDTH - form.digits );

	}

	if ( !explicit_top )
		digits &= ~top;

	unsigned __int128 bits = digits | static_cast < unsigned __int128 > ( biased ) << ( explicit_top ? form.digits : form.digits - 1 );

	if ( value.negative )
		bits |= one << ( form.width - 1 );

	low = static_cast < int64_t > ( static_cast < uint64_t > ( bits ) );
	high = static_cast < int64_t > ( static_cast < uint64_t > ( bits >> 64 ) );

}

code::long_real code::long_reals_whole ( uint64_t value, bool negative ) {

	long_real made = long_reals_settle ( 0, value, LONG_REALS_TOP, negative, false );

	made.negative = made.kind == long_real_kind::NUMBER && negative;

	return made;

}

bool code::long_reals_fits ( const long_real& value, int32_t size, bool is_signed ) {

	if ( value.kind == long_real_kind::ZERO || ( value.kind == long_real_kind::NUMBER && value.exponent < 0 ) )
		return true;

	if ( value.kind != long_real_kind::NUMBER || ( value.negative && !is_signed ) )
		return false;

	int32_t bits = size * 8 - ( is_signed ? 1 : 0 );
	uint64_t whole = value.high >> ( value.exponent < LONG_REALS_TOP ? LONG_REALS_TOP - value.exponent : 0 );

	return value.exponent < bits || ( value.negative && value.exponent == bits && whole == 1ull << bits );

}

int64_t code::long_reals_trim ( const long_real& value, int32_t size, bool is_signed ) {

	int64_t outside = size == 8 || !is_signed ? static_cast < int64_t > ( 0x8000000000000000ull ) : static_cast < int64_t > ( static_cast < int32_t > ( 0x80000000u ) );

	if ( value.kind == long_real_kind::ZERO || ( value.kind == long_real_kind::NUMBER && value.exponent < 0 ) )
		return 0;

	if ( value.kind != long_real_kind::NUMBER || value.exponent > 63 )
		return outside;

	uint64_t whole = value.high >> ( 63 - value.exponent );

	if ( ( is_signed || size < 8 ) && value.exponent == 63 && !( value.negative && whole == 1ull << 63 ) )
		return outside;

	return static_cast < int64_t > ( value.negative ? 0ull - whole : whole );

}

code::long_real code::long_reals_opposite ( const long_real& value ) {

	long_real made = value;

	made.negative = !made.negative;

	return made;

}

code::long_real code::long_reals_sum ( const long_real& a, const long_real& b ) {

	if ( a.kind == long_real_kind::NONE || b.kind == long_real_kind::NONE )
		return a.kind == long_real_kind::NONE ? a : b;

	if ( a.kind == long_real_kind::INFINITE || b.kind == long_real_kind::INFINITE ) {

		long_real made = a.kind == long_real_kind::INFINITE ? a : b;

		if ( a.kind == b.kind && a.negative != b.negative ) {

			made.kind = long_real_kind::NONE;
			made.negative = true;

		}

		return made;

	}

	if ( a.kind == long_real_kind::ZERO || b.kind == long_real_kind::ZERO ) {

		long_real made = a.kind == long_real_kind::ZERO ? b : a;

		if ( a.kind == b.kind )
			made.negative = a.negative && b.negative;

		return made;

	}

	bool turned = a.exponent < b.exponent || ( a.exponent == b.exponent && ( a.high < b.high || ( a.high == b.high && a.low < b.low ) ) );
	const long_real& large = turned ? b : a;
	const long_real& small = turned ? a : b;
	unsigned __int128 first = static_cast < unsigned __int128 > ( large.high ) << 64 | large.low;
	unsigned __int128 second = static_cast < unsigned __int128 > ( small.high ) << 64 | small.low;
	int32_t apart = large.exponent - small.exponent;
	bool rest = false;

	if ( apart >= LONG_REALS_WIDTH ) {

		rest = true;
		second = 0;

	} else if ( apart > 0 ) {

		rest = second << ( LONG_REALS_WIDTH - apart ) != 0;
		second >>= apart;

	}

	if ( a.negative != b.negative ) {

		unsigned __int128 made = first - second - ( rest ? 1 : 0 );
		long_real out = long_reals_settle ( static_cast < uint64_t > ( made ), static_cast < uint64_t > ( made >> 64 ), large.exponent, large.negative, rest );

		if ( out.kind == long_real_kind::ZERO )
			out.negative = false;

		return out;

	}

	unsigned __int128 made = first + second;
	int32_t exponent = large.exponent;

	if ( made < first ) {

		rest = rest || ( made & 1 ) != 0;
		made = made >> 1 | static_cast < unsigned __int128 > ( 1 ) << 127;
		exponent++;

	}

	return long_reals_settle ( static_cast < uint64_t > ( made ), static_cast < uint64_t > ( made >> 64 ), exponent, large.negative, rest );

}

code::long_real code::long_reals_product ( const long_real& a, const long_real& b ) {

	long_real made;

	made.negative = a.negative != b.negative;

	if ( a.kind == long_real_kind::NONE || b.kind == long_real_kind::NONE )
		return a.kind == long_real_kind::NONE ? a : b;

	if ( a.kind == long_real_kind::INFINITE || b.kind == long_real_kind::INFINITE ) {

		bool missing = a.kind == long_real_kind::ZERO || b.kind == long_real_kind::ZERO;

		made.kind = missing ? long_real_kind::NONE : long_real_kind::INFINITE;
		made.negative = missing || made.negative;

		return made;

	}

	if ( a.kind == long_real_kind::ZERO || b.kind == long_real_kind::ZERO )
		return made;

	unsigned __int128 lows = static_cast < unsigned __int128 > ( a.low ) * b.low;
	unsigned __int128 first = static_cast < unsigned __int128 > ( a.high ) * b.low;
	unsigned __int128 second = static_cast < unsigned __int128 > ( a.low ) * b.high;
	unsigned __int128 highs = static_cast < unsigned __int128 > ( a.high ) * b.high;
	unsigned __int128 middle = ( lows >> 64 ) + static_cast < uint64_t > ( first ) + static_cast < uint64_t > ( second );
	uint64_t below = static_cast < uint64_t > ( lows );
	uint64_t next = static_cast < uint64_t > ( middle );

	highs += ( first >> 64 ) + ( second >> 64 ) + ( middle >> 64 );

	int32_t exponent = a.exponent + b.exponent + 1;

	if ( highs >> 127 == 0 ) {

		highs = highs << 1 | next >> 63;
		next <<= 1;
		exponent--;

	}

	return long_reals_settle ( static_cast < uint64_t > ( highs ), static_cast < uint64_t > ( highs >> 64 ), exponent, made.negative, below != 0 || next != 0 );

}

code::long_real code::long_reals_ratio ( const long_real& a, const long_real& b ) {

	long_real made;

	made.negative = a.negative != b.negative;

	if ( a.kind == long_real_kind::NONE || b.kind == long_real_kind::NONE )
		return a.kind == long_real_kind::NONE ? a : b;

	if ( a.kind == b.kind && a.kind != long_real_kind::NUMBER ) {

		made.kind = long_real_kind::NONE;
		made.negative = true;

		return made;

	}

	if ( a.kind == long_real_kind::INFINITE || b.kind == long_real_kind::ZERO ) {

		made.kind = long_real_kind::INFINITE;

		return made;

	}

	if ( a.kind == long_real_kind::ZERO || b.kind == long_real_kind::INFINITE )
		return made;

	unsigned __int128 left = static_cast < unsigned __int128 > ( a.high ) << 64 | a.low;
	unsigned __int128 by = static_cast < unsigned __int128 > ( b.high ) << 64 | b.low;
	unsigned __int128 whole = 0;
	int32_t exponent = a.exponent - b.exponent;
	bool carried = false;

	if ( left < by ) {

		carried = true;
		left <<= 1;
		exponent--;

	}

	for ( int32_t i = 0; i < LONG_REALS_WIDTH; i++ ) {

		bool fits = carried || left >= by;

		whole = whole << 1 | ( fits ? 1 : 0 );

		if ( fits )
			left -= by;

		carried = left >> 127 != 0;
		left <<= 1;

	}

	return long_reals_settle ( static_cast < uint64_t > ( whole ), static_cast < uint64_t > ( whole >> 64 ), exponent, made.negative, left != 0 || carried );

}

code::long_real code::long_reals_root ( const long_real& value ) {

	long_real made = value;

	if ( value.kind == long_real_kind::ZERO || value.kind == long_real_kind::NONE || ( value.kind == long_real_kind::INFINITE && !value.negative ) )
		return made;

	if ( value.negative ) {

		made.kind = long_real_kind::NONE;

		return made;

	}

	unsigned __int128 given = static_cast < unsigned __int128 > ( value.high ) << 64 | value.low;
	unsigned __int128 whole = 0;
	unsigned __int128 left = 0;
	bool odd = ( value.exponent & 1 ) != 0;
	int32_t exponent = ( value.exponent - ( odd ? 1 : 0 ) ) / 2;
	int32_t used = odd ? 0 : -1;
	bool carried = false;

	for ( int32_t i = 0; i < LONG_REALS_WIDTH; i++ ) {

		for ( int32_t k = 0; k < 2; k++, used++ ) {

			carried = carried || left >> 127 != 0;
			left = left << 1 | ( used >= 0 && used < LONG_REALS_WIDTH ? given >> ( 127 - used ) & 1 : 0 );

		}

		bool high = whole >> 126 != 0;
		unsigned __int128 trial = whole << 2 | 1;

		if ( carried || ( !high && left >= trial ) ) {

			left -= trial;
			carried = false;
			whole = whole << 1 | 1;

		} else {

			whole <<= 1;

		}

	}

	return long_reals_settle ( static_cast < uint64_t > ( whole ), static_cast < uint64_t > ( whole >> 64 ), exponent, false, left != 0 );

}

code::long_real code::long_reals_made ( ir_op op, const long_real& a, const long_real& b ) {

	switch ( op ) {

		case ir_op::FADD: return long_reals_sum ( a, b );
		case ir_op::FSUB: return b.kind == long_real_kind::NONE ? long_reals_sum ( a, b ) : long_reals_sum ( a, long_reals_opposite ( b ) );
		case ir_op::FMUL: return long_reals_product ( a, b );
		default: return long_reals_ratio ( a, b );

	}

}

code::long_order code::long_reals_order ( const long_real& a, const long_real& b ) {

	if ( a.kind == long_real_kind::NONE || b.kind == long_real_kind::NONE )
		return long_order::NONE;

	if ( a.kind == long_real_kind::ZERO && b.kind == long_real_kind::ZERO )
		return long_order::SAME;

	if ( a.kind == long_real_kind::ZERO )
		return b.negative ? long_order::MORE : long_order::LESS;

	if ( b.kind == long_real_kind::ZERO || a.negative != b.negative )
		return a.negative ? long_order::LESS : long_order::MORE;

	bool less = false;

	if ( a.kind != b.kind )
		less = b.kind == long_real_kind::INFINITE;
	else if ( a.kind == long_real_kind::INFINITE || ( a.exponent == b.exponent && a.high == b.high && a.low == b.low ) )
		return long_order::SAME;
	else
		less = a.exponent != b.exponent ? a.exponent < b.exponent : a.high != b.high ? a.high < b.high : a.low < b.low;

	return less != a.negative ? long_order::LESS : long_order::MORE;

}

bool code::long_reals_holds ( ir_op op, const long_real& a, const long_real& b ) {

	long_order order = long_reals_order ( a, b );

	switch ( op ) {

		case ir_op::FEQ: return order == long_order::SAME;
		case ir_op::FNE: return order != long_order::SAME;
		case ir_op::FLT: return order == long_order::LESS;
		case ir_op::FLE: return order == long_order::LESS || order == long_order::SAME;
		case ir_op::FGT: return order == long_order::MORE;
		default: return order == long_order::MORE || order == long_order::SAME;

	}

}

bool code::long_reals_scan ( const char* letters, int32_t size, long_real& out ) {

	stock::list < uint32_t > digits;
	int32_t tens = 0;
	int32_t at = 0;
	bool point = false;
	bool any = false;

	for ( ; at < size && letters [ at ] != 'e' && letters [ at ] != 'E'; at++ ) {

		char letter = letters [ at ];

		if ( letter == '\'' )
			continue;

		if ( letter == '.' && !point ) {

			point = true;

			continue;

		}

		if ( letter < '0' || letter > '9' )
			return false;

		uint64_t carry = static_cast < uint64_t > ( letter - '0' );

		for ( uint32_t& digit : digits ) {

			carry += static_cast < uint64_t > ( digit ) * 10;
			digit = static_cast < uint32_t > ( carry );
			carry >>= 32;

		}

		if ( carry != 0 )
			digits.push ( static_cast < uint32_t > ( carry ) );

		any = true;
		tens -= point ? 1 : 0;

	}

	if ( !any )
		return false;

	if ( at < size ) {

		bool negative = at + 1 < size && letters [ at + 1 ] == '-';
		int32_t written = 0;

		at += negative || ( at + 1 < size && letters [ at + 1 ] == '+' ) ? 2 : 1;

		if ( at >= size )
			return false;

		for ( ; at < size; at++ ) {

			if ( letters [ at ] < '0' || letters [ at ] > '9' )
				return false;

			written = written > LONG_REALS_MOST_TENS * 2 ? written : written * 10 + letters [ at ] - '0';

		}

		tens += negative ? -written : written;

	}

	out = long_real ( );

	if ( digits.empty ( ) )
		return true;

	if ( tens > LONG_REALS_MOST_TENS || tens < -LONG_REALS_MOST_TENS * 2 ) {

		out.kind = tens > 0 ? long_real_kind::INFINITE : long_real_kind::ZERO;

		return true;

	}

	stock::list < uint32_t > below;

	below.push ( 1 );

	for ( int32_t i = 0; i < ( tens < 0 ? -tens : tens ); i++ ) {

		stock::list < uint32_t >& grown = tens < 0 ? below : digits;
		uint64_t carry = 0;

		for ( uint32_t& digit : grown ) {

			carry += static_cast < uint64_t > ( digit ) * 10;
			digit = static_cast < uint32_t > ( carry );
			carry >>= 32;

		}

		if ( carry != 0 )
			grown.push ( static_cast < uint32_t > ( carry ) );

	}

	int32_t above_bits = digits.count ( ) * 32 - __builtin_clz ( digits.back ( ) );
	int32_t below_bits = below.count ( ) * 32 - __builtin_clz ( below.back ( ) );
	int32_t count = digits.count ( ) > below.count ( ) ? digits.count ( ) + 1 : below.count ( ) + 1;
	stock::list < uint32_t > left;
	unsigned __int128 whole = 0;
	int32_t taken = above_bits - below_bits;
	bool rest = false;

	left.resize ( count );

	for ( int32_t bit = above_bits - 1; bit >= above_bits - below_bits - LONG_REALS_WIDTH; bit-- ) {

		uint32_t carry = bit >= 0 ? digits [ bit / 32 ] >> ( bit % 32 ) & 1 : 0;

		for ( uint32_t& digit : left ) {

			uint32_t top = digit >> 31;

			digit = digit << 1 | carry;
			carry = top;

		}

		bool fits = true;

		for ( int32_t i = count - 1; i >= 0; i-- ) {

			uint32_t other = i < below.count ( ) ? below [ i ] : 0;

			if ( left [ i ] == other )
				continue;

			fits = left [ i ] > other;

			break;

		}

		if ( whole >> 127 != 0 ) {

			rest = fits;

			break;

		}

		whole = whole << 1 | ( fits ? 1 : 0 );
		taken = bit;

		if ( !fits )
			continue;

		int64_t borrow = 0;

		for ( int32_t i = 0; i < count; i++ ) {

			borrow += static_cast < int64_t > ( left [ i ] ) - ( i < below.count ( ) ? below [ i ] : 0 );
			left [ i ] = static_cast < uint32_t > ( borrow );
			borrow >>= 32;

		}

	}

	for ( uint32_t digit : left )
		rest = rest || digit != 0;

	for ( int32_t bit = taken - 1; bit >= 0 && !rest; bit-- )
		rest = ( digits [ bit / 32 ] >> ( bit % 32 ) & 1 ) != 0;

	out = long_reals_settle ( static_cast < uint64_t > ( whole ), static_cast < uint64_t > ( whole >> 64 ), taken + LONG_REALS_WIDTH - 1, false, rest );

	return true;

}

bool code::long_reals_scan_hex ( const char* letters, int32_t size, long_real& out ) {

	unsigned __int128 whole = 0;
	int32_t exponent = LONG_REALS_WIDTH - 1;
	int32_t written = 0;
	int32_t at = 2;
	bool point = false;
	bool rest = false;
	bool negative = false;

	for ( ; at < size && letters [ at ] != 'p' && letters [ at ] != 'P'; at++ ) {

		char letter = stock::lower ( letters [ at ] );

		if ( letter == '\'' )
			continue;

		if ( letter == '.' && !point ) {

			point = true;

			continue;

		}

		int32_t digit = letter >= '0' && letter <= '9' ? letter - '0' : letter >= 'a' && letter <= 'f' ? letter - 'a' + 10 : -1;

		if ( digit < 0 )
			return false;

		if ( whole >> 124 == 0 ) {

			whole = whole << 4 | static_cast < uint32_t > ( digit );
			exponent -= point ? 4 : 0;

		} else {

			rest = rest || digit != 0;
			exponent += point ? 0 : 4;

		}

	}

	if ( ++at < size && ( letters [ at ] == '-' || letters [ at ] == '+' ) )
		negative = letters [ at++ ] == '-';

	if ( at >= size )
		return false;

	for ( ; at < size; at++ ) {

		if ( letters [ at ] < '0' || letters [ at ] > '9' )
			return false;

		written = written > 1000000 ? written : written * 10 + letters [ at ] - '0';

	}

	out = long_reals_settle ( static_cast < uint64_t > ( whole ), static_cast < uint64_t > ( whole >> 64 ), exponent + ( negative ? -written : written ), false, rest );

	return true;

}

double code::long_reals_double ( ir_type type, int64_t low, int64_t high ) {

	int64_t bits = 0;
	int64_t above = 0;
	double made = 0.0;

	long_reals_write ( ir_type::F64, long_reals_read ( type, low, high ), bits, above );
	stock::bytes_copy ( &made, &bits, 8 );

	return made;

}