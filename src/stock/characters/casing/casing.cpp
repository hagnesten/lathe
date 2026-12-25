#include "stock/characters/casing/casing.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

uint32_t stock::casing_change ( const case_span* spans, int32_t count, uint32_t code ) {

	int32_t low = 0;
	int32_t high = count - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const case_span& one = spans [ middle ];

		if ( code < one.first )
			high = middle - 1;
		else if ( code > one.last )
			low = middle + 1;
		else if ( ( code - one.first ) % one.step == 0 )
			return static_cast < uint32_t > ( static_cast < int32_t > ( code ) + one.change );
		else
			return code;

	}

	return code;

}

uint32_t stock::character_upper ( uint32_t code ) {

	if ( code < 0x80u )
		return code >= 'a' && code <= 'z' ? code - 32 : code;

	return casing_change ( cases_upper, CASES_UPPER, code );

}

uint32_t stock::character_lower ( uint32_t code ) {

	if ( code < 0x80u )
		return code >= 'A' && code <= 'Z' ? code + 32 : code;

	return casing_change ( cases_lower, CASES_LOWER, code );

}

uint32_t stock::character_fold ( uint32_t code ) {

	if ( code < 0x80u )
		return code >= 'A' && code <= 'Z' ? code + 32 : code;

	return casing_change ( cases_fold, CASES_FOLD, code );

}

stock::text stock::text_upper ( const text& words ) {

	writer out;
	int32_t at = 0;

	while ( at < words.size ( ) ) {

		uint32_t code = 0;
		char made [ 4 ];
		int32_t used = utf8_read ( words.get ( ) + at, words.size ( ) - at, code );
		int32_t size = utf8_write ( character_upper ( code ), made );

		at += used > 0 ? used : 1;

		for ( int32_t i = 0; i < size; i++ )
			out.letter ( made [ i ] );

	}

	return out.take ( );

}

stock::text stock::text_lower ( const text& words ) {

	writer out;
	int32_t at = 0;

	while ( at < words.size ( ) ) {

		uint32_t code = 0;
		char made [ 4 ];
		int32_t used = utf8_read ( words.get ( ) + at, words.size ( ) - at, code );
		int32_t size = utf8_write ( character_lower ( code ), made );

		at += used > 0 ? used : 1;

		for ( int32_t i = 0; i < size; i++ )
			out.letter ( made [ i ] );

	}

	return out.take ( );

}