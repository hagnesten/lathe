#include "fonts/text/shaping/shaping.h"
#include "fonts/text/reordering/reordering.h"
#include "stock/characters/kinds/kinds.h"
#include "stock/math/scalar/scalar.h"

int32_t fonts::shaping_coverage ( const view& table, uint32_t glyph ) {

	int32_t form = table.u16 ( 0 );
	int32_t low = 0;
	int32_t high = table.u16 ( 2 ) - 1;

	while ( low <= high && ( form == 1 || form == 2 ) ) {

		int32_t middle = ( low + high ) / 2;
		int64_t here = form == 1 ? 4 + middle * 2 : 4 + middle * 6;
		uint32_t first = table.u16 ( here );
		uint32_t last = form == 1 ? first : table.u16 ( here + 2 );

		if ( glyph < first )
			high = middle - 1;
		else if ( glyph > last )
			low = middle + 1;
		else
			return form == 1 ? middle : table.u16 ( here + 4 ) + static_cast < int32_t > ( glyph - first );

	}

	return -1;

}

int32_t fonts::shaping_class ( const view& table, uint32_t glyph ) {

	int32_t form = table.u16 ( 0 );

	if ( form == 1 ) {

		uint32_t first = table.u16 ( 2 );

		return glyph >= first && glyph - first < table.u16 ( 4 ) ? table.u16 ( 6 + static_cast < int64_t > ( glyph - first ) * 2 ) : 0;

	}

	int32_t low = 0;
	int32_t high = form == 2 ? table.u16 ( 2 ) - 1 : -1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		int64_t here = 4 + middle * 6;

		if ( glyph < table.u16 ( here ) )
			high = middle - 1;
		else if ( glyph > table.u16 ( here + 2 ) )
			low = middle + 1;
		else
			return table.u16 ( here + 4 );

	}

	return 0;

}

fonts::glyph_class fonts::shaping_glyph_class ( const face& font, uint32_t glyph ) {

	int64_t classes = font.gdef.u16 ( 4 );
	int32_t found = classes ? shaping_class ( font.gdef.rest ( classes ), glyph ) : 0;

	return found >= 1 && found <= 4 ? static_cast < glyph_class > ( found ) : glyph_class::NONE;

}

bool fonts::shaping_skips ( const face& font, const view& lookup, uint32_t glyph ) {

	uint32_t flags = lookup.u16 ( 2 );

	if ( ( flags & ( SHAPING_SKIP_BASES | SHAPING_SKIP_JOINED | SHAPING_SKIP_MARKS | SHAPING_MARK_SET | 0xFF00u ) ) == 0 )
		return false;

	glyph_class kind = shaping_glyph_class ( font, glyph );

	if ( kind == glyph_class::BASE )
		return ( flags & SHAPING_SKIP_BASES ) != 0;

	if ( kind == glyph_class::JOINED )
		return ( flags & SHAPING_SKIP_JOINED ) != 0;

	if ( kind != glyph_class::MARK )
		return false;

	if ( flags & SHAPING_SKIP_MARKS )
		return true;

	if ( flags & SHAPING_MARK_SET ) {

		view sets = font.gdef.rest ( font.gdef.u16 ( 12 ) );
		int64_t wanted = lookup.u16 ( 6 + lookup.u16 ( 4 ) * 2 );

		return wanted >= sets.u16 ( 2 ) || shaping_coverage ( sets.rest ( sets.u32 ( 4 + wanted * 4 ) ), glyph ) < 0;

	}

	int32_t attached = static_cast < int32_t > ( flags >> 8 );

	return attached != 0 && shaping_class ( font.gdef.rest ( font.gdef.u16 ( 10 ) ), glyph ) != attached;

}

int32_t fonts::shaping_on ( const shaping_run& run, const view& lookup, int32_t at ) {

	for ( int32_t i = at + 1; i < run.glyphs.count ( ); i++ ) {

		if ( run.bounded && run.glyphs [ i ].syllable != run.glyphs [ at ].syllable )
			return -1;

		if ( !shaping_skips ( *run.font, lookup, run.glyphs [ i ].glyph ) )
			return i;

	}

	return -1;

}

