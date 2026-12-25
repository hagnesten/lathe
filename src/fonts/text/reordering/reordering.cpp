#include "fonts/text/reordering/reordering.h"
#include "stock/characters/composing/composing.h"
#include "stock/characters/kinds/kinds.h"
#include "stock/math/scalar/scalar.h"

bool fonts::reordering_carries ( stock::syllable_part part ) {

	return part == stock::syllable_part::CONSONANT || part == stock::syllable_part::HOLDER || part == stock::syllable_part::VOWEL;

}

bool fonts::reordering_trails ( stock::syllable_part part ) {

	return part >= stock::syllable_part::VOWEL_SIGN && part <= stock::syllable_part::TONE && part != stock::syllable_part::REPHA;

}

stock::syllable_part fonts::reordering_part ( const shaping_run& run, int32_t at ) {

	return at >= 0 && at < run.glyphs.count ( ) ? stock::syllable_part_of ( run.glyphs [ at ].code ) : stock::syllable_part::NONE;

}

void fonts::reordering_split ( uint32_t code, order_way way, stock::list < uint32_t >& out ) {

	bool whole = code == 0x0931u || code == 0x09DCu || code == 0x09DDu || code == 0x0B94u;
	bool khmer = code == 0x17BEu || code == 0x17BFu || code == 0x17C0u || code == 0x17C4u || code == 0x17C5u;

	if ( khmer )
		out.push ( 0x17C1u );

	if ( way == order_way::THAI && ( code == 0x0E33u || code == 0x0EB3u ) ) {

		out.push ( code == 0x0E33u ? 0x0E4Du : 0x0ECDu );
		out.push ( code - 1u );

		return;

	}

	bool sign = way == order_way::STACKED && stock::syllable_part_of ( code ) == stock::syllable_part::VOWEL_SIGN;

	if ( !whole && ( way == order_way::INDIAN || sign ) )
		stock::composing_split ( code, out );
	else
		out.push ( code );

}

void fonts::reordering_read ( shaping_run& run, const uint32_t* codes, int32_t count, order_way way ) {

	stock::list < uint32_t > parts;

	for ( int32_t i = 0; i < count; i++ ) {

		parts.clear ( );
		reordering_split ( codes [ i ], way, parts );

		for ( uint32_t code : parts ) {

			shaped_glyph made;

			made.glyph = face_glyph ( *run.font, code );
			made.code = code;
			made.source = i;
			made.start = i;
			run.glyphs.push ( made );

		}

	}

}

int32_t fonts::reordering_end ( const shaping_run& run, int32_t from ) {

	int32_t count = run.glyphs.count ( );
	int32_t at = from;

	while ( at < count && reordering_part ( run, at ) == stock::syllable_part::REPHA )
		at++;

	if ( at < count )
		at++;

	while ( at < count ) {

		stock::syllable_part part = reordering_part ( run, at );
		bool joiner = part == stock::syllable_part::JOINER || part == stock::syllable_part::NON_JOINER;

		if ( part == stock::syllable_part::HALANT || part == stock::syllable_part::STACKER ) {

			stock::syllable_part next = reordering_part ( run, at + 1 );
			bool joined = next == stock::syllable_part::JOINER || next == stock::syllable_part::NON_JOINER;
			int32_t letter = joined ? at + 2 : at + 1;
			stock::syllable_part before = reordering_part ( run, at - 1 );
			bool after_sign = part == stock::syllable_part::HALANT && ( before == stock::syllable_part::VOWEL_SIGN || before == stock::syllable_part::BINDU );

			at = reordering_carries ( reordering_part ( run, letter ) ) && !after_sign ? letter + 1 : at + 1;

			continue;

		}

		if ( !joiner && !reordering_trails ( part ) )
			break;

		at++;

	}

	return at;

}

