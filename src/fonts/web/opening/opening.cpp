#include "fonts/web/opening/opening.h"
#include "stock/codecs/brotli/unpacking/unpacking.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/essentials/basics/basics.h"

constinit const char* const fonts::web_names [ WEB_NAMES ] = {

	"cmap", "head", "hhea", "hmtx", "maxp", "name", "OS/2", "post", "cvt", "fpgm", "glyf", "loca", "prep", "CFF", "VORG", "EBDT",
	"EBLC", "gasp", "hdmx", "kern", "LTSH", "PCLT", "VDMX", "vhea", "vmtx", "BASE", "GDEF", "GPOS", "GSUB", "EBSC", "JSTF", "MATH",
	"CBDT", "CBLC", "COLR", "CPAL", "SVG", "sbix", "acnt", "avar", "bdat", "bloc", "bsln", "cvar", "fdsc", "feat", "fmtx", "fvar",
	"gvar", "hsty", "just", "lcar", "mort", "morx", "opbd", "prop", "trak", "Zapf", "Silf", "Glat", "Gloc", "Feat", "Sill"

};

bool fonts::web_is ( const view& file ) {

	return file.u32 ( 0 ) == tag ( "wOFF" ) || file.u32 ( 0 ) == tag ( "wOF2" );

}

bool fonts::web_open_first ( const view& file, stock::list < uint8_t >& out ) {

	int32_t count = file.u16 ( 12 );
	int64_t total = 0;
	stock::list < builder_table > tables;

	if ( count < 1 || count > WEB_TABLES_MOST || !file.holds ( 44, count * 20 ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t entry = 44 + i * 20;
		int64_t packed = file.u32 ( entry + 8 );
		int64_t whole = file.u32 ( entry + 12 );
		view held = file.part ( file.u32 ( entry + 4 ), packed );
		builder_table made;

		made.name = file.u32 ( entry );
		total += whole;

		if ( held.size != packed || packed > whole || total > WEB_BYTES_MOST )
			return false;

		if ( packed == whole )
			made.bytes.add ( held.bytes, static_cast < int32_t > ( held.size ) );
		else if ( stock::inflate_zlib ( held.bytes, held.size, made.bytes, whole ) != stock::inflate_error::NONE || made.bytes.count ( ) != whole )
			return false;

		tables.push ( stock::move ( made ) );

	}

	builder_file ( tables, file.u32 ( 4 ) == tag ( "OTTO" ), out );

	return true;

}

bool fonts::web_tables ( web_stream& from, int32_t count, web_font& made ) {

	int64_t at = 0;
	int64_t total = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		web_table one;
		int32_t flags = static_cast < int32_t > ( from.u8 ( ) );
		int32_t known = flags & 63;
		int32_t way = flags >> 6;

		one.name = known < WEB_NAMES ? tag ( web_names [ known ] ) : from.u32 ( );

		bool shape = one.name == tag ( "glyf" ) || one.name == tag ( "loca" );

		one.changed = shape ? way == 0 : way != 0;
		one.whole = from.packed ( );
		one.size = one.changed ? from.packed ( ) : one.whole;
		one.from = at;
		at += one.size;
		total += one.whole;

		if ( from.cut || at > WEB_BYTES_MOST || total > WEB_BYTES_MOST || ( one.changed && !shape && ( one.name != tag ( "hmtx" ) || way != 1 ) ) || ( shape && way != 0 && way != 3 ) )
			return false;

		made.tables.push ( one );

	}

	return at > 0;

}

const fonts::web_table* fonts::web_find ( const web_font& from, const stock::list < int32_t >& chosen, const char* name ) {

	for ( int32_t each : chosen )
		if ( from.tables [ each ].name == tag ( name ) )
			return &from.tables [ each ];

	return nullptr;

}

