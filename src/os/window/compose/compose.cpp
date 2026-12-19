#include "os/window/compose/compose.h"
#include "os/window/keysyms/keysyms.h"

constinit const uint32_t os::compose_dead [ COMPOSE_DEAD_SIZE ] = {
	0xFE50u, 'A', 0xC0u, 0xFE50u, 'E', 0xC8u, 0xFE50u, 'I', 0xCCu, 0xFE50u, 'O', 0xD2u, 0xFE50u, 'U', 0xD9u, 0xFE50u, 'a', 0xE0u, 0xFE50u, 'e', 0xE8u, 0xFE50u, 'i', 0xECu,
	0xFE50u, 'o', 0xF2u, 0xFE50u, 'u', 0xF9u, 0xFE50u, 'N', 0x1F8u, 0xFE50u, 'n', 0x1F9u, 0xFE50u, 'W', 0x1E80u, 0xFE50u, 'w', 0x1E81u, 0xFE50u, 'Y', 0x1EF2u, 0xFE50u, 'y', 0x1EF3u,
	0xFE51u, 'A', 0xC1u, 0xFE51u, 'E', 0xC9u, 0xFE51u, 'I', 0xCDu, 0xFE51u, 'O', 0xD3u, 0xFE51u, 'U', 0xDAu, 0xFE51u, 'Y', 0xDDu, 0xFE51u, 'a', 0xE1u, 0xFE51u, 'e', 0xE9u,
	0xFE51u, 'i', 0xEDu, 0xFE51u, 'o', 0xF3u, 0xFE51u, 'u', 0xFAu, 0xFE51u, 'y', 0xFDu, 0xFE51u, 'C', 0x106u, 0xFE51u, 'c', 0x107u, 0xFE51u, 'L', 0x139u, 0xFE51u, 'l', 0x13Au,
	0xFE51u, 'N', 0x143u, 0xFE51u, 'n', 0x144u, 0xFE51u, 'R', 0x154u, 0xFE51u, 'r', 0x155u, 0xFE51u, 'S', 0x15Au, 0xFE51u, 's', 0x15Bu, 0xFE51u, 'Z', 0x179u, 0xFE51u, 'z', 0x17Au,
	0xFE51u, 'G', 0x1F4u, 0xFE51u, 'g', 0x1F5u, 0xFE51u, 'W', 0x1E82u, 0xFE51u, 'w', 0x1E83u,
	0xFE52u, 'A', 0xC2u, 0xFE52u, 'E', 0xCAu, 0xFE52u, 'I', 0xCEu, 0xFE52u, 'O', 0xD4u, 0xFE52u, 'U', 0xDBu, 0xFE52u, 'a', 0xE2u, 0xFE52u, 'e', 0xEAu, 0xFE52u, 'i', 0xEEu,
	0xFE52u, 'o', 0xF4u, 0xFE52u, 'u', 0xFBu, 0xFE52u, 'C', 0x108u, 0xFE52u, 'c', 0x109u, 0xFE52u, 'G', 0x11Cu, 0xFE52u, 'g', 0x11Du, 0xFE52u, 'H', 0x124u, 0xFE52u, 'h', 0x125u,
	0xFE52u, 'J', 0x134u, 0xFE52u, 'j', 0x135u, 0xFE52u, 'S', 0x15Cu, 0xFE52u, 's', 0x15Du, 0xFE52u, 'W', 0x174u, 0xFE52u, 'w', 0x175u, 0xFE52u, 'Y', 0x176u, 0xFE52u, 'y', 0x177u,
	0xFE53u, 'A', 0xC3u, 0xFE53u, 'N', 0xD1u, 0xFE53u, 'O', 0xD5u, 0xFE53u, 'a', 0xE3u, 0xFE53u, 'n', 0xF1u, 0xFE53u, 'o', 0xF5u, 0xFE53u, 'I', 0x128u, 0xFE53u, 'i', 0x129u,
	0xFE53u, 'U', 0x168u, 0xFE53u, 'u', 0x169u,
	0xFE54u, 'A', 0x100u, 0xFE54u, 'a', 0x101u, 0xFE54u, 'E', 0x112u, 0xFE54u, 'e', 0x113u, 0xFE54u, 'I', 0x12Au, 0xFE54u, 'i', 0x12Bu, 0xFE54u, 'O', 0x14Cu, 0xFE54u, 'o', 0x14Du,
	0xFE54u, 'U', 0x16Au, 0xFE54u, 'u', 0x16Bu,
	0xFE55u, 'A', 0x102u, 0xFE55u, 'a', 0x103u, 0xFE55u, 'E', 0x114u, 0xFE55u, 'e', 0x115u, 0xFE55u, 'G', 0x11Eu, 0xFE55u, 'g', 0x11Fu, 0xFE55u, 'I', 0x12Cu, 0xFE55u, 'i', 0x12Du,
	0xFE55u, 'O', 0x14Eu, 0xFE55u, 'o', 0x14Fu, 0xFE55u, 'U', 0x16Cu, 0xFE55u, 'u', 0x16Du,
	0xFE56u, 'C', 0x10Au, 0xFE56u, 'c', 0x10Bu, 0xFE56u, 'E', 0x116u, 0xFE56u, 'e', 0x117u, 0xFE56u, 'G', 0x120u, 0xFE56u, 'g', 0x121u, 0xFE56u, 'I', 0x130u, 0xFE56u, 'Z', 0x17Bu,
	0xFE56u, 'z', 0x17Cu,
	0xFE57u, 'A', 0xC4u, 0xFE57u, 'E', 0xCBu, 0xFE57u, 'I', 0xCFu, 0xFE57u, 'O', 0xD6u, 0xFE57u, 'U', 0xDCu, 0xFE57u, 'a', 0xE4u, 0xFE57u, 'e', 0xEBu, 0xFE57u, 'i', 0xEFu,
	0xFE57u, 'o', 0xF6u, 0xFE57u, 'u', 0xFCu, 0xFE57u, 'y', 0xFFu, 0xFE57u, 'Y', 0x178u,
	0xFE58u, 'A', 0xC5u, 0xFE58u, 'a', 0xE5u, 0xFE58u, 'U', 0x16Eu, 0xFE58u, 'u', 0x16Fu,
	0xFE59u, 'O', 0x150u, 0xFE59u, 'o', 0x151u, 0xFE59u, 'U', 0x170u, 0xFE59u, 'u', 0x171u,
	0xFE5Au, 'C', 0x10Cu, 0xFE5Au, 'c', 0x10Du, 0xFE5Au, 'D', 0x10Eu, 0xFE5Au, 'd', 0x10Fu, 0xFE5Au, 'E', 0x11Au, 0xFE5Au, 'e', 0x11Bu, 0xFE5Au, 'N', 0x147u, 0xFE5Au, 'n', 0x148u,
	0xFE5Au, 'R', 0x158u, 0xFE5Au, 'r', 0x159u, 0xFE5Au, 'S', 0x160u, 0xFE5Au, 's', 0x161u, 0xFE5Au, 'T', 0x164u, 0xFE5Au, 't', 0x165u, 0xFE5Au, 'Z', 0x17Du, 0xFE5Au, 'z', 0x17Eu,
	0xFE5Bu, 'C', 0xC7u, 0xFE5Bu, 'c', 0xE7u, 0xFE5Bu, 'G', 0x122u, 0xFE5Bu, 'g', 0x123u, 0xFE5Bu, 'K', 0x136u, 0xFE5Bu, 'k', 0x137u, 0xFE5Bu, 'L', 0x13Bu, 0xFE5Bu, 'l', 0x13Cu,
	0xFE5Bu, 'N', 0x145u, 0xFE5Bu, 'n', 0x146u, 0xFE5Bu, 'R', 0x156u, 0xFE5Bu, 'r', 0x157u, 0xFE5Bu, 'S', 0x15Eu, 0xFE5Bu, 's', 0x15Fu, 0xFE5Bu, 'T', 0x162u, 0xFE5Bu, 't', 0x163u,
	0xFE5Cu, 'A', 0x104u, 0xFE5Cu, 'a', 0x105u, 0xFE5Cu, 'E', 0x118u, 0xFE5Cu, 'e', 0x119u, 0xFE5Cu, 'I', 0x12Eu, 0xFE5Cu, 'i', 0x12Fu, 0xFE5Cu, 'U', 0x172u, 0xFE5Cu, 'u', 0x173u
};

