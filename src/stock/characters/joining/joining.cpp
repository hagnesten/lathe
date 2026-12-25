#include "stock/characters/joining/joining.h"
#include "stock/characters/kinds/kinds.h"
#include "stock/strings/utf/utf.h"

bool stock::joining_splits ( const joining_state& state, uint32_t code ) {

	const character_facts& facts = character_of ( code );
	character_join last = state.last;
	character_join next = static_cast < character_join > ( facts.joins );

	if ( !state.started )
		return true;

	if ( last == character_join::RETURN && next == character_join::NEW_LINE )
		return false;

	if ( last >= character_join::RETURN && last <= character_join::CONTROL )
		return true;

	if ( next >= character_join::RETURN && next <= character_join::CONTROL )
		return true;

	if ( last == character_join::LEAD && ( next == character_join::LEAD || next == character_join::VOWEL || next == character_join::LEAD_VOWEL || next == character_join::LEAD_VOWEL_TAIL ) )
		return false;

	if ( ( last == character_join::LEAD_VOWEL || last == character_join::VOWEL ) && ( next == character_join::VOWEL || next == character_join::TAIL ) )
		return false;

	if ( ( last == character_join::LEAD_VOWEL_TAIL || last == character_join::TAIL ) && next == character_join::TAIL )
		return false;

	if ( next == character_join::EXTEND || next == character_join::JOINER || next == character_join::SPACING || last == character_join::PREPEND )
		return false;

	if ( state.consonant && state.linked && ( facts.flags & CHARACTERS_CONSONANT ) )
		return false;

	if ( state.picture_joined && ( facts.flags & CHARACTERS_PICTURE ) )
		return false;

	return !( last == character_join::FLAG && next == character_join::FLAG && state.flags % 2 == 1 );

}

void stock::joining_take ( joining_state& state, uint32_t code ) {

	const character_facts& facts = character_of ( code );
	character_join next = static_cast < character_join > ( facts.joins );

	state.picture_joined = state.picture && next == character_join::JOINER;

	if ( facts.flags & CHARACTERS_PICTURE )
		state.picture = true;
	else if ( next != character_join::EXTEND )
		state.picture = false;

	if ( facts.flags & CHARACTERS_CONSONANT ) {

		state.consonant = true;
		state.linked = false;

	} else if ( state.consonant && ( facts.flags & CHARACTERS_LINKER ) ) {

		state.linked = true;

	} else if ( !( facts.flags & CHARACTERS_EXTENDER ) ) {

		state.consonant = false;
		state.linked = false;

	}

	state.flags = next == character_join::FLAG ? state.flags + 1 : 0;
	state.last = next;
	state.started = true;

}

int32_t stock::joining_next ( const char* letters, int32_t amount, int32_t at ) {

	joining_state state;

	while ( at < amount ) {

		uint32_t code = 0;
		int32_t used = utf8_read ( letters + at, amount - at, code );

		if ( state.started && joining_splits ( state, code ) )
			return at;

		joining_take ( state, code );
		at += used > 0 ? used : 1;

	}

	return amount;

}

int32_t stock::joining_before ( const char* letters, int32_t amount, int32_t at ) {

	int32_t from = at < amount ? at : amount;

	while ( from > 0 && letters [ from - 1 ] != '\n' )
		from--;

	if ( from == at && from > 0 )
		return from > 1 && letters [ from - 2 ] == '\r' ? from - 2 : from - 1;

	int32_t last = from;

	while ( from < at && from < amount ) {

		last = from;
		from = joining_next ( letters, amount, from );

	}

	return last;

}

int32_t stock::joining_count ( const char* letters, int32_t amount ) {

	int32_t count = 0;

	for ( int32_t at = 0; at < amount; at = joining_next ( letters, amount, at ) )
		count++;

	return count;

}