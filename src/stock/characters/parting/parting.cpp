#include "stock/characters/parting/parting.h"
#include "stock/characters/syllables/syllables.h"

int32_t stock::syllable_span_of ( uint32_t code ) {

	int32_t low = 0;
	int32_t high = SYLLABLES_KNOWN - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const syllable_span& here = syllables_known [ middle ];

		if ( code > here.last )
			low = middle + 1;
		else if ( code < here.first )
			high = middle - 1;
		else
			return middle;

	}

	return -1;

}

stock::syllable_part stock::syllable_part_of ( uint32_t code ) {

	int32_t at = syllable_span_of ( code );

	return at < 0 ? syllable_part::NONE : static_cast < syllable_part > ( syllables_known [ at ].part );

}

stock::syllable_side stock::syllable_side_of ( uint32_t code ) {

	int32_t at = syllable_span_of ( code );

	return at < 0 ? syllable_side::NONE : static_cast < syllable_side > ( syllables_known [ at ].side );

}