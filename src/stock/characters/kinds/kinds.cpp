#include "stock/characters/kinds/kinds.h"
#include "stock/characters/tables/tables.h"

const stock::character_facts& stock::character_of ( uint32_t code ) {

	uint32_t known = code <= CHARACTERS_LAST ? code : CHARACTERS_LAST;
	int32_t block = characters_firsts [ known >> CHARACTERS_SHIFT ];

	return characters_records [ characters_places [ block * CHARACTERS_BLOCK + static_cast < int32_t > ( known % CHARACTERS_BLOCK ) ] ];

}

stock::character_kind stock::character_kind_of ( uint32_t code ) {

	return static_cast < character_kind > ( character_of ( code ).kind );

}

bool stock::character_is_letter ( uint32_t code ) {

	character_kind kind = character_kind_of ( code );

	return kind >= character_kind::UPPER_LETTER && kind <= character_kind::OTHER_LETTER;

}

bool stock::character_is_digit ( uint32_t code ) {

	return character_kind_of ( code ) == character_kind::DIGIT;

}

bool stock::character_is_space ( uint32_t code ) {

	character_kind kind = character_kind_of ( code );

	return ( code >= 9 && code <= 13 ) || code == 0x85 || ( kind >= character_kind::SPACE && kind <= character_kind::PARAGRAPH_SEPARATOR );

}

bool stock::character_is_mark ( uint32_t code ) {

	character_kind kind = character_kind_of ( code );

	return kind >= character_kind::MARK && kind <= character_kind::ENCLOSING_MARK;

}