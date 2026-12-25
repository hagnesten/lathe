#include "stock/characters/composing/composing.h"
#include "stock/characters/kinds/kinds.h"
#include "stock/characters/pairs/pairs.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

#define COMPOSING_LEAD 0x1100u
#define COMPOSING_VOWEL 0x1161u
#define COMPOSING_TAIL 0x11A7u
#define COMPOSING_SYLLABLE 0xAC00u
#define COMPOSING_LEADS 19u
#define COMPOSING_VOWELS 21u
#define COMPOSING_TAILS 28u
#define COMPOSING_SYLLABLES ( COMPOSING_LEADS * COMPOSING_VOWELS * COMPOSING_TAILS )

void stock::composing_split ( uint32_t code, list < uint32_t >& out ) {

	if ( code >= COMPOSING_SYLLABLE && code < COMPOSING_SYLLABLE + COMPOSING_SYLLABLES ) {

		uint32_t index = code - COMPOSING_SYLLABLE;
		uint32_t tail = index % COMPOSING_TAILS;

		out.push ( COMPOSING_LEAD + index / ( COMPOSING_VOWELS * COMPOSING_TAILS ) );
		out.push ( COMPOSING_VOWEL + index / COMPOSING_TAILS % COMPOSING_VOWELS );

		if ( tail > 0 )
			out.push ( COMPOSING_TAIL + tail );

		return;

	}

	int32_t low = 0;
	int32_t high = PAIRS_APART - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const letter_pair& one = pairs_apart [ middle ];

		if ( one.whole == code ) {

			composing_split ( one.first, out );

			if ( one.second )
				composing_split ( one.second, out );

			return;

		}

		if ( one.whole < code )
			low = middle + 1;
		else
			high = middle - 1;

	}

	out.push ( code );

}

uint32_t stock::composing_join ( uint32_t first, uint32_t second ) {

	if ( first >= COMPOSING_LEAD && first < COMPOSING_LEAD + COMPOSING_LEADS && second >= COMPOSING_VOWEL && second < COMPOSING_VOWEL + COMPOSING_VOWELS )
		return COMPOSING_SYLLABLE + ( ( first - COMPOSING_LEAD ) * COMPOSING_VOWELS + second - COMPOSING_VOWEL ) * COMPOSING_TAILS;

	bool open = first >= COMPOSING_SYLLABLE && first < COMPOSING_SYLLABLE + COMPOSING_SYLLABLES && ( first - COMPOSING_SYLLABLE ) % COMPOSING_TAILS == 0;

	if ( open && second > COMPOSING_TAIL && second < COMPOSING_TAIL + COMPOSING_TAILS )
		return first + second - COMPOSING_TAIL;

	int32_t low = 0;
	int32_t high = PAIRS_JOINED - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const letter_pair& one = pairs_apart [ pairs_joined [ middle ] ];

		if ( one.first == first && one.second == second )
			return one.whole;

		if ( one.first < first || ( one.first == first && one.second < second ) )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return 0;

}

void stock::composing_apart ( const uint32_t* codes, int32_t count, list < uint32_t >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		composing_split ( codes [ i ], out );

	for ( int32_t i = 1; i < out.count ( ); i++ ) {

		uint32_t code = out [ i ];
		uint8_t stacking = character_of ( code ).stacking;
		int32_t at = i;

		if ( stacking == 0 )
			continue;

		while ( at > 0 && character_of ( out [ at - 1 ] ).stacking > stacking ) {

			out [ at ] = out [ at - 1 ];
			at--;

		}

		out [ at ] = code;

	}

}

void stock::composing_together ( const uint32_t* codes, int32_t count, list < uint32_t >& out ) {

	composing_apart ( codes, count, out );

	int32_t kept = 0;
	int32_t base = -1;
	uint8_t last = 0;

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		uint32_t code = out [ i ];
		uint8_t stacking = character_of ( code ).stacking;
		bool reaches = base >= 0 && ( base == kept - 1 || ( last != 0 && last < stacking ) );
		uint32_t joined = reaches ? composing_join ( out [ base ], code ) : 0;

		if ( joined ) {

			out [ base ] = joined;

			continue;

		}

		if ( stacking == 0 )
			base = kept;

		last = stacking;
		out [ kept++ ] = code;

	}

	out.resize ( kept );

}

bool stock::text_is_plain ( const char* letters ) {

	for ( int32_t i = 0; letters && letters [ i ]; i++ )
		if ( static_cast < uint8_t > ( letters [ i ] ) >= 0x80u )
			return false;

	return true;

}

stock::text stock::text_composed ( const text& words ) {

	if ( text_is_plain ( words.get ( ) ) )
		return words;

	list < uint32_t > codes;
	list < uint32_t > made;
	writer out;
	int32_t at = 0;

	while ( at < words.size ( ) ) {

		uint32_t code = 0;
		int32_t used = utf8_read ( words.get ( ) + at, words.size ( ) - at, code );

		at += used > 0 ? used : 1;
		codes.push ( code );

	}

	composing_together ( codes.data ( ), codes.count ( ), made );

	for ( uint32_t code : made ) {

		char letters [ UTF_LONGEST ];
		int32_t size = utf8_write ( code, letters );

		for ( int32_t i = 0; i < size; i++ )
			out.letter ( letters [ i ] );

	}

	return out.take ( );

}