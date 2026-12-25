#include "stock/characters/lettering/lettering.h"
#include "stock/characters/capitals/capitals.h"
#include "stock/characters/casing/casing.h"
#include "stock/characters/composing/composing.h"
#include "stock/characters/kinds/kinds.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

#define LETTERING_DOT 0x307u
#define LETTERING_DOTTED_CAPITAL 0x130u
#define LETTERING_DOTLESS 0x131u
#define LETTERING_DIAERESIS 0x308u
#define LETTERING_ACUTE 0x301u
#define LETTERING_SIGMA 0x3A3u
#define LETTERING_LAST_SIGMA 0x3C2u
#define LETTERING_ABOVE 230

stock::lettering_rules stock::lettering_of ( const char* language ) {

	text code ( language );
	int32_t dash = code.find ( "-" );

	if ( dash >= 0 )
		code = code.part ( 0, dash );

	if ( code == "tr" || code == "az" )
		return lettering_rules::TURKISH;

	if ( code == "lt" )
		return lettering_rules::LITHUANIAN;

	if ( code == "el" )
		return lettering_rules::GREEK;

	return lettering_rules::COMMON;

}

void stock::lettering_read ( const text& words, list < uint32_t >& out ) {

	out.clear ( );

	for ( int32_t at = 0; at < words.size ( ); ) {

		uint32_t code = 0;
		int32_t used = utf8_read ( words.get ( ) + at, words.size ( ) - at, code );

		at += used > 0 ? used : 1;
		out.push ( code );

	}

}

stock::text stock::lettering_write ( const list < uint32_t >& codes ) {

	writer out;

	for ( int32_t i = 0; i < codes.count ( ); i++ )
		out.code ( codes [ i ] );

	return out.take ( );

}

bool stock::lettering_has_case ( uint32_t code ) {

	character_kind kind = character_kind_of ( code );

	if ( kind == character_kind::UPPER_LETTER || kind == character_kind::LOWER_LETTER || kind == character_kind::TITLE_LETTER )
		return true;

	return character_upper ( code ) != code || character_lower ( code ) != code;

}

bool stock::lettering_is_skipped ( uint32_t code ) {

	if ( code == '\'' || code == '.' || code == ':' || code == 0xB7u || code == 0x2018u || code == 0x2019u || code == 0x2024u || code == 0x2027u )
		return true;

	character_kind kind = character_kind_of ( code );

	return kind == character_kind::MARK || kind == character_kind::ENCLOSING_MARK || kind == character_kind::FORMAT || kind == character_kind::MODIFIER_LETTER || kind == character_kind::MODIFIER_SIGN;

}

bool stock::lettering_ends_word ( const list < uint32_t >& codes, int32_t at ) {

	int32_t before = at - 1;
	int32_t after = at + 1;

	while ( before >= 0 && lettering_is_skipped ( codes [ before ] ) )
		before--;

	while ( after < codes.count ( ) && lettering_is_skipped ( codes [ after ] ) )
		after++;

	if ( before < 0 || !lettering_has_case ( codes [ before ] ) )
		return false;

	return after >= codes.count ( ) || !lettering_has_case ( codes [ after ] );

}

bool stock::lettering_above_follows ( const list < uint32_t >& codes, int32_t at ) {

	for ( int32_t i = at + 1; i < codes.count ( ); i++ ) {

		uint8_t stacking = character_of ( codes [ i ] ).stacking;

		if ( stacking == 0 )
			return false;

		if ( stacking == LETTERING_ABOVE )
			return true;

	}

	return false;

}

bool stock::lettering_dot_follows ( const list < uint32_t >& codes, int32_t at ) {

	for ( int32_t i = at + 1; i < codes.count ( ); i++ ) {

		uint8_t stacking = character_of ( codes [ i ] ).stacking;

		if ( codes [ i ] == LETTERING_DOT )
			return true;

		if ( stacking == 0 || stacking == LETTERING_ABOVE )
			return false;

	}

	return false;

}

bool stock::lettering_is_dotted ( uint32_t code ) {

	return code == 'i' || code == 'j' || code == 0x12Fu || code == 0x268u || code == 0x1E2Du || code == 0x1ECBu;

}

bool stock::lettering_is_greek ( uint32_t code ) {

	return ( code >= 0x370u && code <= 0x3FFu ) || ( code >= 0x1F00u && code <= 0x1FFFu );

}

bool stock::lettering_is_greek_accent ( uint32_t code ) {

	return code == 0x300u || code == LETTERING_ACUTE || code == 0x342u || code == 0x313u || code == 0x314u;

}

bool stock::lettering_is_greek_vowel ( uint32_t code ) {

	return code == 0x391u || code == 0x395u || code == 0x397u || code == 0x399u || code == 0x39Fu || code == 0x3A5u || code == 0x3A9u;

}

void stock::lettering_capital ( uint32_t code, list < uint32_t >& out ) {

	int32_t low = 0;
	int32_t high = LONG_CAPITALS - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const long_capital& one = long_capitals [ middle ];

		if ( one.code == code ) {

			for ( int32_t i = 0; i < LONG_CAPITAL_CODES && one.made [ i ]; i++ )
				out.push ( one.made [ i ] );

			return;

		}

		if ( one.code < code )
			low = middle + 1;
		else
			high = middle - 1;

	}

	out.push ( character_upper ( code ) );

}