void fonts::reordering_syllables ( shaping_run& run ) {

	int32_t from = 0;
	int32_t number = 0;

	while ( from < run.glyphs.count ( ) ) {

		int32_t to = reordering_end ( run, from );

		number++;

		for ( int32_t i = from; i < to; i++ ) {

			run.glyphs [ i ].syllable = number;
			run.glyphs [ i ].start = run.glyphs [ from ].source;

		}

		from = to;

	}

}

int32_t fonts::reordering_until ( const shaping_run& run, int32_t from ) {

	int32_t to = from;

	while ( to < run.glyphs.count ( ) && run.glyphs [ to ].syllable == run.glyphs [ from ].syllable )
		to++;

	return to;

}

bool fonts::reordering_forms ( const shaping_run& run, uint32_t script, const uint32_t* codes, int32_t count, uint32_t feature ) {

	shaping_run tried;

	tried.font = run.font;
	tried.most = SHAPING_ROOM;

	for ( int32_t i = 0; i < count; i++ ) {

		shaped_glyph made;

		made.glyph = face_glyph ( *run.font, codes [ i ] );
		tried.glyphs.push ( made );

	}

	shaping_feature ( tried, script, feature, 0 );

	return tried.glyphs.count ( ) < count;

}

fonts::letter_place fonts::reordering_place ( const shaping_run& run, const order_rules& rules, uint32_t code ) {

	const uint32_t pair [ 2 ] = { rules.halant, code };

	if ( reordering_forms ( run, rules.script, pair, 2, tag ( "blwf" ) ) || reordering_forms ( run, rules.script, pair, 2, tag ( "vatu" ) ) )
		return letter_place::BELOW;

	if ( reordering_forms ( run, rules.script, pair, 2, tag ( "pstf" ) ) || reordering_forms ( run, rules.script, pair, 2, tag ( "pref" ) ) )
		return letter_place::POST;

	return letter_place::BASE;

}

fonts::letter_place fonts::reordering_sign ( const order_rules& rules, uint32_t code ) {

	stock::syllable_side side = stock::syllable_side_of ( code );

	if ( side == stock::syllable_side::LEFT )
		return letter_place::LEFT_SIGN;

	if ( side == stock::syllable_side::TOP )
		return rules.top;

	if ( side == stock::syllable_side::BOTTOM )
		return rules.bottom;

	return code >= rules.late_first && code <= rules.late_last ? letter_place::AFTER_BELOW : rules.right;

}

int32_t fonts::reordering_base ( const shaping_run& run, const order_rules& rules, int32_t from, int32_t to, int32_t& repha ) {

	stock::syllable_part third = reordering_part ( run, from + 2 );
	const uint32_t written [ 3 ] = { rules.ra, rules.halant, 0x200Du };
	bool starts = to - from >= 3 && run.glyphs [ from ].code == rules.ra && run.glyphs [ from + 1 ].code == rules.halant;
	bool fits = rules.repha_joined ? third == stock::syllable_part::JOINER : third != stock::syllable_part::JOINER && third != stock::syllable_part::NON_JOINER;
	int32_t length = rules.repha_joined ? 3 : 2;

	repha = 0;

	if ( reordering_part ( run, from ) == stock::syllable_part::REPHA )
		repha = 1;
	else if ( starts && fits && reordering_forms ( run, rules.script, written, length, tag ( "rphf" ) ) )
		repha = length;

	int32_t base = -1;
	bool below = false;

	for ( int32_t i = to - 1; i >= from + repha; i-- ) {

		stock::syllable_part part = reordering_part ( run, i );

		if ( part == stock::syllable_part::JOINER && i > from && reordering_part ( run, i - 1 ) == stock::syllable_part::HALANT && base >= 0 )
			break;

		if ( !reordering_carries ( part ) )
			continue;

		letter_place place = reordering_place ( run, rules, run.glyphs [ i ].code );

		base = i;

		if ( place != letter_place::BELOW && ( place != letter_place::POST || below ) )
			break;

		below = below || place == letter_place::BELOW;

	}

	if ( base < 0 && repha > 1 ) {

		repha = 0;
		base = from;

	}

	return base;

}

