#include "stock/characters/linking/linking.h"
#include "stock/characters/kinds/kinds.h"
#include "stock/characters/links/links.h"
#include "stock/characters/scripts/scripts.h"

stock::character_link stock::character_link_of ( uint32_t code ) {

	int32_t low = 0;
	int32_t high = LINKS_KNOWN - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const link_span& here = links_known [ middle ];

		if ( code > here.last )
			low = middle + 1;
		else if ( code < here.first )
			high = middle - 1;
		else
			return static_cast < character_link > ( here.link );

	}

	character_kind kind = character_kind_of ( code );
	bool through = kind == character_kind::MARK || kind == character_kind::ENCLOSING_MARK || kind == character_kind::FORMAT;

	return through ? character_link::THROUGH : character_link::NEVER;

}

uint32_t stock::character_script_of ( uint32_t code ) {

	int32_t low = 0;
	int32_t high = SCRIPTS_KNOWN - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const script_span& here = scripts_known [ middle ];

		if ( code > here.last )
			low = middle + 1;
		else if ( code < here.first )
			high = middle - 1;
		else
			return here.script;

	}

	return 0;

}

bool stock::linking_goes_on ( character_link link ) {

	return link == character_link::BOTH || link == character_link::CAUSES || link == character_link::AFTER;

}

bool stock::linking_goes_back ( character_link link ) {

	return link == character_link::BOTH || link == character_link::CAUSES || link == character_link::BEFORE;

}

void stock::linking_forms ( const uint32_t* codes, int32_t count, list < letter_form >& out ) {

	int32_t before = -1;
	character_link last = character_link::NEVER;
	bool held = false;

	out.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		character_link link = character_link_of ( codes [ i ] );

		out.push ( letter_form::NONE );

		if ( link == character_link::THROUGH )
			continue;

		bool joined = before >= 0 && linking_goes_on ( last ) && linking_goes_back ( link );

		if ( joined && out [ before ] != letter_form::NONE )
			out [ before ] = held ? letter_form::MIDDLE : letter_form::FIRST;

		if ( link == character_link::BOTH || link == character_link::BEFORE || link == character_link::AFTER )
			out [ i ] = joined ? letter_form::LAST : letter_form::ALONE;

		before = i;
		last = link;
		held = joined;

	}

}