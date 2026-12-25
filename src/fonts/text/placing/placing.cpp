#include "fonts/text/placing/placing.h"
#include "stock/math/scalar/scalar.h"

int32_t fonts::placing_bits ( uint32_t form ) {

	int32_t count = 0;

	for ( uint32_t left = form & 0xFFu; left; left &= left - 1 )
		count++;

	return count;

}

void fonts::placing_value ( const view& part, int64_t at, uint32_t form, glyph_place& out ) {

	if ( form & PLACING_MOVES_X ) {

		out.x += part.i16 ( at );
		at += 2;

	}

	if ( form & PLACING_MOVES_Y ) {

		out.y += part.i16 ( at );
		at += 2;

	}

	if ( form & PLACING_WIDENS )
		out.advance += part.i16 ( at );

}

fonts::placing_anchor fonts::placing_anchor_at ( const view& part, int32_t offset ) {

	placing_anchor made;

	if ( offset == 0 || !part.holds ( offset, 6 ) )
		return made;

	made.x = part.i16 ( offset + 2 );
	made.y = part.i16 ( offset + 4 );
	made.any = true;

	return made;

}

bool fonts::placing_apply ( placing_run& run, int32_t index, int32_t at, int32_t depth, int32_t& next ) {

	shaping_run& shaped = *run.shaped;
	view lookup = shaping_lookup ( shaped.font->gpos, index );

	next = at + 1;

	if ( depth > SHAPING_DEPTH_MOST || at < 0 || at >= shaped.glyphs.count ( ) || shaping_skips ( *shaped.font, lookup, shaped.glyphs [ at ].glyph ) )
		return false;

	for ( int32_t i = 0; i < lookup.u16 ( 4 ); i++ ) {

		if ( ++shaped.work > SHAPING_WORK_MOST )
			return false;

		int32_t kind = 0;
		view part = shaping_part ( lookup, i, PLACING_EXTENSION, kind );

		if ( kind == 1 && placing_single ( run, part, at ) )
			return true;

		if ( kind == 2 && placing_pair ( run, lookup, part, at, next ) )
			return true;

		if ( kind == 3 && placing_tied ( run, lookup, part, at ) )
			return true;

		if ( kind >= 4 && kind <= 6 && placing_mark ( run, lookup, part, kind, at ) )
			return true;

		shaping_fit fit;

		if ( ( kind == 7 || kind == 8 ) && shaping_context ( shaped, lookup, part, kind == 8, at, fit ) ) {

			placing_act ( run, part, fit, depth, next );

			return true;

		}

	}

	return false;

}

bool fonts::placing_single ( placing_run& run, const view& part, int32_t at ) {

	int32_t place = shaping_coverage ( part.rest ( part.u16 ( 2 ) ), run.shaped->glyphs [ at ].glyph );
	uint32_t form = part.u16 ( 4 );

	if ( place < 0 )
		return false;

	if ( part.u16 ( 0 ) == 1 )
		placing_value ( part, 6, form, run.places [ at ] );
	else if ( part.u16 ( 0 ) == 2 && place < part.u16 ( 6 ) )
		placing_value ( part, 8 + static_cast < int64_t > ( place ) * placing_bits ( form ) * 2, form, run.places [ at ] );
	else
		return false;

	return true;

}