int32_t fonts::shaping_back ( const shaping_run& run, const view& lookup, int32_t at ) {

	for ( int32_t i = at - 1; i >= 0; i-- ) {

		if ( run.bounded && run.glyphs [ i ].syllable != run.glyphs [ at ].syllable )
			return -1;

		if ( !shaping_skips ( *run.font, lookup, run.glyphs [ i ].glyph ) )
			return i;

	}

	return -1;

}

int64_t fonts::shaping_language ( const view& table, uint32_t script ) {

	int64_t scripts = table.u16 ( 4 );
	int64_t spare = 0;
	int64_t older = 0;
	uint32_t newer = ordering_newer ( script );

	if ( scripts == 0 )
		return 0;

	for ( int32_t i = 0; i < table.u16 ( scripts ); i++ ) {

		int64_t record = scripts + 2 + i * 6;
		uint32_t name = table.u32 ( record );
		int64_t at = scripts + table.u16 ( record + 4 );
		int64_t language = table.u16 ( at ) ? at + table.u16 ( at ) : 0;

		if ( name == newer )
			return language;

		if ( name == script )
			older = language;

		if ( name == tag ( "DFLT" ) )
			spare = language;

	}

	return older ? older : spare;

}

void fonts::shaping_rules ( const view& table, uint32_t script, uint32_t feature, stock::letter_form form, stock::list < shaping_rule >& out ) {

	int64_t language = shaping_language ( table, script );
	int64_t features = table.u16 ( 6 );

	if ( language == 0 || features == 0 )
		return;

	int32_t needed = table.u16 ( language + 2 );
	int32_t count = feature == SHAPING_REQUIRED ? 1 : table.u16 ( language + 4 );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t index = feature == SHAPING_REQUIRED ? needed : table.u16 ( language + 6 + i * 2 );
		int64_t record = features + 2 + static_cast < int64_t > ( index ) * 6;

		if ( index == SHAPING_NO_FEATURE || index >= table.u16 ( features ) )
			continue;

		if ( feature != SHAPING_REQUIRED && table.u32 ( record ) != feature )
			continue;

		int64_t at = features + table.u16 ( record + 4 );

		for ( int32_t k = 0; k < table.u16 ( at + 2 ); k++ ) {

			shaping_rule made;

			made.lookup = table.u16 ( at + 4 + k * 2 );
			made.form = form;
			out.push ( made );

		}

	}

}

void fonts::shaping_order ( stock::list < shaping_rule >& rules ) {

	for ( int32_t i = 1; i < rules.count ( ); i++ ) {

		shaping_rule moved = rules [ i ];
		int32_t at = i;

		while ( at > 0 && rules [ at - 1 ].lookup > moved.lookup ) {

			rules [ at ] = rules [ at - 1 ];
			at--;

		}

		rules [ at ] = moved;

	}

}

fonts::view fonts::shaping_lookup ( const view& table, int32_t index ) {

	int64_t lookups = table.u16 ( 8 );

	if ( lookups == 0 || index >= table.u16 ( lookups ) )
		return view ( );

	return table.rest ( lookups + table.u16 ( lookups + 2 + static_cast < int64_t > ( index ) * 2 ) );

}

fonts::view fonts::shaping_part ( const view& lookup, int32_t index, int32_t extension, int32_t& kind ) {

	view made = lookup.rest ( lookup.u16 ( 6 + static_cast < int64_t > ( index ) * 2 ) );

	kind = lookup.u16 ( 0 );

	if ( kind != extension )
		return made;

	kind = made.u16 ( 2 );

	return made.rest ( made.u32 ( 4 ) );

}

