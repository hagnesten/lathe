#include "gui/languages/plurals/plurals.h"
#include "stock/strings/text/text.h"

int32_t gui::plurals_rule ( const char* code ) {

	const char* zero_one [ 3 ] = { "fr", "pt-BR", "hy" };
	const char* none [ 8 ] = { "ja", "zh", "ko", "th", "vi", "id", "ms", "lo" };
	const char* east [ 3 ] = { "ru", "uk", "be" };
	const char* czech [ 2 ] = { "cs", "sk" };

	for ( const char* one : zero_one )
		if ( plurals_matches ( code, one ) )
			return PLURALS_ZERO_ONE;

	for ( const char* one : none )
		if ( plurals_matches ( code, one ) )
			return PLURALS_NONE;

	for ( const char* one : east )
		if ( plurals_matches ( code, one ) )
			return PLURALS_EAST_SLAVIC;

	for ( const char* one : czech )
		if ( plurals_matches ( code, one ) )
			return PLURALS_CZECH;

	if ( plurals_matches ( code, "pl" ) )
		return PLURALS_POLISH;

	if ( plurals_matches ( code, "ar" ) )
		return PLURALS_ARABIC;

	return PLURALS_ONE_OTHER;

}

bool gui::plurals_matches ( const char* code, const char* language ) {

	if ( !code || !language )
		return false;

	int32_t size = stock::length ( language );

	for ( int32_t i = 0; i < size; i++ )
		if ( stock::lower ( code [ i ] ) != stock::lower ( language [ i ] ) )
			return false;

	return code [ size ] == 0 || code [ size ] == '-' || code [ size ] == '_';

}

int32_t gui::plurals_form ( int32_t rule, int64_t count ) {

	int64_t n = count < 0 ? -count : count;
	int64_t ten = n % 10;
	int64_t hundred = n % 100;

	if ( rule == PLURALS_NONE )
		return PLURALS_OTHER;

	if ( rule == PLURALS_ZERO_ONE )
		return n <= 1 ? PLURALS_ONE : PLURALS_OTHER;

	if ( rule == PLURALS_EAST_SLAVIC ) {

		if ( ten == 1 && hundred != 11 )
			return PLURALS_ONE;

		if ( ten >= 2 && ten <= 4 && ( hundred < 12 || hundred > 14 ) )
			return PLURALS_FEW;

		return PLURALS_MANY;

	}

	if ( rule == PLURALS_POLISH ) {

		if ( n == 1 )
			return PLURALS_ONE;

		if ( ten >= 2 && ten <= 4 && ( hundred < 12 || hundred > 14 ) )
			return PLURALS_FEW;

		return PLURALS_MANY;

	}

	if ( rule == PLURALS_CZECH ) {

		if ( n == 1 )
			return PLURALS_ONE;

		return n >= 2 && n <= 4 ? PLURALS_FEW : PLURALS_OTHER;

	}

	if ( rule == PLURALS_ARABIC ) {

		if ( n == 0 )
			return PLURALS_ZERO;

		if ( n == 1 )
			return PLURALS_ONE;

		if ( n == 2 )
			return PLURALS_TWO;

		if ( hundred >= 3 && hundred <= 10 )
			return PLURALS_FEW;

		return hundred >= 11 ? PLURALS_MANY : PLURALS_OTHER;

	}

	return n == 1 ? PLURALS_ONE : PLURALS_OTHER;

}

int32_t gui::plurals_named ( const char* name ) {

	for ( int32_t i = 0; name && i < PLURALS_FORMS; i++ )
		if ( stock::equal ( name, plurals_name ( i ) ) )
			return i;

	return -1;

}

const char* gui::plurals_name ( int32_t form ) {

	const char* names [ PLURALS_FORMS ] = { "zero", "one", "two", "few", "many", "other" };

	return form >= 0 && form < PLURALS_FORMS ? names [ form ] : "other";

}