void fonts::reordering_sort ( shaping_run& run, int32_t from, int32_t to ) {

	for ( int32_t i = from + 1; i < to; i++ ) {

		shaped_glyph moved = run.glyphs [ i ];
		int32_t at = i;

		while ( at > from && run.glyphs [ at - 1 ].place > moved.place ) {

			run.glyphs [ at ] = run.glyphs [ at - 1 ];
			at--;

		}

		run.glyphs [ at ] = moved;

	}

}

void fonts::reordering_move ( shaping_run& run, int32_t from, int32_t to ) {

	shaped_glyph moved = run.glyphs [ from ];
	int32_t step = to > from ? 1 : -1;

	for ( int32_t i = from; i != to; i += step )
		run.glyphs [ i ] = run.glyphs [ i + step ];

	run.glyphs [ to ] = moved;

}

void fonts::reordering_first ( shaping_run& run, const order_rules& rules, int32_t from, int32_t to ) {

	int32_t repha = 0;
	int32_t base = reordering_base ( run, rules, from, to, repha );

	if ( base < 0 )
		return;

	letter_place last = letter_place::BEFORE;

	for ( int32_t i = from; i < to; i++ ) {

		shaped_glyph& one = run.glyphs [ i ];
		stock::syllable_part part = reordering_part ( run, i );

		if ( i < from + repha ) {

			one.place = letter_place::REPHA;

			continue;

		}

		if ( reordering_carries ( part ) ) {

			one.place = i < base ? letter_place::BEFORE : letter_place::BASE;

			if ( i > base ) {

				one.place = stock::max ( reordering_place ( run, rules, one.code ), letter_place::BELOW );

				for ( int32_t k = i - 1; k > base && !reordering_carries ( reordering_part ( run, k ) ) && reordering_part ( run, k ) != stock::syllable_part::NUKTA; k-- )
					run.glyphs [ k ].place = one.place;

			}

			last = one.place;

		} else if ( part == stock::syllable_part::VOWEL_SIGN ) {

			one.place = reordering_sign ( rules, one.code );
			last = one.place == letter_place::LEFT_SIGN ? last : one.place;

		} else if ( part == stock::syllable_part::BINDU || part == stock::syllable_part::VISARGA || part == stock::syllable_part::TONE ) {

			one.place = letter_place::MARKS;
			last = one.place;

		} else {

			one.place = last;

		}

	}

	reordering_sort ( run, from, to );
	reordering_want ( run, rules, from, to );

}

void fonts::reordering_want ( shaping_run& run, const order_rules& rules, int32_t from, int32_t to ) {

	int32_t base = from;

	while ( base < to && run.glyphs [ base ].place < letter_place::BASE )
		base++;

	for ( int32_t i = from; i < to; i++ ) {

		shaped_glyph& one = run.glyphs [ i ];

		if ( one.place == letter_place::REPHA )
			one.wants = REORDERING_REPHA;
		else if ( one.place == letter_place::BEFORE )
			one.wants = REORDERING_HALF | ( rules.below_first ? REORDERING_BELOW : 0u );
		else if ( one.place > letter_place::BASE )
			one.wants = REORDERING_BELOW | REORDERING_ABOVE | REORDERING_POST;

	}

	for ( int32_t i = from + 1; i < base; i++ ) {

		if ( reordering_part ( run, i ) != stock::syllable_part::NON_JOINER )
			continue;

		for ( int32_t k = i - 1; k >= from; k-- ) {

			run.glyphs [ k ].wants &= ~REORDERING_HALF;

			if ( reordering_carries ( reordering_part ( run, k ) ) )
				break;

		}

	}

	for ( int32_t i = base + 1; i + 1 < to; i++ ) {

		const uint32_t pair [ 2 ] = { run.glyphs [ i ].code, run.glyphs [ i + 1 ].code };

		if ( pair [ 0 ] != rules.halant || !reordering_forms ( run, rules.script, pair, 2, tag ( "pref" ) ) )
			continue;

		run.glyphs [ i ].wants |= REORDERING_FRONT;
		run.glyphs [ i + 1 ].wants |= REORDERING_FRONT;

		break;

	}

}

