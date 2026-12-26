#include "workshop/lettering/lettering.h"
#include "workshop/errands/errands.h"
#include "workshop/paving/paving.h"
#include "workshop/placing/placing.h"
#include "animation/skeletal/shelf/shelf.h"
#include "code/errands/errands.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"

void workshop::lettering_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "letters_make",
			.title = "Create 3D text",
			.description = "Puts words in the scene as solid letters with depth, made from the outlines of a font. It is one step.",
			.menu = "Entity/World/New 3D text",
			.keywords = "text_3d letters words sign title logo extrude bevel font solid",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = lettering_make,
			.arguments = {
				{ .name = "words", .tip = "What it says", .fallback = "Text" },
				{ .name = "font", .tip = "A TrueType or OpenType font in the game's folder; empty takes Lathe's own", .fallback = "" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Where toward the eye, in units", .fallback = "0" }
			}
		}
	};

	actions_rows ( registry, rows );

	const char* parts [ ] = { "text_3d" };
	lathe::errand_info builder;

	builder.name = "build_text";
	builder.title = "3D text";
	builder.parts = parts;
	builder.part_count = 1;
	builder.build = lettering_build;
	code::errands_add ( builder, &code::errands_now );

}

stock::text workshop::lettering_words ( const char* from ) {

	stock::writer out;

	for ( int32_t i = 0; from [ i ]; i++ ) {

		bool line = from [ i ] == '\\' && from [ i + 1 ] == 'n';

		out.letter ( line ? '\n' : from [ i ] );
		i += line ? 1 : 0;

	}

	return out.take ( );

}

bool workshop::lettering_font ( const char* path, stock::list < uint8_t >& bytes, fonts::face& out ) {

	if ( !path [ 0 ] )
		return fonts::pixel_font_open ( bytes, out );

	return os::file_load ( animation::shelf_full ( path ), bytes ) == os::file_error::NONE && fonts::face_open ( fonts::view { bytes.data ( ), bytes.count ( ) }, 0, out );

}

const workshop::engraved_form& workshop::lettering_form ( const fonts::face& font, uint32_t glyph, stock::list < lettering_glyph >& known ) {

	for ( const lettering_glyph& one : known )
		if ( one.glyph == glyph )
			return one.form;

	lettering_glyph& made = known.emplace ( );
	fonts::outline shape;

	made.glyph = glyph;

	if ( fonts::face_outline ( font, glyph, shape ) )
		engraving_form ( shape, 1.0f / static_cast < float > ( font.units_per_em ), made.form );

	return made.form;

}

void workshop::lettering_lines ( const fonts::face& font, const lathe::text_3d& rule, fonts::text_layout& made, stock::list < lettering_glyph >& known, stock::list < lettering_line >& out ) {

	for ( int32_t i = 0; i < made.glyphs.count ( ); i++ ) {

		fonts::placed_glyph& one = made.glyphs [ i ];

		if ( out.empty ( ) || out.back ( ).y != one.y ) {

			lettering_line& line = out.emplace ( );

			line.first = i;
			line.y = one.y;

		}

		lettering_line& line = out.back ( );

		one.x += static_cast < float > ( line.count ) * rule.gap / rule.size;
		line.count++;

		if ( !lettering_form ( font, one.glyph, known ).corners.empty ( ) )
			line.width = stock::max ( line.width, one.x + one.advance );

	}

}

void workshop::lettering_finish ( models::model& made ) {

	models::model_part& part = made.parts.emplace ( );

	part.index_count = made.indices.count ( );
	part.color [ 0 ] = 0.8f;
	part.color [ 1 ] = 0.8f;
	part.color [ 2 ] = 0.82f;
	part.rough = 0.6f;
	models::model_tangents ( made, 0, 0 );
	models::model_bounds ( made );

}