bool fonts::placing_pair ( placing_run& run, const view& lookup, const view& part, int32_t at, int32_t& next ) {

	const stock::list < shaped_glyph >& glyphs = run.shaped->glyphs;
	int32_t place = shaping_coverage ( part.rest ( part.u16 ( 2 ) ), glyphs [ at ].glyph );
	int32_t other = place < 0 ? -1 : shaping_on ( *run.shaped, lookup, at );
	uint32_t first = part.u16 ( 4 );
	uint32_t second = part.u16 ( 6 );
	int64_t each = ( placing_bits ( first ) + placing_bits ( second ) ) * 2;
	int64_t values = -1;
	view from = part;

	if ( other < 0 )
		return false;

	if ( part.u16 ( 0 ) == 1 && place < part.u16 ( 8 ) ) {

		from = part.rest ( part.u16 ( 10 + static_cast < int64_t > ( place ) * 2 ) );

		int32_t low = 0;
		int32_t high = from.u16 ( 0 ) - 1;

		while ( low <= high && values < 0 ) {

			int32_t middle = ( low + high ) / 2;
			int64_t record = 2 + middle * ( each + 2 );
			uint32_t here = from.u16 ( record );

			if ( here == glyphs [ other ].glyph )
				values = record + 2;
			else if ( here < glyphs [ other ].glyph )
				low = middle + 1;
			else
				high = middle - 1;

		}

	}

	if ( part.u16 ( 0 ) == 2 ) {

		int64_t left = shaping_class ( part.rest ( part.u16 ( 8 ) ), glyphs [ at ].glyph );
		int64_t right = shaping_class ( part.rest ( part.u16 ( 10 ) ), glyphs [ other ].glyph );

		if ( left < part.u16 ( 12 ) && right < part.u16 ( 14 ) )
			values = 16 + ( left * part.u16 ( 14 ) + right ) * each;

	}

	if ( values < 0 )
		return false;

	placing_value ( from, values, first, run.places [ at ] );
	placing_value ( from, values + placing_bits ( first ) * 2, second, run.places [ other ] );
	next = second ? other + 1 : other;

	return true;

}

bool fonts::placing_tied ( placing_run& run, const view& lookup, const view& part, int32_t at ) {

	const stock::list < shaped_glyph >& glyphs = run.shaped->glyphs;
	view covered = part.rest ( part.u16 ( 2 ) );
	int32_t place = shaping_coverage ( covered, glyphs [ at ].glyph );
	int32_t before = place < 0 ? -1 : shaping_back ( *run.shaped, lookup, at );
	int32_t there = before < 0 ? -1 : shaping_coverage ( covered, glyphs [ before ].glyph );

	if ( there < 0 || part.u16 ( 0 ) != 1 || place >= part.u16 ( 4 ) || there >= part.u16 ( 4 ) )
		return false;

	placing_anchor entry = placing_anchor_at ( part, part.u16 ( 6 + static_cast < int64_t > ( place ) * 4 ) );
	placing_anchor exit = placing_anchor_at ( part, part.u16 ( 8 + static_cast < int64_t > ( there ) * 4 ) );

	if ( !entry.any || !exit.any )
		return false;

	int32_t wide = face_glyph_metrics ( *run.shaped->font, glyphs [ at ].glyph ).advance;

	if ( run.turned ) {

		run.places [ before ].x -= exit.x;
		run.places [ before ].advance -= exit.x;
		run.places [ at ].advance += entry.x - wide - run.places [ at ].advance;

	} else {

		int32_t last = face_glyph_metrics ( *run.shaped->font, glyphs [ before ].glyph ).advance;

		run.places [ before ].advance = exit.x + run.places [ before ].x - last;
		run.places [ at ].x -= entry.x;
		run.places [ at ].advance -= entry.x;

	}

	bool backward = ( lookup.u16 ( 2 ) & PLACING_RIGHT_TO_LEFT ) != 0;
	int32_t moved = backward ? before : at;
	int32_t still = backward ? at : before;

	run.places [ moved ].tied_to = still;
	run.places [ moved ].y += backward ? entry.y - exit.y : exit.y - entry.y;

	return true;

}

int32_t fonts::placing_holder ( const placing_run& run, const view& lookup, int32_t kind, int32_t at ) {

	const shaping_run& shaped = *run.shaped;

	if ( kind == 6 ) {

		int32_t before = shaping_back ( shaped, lookup, at );

		return before >= 0 && shaping_glyph_class ( *shaped.font, shaped.glyphs [ before ].glyph ) == glyph_class::MARK ? before : -1;

	}

	for ( int32_t i = at - 1; i >= 0; i-- )
		if ( shaping_glyph_class ( *shaped.font, shaped.glyphs [ i ].glyph ) != glyph_class::MARK )
			return i;

	return -1;

}

