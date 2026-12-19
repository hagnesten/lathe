#include "net/transport/fragments/fragments.h"

int32_t net::fragments_count ( int32_t size ) {

	if ( size <= FRAGMENTS_PART_BYTES )
		return 1;

	return ( size + FRAGMENTS_PART_BYTES - 1 ) / FRAGMENTS_PART_BYTES;

}

bool net::fragments_fit ( int32_t size, int32_t most ) {

	return size >= 0 && size <= most && fragments_count ( size ) <= FRAGMENTS_PARTS_MOST;

}

net::fragment_result net::fragments_add ( fragment_assembly& into, uint16_t part, uint16_t parts, const uint8_t* bytes, int32_t size, int32_t most ) {

	if ( parts < 2 || parts > FRAGMENTS_PARTS_MOST || part >= parts || size <= 0 || size > FRAGMENTS_PART_BYTES ) {

		fragments_reset ( into );

		return fragment_result::BROKEN;

	}

	if ( part == 0 ) {

		fragments_reset ( into );
		into.open = true;
		into.parts = parts;

	} else if ( !into.open || into.parts != parts || into.next != part ) {

		fragments_reset ( into );

		return fragment_result::BROKEN;

	}

	if ( part + 1 < parts && size != FRAGMENTS_PART_BYTES ) {

		fragments_reset ( into );

		return fragment_result::BROKEN;

	}

	if ( into.bytes.count ( ) + size > most ) {

		fragments_reset ( into );

		return fragment_result::BROKEN;

	}

	into.bytes.add ( bytes, size );
	into.next++;

	return into.next == parts ? fragment_result::DONE : fragment_result::HELD;

}

void net::fragments_reset ( fragment_assembly& of ) {

	of.bytes.clear ( );
	of.parts = 0;
	of.next = 0;
	of.open = false;

}