void workshop::lettering_build ( lathe::desk& at, const void* const* parts ) {

	action_context& own = *static_cast < errand_visit* > ( at.self )->at;
	const world::world& in = *own.doc->in;
	const lathe::text_3d& rule = *static_cast < const lathe::text_3d* > ( parts [ 0 ] );
	stock::text words = lettering_words ( world::cells_text ( in, rule.words ) );
	stock::text path ( world::cells_text ( in, rule.font ) );
	stock::text material ( world::cells_text ( in, rule.material ) );
	stock::text edge_material ( world::cells_text ( in, rule.edge_material ) );
	stock::list < uint8_t > bytes;
	stock::list < lettering_glyph > known;
	stock::list < lettering_line > lines;
	fonts::face font;
	fonts::text_layout made;
	fonts::text_style style;
	models::model faces;
	models::model sides;
	stock::text why;

	if ( words.empty ( ) || !( rule.size > 0.0f ) || !( rule.depth > 0.0f ) )
		return;

	if ( words.size ( ) > LETTERING_MOST ) {

		at.refuse ( "a 3D text holds at most {} letters", LETTERING_MOST );

		return;

	}

	if ( !lettering_font ( path.get ( ), bytes, font ) || font.units_per_em <= 0 ) {

		at.refuse ( "{} is not a font that opens", path.get ( ) );

		return;

	}

	style.size = 1.0f;
	style.line_spacing = rule.spacing > 0.0f ? rule.spacing : 1.0f;
	style.wrap = rule.wrap > 0.0f ? rule.wrap / rule.size : 0.0f;
	fonts::layout_text ( font, words.get ( ), words.size ( ), style, made );
	lettering_lines ( font, rule, made, known, lines );

	for ( const lettering_line& line : lines ) {

		float shift = rule.align == lathe::LETTERS_LEFT ? 0.0f : rule.align == lathe::LETTERS_RIGHT ? -line.width : line.width * -0.5f;

		for ( int32_t i = line.first; i < line.first + line.count; i++ ) {

			const fonts::placed_glyph& one = made.glyphs [ i ];
			engraved_place where;

			where.x = ( one.x + shift ) * rule.size;
			where.y = ( lines.back ( ).y - one.y ) * rule.size;
			where.size = rule.size;
			where.depth = rule.depth;
			where.edge = rule.edge;
			engraving_add ( lettering_form ( font, one.glyph, known ), where, faces, edge_material.empty ( ) ? faces : sides );

		}

		if ( faces.indices.count ( ) + sides.indices.count ( ) > LETTERING_CORNERS_MOST ) {

			at.refuse ( "these letters are too many for one text; split it in two" );

			return;

		}

	}

	if ( faces.indices.empty ( ) )
		return;

	lettering_finish ( faces );

	bool fine = paving_model ( own, at.owner ( ), "letters", "Letters", faces, material.get ( ), rule.solid, why ) != 0;

	if ( fine && !sides.indices.empty ( ) ) {

		lettering_finish ( sides );
		fine = paving_model ( own, at.owner ( ), "edges", "Letter edges", sides, edge_material.get ( ), rule.solid, why ) != 0;

	}

	if ( !fine )
		at.refuse ( "{}", why.get ( ) );

}

bool workshop::lettering_make ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	uint64_t id = journal_create ( doc );
	bool fine = id != 0 && journal_set ( doc, id, "name.value", "\"3D text\"" ) && placing_at ( at, id, given.get ( "x" ), given.get ( "y" ), given.get ( "z" ) ) && journal_add ( doc, id, "text_3d" );

	fine = fine && journal_set ( doc, id, "text_3d.words", actions_quoted ( given.get ( "words" ) ).get ( ) );

	if ( given.get ( "font" ) [ 0 ] )
		fine = fine && journal_set ( doc, id, "text_3d.font", actions_quoted ( given.get ( "font" ) ).get ( ) );

	if ( !fine ) {

		out.message = doc.problem;

		return false;

	}

	at.selection.clear ( );
	at.selection.push ( id );
	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( "the Inspector changes its words, font, depth and edges" );

	return true;

}