bool fonts::reordering_halant ( const shaping_run& run, int32_t at ) {

	const shaped_glyph& one = run.glyphs [ at ];

	return one.parts == 1 && reordering_part ( run, at ) == stock::syllable_part::HALANT && one.glyph == face_glyph ( *run.font, one.code );

}

void fonts::reordering_signs ( shaping_run& run, const order_rules& rules, int32_t from, int32_t to, int32_t& base ) {

	int32_t place = base == to ? base - 2 : base - 1;

	if ( !rules.signs_near ) {

		while ( place > from && run.glyphs [ place ].place != letter_place::LEFT_SIGN && !reordering_halant ( run, place ) )
			place--;

		if ( place > from && run.glyphs [ place ].place != letter_place::LEFT_SIGN ) {

			if ( place + 1 < to && reordering_part ( run, place + 1 ) == stock::syllable_part::NON_JOINER )
				place++;

		} else {

			place = from;

		}

	}

	if ( place <= from || run.glyphs [ place ].place == letter_place::LEFT_SIGN )
		return;

	for ( int32_t i = place; i > from; i-- ) {

		if ( run.glyphs [ i - 1 ].place != letter_place::LEFT_SIGN )
			continue;

		if ( i - 1 < base && base <= place )
			base--;

		reordering_move ( run, i - 1, place );
		place--;

	}

}

int32_t fonts::reordering_repha_place ( const shaping_run& run, const order_rules& rules, int32_t from, int32_t to, int32_t base ) {

	if ( rules.repha != letter_place::AFTER_POST ) {

		for ( int32_t i = from + 1; i < base; i++ )
			if ( reordering_halant ( run, i ) )
				return reordering_part ( run, i + 1 ) == stock::syllable_part::JOINER || reordering_part ( run, i + 1 ) == stock::syllable_part::NON_JOINER ? i + 1 : i;

	}

	int32_t place = base;

	if ( rules.repha == letter_place::AFTER_MAIN ) {

		while ( place + 1 < to && run.glyphs [ place + 1 ].place <= letter_place::AFTER_MAIN )
			place++;

		return place;

	}

	if ( rules.repha == letter_place::AFTER_BELOW ) {

		while ( place + 1 < to && run.glyphs [ place + 1 ].place < letter_place::POST )
			place++;

		return place;

	}

	place = to - 1;

	while ( place > from && run.glyphs [ place ].place == letter_place::MARKS )
		place--;

	if ( !reordering_halant ( run, place ) )
		return place;

	for ( int32_t i = base + 1; i < place; i++ )
		if ( reordering_part ( run, i ) == stock::syllable_part::VOWEL_SIGN )
			return place - 1;

	return place;

}