constinit const uint32_t os::compose_spacing [ COMPOSE_SPACINGS ] = { '`', '\'', '^', '~', 0xAFu, 0x2D8u, 0x2D9u, '"', 0xB0u, 0x2DDu, 0x2C7u, 0xB8u, 0x2DBu };

constinit const uint32_t os::compose_marks [ COMPOSE_MARKS_SIZE ] = {
	'\'', 0xFE51u, '`', 0xFE50u, '^', 0xFE52u, '~', 0xFE53u, '"', 0xFE57u, ',', 0xFE5Bu, '_', 0xFE54u, '.', 0xFE56u, 'o', 0xFE58u, '<', 0xFE5Au, '=', 0xFE59u, ';', 0xFE5Cu
};

constinit const uint32_t os::compose_special [ COMPOSE_SPECIAL_SIZE ] = {
	's', 's', 0, 0xDFu, 'a', 'e', 0, 0xE6u, 'A', 'E', 0, 0xC6u, 'o', 'e', 0, 0x153u, 'O', 'E', 0, 0x152u, 'o', '/', 0, 0xF8u,
	'/', 'o', 0, 0xF8u, 'O', '/', 0, 0xD8u, '/', 'O', 0, 0xD8u, 'e', '=', 0, 0x20ACu, '=', 'e', 0, 0x20ACu, 'C', '=', 0, 0x20ACu,
	'=', 'C', 0, 0x20ACu, 'l', '-', 0, 0xA3u, '-', 'l', 0, 0xA3u, 'L', '-', 0, 0xA3u, '-', 'L', 0, 0xA3u, 'y', '=', 0, 0xA5u,
	'=', 'y', 0, 0xA5u, 'Y', '=', 0, 0xA5u, 'c', 'o', 0, 0xA9u, 'o', 'c', 0, 0xA9u, 'C', 'O', 0, 0xA9u, 'r', 'o', 0, 0xAEu,
	'o', 'r', 0, 0xAEu, 't', 'm', 0, 0x2122u, 'T', 'M', 0, 0x2122u, '<', '<', 0, 0xABu, '>', '>', 0, 0xBBu, '!', '!', 0, 0xA1u,
	'?', '?', 0, 0xBFu, '.', '.', 0, 0x2026u, '+', '-', 0, 0xB1u, '-', '+', 0, 0xB1u, 'x', 'x', 0, 0xD7u, ':', '-', 0, 0xF7u,
	'-', ':', 0, 0xF7u, 'o', 'o', 0, 0xB0u, '1', '2', 0, 0xBDu, '1', '4', 0, 0xBCu, '3', '4', 0, 0xBEu, '^', '1', 0, 0xB9u,
	'^', '2', 0, 0xB2u, '^', '3', 0, 0xB3u, 'm', 'u', 0, 0xB5u, 'p', '!', 0, 0xB6u, 'P', '!', 0, 0xB6u, 's', 'o', 0, 0xA7u,
	'o', 's', 0, 0xA7u, '<', '=', 0, 0x2264u, '>', '=', 0, 0x2265u, '=', '/', 0, 0x2260u, '/', '=', 0, 0x2260u, '-', '>', 0, 0x2192u,
	'<', '-', 0, 0x2190u, 'c', '/', 0, 0xA2u, '/', 'c', 0, 0xA2u, 'c', '|', 0, 0xA2u, 't', 'h', 0, 0xFEu, 'T', 'H', 0, 0xDEu,
	'd', '-', 0, 0x111u, 'D', '-', 0, 0x110u, 'a', 'a', 0, 0xE5u, 'A', 'A', 0, 0xC5u, '-', '-', '-', 0x2014u, '-', '-', '.', 0x2013u
};

