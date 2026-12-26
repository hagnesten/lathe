#include "content/cooking/letters/letters.h"
#include "fonts/writing/styling/styling.h"
#include "stock/strings/utf/utf.h"

const content::letter_set content::letter_sets [ LETTERS_SETS ] = {

	{ "english", 0x20, 0x7E },
	{ "english", 0xA0, 0xA0 },
	{ "english", 0x2010, 0x2027 },
	{ "western", 0xA1, 0xFF },
	{ "western", 0x152, 0x153 },
	{ "western", 0x178, 0x178 },
	{ "western", 0x2039, 0x203A },
	{ "western", 0x20AC, 0x20AC },
	{ "western", 0x2122, 0x2122 },
	{ "latin", 0x100, 0x24F },
	{ "latin", 0x300, 0x36F },
	{ "latin", 0x1E00, 0x1EFF },
	{ "european", 0x370, 0x52F },
	{ "european", 0x1F00, 0x1FFF },
	{ "european", 0x2116, 0x2116 }

};

void content::letters_named ( const stock::text& name, stock::list < fonts::trimming_span >& out ) {

	int32_t last = -1;

	stock::text wanted = name == LETTERS_GAME ? stock::text ( "english" ) : name;

	for ( int32_t i = 0; i < LETTERS_SETS; i++ )
		last = wanted == letter_sets [ i ].name ? i : last;

	for ( int32_t i = 0; i <= last; i++ )
		out.push ( fonts::trimming_span { letter_sets [ i ].first, letter_sets [ i ].last } );

	if ( last < 0 )
		out.push ( fonts::trimming_span { ' ', ' ' } );

}

void content::letters_typed ( const stock::text& typed, stock::list < fonts::trimming_span >& out ) {

	int32_t at = 0;

	while ( at < typed.size ( ) ) {

		uint32_t code = 0;
		int32_t used = stock::utf8_read ( typed.get ( ) + at, typed.size ( ) - at, code );

		if ( used <= 0 )
			return;

		out.push ( fonts::trimming_span { code, code } );
		at += used;

	}

}

bool content::letters_cook ( const uint8_t* bytes, int64_t size, const stock::list < settled_setting >& settled, stock::list < uint8_t >& out, stock::text& why ) {

	stock::list < fonts::trimming_span > wanted;
	stock::list < uint8_t > styled;
	stock::text style;
	bool whole = false;

	for ( const settled_setting& one : settled ) {

		stock::text name ( one.rule->name );

		if ( name == "style" )
			style = one.value;
		else if ( name == "letters" && one.value == "all" )
			whole = true;
		else if ( name == "letters" )
			letters_named ( one.value, wanted );
		else if ( name == "also" )
			letters_typed ( one.value, wanted );

	}

	if ( !style.empty ( ) ) {

		if ( !fonts::styling_write ( fonts::view { bytes, size }, style, styled, why ) )
			return false;

		bytes = styled.data ( );
		size = styled.count ( );

	}

	if ( !whole ) {

		if ( fonts::trimming_write ( fonts::view { bytes, size }, wanted, out ) )
			return true;

		why = stock::text ( "these letters cannot be cut out of the font" );

		return false;

	}

	out.clear ( );
	out.add ( bytes, static_cast < int32_t > ( size ) );

	return true;

}