#include "stock/characters/wrapping/wrapping.h"
#include "stock/characters/kinds/kinds.h"

#define WRAPPING_QUOTE_OPENS 1
#define WRAPPING_QUOTE_CLOSES 2
#define WRAPPING_DOTTED_CIRCLE 0x25CCu
#define WRAPPING_HYPHEN 0x2010u

stock::wrap_kind stock::wrap_spot::kind ( int32_t place ) const {

	return place >= 0 && place < units.count ( ) ? units [ place ].kind : wrap_kind::COUNT;

}

bool stock::wrap_spot::wide ( int32_t place ) const {

	return place >= 0 && place < units.count ( ) && units [ place ].wide;

}

stock::wrap_kind stock::wrapping_kind ( uint32_t code ) {

	wrap_kind kind = static_cast < wrap_kind > ( character_of ( code ).breaks );

	switch ( kind ) {

		case wrap_kind::UNKNOWN:
		case wrap_kind::SURROGATE:
		case wrap_kind::AMBIGUOUS: return wrap_kind::LETTER;
		case wrap_kind::SMALL_KANA: return wrap_kind::NO_START;
		case wrap_kind::SOUTH_EAST: return character_is_mark ( code ) ? wrap_kind::COMBINING : wrap_kind::LETTER;
		default: return kind;

	}

}

void stock::wrapping_units ( const uint32_t* codes, int32_t count, list < wrap_unit >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		wrap_unit made;
		character_kind kind = character_kind_of ( codes [ i ] );

		made.kind = wrapping_kind ( codes [ i ] );

		bool follows = made.kind == wrap_kind::COMBINING || made.kind == wrap_kind::JOINER;

		if ( follows && !out.empty ( ) && ( out.back ( ).kind < wrap_kind::MUST || out.back ( ).kind > wrap_kind::ZERO_SPACE ) ) {

			out.back ( ).joined = made.kind == wrap_kind::JOINER;

			continue;

		}

		made.code = codes [ i ];
		made.first = i;
		made.joined = made.kind == wrap_kind::JOINER;
		made.wide = ( character_of ( codes [ i ] ).flags & CHARACTERS_WIDE ) != 0;

		if ( follows )
			made.kind = wrap_kind::LETTER;

		if ( kind == character_kind::OPENING_QUOTE )
			made.quote = WRAPPING_QUOTE_OPENS;
		else if ( kind == character_kind::CLOSING_QUOTE )
			made.quote = WRAPPING_QUOTE_CLOSES;

		out.push ( made );

	}

}

bool stock::wrapping_holds_quote ( const wrap_spot& spot ) {

	int32_t at = spot.at;
	wrap_kind last = spot.kind ( at - 1 );
	wrap_kind next = spot.kind ( at );

	if ( next == wrap_kind::QUOTE ) {

		if ( spot.units [ at ].quote != WRAPPING_QUOTE_OPENS || !spot.wide ( at - 1 ) || !spot.wide ( at + 1 ) )
			return true;

	}

	if ( last == wrap_kind::QUOTE ) {

		if ( spot.units [ at - 1 ].quote != WRAPPING_QUOTE_CLOSES || !spot.wide ( at ) || !spot.wide ( at - 2 ) )
			return true;

	}

	return false;

}

bool stock::wrapping_holds_number ( const wrap_spot& spot ) {

	int32_t at = spot.at;
	wrap_kind last = spot.kind ( at - 1 );
	wrap_kind next = spot.kind ( at );
	bool money = last == wrap_kind::PREFIX || last == wrap_kind::POSTFIX;

	if ( money && next == wrap_kind::OPENING && ( spot.kind ( at + 1 ) == wrap_kind::NUMBER || ( spot.kind ( at + 1 ) == wrap_kind::INFIX && spot.kind ( at + 2 ) == wrap_kind::NUMBER ) ) )
		return true;

	if ( next == wrap_kind::NUMBER && ( money || last == wrap_kind::HYPHEN || last == wrap_kind::INFIX ) )
		return true;

	if ( next != wrap_kind::NUMBER && next != wrap_kind::PREFIX && next != wrap_kind::POSTFIX )
		return false;

	int32_t from = at - 1;

	if ( next != wrap_kind::NUMBER && ( last == wrap_kind::CLOSING || last == wrap_kind::CLOSING_ROUND ) )
		from--;

	while ( spot.kind ( from ) == wrap_kind::SLASH || spot.kind ( from ) == wrap_kind::INFIX )
		from--;

	return spot.kind ( from ) == wrap_kind::NUMBER;

}