int32_t os::compose_feed ( compose_state& state, uint32_t keysym, uint32_t* out ) {

	if ( state.count == 0 ) {

		if ( keysym != COMPOSE_MULTI && !compose_dead_key ( keysym ) )
			return COMPOSE_PASS;

		state.held [ 0 ] = keysym;
		state.count = 1;

		return 0;

	}

	if ( compose_modifier ( keysym ) )
		return 0;

	uint32_t first = state.held [ 0 ];

	if ( compose_dead_key ( first ) ) {

		uint32_t spacing = compose_spacing_of ( first );
		uint32_t made = compose_accent ( first, keysym );
		uint32_t letter = keysym_letter ( keysym );
		int32_t count = 0;

		compose_reset ( state );

		if ( keysym == first || keysym == ' ' ) {

			if ( spacing != 0 )
				out [ count++ ] = spacing;

			return count;

		}

		if ( made != 0 ) {

			out [ 0 ] = made;

			return 1;

		}

		if ( compose_dead_key ( keysym ) ) {

			state.held [ 0 ] = keysym;
			state.count = 1;

			if ( spacing != 0 )
				out [ count++ ] = spacing;

			return count;

		}

		if ( letter == 0 )
			return 0;

		if ( spacing != 0 )
			out [ count++ ] = spacing;

		out [ count++ ] = letter;

		return count;

	}

	if ( state.count >= COMPOSE_HELD ) {

		compose_reset ( state );

		return 0;

	}

	uint32_t made = 0;

	state.held [ state.count++ ] = keysym;

	int32_t found = compose_multi ( state.held + 1, state.count - 1, made );

	if ( found == 0 )
		return 0;

	compose_reset ( state );

	if ( found < 0 )
		return 0;

	out [ 0 ] = made;

	return 1;

}

