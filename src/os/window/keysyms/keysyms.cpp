#include "os/window/keysyms/keysyms.h"

bool os::keysym_keypad ( uint32_t keysym ) {

	return keysym >= KEYSYMS_KEYPAD_FIRST && keysym <= KEYSYMS_KEYPAD_LAST;

}

bool os::keysym_lower ( uint32_t keysym ) {

	return ( keysym >= 'a' && keysym <= 'z' ) || ( keysym >= 0xE0u && keysym <= 0xFEu && keysym != 0xF7u );

}

bool os::keysym_upper ( uint32_t keysym ) {

	return ( keysym >= 'A' && keysym <= 'Z' ) || ( keysym >= 0xC0u && keysym <= 0xDEu && keysym != 0xD7u );

}

uint32_t os::keysym_case ( uint32_t keysym, bool upper ) {

	if ( upper && keysym_lower ( keysym ) )
		return keysym - 0x20u;

	if ( !upper && keysym_upper ( keysym ) )
		return keysym + 0x20u;

	return keysym;

}

uint32_t os::keysym_pick ( const uint32_t* row, int32_t per, uint32_t state ) {

	if ( !row || per <= 0 )
		return 0;

	uint32_t first = row [ 0 ];
	uint32_t second = per > 1 ? row [ 1 ] : 0;

	if ( ( state & KEYSYMS_LEVEL_THREE ) != 0 && per > 4 && row [ 4 ] != 0 ) {

		first = row [ 4 ];
		second = per > 5 ? row [ 5 ] : 0;

	}

	if ( second == 0 ) {

		second = keysym_case ( first, true );
		first = keysym_case ( first, false );

	}

	bool shift = ( state & KEYSYMS_SHIFT ) != 0;
	bool lock = ( state & KEYSYMS_LOCK ) != 0;

	if ( ( state & KEYSYMS_NUM_LOCK ) != 0 && keysym_keypad ( second ) )
		return shift ? first : second;

	if ( !shift )
		return lock ? keysym_case ( first, true ) : first;

	return lock ? keysym_case ( second, true ) : second;

}

uint32_t os::keysym_letter ( uint32_t keysym ) {

	const char keypad [ 6 ] = { '*', '+', ',', '-', '.', '/' };

	if ( ( keysym >= 0x20u && keysym <= 0x7Eu ) || ( keysym >= 0xA0u && keysym <= 0xFFu ) || ( keysym >= 0x20A0u && keysym <= 0x20ACu ) )
		return keysym;

	if ( ( keysym & 0xFF000000u ) == KEYSYMS_UNICODE ) {

		uint32_t code = keysym & 0x00FFFFFFu;

		return code >= 0xA0u && code <= 0x10FFFFu && ( code < 0xD800u || code > 0xDFFFu ) ? code : 0;

	}

	if ( keysym == 0xFF80u )
		return ' ';

	if ( keysym >= 0xFFAAu && keysym <= 0xFFAFu )
		return static_cast < uint32_t > ( keypad [ keysym - 0xFFAAu ] );

	if ( keysym >= 0xFFB0u && keysym <= 0xFFB9u )
		return '0' + ( keysym - 0xFFB0u );

	if ( keysym == 0xFFBDu )
		return '=';

	return 0;

}

uint32_t os::keysym_typed ( const uint32_t* row, int32_t per, uint32_t state ) {

	if ( ( state & ( KEYSYMS_CONTROL | KEYSYMS_ALT ) ) != 0 )
		return 0;

	return keysym_letter ( keysym_pick ( row, per, state ) );

}