bool fonts::placing_mark ( placing_run& run, const view& lookup, const view& part, int32_t kind, int32_t at ) {

	const stock::list < shaped_glyph >& glyphs = run.shaped->glyphs;
	int32_t mark = shaping_coverage ( part.rest ( part.u16 ( 2 ) ), glyphs [ at ].glyph );
	int32_t holder = mark < 0 ? -1 : placing_holder ( run, lookup, kind, at );
	int32_t held = holder < 0 ? -1 : shaping_coverage ( part.rest ( part.u16 ( 4 ) ), glyphs [ holder ].glyph );

	if ( held < 0 || part.u16 ( 0 ) != 1 )
		return false;

	int32_t classes = part.u16 ( 6 );
	view marks = part.rest ( part.u16 ( 8 ) );
	view bases = part.rest ( part.u16 ( 10 ) );
	int32_t group = marks.u16 ( 2 + static_cast < int64_t > ( mark ) * 4 );
	int64_t row = held;

	if ( mark >= marks.u16 ( 0 ) || held >= bases.u16 ( 0 ) || group >= classes )
		return false;

	if ( kind == 5 ) {

		bases = bases.rest ( bases.u16 ( 2 + static_cast < int64_t > ( held ) * 2 ) );
		row = stock::min ( glyphs [ at ].part, bases.u16 ( 0 ) - 1 );

		if ( row < 0 )
			return false;

	}

	placing_anchor from = placing_anchor_at ( marks, marks.u16 ( 4 + static_cast < int64_t > ( mark ) * 4 ) );
	placing_anchor to = placing_anchor_at ( bases, bases.u16 ( 2 + ( row * classes + group ) * 2 ) );

	if ( !from.any || !to.any )
		return false;

	run.places [ at ].x = to.x - from.x;
	run.places [ at ].y = to.y - from.y;
	run.places [ at ].held_by = holder;

	return true;

}

void fonts::placing_act ( placing_run& run, const view& part, const shaping_fit& fit, int32_t depth, int32_t& next ) {

	for ( int32_t i = 0; i < fit.acts; i++ ) {

		int32_t which = part.u16 ( fit.actions + i * 4 );
		int32_t ignored = 0;

		if ( which < fit.count )
			placing_apply ( run, part.u16 ( fit.actions + i * 4 + 2 ), fit.places [ which ], depth + 1, ignored );

	}

	next = stock::max ( next, fit.places [ fit.count - 1 ] + 1 );

}

bool fonts::placing_feature ( placing_run& run, uint32_t script, uint32_t feature ) {

	stock::list < shaping_rule > rules;

	shaping_rules ( run.shaped->font->gpos, script, feature, stock::letter_form::NONE, rules );
	shaping_order ( rules );

	for ( int32_t i = 0; i < rules.count ( ); i++ ) {

		int32_t next = 0;

		if ( i > 0 && rules [ i ].lookup == rules [ i - 1 ].lookup )
			continue;

		for ( int32_t at = 0; at < run.places.count ( ); at = stock::max ( next, at + 1 ) )
			placing_apply ( run, rules [ i ].lookup, at, 0, next );

	}

	return !rules.empty ( );

}

void fonts::placing_settle ( placing_run& run ) {

	int32_t count = run.places.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t at = run.turned ? count - 1 - i : i;
		int32_t to = run.places [ at ].tied_to;

		for ( int32_t steps = 0; to >= 0 && steps < count; steps++ ) {

			run.places [ at ].y += run.places [ to ].y;
			to = run.places [ to ].tied_to;

		}

		run.places [ at ].tied_to = -1;

	}

}

void fonts::placing_glyphs ( shaping_run& shaped, uint32_t script, bool turned, placing_run& out ) {

	const face& font = *shaped.font;

	out = placing_run ( );
	out.shaped = &shaped;
	out.turned = turned;
	out.places.resize ( shaped.glyphs.count ( ) );
	shaped.work = 0;

	bool kerned = false;

	if ( !font.gpos.empty ( ) ) {

		placing_feature ( out, script, SHAPING_REQUIRED );
		placing_feature ( out, script, tag ( "curs" ) );
		kerned = placing_feature ( out, script, tag ( "kern" ) );
		placing_feature ( out, script, tag ( "dist" ) );
		placing_feature ( out, script, tag ( "abvm" ) );
		placing_feature ( out, script, tag ( "blwm" ) );
		placing_feature ( out, script, tag ( "mark" ) );
		placing_feature ( out, script, tag ( "mkmk" ) );

	}

	for ( int32_t i = 1; i < shaped.glyphs.count ( ) && !kerned; i++ )
		out.places [ i - 1 ].advance += face_kerning ( font, shaped.glyphs [ i - 1 ].glyph, shaped.glyphs [ i ].glyph );

	placing_settle ( out );

}