bool fonts::shaping_substitute ( shaping_run& run, int32_t index, int32_t at, int32_t depth, int32_t& next ) {

	view lookup = shaping_lookup ( run.font->gsub, index );

	next = at + 1;

	if ( depth > SHAPING_DEPTH_MOST || at < 0 || at >= run.glyphs.count ( ) || shaping_skips ( *run.font, lookup, run.glyphs [ at ].glyph ) )
		return false;

	for ( int32_t i = 0; i < lookup.u16 ( 4 ); i++ ) {

		if ( ++run.work > SHAPING_WORK_MOST )
			return false;

		int32_t kind = 0;
		view part = shaping_part ( lookup, i, SHAPING_EXTENSION, kind );

		if ( kind == 1 && shaping_single ( run, part, at ) )
			return true;

		if ( kind == 2 && shaping_many ( run, part, at, next ) )
			return true;

		if ( kind == 3 && shaping_other ( run, part, at ) )
			return true;

		if ( kind == 4 && shaping_joined ( run, lookup, part, at ) )
			return true;

		if ( kind == SHAPING_REVERSED && shaping_reversed ( run, lookup, part, at ) )
			return true;

		shaping_fit fit;

		if ( ( kind == 5 || kind == 6 ) && shaping_context ( run, lookup, part, kind == 6, at, fit ) ) {

			shaping_act ( run, part, fit, depth, next );

			return true;

		}

	}

	return false;

}

bool fonts::shaping_single ( shaping_run& run, const view& part, int32_t at ) {

	shaped_glyph& one = run.glyphs [ at ];
	int32_t place = shaping_coverage ( part.rest ( part.u16 ( 2 ) ), one.glyph );

	if ( place < 0 )
		return false;

	if ( part.u16 ( 0 ) == 1 ) {

		one.glyph = ( one.glyph + part.u16 ( 4 ) ) & 0xFFFFu;

		return true;

	}

	if ( part.u16 ( 0 ) != 2 || place >= part.u16 ( 4 ) )
		return false;

	one.glyph = part.u16 ( 6 + static_cast < int64_t > ( place ) * 2 );

	return true;

}

bool fonts::shaping_many ( shaping_run& run, const view& part, int32_t at, int32_t& next ) {

	int32_t place = shaping_coverage ( part.rest ( part.u16 ( 2 ) ), run.glyphs [ at ].glyph );

	if ( place < 0 || part.u16 ( 0 ) != 1 || place >= part.u16 ( 4 ) )
		return false;

	view made = part.rest ( part.u16 ( 6 + static_cast < int64_t > ( place ) * 2 ) );
	int32_t count = made.u16 ( 0 );
	stock::list < shaped_glyph > glyphs;

	if ( !made.holds ( 2, static_cast < int64_t > ( count ) * 2 ) || run.glyphs.count ( ) + count > run.most )
		return false;

	for ( int32_t i = 0; i < run.glyphs.count ( ); i++ ) {

		if ( i != at ) {

			glyphs.push ( run.glyphs [ i ] );

			continue;

		}

		for ( int32_t k = 0; k < count; k++ ) {

			shaped_glyph one = run.glyphs [ at ];

			one.glyph = made.u16 ( 2 + k * 2 );
			glyphs.push ( one );

		}

	}

	run.glyphs = glyphs;
	next = at + count;

	return true;

}

bool fonts::shaping_other ( shaping_run& run, const view& part, int32_t at ) {

	int32_t place = shaping_coverage ( part.rest ( part.u16 ( 2 ) ), run.glyphs [ at ].glyph );

	if ( place < 0 || part.u16 ( 0 ) != 1 || place >= part.u16 ( 4 ) )
		return false;

	view choices = part.rest ( part.u16 ( 6 + static_cast < int64_t > ( place ) * 2 ) );

	if ( choices.u16 ( 0 ) == 0 )
		return false;

	run.glyphs [ at ].glyph = choices.u16 ( 2 );

	return true;

}

bool fonts::shaping_joined ( shaping_run& run, const view& lookup, const view& part, int32_t at ) {

	int32_t place = shaping_coverage ( part.rest ( part.u16 ( 2 ) ), run.glyphs [ at ].glyph );

	if ( place < 0 || part.u16 ( 0 ) != 1 || place >= part.u16 ( 4 ) )
		return false;

	view choices = part.rest ( part.u16 ( 6 + static_cast < int64_t > ( place ) * 2 ) );

	for ( int32_t i = 0; i < choices.u16 ( 0 ); i++ ) {

		view choice = choices.rest ( choices.u16 ( 2 + i * 2 ) );
		int32_t parts = choice.u16 ( 2 );
		int32_t places [ SHAPING_CONTEXT_MOST ] = { at };
		bool fits = parts > 0 && parts <= SHAPING_CONTEXT_MOST;

		for ( int32_t k = 1; k < parts && fits; k++ ) {

			places [ k ] = shaping_on ( run, lookup, places [ k - 1 ] );
			fits = places [ k ] >= 0 && run.glyphs [ places [ k ] ].glyph == choice.u16 ( 2 + k * 2 );

		}

		if ( !fits )
			continue;

		int32_t part_now = 0;

		for ( int32_t k = at + 1; k < run.glyphs.count ( ); k++ ) {

			if ( part_now + 1 < parts && places [ part_now + 1 ] == k ) {

				part_now++;

				continue;

			}

			if ( shaping_glyph_class ( *run.font, run.glyphs [ k ].glyph ) != glyph_class::MARK )
				break;

			run.glyphs [ k ].part = part_now;

		}

		run.glyphs [ at ].glyph = choice.u16 ( 0 );
		run.glyphs [ at ].parts = parts;

		for ( int32_t k = parts - 1; k > 0; k-- )
			run.glyphs.remove ( places [ k ] );

		return true;

	}

	return false;

}

