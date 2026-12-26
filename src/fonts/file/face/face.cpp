#include "fonts/file/face/face.h"
#include "fonts/file/kern/kern.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

uint32_t fonts::face_version ( const view& file, int64_t at ) {

	uint32_t version = file.u32 ( at );

	if ( !file.holds ( at, 12 ) )
		return 0;

	if ( version == 0x00010000u || version == tag ( "OTTO" ) || version == tag ( "true" ) )
		return version;

	return 0;

}

int32_t fonts::face_count ( const view& file ) {

	if ( file.u32 ( 0 ) == tag ( "ttcf" ) ) {

		int64_t count = file.u32 ( 8 );

		if ( !file.holds ( 12, count * 4 ) )
			return 0;

		return static_cast < int32_t > ( stock::min ( count, static_cast < int64_t > ( 65536 ) ) );

	}

	return face_version ( file, 0 ) != 0 ? 1 : 0;

}

fonts::view fonts::face_table ( const view& file, int64_t directory, uint32_t name ) {

	int64_t count = file.u16 ( directory + 4 );

	if ( count > FACE_TABLES_MOST || !file.holds ( directory + 12, count * 16 ) )
		return view ( );

	for ( int64_t i = 0; i < count; i++ ) {

		int64_t at = directory + 12 + i * 16;

		if ( file.u32 ( at ) == name )
			return file.part ( file.u32 ( at + 8 ), file.u32 ( at + 12 ) );

	}

	return view ( );

}

bool fonts::face_open ( const view& file, int32_t index, face& out ) {

	int64_t directory = 0;

	out = face ( );
	out.file = file;

	if ( file.u32 ( 0 ) == tag ( "ttcf" ) ) {

		if ( index < 0 || index >= face_count ( file ) )
			return false;

		directory = file.u32 ( 12 + static_cast < int64_t > ( index ) * 4 );

	} else if ( index != 0 ) {

		return false;

	}

	if ( face_version ( file, directory ) == 0 )
		return false;

	out.head = face_table ( file, directory, tag ( "head" ) );
	out.hhea = face_table ( file, directory, tag ( "hhea" ) );
	out.maxp = face_table ( file, directory, tag ( "maxp" ) );
	out.os2 = face_table ( file, directory, tag ( "OS/2" ) );
	out.names = face_table ( file, directory, tag ( "name" ) );
	out.cmap = face_table ( file, directory, tag ( "cmap" ) );
	out.hmtx = face_table ( file, directory, tag ( "hmtx" ) );
	out.loca = face_table ( file, directory, tag ( "loca" ) );
	out.glyf = face_table ( file, directory, tag ( "glyf" ) );
	out.cff = face_table ( file, directory, tag ( "CFF" ) );
	out.kern = face_table ( file, directory, tag ( "kern" ) );
	out.post = face_table ( file, directory, tag ( "post" ) );
	out.vhea = face_table ( file, directory, tag ( "vhea" ) );
	out.vmtx = face_table ( file, directory, tag ( "vmtx" ) );
	out.gsub = face_table ( file, directory, tag ( "GSUB" ) );
	out.gpos = face_table ( file, directory, tag ( "GPOS" ) );
	out.gdef = face_table ( file, directory, tag ( "GDEF" ) );

	if ( !out.head.holds ( 0, 54 ) || !out.maxp.holds ( 0, 6 ) || !out.hhea.holds ( 0, 36 ) )
		return false;

	out.units_per_em = out.head.u16 ( 18 );
	out.glyph_count = out.maxp.u16 ( 4 );

	if ( out.units_per_em < 16 || out.units_per_em > 16384 || out.glyph_count == 0 )
		return false;

	out.x_least = out.head.i16 ( 36 );
	out.y_least = out.head.i16 ( 38 );
	out.x_most = out.head.i16 ( 40 );
	out.y_most = out.head.i16 ( 42 );
	out.bold = ( out.head.u16 ( 44 ) & 1 ) != 0;
	out.italic = ( out.head.u16 ( 44 ) & 2 ) != 0;
	out.ascender = out.hhea.i16 ( 4 );
	out.descender = out.hhea.i16 ( 6 );
	out.line_gap = out.hhea.i16 ( 8 );
	out.horizontal_count = static_cast < int32_t > ( stock::min ( static_cast < int64_t > ( stock::min ( static_cast < int32_t > ( out.hhea.u16 ( 34 ) ), out.glyph_count ) ), out.hmtx.size / 4 ) );

	if ( out.os2.holds ( 0, 78 ) ) {

		uint32_t selection = out.os2.u16 ( 62 );

		out.weight = out.os2.u16 ( 4 );
		out.italic = ( selection & FACE_ITALIC ) != 0;
		out.bold = ( selection & FACE_BOLD ) != 0;

		if ( ( selection & FACE_USE_TYPO_METRICS ) || ( out.ascender == 0 && out.descender == 0 ) ) {

			out.ascender = out.os2.i16 ( 68 );
			out.descender = out.os2.i16 ( 70 );
			out.line_gap = out.os2.i16 ( 72 );

		}

		if ( out.ascender == 0 && out.descender == 0 ) {

			out.ascender = out.os2.u16 ( 74 );
			out.descender = -static_cast < int32_t > ( out.os2.u16 ( 76 ) );

		}

		if ( out.os2.u16 ( 0 ) >= 2 && out.os2.holds ( 0, 90 ) ) {

			out.x_height = out.os2.i16 ( 86 );
			out.cap_height = out.os2.i16 ( 88 );

		}

	}

	if ( out.post.holds ( 0, 16 ) ) {

		out.italic_angle = out.post.fixed ( 4 );
		out.underline_position = out.post.i16 ( 8 );
		out.underline_thickness = out.post.i16 ( 10 );
		out.fixed_pitch = out.post.u32 ( 12 ) != 0;

	}

	if ( out.vhea.holds ( 0, 36 ) )
		out.vertical_count = static_cast < int32_t > ( stock::min ( static_cast < int64_t > ( stock::min ( static_cast < int32_t > ( out.vhea.u16 ( 34 ) ), out.glyph_count ) ), out.vmtx.size / 4 ) );

	cmap_open ( out.cmap, out.map );

	if ( !out.glyf.empty ( ) && !out.loca.empty ( ) ) {

		out.glyphs.loca = out.loca;
		out.glyphs.glyf = out.glyf;
		out.glyphs.long_offsets = out.head.i16 ( 50 ) == 1;
		out.glyphs.glyph_count = out.glyph_count;

	} else if ( !out.cff.empty ( ) ) {

		out.has_cff = cff_open ( out.cff, out.charstrings );

	}

	return true;

}