bool stock::wrapping_holds_letters ( const wrap_spot& spot ) {

	int32_t at = spot.at;
	wrap_kind last = spot.kind ( at - 1 );
	wrap_kind next = spot.kind ( at );
	bool last_letter = last == wrap_kind::LETTER || last == wrap_kind::HEBREW;
	bool next_letter = next == wrap_kind::LETTER || next == wrap_kind::HEBREW;
	bool last_picture = last == wrap_kind::IDEOGRAPH || last == wrap_kind::PICTURE_BASE || last == wrap_kind::PICTURE_MODIFIER;
	bool next_picture = next == wrap_kind::IDEOGRAPH || next == wrap_kind::PICTURE_BASE || next == wrap_kind::PICTURE_MODIFIER;
	bool last_syllable = last >= wrap_kind::SYLLABLE_OPEN && last <= wrap_kind::TAIL;
	bool next_syllable = next >= wrap_kind::SYLLABLE_OPEN && next <= wrap_kind::TAIL;
	bool last_money = last == wrap_kind::PREFIX || last == wrap_kind::POSTFIX;
	bool next_money = next == wrap_kind::PREFIX || next == wrap_kind::POSTFIX;

	if ( ( last_letter && ( next_letter || next == wrap_kind::NUMBER || next_money ) ) || ( next_letter && ( last == wrap_kind::NUMBER || last_money || last == wrap_kind::INFIX ) ) )
		return true;

	if ( ( last == wrap_kind::PREFIX && ( next_picture || next_syllable ) ) || ( next == wrap_kind::POSTFIX && ( last_picture || last_syllable ) ) )
		return true;

	if ( last == wrap_kind::LEAD && next_syllable && next != wrap_kind::TAIL )
		return true;

	if ( ( last == wrap_kind::VOWEL || last == wrap_kind::SYLLABLE_OPEN ) && ( next == wrap_kind::VOWEL || next == wrap_kind::TAIL ) )
		return true;

	if ( ( last == wrap_kind::TAIL || last == wrap_kind::SYLLABLE_CLOSED ) && next == wrap_kind::TAIL )
		return true;

	bool last_base = last == wrap_kind::AKSARA || last == wrap_kind::AKSARA_START || spot.units [ at - 1 ].code == WRAPPING_DOTTED_CIRCLE;
	bool next_circle = spot.units [ at ].code == WRAPPING_DOTTED_CIRCLE;
	bool next_base = next == wrap_kind::AKSARA || next == wrap_kind::AKSARA_START || next_circle;

	if ( last == wrap_kind::AKSARA_PREFIX && next_base )
		return true;

	if ( last_base && ( next == wrap_kind::VIRAMA_FINAL || next == wrap_kind::VIRAMA || ( next_base && spot.kind ( at + 1 ) == wrap_kind::VIRAMA_FINAL ) ) )
		return true;

	if ( last == wrap_kind::VIRAMA && at >= 2 && ( next == wrap_kind::AKSARA || next_circle ) ) {

		wrap_kind before = spot.kind ( at - 2 );

		if ( before == wrap_kind::AKSARA || before == wrap_kind::AKSARA_START || spot.units [ at - 2 ].code == WRAPPING_DOTTED_CIRCLE )
			return true;

	}

	if ( ( last_letter || last == wrap_kind::NUMBER ) && next == wrap_kind::OPENING && !spot.wide ( at ) )
		return true;

	if ( last == wrap_kind::CLOSING_ROUND && !spot.wide ( at - 1 ) && ( next_letter || next == wrap_kind::NUMBER ) )
		return true;

	if ( last == wrap_kind::FLAG && next == wrap_kind::FLAG && spot.flags % 2 == 1 )
		return true;

	uint32_t code = spot.units [ at - 1 ].code;
	bool coming = ( character_of ( code ).flags & CHARACTERS_PICTURE ) != 0 && character_kind_of ( code ) == character_kind::UNASSIGNED;

	return next == wrap_kind::PICTURE_MODIFIER && ( last == wrap_kind::PICTURE_BASE || coming );

}