bool fonts::shaping_reversed ( shaping_run& run, const view& lookup, const view& part, int32_t at ) {

	int32_t place = shaping_coverage ( part.rest ( part.u16 ( 2 ) ), run.glyphs [ at ].glyph );
	int64_t cursor = 4;
	int32_t near = at;

	if ( place < 0 || part.u16 ( 0 ) != 1 )
		return false;

	for ( int32_t i = 0; i < part.u16 ( cursor ); i++ ) {

		near = shaping_back ( run, lookup, near );

		if ( near < 0 || shaping_coverage ( part.rest ( part.u16 ( cursor + 2 + i * 2 ) ), run.glyphs [ near ].glyph ) < 0 )
			return false;

	}

	cursor += 2 + part.u16 ( cursor ) * 2;
	near = at;

	for ( int32_t i = 0; i < part.u16 ( cursor ); i++ ) {

		near = shaping_on ( run, lookup, near );

		if ( near < 0 || shaping_coverage ( part.rest ( part.u16 ( cursor + 2 + i * 2 ) ), run.glyphs [ near ].glyph ) < 0 )
			return false;

	}

	cursor += 2 + part.u16 ( cursor ) * 2;

	if ( place >= part.u16 ( cursor ) )
		return false;

	run.glyphs [ at ].glyph = part.u16 ( cursor + 2 + static_cast < int64_t > ( place ) * 2 );

	return true;

}

bool fonts::shaping_context ( const shaping_run& run, const view& lookup, const view& part, bool chained, int32_t at, shaping_fit& out ) {

	int32_t form = part.u16 ( 0 );
	uint32_t glyph = run.glyphs [ at ].glyph;

	if ( form == 3 )
		return shaping_rule_fits ( run, lookup, part, part.rest ( 2 ), form, chained, at, out );

	if ( form != 1 && form != 2 )
		return false;

	int32_t place = shaping_coverage ( part.rest ( part.u16 ( 2 ) ), glyph );
	int64_t groups = 4;

	if ( place < 0 )
		return false;

	if ( form == 2 ) {

		place = shaping_class ( part.rest ( part.u16 ( chained ? 6 : 4 ) ), glyph );
		groups = chained ? 10 : 6;

	}

	int32_t offset = place < part.u16 ( groups ) ? part.u16 ( groups + 2 + static_cast < int64_t > ( place ) * 2 ) : 0;

	if ( offset == 0 )
		return false;

	view group = part.rest ( offset );

	for ( int32_t i = 0; i < group.u16 ( 0 ); i++ )
		if ( shaping_rule_fits ( run, lookup, part, group.rest ( group.u16 ( 2 + i * 2 ) ), form, chained, at, out ) )
			return true;

	return false;

}

bool fonts::shaping_matches ( const view& part, int32_t form, int32_t list, uint32_t wanted, uint32_t glyph ) {

	if ( form == 1 )
		return wanted == glyph;

	if ( form == 2 )
		return shaping_class ( part.rest ( part.u16 ( list ) ), glyph ) == static_cast < int32_t > ( wanted );

	return shaping_coverage ( part.rest ( wanted ), glyph ) >= 0;

}