const char* fonts::face_problem ( const view& file ) {

	face opened;

	if ( file.u32 ( 0 ) == tag ( "wOFF" ) || file.u32 ( 0 ) == tag ( "wOF2" ) )
		return "it is a web font (WOFF); Lathe reads the TTF or OTF it was made from";

	if ( file.u32 ( 0 ) == tag ( "typ1" ) || file.u32 ( 0 ) == 0x25215053u || file.u16 ( 0 ) == 0x8001 )
		return "it is a PostScript Type 1 font; Lathe reads TTF, OTF, TTC and OTC";

	if ( face_version ( file, 0 ) == 0 && file.u32 ( 0 ) != tag ( "ttcf" ) )
		return "it is not a font Lathe reads; it takes TTF, OTF, TTC and OTC";

	if ( !face_open ( file, 0, opened ) )
		return "the font is damaged or cut short";

	if ( opened.has_cff || opened.glyphs.glyph_count > 0 )
		return nullptr;

	int64_t directory = file.u32 ( 0 ) == tag ( "ttcf" ) ? file.u32 ( 12 ) : 0;

	if ( !face_table ( file, directory, tag ( "CFF2" ) ).empty ( ) )
		return "its letters are variable PostScript curves (CFF2), which Lathe does not read; use the font's TrueType or static files";

	if ( !face_table ( file, directory, tag ( "CBDT" ) ).empty ( ) || !face_table ( file, directory, tag ( "sbix" ) ).empty ( ) )
		return "its letters are pictures, which Lathe does not draw; it needs a font with outlines";

	return "the font has no outlines Lathe can read";

}

uint32_t fonts::face_glyph ( const face& font, uint32_t code, uint32_t selector ) {

	uint32_t glyph = cmap_glyph ( font.map, code, selector );

	return glyph < static_cast < uint32_t > ( font.glyph_count ) ? glyph : 0;

}