void stock::lettering_greek ( const list < uint32_t >& codes, list < uint32_t >& out ) {

	list < uint32_t > apart;
	bool accented = false;

	composing_apart ( codes.data ( ), codes.count ( ), apart );

	for ( int32_t i = 0; i < apart.count ( ); ) {

		uint32_t letter = apart [ i ];
		uint32_t capital = character_upper ( letter );
		int32_t end = i + 1;
		bool greek = lettering_is_greek ( letter );
		bool accent = false;
		bool parted = false;

		while ( end < apart.count ( ) && character_of ( apart [ end ] ).stacking > 0 ) {

			accent = accent || lettering_is_greek_accent ( apart [ end ] );
			parted = parted || apart [ end ] == LETTERING_DIAERESIS;
			end++;

		}

		bool starts = i == 0 || !character_is_letter ( apart [ i - 1 ] );
		bool alone = starts && !character_is_mark ( i > 0 ? apart [ i - 1 ] : ' ' ) && ( end >= apart.count ( ) || !character_is_letter ( apart [ end ] ) );
		bool or_word = capital == 0x397u && accent && alone;

		if ( greek )
			out.push ( capital );
		else
			lettering_capital ( letter, out );

		if ( greek && accented && !accent && !parted && ( capital == 0x399u || capital == 0x3A5u ) )
			out.push ( LETTERING_DIAERESIS );

		for ( int32_t k = i + 1; k < end; k++ ) {

			if ( greek && apart [ k ] == 0x345u )
				out.push ( 0x399u );
			else if ( !greek || !lettering_is_greek_accent ( apart [ k ] ) || ( or_word && apart [ k ] == LETTERING_ACUTE ) )
				out.push ( apart [ k ] );

		}

		accented = greek && accent && !parted && lettering_is_greek_vowel ( capital );
		i = end;

	}

}

stock::text stock::text_upper_in ( const text& words, const char* language ) {

	lettering_rules rules = lettering_of ( language );
	list < uint32_t > codes;
	list < uint32_t > out;

	lettering_read ( words, codes );

	if ( rules == lettering_rules::GREEK ) {

		lettering_greek ( codes, out );

		return text_composed ( lettering_write ( out ) );

	}

	bool dotted = false;

	for ( int32_t i = 0; i < codes.count ( ); i++ ) {

		uint32_t code = codes [ i ];

		if ( rules == lettering_rules::LITHUANIAN && code == LETTERING_DOT && dotted ) {

			dotted = false;

			continue;

		}

		if ( character_of ( code ).stacking == 0 )
			dotted = lettering_is_dotted ( code );
		else if ( character_of ( code ).stacking == LETTERING_ABOVE )
			dotted = false;

		if ( rules == lettering_rules::TURKISH && code == 'i' )
			out.push ( LETTERING_DOTTED_CAPITAL );
		else
			lettering_capital ( code, out );

	}

	return lettering_write ( out );

}

stock::text stock::text_lower_in ( const text& words, const char* language ) {

	lettering_rules rules = lettering_of ( language );
	list < uint32_t > codes;
	list < uint32_t > out;
	bool capital_i = false;

	lettering_read ( words, codes );

	for ( int32_t i = 0; i < codes.count ( ); i++ ) {

		uint32_t code = codes [ i ];
		uint8_t stacking = character_of ( code ).stacking;

		if ( rules == lettering_rules::TURKISH && code == LETTERING_DOT && capital_i ) {

			capital_i = false;

			continue;

		}

		if ( stacking == 0 )
			capital_i = code == 'I';
		else if ( stacking == LETTERING_ABOVE )
			capital_i = false;

		if ( code == LETTERING_SIGMA ) {

			out.push ( lettering_ends_word ( codes, i ) ? LETTERING_LAST_SIGMA : character_lower ( code ) );

			continue;

		}

		if ( rules == lettering_rules::TURKISH && code == 'I' ) {

			out.push ( lettering_dot_follows ( codes, i ) ? 'i' : LETTERING_DOTLESS );

			continue;

		}

		if ( code == LETTERING_DOTTED_CAPITAL ) {

			out.push ( 'i' );

			if ( rules != lettering_rules::TURKISH )
				out.push ( LETTERING_DOT );

			continue;

		}

		if ( rules == lettering_rules::LITHUANIAN && ( code == 0xCCu || code == 0xCDu || code == 0x128u ) ) {

			out.push ( 'i' );
			out.push ( LETTERING_DOT );
			out.push ( code == 0xCCu ? 0x300u : code == 0xCDu ? LETTERING_ACUTE : 0x303u );

			continue;

		}

		out.push ( character_lower ( code ) );

		if ( rules == lettering_rules::LITHUANIAN && ( code == 'I' || code == 'J' || code == 0x12Eu ) && lettering_above_follows ( codes, i ) )
			out.push ( LETTERING_DOT );

	}

	return lettering_write ( out );

}