void os::compose_reset ( compose_state& state ) {

	state = compose_state ( );

}

bool os::compose_dead_key ( uint32_t keysym ) {

	return keysym >= COMPOSE_DEAD_FIRST && keysym <= COMPOSE_DEAD_LAST;

}

bool os::compose_modifier ( uint32_t keysym ) {

	return ( keysym >= 0xFFE1u && keysym <= 0xFFEEu ) || ( keysym >= 0xFE01u && keysym <= 0xFE0Fu ) || keysym == 0xFF7Eu || keysym == 0xFF7Fu;

}

uint32_t os::compose_spacing_of ( uint32_t dead ) {

	uint32_t at = dead - COMPOSE_DEAD_FIRST;

	return dead >= COMPOSE_DEAD_FIRST && at < COMPOSE_SPACINGS ? compose_spacing [ at ] : 0u;

}

uint32_t os::compose_accent ( uint32_t dead, uint32_t base ) {

	for ( int32_t i = 0; i + 2 < COMPOSE_DEAD_SIZE; i += 3 )
		if ( compose_dead [ i ] == dead && compose_dead [ i + 1 ] == base )
			return compose_dead [ i + 2 ];

	return 0;

}

uint32_t os::compose_mark ( uint32_t letter ) {

	for ( int32_t i = 0; i + 1 < COMPOSE_MARKS_SIZE; i += 2 )
		if ( compose_marks [ i ] == letter )
			return compose_marks [ i + 1 ];

	return 0;

}

int32_t os::compose_multi ( const uint32_t* keys, int32_t count, uint32_t& made ) {

	made = 0;

	if ( count == 1 )
		return keysym_letter ( keys [ 0 ] ) != 0 ? 0 : -1;

	bool longer = false;

	for ( int32_t i = 0; i + 3 < COMPOSE_SPECIAL_SIZE; i += 4 ) {

		const uint32_t* entry = compose_special + i;

		if ( entry [ 0 ] != keys [ 0 ] || entry [ 1 ] != keys [ 1 ] )
			continue;

		if ( count == 2 && entry [ 2 ] == 0 ) {

			made = entry [ 3 ];

			return 1;

		}

		if ( count == 2 && entry [ 2 ] != 0 )
			longer = true;

		if ( count == 3 && entry [ 2 ] == keys [ 2 ] ) {

			made = entry [ 3 ];

			return 1;

		}

	}

	if ( count != 2 )
		return -1;

	uint32_t mark = compose_mark ( keys [ 0 ] );

	made = mark != 0 ? compose_accent ( mark, keys [ 1 ] ) : 0u;

	if ( made == 0 ) {

		mark = compose_mark ( keys [ 1 ] );
		made = mark != 0 ? compose_accent ( mark, keys [ 0 ] ) : 0u;

	}

	if ( made != 0 )
		return 1;

	return longer ? 0 : -1;

}