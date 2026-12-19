#include "fonts/system/system.h"
#include "fonts/builtin/icons/icons.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/files/font_folders/font_folders.h"
#include "os/files/mapping/mapping.h"
#include "stock/strings/paths/paths.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const fonts::system_text_families [ SYSTEM_TEXT_FAMILIES ] = { "Segoe UI", "Inter", "Noto Sans", "Ubuntu Sans", "Open Sans", "Cantarell", "Ubuntu", "Roboto", "Source Sans 3", "Source Sans Pro", "Fira Sans", "IBM Plex Sans", "Lato", "Liberation Sans", "Arimo", "DejaVu Sans", "Droid Sans", "FreeSans" };

constinit const char* const fonts::system_code_families [ SYSTEM_CODE_FAMILIES ] = { "Consolas", "JetBrains Mono", "Source Code Pro", "Fira Mono", "Fira Code", "IBM Plex Mono", "Noto Sans Mono", "Ubuntu Sans Mono", "DejaVu Sans Mono", "Hack", "Liberation Mono", "Cousine", "Ubuntu Mono", "Inconsolata", "Droid Sans Mono", "Nimbus Mono PS", "FreeMono" };

constinit const char* const fonts::system_plain_styles [ SYSTEM_PLAIN_STYLES ] = { "Regular", "Book", "Normal", "Roman", "Text" };

constinit const char* const fonts::system_odd_styles [ SYSTEM_ODD_STYLES ] = { "Italic", "Oblique", "Condensed", "Narrow", "Expanded", "Compressed", "Extended", "Semi" };

bool fonts::system_open ( const char* file, stock::list < uint8_t >& bytes, face& out ) {

	stock::text folder;

	if ( os::folder_fonts ( folder ) != os::file_error::NONE )
		return false;

	if ( os::file_load ( stock::path_join ( folder, file ), bytes ) != os::file_error::NONE )
		return false;

	return face_open ( view { bytes.data ( ), bytes.count ( ) }, 0, out );

}

bool fonts::system_text ( stock::list < uint8_t >& bytes, face& out ) {

	if ( system_open ( SYSTEM_TEXT_FILE, bytes, out ) && face_glyph ( out, 'A' ) != 0 )
		return true;

	return system_search ( system_role::TEXT, bytes, out );

}

bool fonts::system_code ( stock::list < uint8_t >& bytes, face& out ) {

	if ( system_open ( SYSTEM_CODE_FILE, bytes, out ) && face_glyph ( out, 'A' ) != 0 )
		return true;

	return system_search ( system_role::CODE, bytes, out );

}

bool fonts::system_icons ( stock::list < uint8_t >& bytes, face& out ) {

	if ( system_open ( SYSTEM_ICONS_FILE, bytes, out ) && face_glyph ( out, SYSTEM_ICON_TEST ) != 0 )
		return true;

	bytes.clear ( );

	if ( system_open ( SYSTEM_ICONS_OLDER_FILE, bytes, out ) && face_glyph ( out, SYSTEM_ICON_TEST ) != 0 )
		return true;

	return icons_font_open ( bytes, out ) && face_glyph ( out, SYSTEM_ICON_TEST ) != 0;

}

bool fonts::system_search ( system_role role, stock::list < uint8_t >& bytes, face& out ) {

	stock::list < stock::text > folders;
	system_face chosen;

	bytes.clear ( );
	out = face ( );
	os::font_folders ( folders );

	return system_find ( folders, role, chosen ) && system_load ( chosen, bytes, out );

}

bool fonts::system_font_file ( const stock::text& name ) {

	stock::text extension = stock::path_extension ( name );

	return stock::equal_folded ( extension.get ( ), "ttf" ) || stock::equal_folded ( extension.get ( ), "otf" ) || stock::equal_folded ( extension.get ( ), "ttc" ) || stock::equal_folded ( extension.get ( ), "otc" );

}

void fonts::system_files ( const stock::list < stock::text >& folders, stock::list < stock::text >& out ) {

	stock::list < stock::text > pending = folders;

	out.clear ( );

	for ( int32_t at = 0; at < pending.count ( ) && out.count ( ) < SYSTEM_FILES_MOST; at++ ) {

		if ( at < folders.count ( ) && system_inside ( folders, at ) )
			continue;

		stock::list < os::folder_entry > entries;
		stock::text folder = pending [ at ];

		os::folder_walk ( folder, entries );

		for ( const os::folder_entry& one : entries ) {

			stock::text path = stock::path_join ( folder, one.name );

			if ( one.link && os::file_is_folder ( path ) ) {

				if ( pending.count ( ) < folders.count ( ) + SYSTEM_LINKED_MOST && !pending.has ( path ) )
					pending.push ( path );

				continue;

			}

			if ( !one.folder && system_font_file ( one.name ) && out.count ( ) < SYSTEM_FILES_MOST )
				out.push ( path );

		}

	}

}