bool fonts::shaping_rule_fits ( const shaping_run& run, const view& lookup, const view& part, const view& rule, int32_t form, bool chained, int32_t at, shaping_fit& out ) {

	int64_t cursor = 0;
	int32_t near = at;

	if ( rule.empty ( ) )
		return false;

	if ( chained ) {

		int32_t before = rule.u16 ( 0 );

		for ( int32_t i = 0; i < before; i++ ) {

			near = shaping_back ( run, lookup, near );

			if ( near < 0 || !shaping_matches ( part, form, 4, rule.u16 ( 2 + i * 2 ), run.glyphs [ near ].glyph ) )
				return false;

		}

		cursor = 2 + static_cast < int64_t > ( before ) * 2;

	}

	out.count = rule.u16 ( cursor );
	cursor += 2;

	if ( !chained ) {

		out.acts = rule.u16 ( cursor );
		cursor += 2;

	}

	if ( out.count < 1 || out.count > SHAPING_CONTEXT_MOST )
		return false;

	near = at;

	for ( int32_t i = 0; i < out.count; i++ ) {

		near = i > 0 ? shaping_on ( run, lookup, near ) : at;

		if ( near < 0 )
			return false;

		out.places [ i ] = near;

		if ( i == 0 && form != 3 )
			continue;

		if ( !shaping_matches ( part, form, chained ? 6 : 4, rule.u16 ( cursor ), run.glyphs [ near ].glyph ) )
			return false;

		cursor += 2;

	}

	if ( chained ) {

		int32_t after = rule.u16 ( cursor );

		cursor += 2;

		for ( int32_t i = 0; i < after; i++ ) {

			near = shaping_on ( run, lookup, near );

			if ( near < 0 || !shaping_matches ( part, form, 8, rule.u16 ( cursor + i * 2 ), run.glyphs [ near ].glyph ) )
				return false;

		}

		cursor += static_cast < int64_t > ( after ) * 2;
		out.acts = rule.u16 ( cursor );
		cursor += 2;

	}

	out.actions = rule.bytes + cursor - part.bytes;

	return rule.holds ( cursor, static_cast < int64_t > ( out.acts ) * 4 );

}

void fonts::shaping_act ( shaping_run& run, const view& part, shaping_fit& fit, int32_t depth, int32_t& next ) {

	int32_t end = fit.places [ fit.count - 1 ] + 1;

	for ( int32_t i = 0; i < fit.acts; i++ ) {

		int32_t which = part.u16 ( fit.actions + i * 4 );
		int32_t before = run.glyphs.count ( );
		int32_t ignored = 0;

		if ( which >= fit.count )
			continue;

		shaping_substitute ( run, part.u16 ( fit.actions + i * 4 + 2 ), fit.places [ which ], depth + 1, ignored );

		int32_t grown = run.glyphs.count ( ) - before;

		end += grown;

		for ( int32_t k = which + 1; k < fit.count && grown != 0; k++ )
			fit.places [ k ] = stock::max ( fit.places [ k ] + grown, fit.places [ k - 1 ] + 1 );

	}

	next = stock::max ( next, stock::min ( end, run.glyphs.count ( ) ) );

}

bool fonts::shaping_allows ( const stock::list < shaping_rule >& rules, int32_t from, int32_t to, const shaped_glyph& one ) {

	for ( int32_t i = from; i < to; i++ ) {

		bool formed = rules [ i ].form == stock::letter_form::NONE || rules [ i ].form == one.form;
		bool wanted = rules [ i ].wants == 0 || ( rules [ i ].wants & one.wants ) != 0;

		if ( formed && wanted )
			return true;

	}

	return false;

}

void fonts::shaping_feature ( shaping_run& run, uint32_t script, uint32_t feature, uint32_t wants ) {

	stock::list < shaping_rule > rules;

	shaping_rules ( run.font->gsub, script, feature, stock::letter_form::NONE, rules );

	for ( shaping_rule& one : rules )
		one.wants = wants;

	shaping_stage ( run, rules );

}