void fonts::reordering_last ( shaping_run& run, const order_rules& rules, int32_t from, int32_t to ) {

	int32_t base = from;

	while ( base < to && run.glyphs [ base ].place < letter_place::BASE )
		base++;

	if ( base < to && base > from && run.glyphs [ base ].place > letter_place::BASE )
		base--;

	while ( base < to && base > from && ( reordering_part ( run, base ) == stock::syllable_part::NUKTA || reordering_halant ( run, base ) ) )
		base--;

	if ( to - from > 1 && base > from )
		reordering_signs ( run, rules, from, to, base );

	const shaped_glyph& first = run.glyphs [ from ];
	bool formed = first.parts > 1 || reordering_part ( run, from ) == stock::syllable_part::REPHA;

	if ( to - from > 1 && first.place == letter_place::REPHA && formed ) {

		int32_t place = reordering_repha_place ( run, rules, from, to, base );

		reordering_move ( run, from, place );

		if ( base > from && base <= place )
			base--;

	}

	for ( int32_t i = base + 1; i < to; i++ ) {

		if ( ( run.glyphs [ i ].wants & REORDERING_FRONT ) == 0 || run.glyphs [ i ].parts < 2 )
			continue;

		int32_t place = base;

		while ( !rules.signs_near && place > from && run.glyphs [ place - 1 ].place != letter_place::LEFT_SIGN && !reordering_halant ( run, place - 1 ) )
			place--;

		reordering_move ( run, i, place );

		break;

	}

	bool begins = from == 0 || !( stock::character_is_letter ( run.glyphs [ from - 1 ].code ) || stock::character_is_mark ( run.glyphs [ from - 1 ].code ) );

	if ( begins && run.glyphs [ from ].place == letter_place::LEFT_SIGN )
		run.glyphs [ from ].wants |= REORDERING_INITIAL;

}

void fonts::reordering_stacked ( shaping_run& run, uint32_t script, int32_t from, int32_t to ) {

	stock::list < shaped_glyph >& glyphs = run.glyphs;
	const uint32_t written [ 3 ] = { glyphs [ from ].code, to - from > 3 ? glyphs [ from + 1 ].code : 0u, to - from > 3 ? glyphs [ from + 2 ].code : 0u };
	bool killed = written [ 1 ] == 0x103Au && written [ 2 ] == 0x1039u;
	bool joined = written [ 0 ] == 0x0DBBu && written [ 1 ] == 0x0DCAu && written [ 2 ] == 0x200Du;

	if ( ( killed || joined ) && reordering_forms ( run, script, written, 3, tag ( "rphf" ) ) ) {

		int32_t last = killed ? from + 3 : to - 1;

		while ( joined && last > from + 3 && reordering_part ( run, last ) >= stock::syllable_part::BINDU )
			last--;

		for ( int32_t i = 0; i < 3; i++ ) {

			glyphs [ from ].wants |= REORDERING_REPHA;
			reordering_move ( run, from, last );

		}

	}

	int32_t front = from;

	for ( int32_t i = from; i + 1 < to; i++ )
		if ( reordering_part ( run, i ) == stock::syllable_part::HALANT && reordering_carries ( reordering_part ( run, i + 1 ) ) )
			front = i + 1;

	for ( int32_t i = front + 1; i < to; i++ ) {

		stock::syllable_part part = reordering_part ( run, i );
		stock::syllable_side side = stock::syllable_side_of ( glyphs [ i ].code );
		bool left = side == stock::syllable_side::LEFT || side == stock::syllable_side::TOP_BOTTOM_LEFT;

		if ( glyphs [ i ].code == 0x179Au && glyphs [ i - 1 ].code == 0x17D2u && i - 1 > front ) {

			glyphs [ i ].wants |= REORDERING_FRONT;
			glyphs [ i - 1 ].wants |= REORDERING_FRONT;
			reordering_move ( run, i, front );
			reordering_move ( run, i, front );

			continue;

		}

		if ( left && ( part == stock::syllable_part::MEDIAL || part == stock::syllable_part::SUBJOINED || part == stock::syllable_part::FINAL ) )
			reordering_move ( run, i, front );

	}

	for ( int32_t i = front + 1; i < to; i++ )
		if ( reordering_part ( run, i ) == stock::syllable_part::VOWEL_SIGN && stock::syllable_side_of ( glyphs [ i ].code ) == stock::syllable_side::LEFT )
			reordering_move ( run, i, front );

}

