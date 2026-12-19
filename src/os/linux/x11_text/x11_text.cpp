#include "os/linux/x11_text/x11_text.h"
#include "os/linux/x11_charsets/x11_charsets.h"
#include "stock/strings/utf/utf.h"

#if defined ( __linux__ )

bool os::x11_compound_read ( const uint8_t* bytes, int32_t size, stock::text& out ) {

	stock::list < char > made;
	int32_t left = X11_TEXT_ASCII;
	int32_t right = X11_TEXT_LATIN;
	bool fine = true;
	int32_t at = 0;

	while ( bytes && at < size ) {

		uint8_t one = bytes [ at ];

		if ( one == 0x1Bu ) {

			at = x11_compound_escape ( bytes, size, at, left, right, made, fine );

			continue;

		}

		if ( one == 0x9Bu ) {

			at++;

			while ( at < size && !( bytes [ at ] >= 0x40u && bytes [ at ] <= 0x7Eu ) )
				at++;

			at++;

			continue;

		}

		if ( one == '\n' || one == '\t' ) {

			made.push ( static_cast < char > ( one ) );
			at++;

			continue;

		}

		int32_t set = one < 0x80u ? left : right;
		bool twice = set == X11_TEXT_GB || set == X11_TEXT_JIS || set == X11_TEXT_KSC;
		uint32_t code = 0;

		if ( ( one & 0x7Fu ) < 0x20u || ( one == 0x7Fu ) || ( !twice && set < X11_TEXT_HALF && set != X11_TEXT_LATIN && ( one == 0xA0u || one == 0xFFu ) ) ) {

			at++;

			continue;

		}

		if ( twice ) {

			if ( at + 1 >= size ) {

				fine = false;

				break;

			}

			code = x11_compound_double ( set, one & 0x7Fu, bytes [ at + 1 ] & 0x7Fu );
			at += 2;

		} else {

			code = x11_compound_single ( set, one );
			at++;

		}

		if ( code == 0 ) {

			fine = false;
			code = UTF_REPLACEMENT;

		}

		x11_compound_put ( made, code );

	}

	out = stock::text ( made.data ( ), made.count ( ) );

	return fine;

}

int32_t os::x11_compound_escape ( const uint8_t* bytes, int32_t size, int32_t at, int32_t& left, int32_t& right, stock::list < char >& made, bool& fine ) {

	uint8_t first = at + 1 < size ? bytes [ at + 1 ] : 0u;
	uint8_t second = at + 2 < size ? bytes [ at + 2 ] : 0u;
	uint8_t third = at + 3 < size ? bytes [ at + 3 ] : 0u;
	const char* finals = X11_TEXT_HALF_FINALS;

	if ( first == '(' && ( second == 'B' || second == 'J' ) ) {

		left = second == 'B' ? X11_TEXT_ASCII : X11_TEXT_ROMAN;

		return at + 3;

	}

	if ( first == ')' && second == 'I' ) {

		right = X11_TEXT_KANA;

		return at + 3;

	}

	if ( first == '-' ) {

		right = second == 'A' ? X11_TEXT_LATIN : -1;

		for ( int32_t i = 0; finals [ i ] && right < 0; i++ )
			if ( static_cast < uint8_t > ( finals [ i ] ) == second )
				right = X11_TEXT_HALF + i;

		if ( right < 0 ) {

			right = X11_TEXT_LATIN;
			fine = false;

		}

		return at + 3;

	}

	if ( first == '$' ) {

		bool long_form = second == '(' || second == ')';
		uint8_t final = long_form ? third : second;
		int32_t set = final == 'A' ? X11_TEXT_GB : final == 'B' ? X11_TEXT_JIS : final == 'C' ? X11_TEXT_KSC : -1;

		if ( set < 0 )
			fine = false;
		else if ( long_form && second == ')' )
			right = set;
		else
			left = set;

		return at + ( long_form ? 4 : 3 );

	}

	if ( first == '%' && second == 'G' ) {

		int32_t from = at + 3;
		int32_t end = from;

		while ( end < size && !( bytes [ end ] == 0x1Bu && end + 2 < size && bytes [ end + 1 ] == '%' && bytes [ end + 2 ] == '@' ) )
			end++;

		if ( stock::utf8_valid ( reinterpret_cast < const char* > ( bytes + from ), end - from ) )
			made.add ( reinterpret_cast < const char* > ( bytes + from ), end - from );
		else
			fine = false;

		return end < size ? end + 3 : end;

	}

	if ( first == '%' && second == '/' && at + 6 <= size ) {

		int32_t length = ( static_cast < int32_t > ( bytes [ at + 4 ] & 0x7Fu ) << 7 ) | ( bytes [ at + 5 ] & 0x7Fu );
		int32_t from = at + 6;
		int32_t end = from + length < size ? from + length : size;
		int32_t mark = from;

		while ( mark < end && bytes [ mark ] != 0x02u )
			mark++;

		stock::text name ( reinterpret_cast < const char* > ( bytes + from ), mark - from );
		bool koi8 = name == "koi8-r" || name == "KOI8-R";

		fine = fine && koi8 && mark < end;

		for ( int32_t i = mark + 1; koi8 && i < end; i++ )
			x11_compound_put ( made, bytes [ i ] < 0x80u ? bytes [ i ] : x11_charset_koi8 [ bytes [ i ] - 0x80u ] );

		return end;

	}

	fine = false;

	return at + 1;

}

uint32_t os::x11_compound_single ( int32_t set, uint8_t letter ) {

	if ( set == X11_TEXT_ASCII || set == X11_TEXT_LATIN )
		return letter;

	if ( set == X11_TEXT_ROMAN )
		return letter == 0x5Cu ? 0xA5u : letter == 0x7Eu ? 0x203Eu : letter;

	if ( set == X11_TEXT_KANA )
		return letter >= 0xA1u && letter <= 0xDFu ? 0xFF61u + ( letter - 0xA1u ) : 0u;

	if ( set >= X11_TEXT_HALF && set < X11_TEXT_HALF + X11_CHARSET_HALVES && letter >= 0xA0u )
		return x11_charset_halves [ ( set - X11_TEXT_HALF ) * 96 + ( letter - 0xA0u ) ];

	return 0;

}

uint32_t os::x11_compound_double ( int32_t set, uint8_t first, uint8_t second ) {

	if ( first < 0x21u || first > 0x7Eu || second < 0x21u || second > 0x7Eu )
		return 0;

	int32_t cell = ( first - 0x21 ) * 94 + ( second - 0x21 );

	if ( set == X11_TEXT_JIS )
		return x11_charset_jis [ cell ];

	if ( set == X11_TEXT_KSC )
		return x11_charset_ksc [ cell ];

	return set == X11_TEXT_GB ? x11_charset_gb [ cell ] : 0u;

}

void os::x11_compound_put ( stock::list < char >& made, uint32_t code ) {

	char letters [ 4 ] = { };

	made.add ( letters, stock::utf8_write ( code, letters ) );

}

#endif