bool fonts::system_inside ( const stock::list < stock::text >& folders, int32_t at ) {

	const stock::text& path = folders [ at ];

	for ( int32_t i = 0; i < folders.count ( ); i++ ) {

		const stock::text& other = folders [ i ];

		if ( i == at || other.empty ( ) || other.size ( ) > path.size ( ) || !path.starts ( other.get ( ) ) )
			continue;

		if ( other.size ( ) == path.size ( ) ? i < at : path [ other.size ( ) ] == '/' || other.ends ( "/" ) )
			return true;

	}

	return false;

}

bool fonts::system_mono ( const face& font ) {

	if ( font.fixed_pitch )
		return true;

	if ( font.os2.holds ( 32, 10 ) && font.os2.u8 ( 32 ) == 2 && font.os2.u8 ( 35 ) == 9 )
		return true;

	const uint32_t probes [ 5 ] = { 'i', 'l', 'm', 'W', '0' };
	int32_t advance = -1;

	for ( uint32_t code : probes ) {

		uint32_t glyph = face_glyph ( font, code );
		int32_t wide = glyph != 0 ? face_glyph_metrics ( font, glyph ).advance : 0;

		if ( wide <= 0 || ( advance >= 0 && wide != advance ) )
			return false;

		advance = wide;

	}

	return true;

}

bool fonts::system_describe ( const face& font, system_face& out ) {

	out.family = face_family ( font );
	out.style = face_style ( font );
	out.weight = font.weight;
	out.width = font.os2.holds ( 0, 8 ) ? font.os2.u16 ( 6 ) : 5;
	out.italic = font.italic;
	out.mono = system_mono ( font );
	out.latin = !font.map.symbol && face_glyph ( font, 'A' ) != 0 && face_glyph ( font, 'a' ) != 0 && face_glyph ( font, 'z' ) != 0;

	if ( out.weight >= 1 && out.weight <= 9 )
		out.weight *= 100;

	if ( out.weight <= 0 )
		out.weight = 400;

	if ( out.width < 1 || out.width > 9 )
		out.width = 5;

	return !out.family.empty ( );

}

int32_t fonts::system_score ( const system_face& one, system_role role ) {

	if ( !one.latin || one.family.empty ( ) || one.family [ 0 ] == '.' )
		return 0;

	bool code = role == system_role::CODE;
	const char* const* names = code ? system_code_families : system_text_families;
	int32_t count = code ? SYSTEM_CODE_FAMILIES : SYSTEM_TEXT_FAMILIES;
	int32_t score = 0;

	for ( int32_t i = 0; i < count && score == 0; i++ )
		if ( stock::equal_folded ( one.family.get ( ), names [ i ] ) )
			score = SYSTEM_FAMILY_SCORE + ( count - i ) * SYSTEM_FAMILY_STEP;

	if ( score == 0 && code )
		score = one.mono ? SYSTEM_LIKELY_SCORE : 0;
	else if ( score == 0 && one.mono )
		score = SYSTEM_LAST_SCORE;
	else if ( score == 0 )
		score = stock::contains_folded ( one.family.get ( ), "sans" ) ? SYSTEM_LIKELY_SCORE : SYSTEM_OTHER_SCORE;

	if ( score == 0 )
		return 0;

	score -= stock::abs ( one.weight - 400 ) * SYSTEM_WEIGHT_STEP;
	score -= stock::abs ( one.width - 5 ) * SYSTEM_WIDTH_STEP;

	if ( one.italic )
		score -= SYSTEM_ITALIC_COST;

	for ( const char* plain : system_plain_styles )
		if ( stock::equal_folded ( one.style.get ( ), plain ) )
			score += SYSTEM_PLAIN_GAIN;

	for ( const char* odd : system_odd_styles )
		if ( stock::contains_folded ( one.style.get ( ), odd ) || stock::contains_folded ( one.family.get ( ), odd ) )
			score -= SYSTEM_ODD_COST;

	return stock::max ( score, 1 );

}

void fonts::system_weigh ( const stock::text& path, system_role role, system_face& best ) {

	os::file_map mapped;

	if ( mapped.open ( path, os::map_mode::READ ) != os::file_error::NONE || mapped.size <= 0 )
		return;

	view file { mapped.data, mapped.size };
	int32_t faces = stock::min ( face_count ( file ), SYSTEM_FACES_MOST );

	for ( int32_t index = 0; index < faces; index++ ) {

		face font;
		system_face one;

		if ( !face_open ( file, index, font ) || !system_describe ( font, one ) )
			continue;

		one.score = system_score ( one, role );

		if ( one.score <= best.score )
			continue;

		one.path = path;
		one.index = index;
		best = stock::move ( one );

	}

}

bool fonts::system_find ( const stock::list < stock::text >& folders, system_role role, system_face& out ) {

	stock::list < stock::text > files;

	out = system_face ( );
	system_files ( folders, files );

	for ( const stock::text& path : files )
		system_weigh ( path, role, out );

	return out.score > 0;

}

bool fonts::system_load ( const system_face& chosen, stock::list < uint8_t >& bytes, face& out ) {

	if ( chosen.path.empty ( ) || os::file_load ( chosen.path, bytes ) != os::file_error::NONE )
		return false;

	return face_open ( view { bytes.data ( ), bytes.count ( ) }, chosen.index, out ) && face_glyph ( out, 'A' ) != 0;

}