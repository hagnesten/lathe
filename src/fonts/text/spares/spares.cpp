#include "fonts/text/spares/spares.h"
#include "fonts/file/tints/tints.h"
#include "fonts/system/system.h"
#include "os/files/font_folders/font_folders.h"
#include "stock/strings/paths/paths.h"

constinit const char* const fonts::spares_names [ SPARES_NAMES ] = {

	"segoeui.ttf", "Nirmala.ttc", "Nirmala.ttf", "LeelawUI.ttf", "ebrima.ttf", "gadugi.ttf", "mmrtext.ttf", "msyh.ttc", "malgun.ttf", "YuGothM.ttc", "seguisym.ttf", "seguiemj.ttf",
	"NotoSans-Regular.ttf", "NotoSansArabic-Regular.ttf", "NotoSansHebrew-Regular.ttf", "NotoSansDevanagari-Regular.ttf", "NotoSansThai-Regular.ttf", "NotoSansCJK-Regular.ttc", "NotoSansSymbols-Regular.ttf", "NotoSansSymbols2-Regular.ttf", "NotoColorEmoji.ttf", "NotoEmoji-Regular.ttf", "DejaVuSans.ttf", "LiberationSans-Regular.ttf", "FreeSans.ttf"

};

constinit const fonts::spare_leaning fonts::spares_leanings [ SPARES_LEANINGS ] = {

	{ "ja", "YuGothM.ttc" },
	{ "ko", "malgun.ttf" },
	{ "zh-CN", "msyh.ttc" }

};

void fonts::spares_lean ( spare_fonts& into, const char* language ) {

	if ( into.leaning == language )
		return;

	into.leaning = stock::text ( language );
	into.favored = -1;
	stock::lookup_clear ( into.found );

	if ( !into.listed )
		spares_list ( into );

	for ( const spare_leaning& one : spares_leanings )
		for ( int32_t i = 0; i < into.fonts.count ( ) && stock::equal ( one.language, language ); i++ )
			if ( stock::equal_folded ( stock::path_name ( into.fonts [ i ].path ).get ( ), one.name ) )
				into.favored = i;

}

void fonts::spares_add ( spare_fonts& into, const stock::text& path ) {

	if ( into.fonts.count ( ) >= SPARES_MOST )
		return;

	into.fonts.push ( spare_font ( ) );
	into.fonts.back ( ).path = path;
	into.fonts.back ( ).id = SPARES_FACE_FIRST + static_cast < uint32_t > ( into.fonts.count ( ) - 1 );

}

void fonts::spares_order ( spare_fonts& into, const stock::list < stock::text >& files ) {

	stock::list < bool > taken;

	into.fonts.clear ( );
	into.listed = true;

	for ( int32_t i = 0; i < files.count ( ); i++ )
		taken.push ( false );

	for ( const char* name : spares_names ) {

		for ( int32_t i = 0; i < files.count ( ); i++ ) {

			if ( taken [ i ] || !stock::equal_folded ( stock::path_name ( files [ i ] ).get ( ), name ) )
				continue;

			taken [ i ] = true;
			spares_add ( into, files [ i ] );

		}

	}

	for ( int32_t i = 0; i < files.count ( ); i++ )
		if ( !taken [ i ] )
			spares_add ( into, files [ i ] );

}

void fonts::spares_list ( spare_fonts& into ) {

	stock::list < stock::text > folders;
	stock::list < stock::text > files;

	os::font_folders ( folders );
	system_files ( folders, files );
	spares_order ( into, files );

}

bool fonts::spares_open ( spare_font& one ) {

	if ( one.tried )
		return one.ready;

	one.tried = true;

	if ( one.file.open ( one.path, os::map_mode::READ ) != os::file_error::NONE || one.file.size <= 0 )
		return false;

	bool opened = face_open ( view { one.file.data, one.file.size }, 0, one.font );

	one.ready = opened && one.font.units_per_em > 0 && !one.font.italic && !one.font.map.symbol && one.font.weight <= SPARES_WEIGHT_MOST;

	if ( !one.ready ) {

		one.font = face ( );
		one.file.close ( );

	}

	return one.ready;

}

int32_t fonts::spares_find ( const face& font, uint32_t code ) {

	if ( !font.spares || code < ' ' )
		return 0;

	spare_fonts& spares = *font.spares;
	int32_t known = stock::lookup_find ( spares.found, code );

	if ( known >= 0 )
		return known;

	if ( !spares.listed )
		spares_list ( spares );

	int32_t found = 0;

	if ( spares.favored >= 0 && spares_open ( spares.fonts [ spares.favored ] ) && face_glyph ( spares.fonts [ spares.favored ].font, code ) != 0 )
		found = spares.favored + 1;

	for ( int32_t i = 0; i < spares.fonts.count ( ) && found == 0; i++ )
		if ( spares_open ( spares.fonts [ i ] ) && face_glyph ( spares.fonts [ i ].font, code ) != 0 )
			found = i + 1;

	stock::lookup_set ( spares.found, code, found );

	return found;

}

int32_t fonts::spares_colored ( const face& font, uint32_t code ) {

	if ( !font.spares || tints_kind ( font, face_glyph ( font, code ) ) != tint_kind::NONE )
		return 0;

	spare_fonts& spares = *font.spares;

	if ( !spares.listed )
		spares_list ( spares );

	for ( int32_t i = 0; i < spares.fonts.count ( ); i++ )
		if ( spares_open ( spares.fonts [ i ] ) && tints_kind ( spares.fonts [ i ].font, face_glyph ( spares.fonts [ i ].font, code ) ) != tint_kind::NONE )
			return i + 1;

	return 0;

}

const fonts::face& fonts::spares_face ( const face& font, int32_t spare ) {

	if ( spare <= 0 || !font.spares || spare > font.spares->fonts.count ( ) )
		return font;

	return font.spares->fonts [ spare - 1 ].font;

}

uint32_t fonts::spares_face_id ( const face& font, uint32_t face_id, int32_t spare ) {

	if ( spare <= 0 || !font.spares || spare > font.spares->fonts.count ( ) )
		return face_id;

	return font.spares->fonts [ spare - 1 ].id;

}

void fonts::spares_lend ( spare_fonts& into, const face& font, uint32_t id ) {

	into.listed = true;
	into.fonts.push ( spare_font ( ) );

	spare_font& made = into.fonts.back ( );

	made.font = font;
	made.font.spares = nullptr;
	made.id = id;
	made.tried = true;
	made.ready = true;

}