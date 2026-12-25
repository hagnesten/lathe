#include "gui/languages/disguising/disguising.h"
#include "gui/languages/customs/writing/writing.h"

constinit const uint16_t gui::disguising_letters [ DISGUISING_LETTERS ] = {
	0x00C5, 0x0181, 0x00C7, 0x00D0, 0x00C9, 0x0191, 0x011C, 0x0124, 0x00CE, 0x0134, 0x0136, 0x013B, 0x1E40,
	0x00D1, 0x00D6, 0x00DE, 0x01EA, 0x0154, 0x0160, 0x0162, 0x00DB, 0x1E7C, 0x0174, 0x1E8A, 0x00DD, 0x017D,
	0x00E5, 0x0180, 0x00E7, 0x00F0, 0x00E9, 0x0192, 0x011D, 0x0125, 0x00EE, 0x0135, 0x0137, 0x013C, 0x1E41,
	0x00F1, 0x00F6, 0x00FE, 0x01EB, 0x0155, 0x0161, 0x0163, 0x00FB, 0x1E7D, 0x0175, 0x1E8B, 0x00FD, 0x017E
};

bool gui::disguising_is ( const char* code ) {

	return code && ( stock::equal_folded ( code, DISGUISING_LONG ) || stock::equal_folded ( code, DISGUISING_TURNED ) );

}

bool gui::disguising_table ( const language_table& from, const char* code, language_table& out ) {

	if ( !disguising_is ( code ) )
		return false;

	bool turned = stock::equal_folded ( code, DISGUISING_TURNED );

	out = from;
	out.code = stock::text ( turned ? DISGUISING_TURNED : DISGUISING_LONG );
	out.name = stock::text ( disguising_name ( code ) );

	for ( language_string& one : out.strings )
		for ( stock::text& form : one.forms )
			if ( !form.empty ( ) )
				form = turned ? disguising_turned ( form ) : disguising_long ( form );

	return true;

}

void gui::disguising_offer ( const language_set& set, stock::list < stock::text >& codes, stock::list < stock::text >& names ) {

	const char* const offered [ ] = { DISGUISING_LONG, DISGUISING_TURNED };

	for ( const char* code : offered ) {

		if ( strings_table ( set, code ) != STRINGS_NONE )
			continue;

		codes.push ( stock::text ( code ) );
		names.push ( stock::text ( disguising_name ( code ) ) );

	}

}

const char* gui::disguising_name ( const char* code ) {

	return stock::equal_folded ( code, DISGUISING_TURNED ) ? "Test: right to left" : "Test: long and accented";

}

stock::text gui::disguising_long ( const stock::text& words ) {

	stock::writer out;
	int32_t letters = 0;

	out.letter ( '[' );

	for ( int32_t i = 0; i < words.size ( ); i++ ) {

		char letter = words [ i ];
		int32_t place = disguising_place ( words, i );

		if ( place > 0 ) {

			out.add ( words.part ( i, place ) );
			i += place - 1;

			continue;

		}

		letters += ( static_cast < uint8_t > ( letter ) & 0xC0 ) != 0x80 ? 1 : 0;

		if ( letter >= 'A' && letter <= 'Z' )
			out.code ( disguising_letters [ letter - 'A' ] );
		else if ( letter >= 'a' && letter <= 'z' )
			out.code ( disguising_letters [ letter - 'a' + DISGUISING_LETTERS / 2 ] );
		else
			out.letter ( letter );

	}

	int32_t more = letters <= DISGUISING_SHORT ? letters : letters * 2 / 5;

	if ( more > 0 )
		out.letter ( ' ' ).repeat ( '~', more );

	return out.letter ( ']' ).take ( );

}

stock::text gui::disguising_turned ( const stock::text& words ) {

	stock::writer out;
	bool open = false;

	for ( int32_t i = 0; i < words.size ( ); i++ ) {

		char letter = words [ i ];
		int32_t place = disguising_place ( words, i );
		bool plain = place == 0 && letter != ' ' && letter != '\n';

		if ( plain != open )
			out.code ( plain ? DISGUISING_TURN : DISGUISING_TURN_END );

		open = plain;

		if ( place > 0 ) {

			out.add ( words.part ( i, place ) );
			i += place - 1;

		} else {

			out.letter ( letter );

		}

	}

	if ( open )
		out.code ( DISGUISING_TURN_END );

	return stock::writer ( ).code ( 0x200F ).add ( out.take ( ) ).code ( 0x200F ).take ( );

}

int32_t gui::disguising_place ( const stock::text& words, int32_t at ) {

	char letter = words [ at ];
	char next = at + 1 < words.size ( ) ? words [ at + 1 ] : 0;

	if ( ( letter == '{' || letter == '}' ) && next == letter )
		return 2;

	custom_place place;

	return customs_place ( words.get ( ), words.size ( ), at, place ) ? place.size : 0;

}