void fonts::shaping_stage ( shaping_run& run, stock::list < shaping_rule >& rules ) {

	int32_t from = 0;

	shaping_order ( rules );

	while ( from < rules.count ( ) ) {

		int32_t index = rules [ from ].lookup;
		int32_t to = from;
		int32_t kind = 0;
		int32_t next = 0;

		while ( to < rules.count ( ) && rules [ to ].lookup == index )
			to++;

		shaping_part ( shaping_lookup ( run.font->gsub, index ), 0, SHAPING_EXTENSION, kind );

		if ( kind == SHAPING_REVERSED ) {

			for ( int32_t at = run.glyphs.count ( ) - 1; at >= 0; at-- )
				if ( shaping_allows ( rules, from, to, run.glyphs [ at ] ) )
					shaping_substitute ( run, index, at, 0, next );

		} else {

			for ( int32_t at = 0; at < run.glyphs.count ( ); at = next ) {

				next = at + 1;

				if ( shaping_allows ( rules, from, to, run.glyphs [ at ] ) )
					shaping_substitute ( run, index, at, 0, next );

			}

		}

		from = to;

	}

	rules.clear ( );

}

bool fonts::shaping_script_needs ( uint32_t script ) {

	const uint32_t known [ ] = {

		tag ( "arab" ), tag ( "syrc" ), tag ( "hebr" ), tag ( "thaa" ), tag ( "nko" ), tag ( "mand" ), tag ( "mong" ), tag ( "phag" ),
		tag ( "mani" ), tag ( "phlp" ), tag ( "rohg" ), tag ( "sogd" ), tag ( "adlm" ), tag ( "chrs" ), tag ( "ougr" )

	};

	for ( uint32_t one : known )
		if ( one == script )
			return true;

	return ordering_way ( script ) != order_way::NONE;

}

bool fonts::shaping_needed ( const uint32_t* codes, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		if ( codes [ i ] >= 0x0300u && ( stock::character_is_mark ( codes [ i ] ) || shaping_script_needs ( stock::character_script_of ( codes [ i ] ) ) ) )
			return true;

	return false;

}

void fonts::shaping_glyphs ( const face& font, const uint32_t* codes, int32_t count, uint32_t script, shaping_run& out ) {

	stock::list < stock::letter_form > forms;
	stock::list < shaping_rule > rules;

	out = shaping_run ( );
	out.font = &font;
	out.most = count * SHAPING_GROWTH_MOST + SHAPING_ROOM;

	if ( ordering_way ( script ) != order_way::NONE )
		return reordering_shape ( out, codes, count, script );

	stock::linking_forms ( codes, count, forms );

	for ( int32_t i = 0; i < count; i++ ) {

		shaped_glyph made;

		made.glyph = face_glyph ( font, codes [ i ] );
		made.code = codes [ i ];
		made.source = i;
		made.start = i;
		made.form = forms [ i ];
		out.glyphs.push ( made );

	}

	if ( font.gsub.empty ( ) )
		return;

	shaping_rules ( font.gsub, script, SHAPING_REQUIRED, stock::letter_form::NONE, rules );
	shaping_rules ( font.gsub, script, tag ( "ccmp" ), stock::letter_form::NONE, rules );
	shaping_rules ( font.gsub, script, tag ( "locl" ), stock::letter_form::NONE, rules );
	shaping_stage ( out, rules );
	shaping_rules ( font.gsub, script, tag ( "isol" ), stock::letter_form::ALONE, rules );
	shaping_stage ( out, rules );
	shaping_rules ( font.gsub, script, tag ( "fina" ), stock::letter_form::LAST, rules );
	shaping_stage ( out, rules );
	shaping_rules ( font.gsub, script, tag ( "medi" ), stock::letter_form::MIDDLE, rules );
	shaping_stage ( out, rules );
	shaping_rules ( font.gsub, script, tag ( "init" ), stock::letter_form::FIRST, rules );
	shaping_stage ( out, rules );
	shaping_rules ( font.gsub, script, tag ( "rlig" ), stock::letter_form::NONE, rules );
	shaping_stage ( out, rules );
	shaping_rules ( font.gsub, script, tag ( "calt" ), stock::letter_form::NONE, rules );
	shaping_stage ( out, rules );
	shaping_rules ( font.gsub, script, tag ( "liga" ), stock::letter_form::NONE, rules );
	shaping_rules ( font.gsub, script, tag ( "clig" ), stock::letter_form::NONE, rules );
	shaping_rules ( font.gsub, script, tag ( "mset" ), stock::letter_form::NONE, rules );
	shaping_stage ( out, rules );

}