#include "gui/languages/plurals/plurals.h"
#include "stock/strings/text/text.h"

constinit const gui::plural_language gui::plurals_languages [ PLURALS_LANGUAGES ] = {
	{ "pt-PT", PLURALS_SPANISH },
	{ "es", PLURALS_SPANISH },
	{ "it", PLURALS_SPANISH },
	{ "ca", PLURALS_SPANISH },
	{ "pt", PLURALS_FRENCH },
	{ "fr", PLURALS_FRENCH },
	{ "is", PLURALS_ICELANDIC },
	{ "mk", PLURALS_ICELANDIC },
	{ "hy", PLURALS_ZERO_ONE },
	{ "am", PLURALS_ZERO_ONE },
	{ "bn", PLURALS_ZERO_ONE },
	{ "fa", PLURALS_ZERO_ONE },
	{ "gu", PLURALS_ZERO_ONE },
	{ "hi", PLURALS_ZERO_ONE },
	{ "kn", PLURALS_ZERO_ONE },
	{ "pa", PLURALS_ZERO_ONE },
	{ "zu", PLURALS_ZERO_ONE },
	{ "ja", PLURALS_NONE },
	{ "zh", PLURALS_NONE },
	{ "ko", PLURALS_NONE },
	{ "th", PLURALS_NONE },
	{ "vi", PLURALS_NONE },
	{ "id", PLURALS_NONE },
	{ "ms", PLURALS_NONE },
	{ "lo", PLURALS_NONE },
	{ "my", PLURALS_NONE },
	{ "km", PLURALS_NONE },
	{ "yue", PLURALS_NONE },
	{ "ru", PLURALS_EAST_SLAVIC },
	{ "uk", PLURALS_EAST_SLAVIC },
	{ "be", PLURALS_EAST_SLAVIC },
	{ "pl", PLURALS_POLISH },
	{ "cs", PLURALS_CZECH },
	{ "sk", PLURALS_CZECH },
	{ "ar", PLURALS_ARABIC },
	{ "hr", PLURALS_SOUTH_SLAVIC },
	{ "sr", PLURALS_SOUTH_SLAVIC },
	{ "bs", PLURALS_SOUTH_SLAVIC },
	{ "sl", PLURALS_SLOVENIAN },
	{ "lt", PLURALS_LITHUANIAN },
	{ "lv", PLURALS_LATVIAN },
	{ "ro", PLURALS_ROMANIAN },
	{ "he", PLURALS_HEBREW }
};

int32_t gui::plurals_rule ( const char* code ) {

	for ( const plural_language& one : plurals_languages )
		if ( plurals_matches ( code, one.code ) )
			return one.rule;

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

	if ( rule == PLURALS_FRENCH || rule == PLURALS_SPANISH ) {

		if ( n == 1 || ( n == 0 && rule == PLURALS_FRENCH ) )
			return PLURALS_ONE;

		return n > 0 && n % PLURALS_MILLION == 0 ? PLURALS_MANY : PLURALS_OTHER;

	}

	if ( rule == PLURALS_ICELANDIC )
		return ten == 1 && hundred != 11 ? PLURALS_ONE : PLURALS_OTHER;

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

	if ( rule == PLURALS_SOUTH_SLAVIC ) {

		if ( ten == 1 && hundred != 11 )
			return PLURALS_ONE;

		return ten >= 2 && ten <= 4 && ( hundred < 12 || hundred > 14 ) ? PLURALS_FEW : PLURALS_OTHER;

	}

	if ( rule == PLURALS_SLOVENIAN ) {

		if ( hundred == 1 )
			return PLURALS_ONE;

		if ( hundred == 2 )
			return PLURALS_TWO;

		return hundred == 3 || hundred == 4 ? PLURALS_FEW : PLURALS_OTHER;

	}

	if ( rule == PLURALS_LITHUANIAN ) {

		if ( ten == 0 || ( hundred >= 11 && hundred <= 19 ) )
			return PLURALS_OTHER;

		return ten == 1 ? PLURALS_ONE : PLURALS_FEW;

	}

	if ( rule == PLURALS_LATVIAN ) {

		if ( ten == 0 || ( hundred >= 11 && hundred <= 19 ) )
			return PLURALS_ZERO;

		return ten == 1 ? PLURALS_ONE : PLURALS_OTHER;

	}

	if ( rule == PLURALS_ROMANIAN ) {

		if ( n == 1 )
			return PLURALS_ONE;

		return n == 0 || ( hundred >= 1 && hundred <= 19 ) ? PLURALS_FEW : PLURALS_OTHER;

	}

	if ( rule == PLURALS_HEBREW && n == 2 )
		return PLURALS_TWO;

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