stock::wrap_place stock::wrapping_between ( const wrap_spot& spot ) {

	int32_t at = spot.at;
	wrap_kind last = spot.kind ( at - 1 );
	wrap_kind next = spot.kind ( at );
	wrap_kind after = spot.kind ( at + 1 );
	wrap_kind solid = spot.kind ( spot.solid );
	wrap_kind before = spot.kind ( spot.solid - 1 );

	if ( last == wrap_kind::RETURN && next == wrap_kind::NEW_LINE )
		return wrap_place::NEVER;

	if ( last >= wrap_kind::MUST && last <= wrap_kind::NEXT_LINE )
		return wrap_place::MUST;

	if ( next >= wrap_kind::MUST && next <= wrap_kind::ZERO_SPACE )
		return wrap_place::NEVER;

	if ( solid == wrap_kind::ZERO_SPACE )
		return wrap_place::MAY;

	if ( spot.units [ at - 1 ].joined || next == wrap_kind::WORD_JOINER || last == wrap_kind::WORD_JOINER || last == wrap_kind::GLUE )
		return wrap_place::NEVER;

	if ( next == wrap_kind::GLUE && last != wrap_kind::SPACE && last != wrap_kind::AFTER && last != wrap_kind::HYPHEN )
		return wrap_place::NEVER;

	if ( next == wrap_kind::CLOSING || next == wrap_kind::CLOSING_ROUND || next == wrap_kind::EXCLAMATION || next == wrap_kind::SLASH || solid == wrap_kind::OPENING )
		return wrap_place::NEVER;

	bool opens = before == wrap_kind::COUNT || ( before >= wrap_kind::MUST && before <= wrap_kind::ZERO_SPACE ) || before == wrap_kind::OPENING || before == wrap_kind::QUOTE || before == wrap_kind::GLUE;

	if ( solid == wrap_kind::QUOTE && spot.units [ spot.solid ].quote == WRAPPING_QUOTE_OPENS && opens )
		return wrap_place::NEVER;

	bool closes = after == wrap_kind::COUNT || ( after >= wrap_kind::MUST && after <= wrap_kind::GLUE ) || after == wrap_kind::CLOSING || after == wrap_kind::CLOSING_ROUND || after == wrap_kind::QUOTE || after == wrap_kind::EXCLAMATION || after == wrap_kind::INFIX || after == wrap_kind::SLASH;

	if ( next == wrap_kind::QUOTE && spot.units [ at ].quote == WRAPPING_QUOTE_CLOSES && closes )
		return wrap_place::NEVER;

	if ( next == wrap_kind::INFIX )
		return last == wrap_kind::SPACE && after == wrap_kind::NUMBER ? wrap_place::MAY : wrap_place::NEVER;

	if ( next == wrap_kind::NO_START && ( solid == wrap_kind::CLOSING || solid == wrap_kind::CLOSING_ROUND ) )
		return wrap_place::NEVER;

	if ( next == wrap_kind::BOTH && solid == wrap_kind::BOTH )
		return wrap_place::NEVER;

	if ( last == wrap_kind::SPACE )
		return wrap_place::MAY;

	if ( wrapping_holds_quote ( spot ) )
		return wrap_place::NEVER;

	if ( last == wrap_kind::OBJECT || next == wrap_kind::OBJECT )
		return wrap_place::MAY;

	wrap_kind second = spot.kind ( at - 2 );
	bool dash = last == wrap_kind::HYPHEN || spot.units [ at - 1 ].code == WRAPPING_HYPHEN;
	bool dash_starts = second == wrap_kind::COUNT || ( second >= wrap_kind::MUST && second <= wrap_kind::ZERO_SPACE ) || second == wrap_kind::OBJECT || second == wrap_kind::GLUE;

	if ( dash && dash_starts && next == wrap_kind::LETTER )
		return wrap_place::NEVER;

	if ( next == wrap_kind::AFTER || next == wrap_kind::HYPHEN || next == wrap_kind::NO_START || last == wrap_kind::BEFORE || next == wrap_kind::INSEPARABLE )
		return wrap_place::NEVER;

	if ( second == wrap_kind::HEBREW && next != wrap_kind::HEBREW && ( last == wrap_kind::HYPHEN || ( last == wrap_kind::AFTER && !spot.wide ( at - 1 ) ) ) )
		return wrap_place::NEVER;

	if ( last == wrap_kind::SLASH && next == wrap_kind::HEBREW )
		return wrap_place::NEVER;

	return wrapping_holds_number ( spot ) || wrapping_holds_letters ( spot ) ? wrap_place::NEVER : wrap_place::MAY;

}

void stock::wrapping_find ( const uint32_t* codes, int32_t count, list < wrap_place >& out ) {

	list < wrap_unit > units;

	out.clear ( );
	out.resize ( count );

	for ( int32_t i = 0; i < count; i++ )
		out [ i ] = wrap_place::NEVER;

	wrapping_units ( codes, count, units );

	wrap_spot spot { units };

	for ( int32_t i = 1; i < units.count ( ); i++ ) {

		if ( units [ i - 1 ].kind != wrap_kind::SPACE )
			spot.solid = i - 1;

		spot.at = i;
		spot.flags = units [ i - 1 ].kind == wrap_kind::FLAG ? spot.flags + 1 : 0;
		out [ units [ i ].first ] = wrapping_between ( spot );

	}

}