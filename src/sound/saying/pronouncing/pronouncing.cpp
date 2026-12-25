#include "sound/saying/pronouncing/pronouncing.h"
#include "sound/saying/spellings/spellings.h"
#include "stock/essentials/basics/basics.h"

bool sound::pronouncing_vowel ( char letter ) {

	return letter == 'a' || letter == 'e' || letter == 'i' || letter == 'o' || letter == 'u' || letter == 'y';

}

bool sound::pronouncing_after ( const stock::text& word, int32_t at, const char* wanted ) {

	for ( ; *wanted; wanted++ ) {

		char letter = at < word.size ( ) ? word [ at ] : '\0';

		if ( *wanted == '_' && letter )
			return false;

		if ( *wanted == 'V' && !pronouncing_vowel ( letter ) )
			return false;

		if ( *wanted == 'C' && ( !letter || pronouncing_vowel ( letter ) ) )
			return false;

		if ( *wanted == 'E' && letter != 'e' && letter != 'i' && letter != 'y' )
			return false;

		if ( *wanted >= 'a' && letter != *wanted )
			return false;

		at++;

	}

	return true;

}

bool sound::pronouncing_before ( const stock::text& word, int32_t at, const char* wanted ) {

	int32_t count = 0;

	while ( wanted [ count ] )
		count++;

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		at--;

		char letter = at >= 0 ? word [ at ] : '\0';

		if ( wanted [ i ] == '_' && letter )
			return false;

		if ( wanted [ i ] == 'V' && !pronouncing_vowel ( letter ) )
			return false;

		if ( wanted [ i ] == 'C' && ( !letter || pronouncing_vowel ( letter ) ) )
			return false;

		if ( wanted [ i ] >= 'a' && letter != wanted [ i ] )
			return false;

	}

	return true;

}

bool sound::pronouncing_read ( const char* names, stock::list < phone >& out ) {

	while ( *names ) {

		int32_t count = 0;
		phone found = phone::REST;

		while ( names [ count ] && names [ count ] != ' ' )
			count++;

		if ( !phone_find ( names, count, found ) )
			return false;

		out.push ( found );
		names += count;

		if ( *names == ' ' )
			names++;

	}

	return true;

}

bool sound::pronouncing_known ( const stock::text& word, stock::list < phone >& out ) {

	for ( const spoken_word& one : spoken_words ) {

		if ( word == one.word )
			return pronouncing_read ( one.phones, out );

	}

	return false;

}

void sound::pronouncing_word ( const stock::text& word, stock::list < phone >& out ) {

	if ( pronouncing_known ( word, out ) )
		return;

	int32_t at = 0;

	while ( at < word.size ( ) ) {

		int32_t taken = 0;

		for ( const spelling_rule& rule : spelling_rules ) {

			if ( rule.letters [ 0 ] != word [ at ] || !pronouncing_after ( word, at, rule.letters ) )
				continue;

			int32_t count = 0;

			while ( rule.letters [ count ] )
				count++;

			if ( !pronouncing_after ( word, at + count, rule.after ) || !pronouncing_before ( word, at, rule.before ) )
				continue;

			pronouncing_read ( rule.phones, out );
			taken = count;

			break;

		}

		at += taken > 0 ? taken : 1;

	}

}