bool fonts::web_build ( const web_font& from, const stock::list < int32_t >& chosen, bool cff, stock::list < uint8_t >& out ) {

	const web_table* shapes = web_find ( from, chosen, "glyf" );
	const web_table* places = web_find ( from, chosen, "loca" );
	const web_table* across = web_find ( from, chosen, "hhea" );
	bool rebuilt = shapes && shapes->changed;
	stock::list < builder_table > tables;
	web_glyphs glyphs;

	if ( rebuilt != ( places && places->changed ) || ( rebuilt && !web_glyphs_read ( from.opened.part ( shapes->from, shapes->size ), glyphs ) ) )
		return false;

	for ( int32_t each : chosen ) {

		const web_table& one = from.tables [ each ];
		view held = from.opened.part ( one.from, one.size );
		builder_table made;

		made.name = one.name;

		if ( rebuilt && &one == shapes )
			made.bytes = stock::move ( glyphs.glyf );
		else if ( rebuilt && &one == places )
			made.bytes = stock::move ( glyphs.loca );
		else if ( !one.changed )
			made.bytes.add ( held.bytes, static_cast < int32_t > ( held.size ) );
		else if ( one.name != tag ( "hmtx" ) || !rebuilt || !across || across->changed || !web_widths_read ( held, glyphs.lefts, from.opened.part ( across->from, across->size ).u16 ( 34 ), made.bytes ) )
			return false;

		if ( rebuilt && one.name == tag ( "head" ) && made.bytes.count ( ) >= 54 )
			builder_set_u16 ( made.bytes, 50, 1 );

		tables.push ( stock::move ( made ) );

	}

	builder_file ( tables, cff, out );

	return true;

}

bool fonts::web_open_second ( const view& file, stock::list < uint8_t >& out ) {

	web_font made;
	web_stream from;
	int32_t count = file.u16 ( 12 );
	uint32_t kind = file.u32 ( 4 );

	from.from = file;
	from.at = 48;

	if ( count < 1 || count > WEB_TABLES_MOST || !web_tables ( from, count, made ) )
		return false;

	stock::list < stock::list < int32_t > > fonts;
	stock::list < bool > cff;

	if ( kind == tag ( "ttcf" ) ) {

		from.u32 ( );

		int32_t amount = static_cast < int32_t > ( from.few ( ) );

		if ( amount < 1 || amount > WEB_FONTS_MOST )
			return false;

		for ( int32_t i = 0; i < amount; i++ ) {

			stock::list < int32_t > chosen;
			int32_t tables = static_cast < int32_t > ( from.few ( ) );

			cff.push ( from.u32 ( ) == tag ( "OTTO" ) );

			for ( int32_t k = 0; k < tables; k++ ) {

				chosen.push ( static_cast < int32_t > ( from.few ( ) ) );

				if ( from.cut || chosen.back ( ) >= count || k > count )
					return false;

			}

			fonts.push ( stock::move ( chosen ) );

		}

	} else {

		stock::list < int32_t > chosen;

		for ( int32_t i = 0; i < count; i++ )
			chosen.push ( i );

		cff.push ( kind == tag ( "OTTO" ) );
		fonts.push ( stock::move ( chosen ) );

	}

	view packed = from.take ( file.u32 ( 20 ) );
	int64_t wanted = made.tables.back ( ).from + made.tables.back ( ).size;

	if ( from.cut || !stock::brotli_unpack ( packed.bytes, packed.size, wanted, made.bytes ) || made.bytes.count ( ) != wanted )
		return false;

	made.opened = view { made.bytes.data ( ), wanted };

	stock::list < stock::list < uint8_t > > built;
	int64_t total = 0;

	for ( int32_t i = 0; i < fonts.count ( ); i++ ) {

		stock::list < uint8_t > one;

		if ( !web_build ( made, fonts [ i ], cff [ i ], one ) )
			return false;

		total += one.count ( );

		if ( total > WEB_BYTES_MOST )
			return false;

		built.push ( stock::move ( one ) );

	}

	if ( kind == tag ( "ttcf" ) )
		return builder_collection ( built, out );

	out = stock::move ( built [ 0 ] );

	return true;

}

bool fonts::web_open ( const view& file, stock::list < uint8_t >& out ) {

	out.clear ( );

	return file.u32 ( 0 ) == tag ( "wOFF" ) ? web_open_first ( file, out ) : file.u32 ( 0 ) == tag ( "wOF2" ) && web_open_second ( file, out );

}

bool fonts::web_settle ( stock::list < uint8_t >& bytes ) {

	stock::list < uint8_t > opened;
	view file { bytes.data ( ), bytes.count ( ) };

	if ( !web_is ( file ) )
		return true;

	if ( !web_open ( file, opened ) )
		return false;

	bytes = stock::move ( opened );

	return true;

}