void fonts::reordering_thai ( shaping_run& run ) {

	for ( int32_t i = 1; i < run.glyphs.count ( ); i++ ) {

		uint32_t ring = run.glyphs [ i ].code;
		int32_t at = i;

		if ( ( ring != 0x0E4Du && ring != 0x0ECDu ) || i + 1 >= run.glyphs.count ( ) || run.glyphs [ i + 1 ].source != run.glyphs [ i ].source )
			continue;

		uint32_t tones = ring - 5u;

		while ( at > 0 && run.glyphs [ at - 1 ].code >= tones && run.glyphs [ at - 1 ].code < tones + 4u )
			at--;

		int32_t start = run.glyphs [ stock::max ( at - 1, 0 ) ].start;

		reordering_move ( run, i, at );

		for ( int32_t k = at; k <= i + 1; k++ )
			run.glyphs [ k ].start = start;

	}

}

void fonts::reordering_shape ( shaping_run& run, const uint32_t* codes, int32_t count, uint32_t script ) {

	order_way way = ordering_way ( script );
	const order_rules* rules = ordering_rules ( script );

	reordering_read ( run, codes, count, way );
	run.bounded = way != order_way::THAI;
	run.keeps_widths = way == order_way::INDIAN || script == tag ( "khmr" );
	run.widens_marks = way == order_way::STACKED;

	if ( way == order_way::THAI )
		reordering_thai ( run );
	else
		reordering_syllables ( run );

	if ( run.font->gsub.empty ( ) )
		return;

	shaping_feature ( run, script, SHAPING_REQUIRED, 0 );
	shaping_feature ( run, script, tag ( "locl" ), 0 );
	shaping_feature ( run, script, tag ( "ccmp" ), 0 );

	for ( int32_t from = 0, to = 0; from < run.glyphs.count ( ) && run.bounded; from = to ) {

		to = reordering_until ( run, from );

		if ( rules )
			reordering_first ( run, *rules, from, to );
		else
			reordering_stacked ( run, script, from, to );

	}

	if ( run.bounded ) {

		shaping_feature ( run, script, tag ( "nukt" ), 0 );
		shaping_feature ( run, script, tag ( "akhn" ), 0 );
		shaping_feature ( run, script, tag ( "rphf" ), REORDERING_REPHA );
		shaping_feature ( run, script, tag ( "rkrf" ), 0 );
		shaping_feature ( run, script, tag ( "pref" ), rules || script == tag ( "khmr" ) ? REORDERING_FRONT : 0u );
		shaping_feature ( run, script, tag ( "blwf" ), rules ? REORDERING_BELOW : 0u );
		shaping_feature ( run, script, tag ( "abvf" ), rules ? REORDERING_ABOVE : 0u );
		shaping_feature ( run, script, tag ( "half" ), rules ? REORDERING_HALF : 0u );
		shaping_feature ( run, script, tag ( "pstf" ), rules ? REORDERING_POST : 0u );
		shaping_feature ( run, script, tag ( "vatu" ), 0 );
		shaping_feature ( run, script, tag ( "cjct" ), 0 );

	}

	for ( int32_t from = 0, to = 0; from < run.glyphs.count ( ) && rules; from = to ) {

		to = reordering_until ( run, from );
		reordering_last ( run, *rules, from, to );

	}

	const uint32_t shown [ ] = { tag ( "init" ), tag ( "pres" ), tag ( "abvs" ), tag ( "blws" ), tag ( "psts" ), tag ( "haln" ) };
	const uint32_t general [ ] = { tag ( "rlig" ), tag ( "calt" ), tag ( "clig" ), tag ( "liga" ), tag ( "rclt" ) };
	stock::list < shaping_rule > chosen;

	for ( uint32_t feature : shown ) {

		int32_t first = chosen.count ( );

		shaping_rules ( run.font->gsub, script, feature, stock::letter_form::NONE, chosen );

		for ( int32_t i = first; i < chosen.count ( ) && feature == tag ( "init" ); i++ )
			chosen [ i ].wants = REORDERING_INITIAL;

	}

	shaping_stage ( run, chosen );
	run.bounded = false;

	for ( uint32_t feature : general )
		shaping_rules ( run.font->gsub, script, feature, stock::letter_form::NONE, chosen );

	shaping_stage ( run, chosen );

}