fonts::glyph_metrics fonts::face_glyph_metrics ( const face& font, uint32_t glyph ) {

	glyph_metrics made;

	if ( glyph >= static_cast < uint32_t > ( font.glyph_count ) )
		return made;

	int64_t index = glyph;
	int64_t count = font.horizontal_count;

	if ( count > 0 ) {

		made.advance = font.hmtx.u16 ( stock::min ( index, count - 1 ) * 4 );
		made.left_bearing = index < count ? font.hmtx.i16 ( index * 4 + 2 ) : font.hmtx.i16 ( count * 4 + ( index - count ) * 2 );

	}

	count = font.vertical_count;

	if ( count > 0 ) {

		made.vertical_advance = font.vmtx.u16 ( stock::min ( index, count - 1 ) * 4 );
		made.top_bearing = index < count ? font.vmtx.i16 ( index * 4 + 2 ) : font.vmtx.i16 ( count * 4 + ( index - count ) * 2 );

	} else {

		int32_t box [ 4 ];

		made.vertical_advance = font.ascender - font.descender;
		made.top_bearing = glyf_box ( font.glyphs, glyph, box ) ? font.ascender - box [ 3 ] : 0;

	}

	return made;

}

bool fonts::face_outline ( const face& font, uint32_t glyph, outline& out ) {

	out.clear ( );

	if ( font.glyphs.glyph_count > 0 )
		return glyf_outline ( font.glyphs, glyph, out );

	if ( font.has_cff ) {

		float width = 0.0f;

		return cff_outline ( font.charstrings, glyph, out, width );

	}

	return false;

}

int32_t fonts::face_kerning ( const face& font, uint32_t left, uint32_t right ) {

	if ( font.kern.empty ( ) )
		return 0;

	return kern_value ( font.kern, left, right );

}

int32_t fonts::face_name_score ( int32_t platform, int32_t encoding, int32_t language ) {

	if ( platform == 3 && ( encoding == 1 || encoding == 10 ) )
		return language == 0x409 ? 6 : 5;

	if ( platform == 0 )
		return 4;

	if ( platform == 1 && encoding == 0 )
		return language == 0 ? 2 : 1;

	return 0;

}

stock::text fonts::face_name ( const face& font, int32_t id ) {

	const view& table = font.names;
	int64_t count = table.u16 ( 2 );
	int64_t storage = table.u16 ( 4 );
	int32_t best = 0;
	view chosen;
	bool wide = false;

	if ( !table.holds ( 6, count * 12 ) )
		return stock::text ( );

	for ( int64_t i = 0; i < count; i++ ) {

		int64_t at = 6 + i * 12;
		int32_t platform = table.u16 ( at );
		int32_t score = face_name_score ( platform, table.u16 ( at + 2 ), table.u16 ( at + 4 ) );
		view found = table.part ( storage + table.u16 ( at + 10 ), table.u16 ( at + 8 ) );

		if ( table.u16 ( at + 6 ) != id || score <= best || found.empty ( ) )
			continue;

		best = score;
		chosen = found;
		wide = platform != 1;

	}

	stock::writer made;

	if ( !wide ) {

		for ( int64_t i = 0; i < chosen.size; i++ )
			made.code ( chosen.u8 ( i ) < 128 ? chosen.u8 ( i ) : 0xFFFDu );

		return made.take ( );

	}

	for ( int64_t i = 0; i + 1 < chosen.size; i += 2 ) {

		uint32_t code = chosen.u16 ( i );

		if ( code >= 0xD800 && code < 0xDC00 && i + 3 < chosen.size ) {

			uint32_t low = chosen.u16 ( i + 2 );

			if ( low >= 0xDC00 && low < 0xE000 ) {

				code = 0x10000 + ( ( code - 0xD800 ) << 10 ) + ( low - 0xDC00 );
				i += 2;

			}

		}

		if ( code >= 0xD800 && code < 0xE000 )
			code = 0xFFFDu;

		made.code ( code );

	}

	return made.take ( );

}

stock::text fonts::face_family ( const face& font ) {

	stock::text found = face_name ( font, FACE_NAME_TYPOGRAPHIC_FAMILY );

	return found.empty ( ) ? face_name ( font, FACE_NAME_FAMILY ) : found;

}

stock::text fonts::face_style ( const face& font ) {

	stock::text found = face_name ( font, FACE_NAME_TYPOGRAPHIC_STYLE );

	return found.empty ( ) ? face_name ( font, FACE_NAME_STYLE ) : found;

}