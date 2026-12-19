#include "tests/font_finding_tests/font_finding_tests.h"
#include "fonts/system/system.h"
#include "fonts/builtin/icons/icons.h"
#include "fonts/writing/builder/builder.h"
#include "fonts/raster/coverage/coverage.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/files/font_folders/font_folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::finding_font ( const char* family, const char* style, int32_t weight, bool mono, stock::list < uint8_t >& out ) {

	fonts::font_builder made;
	const uint32_t codes [ 8 ] = { 'A', 'a', 'z', 'i', 'l', 'm', 'W', '0' };
	const int32_t widths [ 8 ] = { 640, 560, 520, 260, 260, 880, 940, 560 };

	out.clear ( );
	made.family = stock::text ( family );
	made.style = stock::text ( style );
	made.weight = weight;
	fonts::builder_add_glyph ( made, 500 );

	for ( int32_t i = 0; i < 8; i++ ) {

		int32_t wide = mono ? 600 : widths [ i ];
		int32_t glyph = fonts::builder_add_glyph ( made, wide );

		fonts::builder_rectangle ( made.glyphs [ glyph ], 40, 0, wide - 40, 700 );
		fonts::builder_map ( made, codes [ i ], static_cast < uint32_t > ( glyph ) );

	}

	return fonts::builder_write ( made, out );

}

bool tests::finding_save ( const stock::text& root, const char* name, const stock::list < uint8_t >& bytes ) {

	stock::text path = stock::path_join ( root, name );
	stock::text folder = stock::path_parent ( path );
	stock::list < stock::text > parts;
	stock::text made = root;
	stock::text inside;

	if ( stock::path_relative_to ( folder, root, inside ) ) {

		stock::path_split ( inside, 0, parts );

		for ( const stock::text& part : parts ) {

			made = stock::path_join ( made, part );

			if ( !os::file_is_folder ( made ) )
				os::folder_create ( made );

		}

	}

	return os::file_save ( path, bytes ) == os::file_error::NONE;

}

bool tests::finding_save_text ( const stock::text& root, const char* name, const char* words ) {

	stock::list < uint8_t > bytes;

	bytes.add ( reinterpret_cast < const uint8_t* > ( words ), stock::length ( words ) );

	return finding_save ( root, name, bytes );

}

void tests::font_config_reads_folders_includes_and_prefixes ( check& report ) {

	const char* source = "<?xml version=\"1.0\"?>\n<!DOCTYPE fontconfig SYSTEM \"urn:fontconfig:fonts.dtd\">\n<!-- system folders -->\n<fontconfig>\n\t<dir>/usr/share/fonts</dir>\n\t<dir>  /opt/spaced/fonts  </dir>\n\t<dir>/usr/share/fonts/</dir>\n\t<dir prefix=\"xdg\">fonts</dir>\n\t<dir>~/.fonts</dir>\n\t<dir prefix=\"relative\">beside</dir>\n\t<dir>no/prefix/here</dir>\n\t<dir prefix=\"cwd\">here/too</dir>\n\t<dir>~elsewhere/fonts</dir>\n\t<dir>/opt/fish &amp; chips</dir>\n\t<cachedir>/var/cache/fontconfig</cachedir>\n\t<match target=\"pattern\"><edit name=\"dpi\"><double>96</double></edit></match>\n\t<include ignore_missing=\"yes\">conf.d</include>\n\t<include ignore_missing=\"yes\" prefix=\"xdg\">fontconfig/fonts.conf</include>\n\t<include>~/.fonts.conf</include>\n\t<include>/etc/fonts/local.conf</include>\n</fontconfig>\n";
	os::font_places places;
	stock::list < stock::text > folders;
	stock::list < stock::text > includes;

	places.home = stock::text ( "/home/someone" );
	places.data_home = stock::text ( "/home/someone/.local/share" );
	places.config_home = stock::text ( "/home/someone/.config" );
	os::font_config_read ( source, stock::length ( source ), stock::text ( "/etc/fonts/fonts.conf" ), places, folders, includes );

	if ( !report.same ( folders.count ( ), 6, "six folders: the duplicate, the bare relative one, the cwd one and another user's are left out" ) )
		return;

	report.same ( folders [ 0 ], "/usr/share/fonts", "an absolute folder is kept as written" );
	report.same ( folders [ 1 ], "/opt/spaced/fonts", "blanks around a folder are trimmed" );
	report.same ( folders [ 2 ], "/home/someone/.local/share/fonts", "the xdg prefix starts from the data home" );
	report.same ( folders [ 3 ], "/home/someone/.fonts", "a tilde starts from the home folder" );
	report.same ( folders [ 4 ], "/etc/fonts/beside", "the relative prefix starts beside the file" );
	report.same ( folders [ 5 ], "/opt/fish & chips", "entities in a folder are decoded" );

	if ( !report.same ( includes.count ( ), 4, "four includes" ) )
		return;

	report.same ( includes [ 0 ], "/etc/fonts/conf.d", "an include without a prefix starts beside the file" );
	report.same ( includes [ 1 ], "/home/someone/.config/fontconfig/fonts.conf", "the xdg prefix starts an include from the config home" );
	report.same ( includes [ 2 ], "/home/someone/.fonts.conf", "a tilde include starts from home" );
	report.same ( includes [ 3 ], "/etc/fonts/local.conf", "an absolute include is kept" );

	folders.clear ( );
	includes.clear ( );
	places.home = stock::text ( );
	os::font_config_read ( source, stock::length ( source ), stock::text ( "/etc/fonts/fonts.conf" ), places, folders, includes );
	report.expect ( !folders.has ( stock::text ( "/home/someone/.fonts" ) ) && folders.count ( ) == 5, "without a home a tilde folder is left out" );

	const char* wrong = "<fonts><dir>/not/fontconfig</dir></fonts>";
	const char* broken = "<fontconfig><dir>/half";

	folders.clear ( );
	os::font_config_read ( wrong, stock::length ( wrong ), stock::text ( "/etc/fonts/fonts.conf" ), places, folders, includes );
	os::font_config_read ( broken, stock::length ( broken ), stock::text ( "/etc/fonts/fonts.conf" ), places, folders, includes );
	os::font_config_read ( nullptr, 0, stock::text ( "/etc/fonts/fonts.conf" ), places, folders, includes );
	report.same ( folders.count ( ), 0, "a file that is not fontconfig, a broken one and an empty one give no folders" );

}

void tests::font_config_walk_follows_includes_once_in_order ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-font-config", root ) == os::file_error::NONE, "a scratch folder is made" ) )
		return;

	stock::text first = stock::path_join ( root, "first" );
	stock::text second = stock::path_join ( root, "second" );
	stock::text third = stock::path_join ( root, "third" );
	stock::writer top;
	stock::writer ten;
	stock::writer twenty;

	top.add ( "<fontconfig><dir>" ).add ( first ).add ( "</dir><include ignore_missing=\"yes\">conf.d</include><include>fonts.conf</include><include ignore_missing=\"yes\">missing.conf</include></fontconfig>" );
	ten.add ( "<fontconfig><dir>" ).add ( second ).add ( "</dir><dir>" ).add ( first ).add ( "</dir></fontconfig>" );
	twenty.add ( "<fontconfig><dir>" ).add ( third ).add ( "</dir><include>../fonts.conf</include></fontconfig>" );

	bool made = finding_save_text ( root, "fonts.conf", top.get ( ) ) && finding_save_text ( root, "conf.d/20-later.conf", twenty.get ( ) ) && finding_save_text ( root, "conf.d/10-sooner.conf", ten.get ( ) );

	made = made && finding_save_text ( root, "conf.d/README", "<fontconfig><dir>/never/read</dir></fontconfig>" ) && finding_save_text ( root, "conf.d/no-digit.conf", "<fontconfig><dir>/never/either</dir></fontconfig>" );
	made = made && finding_save_text ( root, "conf.d/30-other.conf.bak", "<fontconfig><dir>/never/at/all</dir></fontconfig>" );

	if ( report.expect ( made, "the config files are written" ) ) {

		os::font_places places;
		stock::list < stock::text > folders;
		stock::list < stock::text > seen;

		os::font_config_walk ( stock::path_join ( root, "fonts.conf" ), places, 0, folders, seen );

		if ( report.same ( folders.count ( ), 3, "three folders, each once, though the files include each other" ) ) {

			report.same ( folders [ 0 ], stock::path_normalize ( first ).get ( ), "the file's own folder comes first" );
			report.same ( folders [ 1 ], stock::path_normalize ( second ).get ( ), "then the included folder's files in sorted order" );
			report.same ( folders [ 2 ], stock::path_normalize ( third ).get ( ), "and the later file last" );

		}

		report.expect ( !folders.has ( stock::text ( "/never/read" ) ) && !folders.has ( stock::text ( "/never/either" ) ) && !folders.has ( stock::text ( "/never/at/all" ) ), "only files that start with a digit and end in .conf are read from a folder" );

	}

	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE && !os::file_exists ( root ), "the scratch folder is removed" );

}

void tests::font_files_are_listed_once_with_font_extensions ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-font-files", root ) == os::file_error::NONE, "a scratch folder is made" ) )
		return;

	stock::list < uint8_t > bytes;

	finding_font ( "Lathe Test", "Regular", 400, false, bytes );

	bool made = finding_save ( root, "a.ttf", bytes ) && finding_save ( root, "B.OTF", bytes ) && finding_save ( root, "deep/er/c.ttc", bytes ) && finding_save ( root, "deep/d.otc", bytes );

	made = made && finding_save ( root, "deep/e.ttf.txt", bytes ) && finding_save ( root, "f.woff2", bytes ) && finding_save ( root, "g", bytes ) && finding_save ( root, "deep/er/h.pfb", bytes );

	if ( report.expect ( made, "the files are written" ) ) {

		stock::list < stock::text > folders;
		stock::list < stock::text > files;
		stock::list < stock::text > twice;

		folders.push ( root );
		fonts::system_files ( folders, files );
		report.same ( files.count ( ), 4, "four font files by extension, in any case, in nested folders" );
		report.expect ( files.has ( stock::path_join ( root, "deep/er/c.ttc" ) ) && files.has ( stock::path_join ( root, "B.OTF" ) ), "the paths are full" );

		folders.push ( stock::path_join ( root, "deep" ) );
		folders.push ( root );
		fonts::system_files ( folders, twice );
		report.same ( twice.count ( ), 4, "a folder inside another listed one, or listed twice, adds nothing" );

		folders.clear ( );
		folders.push ( stock::path_join ( root, "missing" ) );
		fonts::system_files ( folders, files );
		report.same ( files.count ( ), 0, "a missing folder gives no files" );

	}

	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE && !os::file_exists ( root ), "the scratch folder is removed" );

}

void tests::system_fonts_are_picked_by_family_then_style ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-font-pick", root ) == os::file_error::NONE, "a scratch folder is made" ) )
		return;

	stock::list < uint8_t > bytes;
	stock::list < stock::list < uint8_t > > parts;
	stock::list < uint8_t > joined;
	bool made = true;

	made = made && finding_font ( "Lathe Odd Sans", "Regular", 400, false, bytes ) && finding_save ( root, "one/odd-sans.ttf", bytes );
	made = made && finding_font ( "Lathe Odd Serif", "Regular", 400, false, bytes ) && finding_save ( root, "one/odd-serif.otf", bytes );
	made = made && finding_font ( "Lathe Grid Mono", "Bold", 700, true, bytes ) && finding_save ( root, "one/grid-mono-bold.ttf", bytes );
	made = made && finding_font ( "Lathe Grid Mono", "Regular", 400, true, bytes ) && finding_save ( root, "one/grid-mono.ttf", bytes );
	made = made && finding_font ( "DejaVu Sans", "Bold", 700, false, bytes ) && finding_save ( root, "two/deep/DejaVuSans-Bold.ttf", bytes );
	made = made && finding_font ( "DejaVu Sans", "Condensed", 400, false, bytes ) && finding_save ( root, "two/deep/DejaVuSansCondensed.ttf", bytes );
	made = made && finding_font ( "DejaVu Sans", "Book", 400, false, bytes ) && finding_save ( root, "two/deep/DejaVuSans.ttf", bytes );
	made = made && finding_font ( "DejaVu Sans Mono", "Book", 400, true, bytes ) && finding_save ( root, "two/deep/DejaVuSansMono.ttf", bytes );
	made = made && finding_font ( "Noto Sans", "Italic", 400, false, bytes ) && finding_save ( root, "two/NotoSans-Italic.ttf", bytes );
	made = made && finding_font ( "Inter", "Regular", 400, false, bytes ) && finding_save ( root, "three/inter.txt", bytes );
	made = made && finding_font ( "Ubuntu", "Bold", 700, false, parts.emplace ( ) ) && finding_font ( "Ubuntu", "Regular", 400, false, parts.emplace ( ) );
	made = made && fonts::builder_collection ( parts, joined ) && finding_save ( root, "three/UBUNTU.TTC", joined );

	stock::list < uint8_t > cut;

	cut.add ( joined.data ( ), 40 );
	made = made && finding_save ( root, "three/broken.ttf", cut ) && finding_save_text ( root, "three/empty.otf", "" ) && finding_save_text ( root, "three/words.ttf", "not a font at all" );

	if ( report.expect ( made, "the fonts are built and written" ) ) {

		stock::list < stock::text > folders;
		fonts::system_face text;
		fonts::system_face code;

		folders.push ( stock::path_join ( root, "one" ) );
		report.expect ( fonts::system_find ( folders, fonts::system_role::TEXT, text ) && text.family == "Lathe Odd Sans", "with no known family, a sans face is the text font" );
		report.expect ( fonts::system_find ( folders, fonts::system_role::CODE, code ) && code.family == "Lathe Grid Mono" && code.style == "Regular", "a face with even advances is the code font, regular before bold" );

		folders.push ( stock::path_join ( root, "two" ) );
		report.expect ( fonts::system_find ( folders, fonts::system_role::TEXT, text ) && text.family == "DejaVu Sans" && text.style == "Book", "a known family wins, and its plain face beats bold, condensed and a better family's italic" );
		report.expect ( text.path == stock::path_join ( root, "two/deep/DejaVuSans.ttf" ), "the face is found in a nested folder" );
		report.expect ( fonts::system_find ( folders, fonts::system_role::CODE, code ) && code.family == "DejaVu Sans Mono", "a known monospace family is the code font" );

		folders.push ( stock::path_join ( root, "three" ) );
		report.expect ( fonts::system_find ( folders, fonts::system_role::TEXT, text ) && text.family == "Ubuntu" && text.index == 1, "a better family inside a collection is picked by its face index" );
		report.expect ( text.path == stock::path_join ( root, "three/UBUNTU.TTC" ), "the collection's path is kept" );

		fonts::face opened;
		stock::list < uint8_t > held;

		report.expect ( fonts::system_load ( text, held, opened ) && fonts::face_style ( opened ) == "Regular" && fonts::face_family ( opened ) == "Ubuntu", "the picked face loads with its own names" );

		folders.clear ( );
		folders.push ( stock::path_join ( root, "nothing" ) );
		report.expect ( !fonts::system_find ( folders, fonts::system_role::TEXT, text ) && text.score == 0, "a missing folder finds nothing" );

		folders.clear ( );
		folders.push ( stock::path_join ( root, "three" ) );
		report.expect ( !fonts::system_find ( folders, fonts::system_role::CODE, code ), "with no monospace face there is no code font" );

	}

	report.expect ( os::folder_remove_tree ( root ) == os::file_error::NONE && !os::file_exists ( root ), "the scratch folder is removed" );

}

void tests::system_fonts_on_this_machine_give_text_code_and_icons ( check& report ) {

	stock::list < stock::text > folders;

	os::font_folders ( folders );

	for ( const stock::text& one : folders )
		report.expect ( os::file_is_folder ( one ), "every font folder listed is a folder" );

	stock::list < uint8_t > bytes;
	fonts::face icons;

	report.expect ( fonts::system_icons ( bytes, icons ) && fonts::face_glyph ( icons, SYSTEM_ICON_TEST ) != 0, "there is always an icon font, the system's or Lathe's own" );

	stock::list < stock::text > files;

	fonts::system_files ( folders, files );

	if ( files.empty ( ) ) {

		report.skip ( "this machine has no font files to pick from" );

		return;

	}

	fonts::face text;
	fonts::face code;
	stock::list < uint8_t > text_bytes;
	stock::list < uint8_t > code_bytes;

	report.expect ( fonts::system_text ( text_bytes, text ) && fonts::face_glyph ( text, 'A' ) != 0, "a text font is found among this machine's fonts" );
	report.expect ( !fonts::face_family ( text ).empty ( ), "it has a family name" );

	if ( fonts::system_code ( code_bytes, code ) )
		report.expect ( fonts::face_glyph ( code, 'A' ) != 0 && fonts::system_mono ( code ), "the code font found is monospace" );

}

void tests::icon_font_has_an_outline_for_every_code_inside_the_em ( check& report ) {

	stock::list < uint8_t > bytes;
	stock::list < uint32_t > codes;
	stock::list < uint32_t > glyphs;
	fonts::face icons;

	fonts::icons_codes ( codes );

	if ( !report.expect ( fonts::icons_font_open ( bytes, icons ), "Lathe's icon font is built and opens" ) )
		return;

	report.same ( codes.count ( ), 32, "it holds the 32 icons the system icon font would give" );
	report.same ( icons.units_per_em, ICONS_UNITS, "its em" );
	report.same ( icons.ascender, ICONS_UNITS, "the ascender is the em, so an icon fills its line" );
	report.same ( icons.descender, 0, "and nothing hangs below" );
	report.same ( fonts::face_family ( icons ), "Lathe Icons", "its family" );

	int32_t inside = 0;
	int32_t drawn = 0;
	int32_t full = 0;

	for ( uint32_t code : codes ) {

		uint32_t glyph = fonts::face_glyph ( icons, code );
		fonts::outline shape;

		if ( glyph == 0 || glyphs.has ( glyph ) )
			continue;

		glyphs.push ( glyph );

		if ( fonts::face_glyph_metrics ( icons, glyph ).advance == ICONS_UNITS )
			full++;

		if ( !fonts::face_outline ( icons, glyph, shape ) || shape.empty ( ) )
			continue;

		drawn++;

		fonts::extent box = fonts::outline_extent ( shape );

		if ( box.x_least >= 0.0f && box.y_least >= 0.0f && box.x_most <= static_cast < float > ( ICONS_UNITS ) && box.y_most <= static_cast < float > ( ICONS_UNITS ) )
			inside++;

	}

	report.same ( glyphs.count ( ), codes.count ( ), "every code has a glyph of its own" );
	report.same ( drawn, codes.count ( ), "every glyph has an outline" );
	report.same ( inside, codes.count ( ), "every outline stays inside the em" );
	report.same ( full, codes.count ( ), "every icon advances by the em" );
	report.expect ( fonts::face_glyph ( icons, 0xE8B7u ) == 0, "icons the interface draws itself are left out" );

}

void tests::icon_font_strokes_land_on_whole_pixels ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face icons;
	fonts::raster_work work;
	fonts::coverage add;
	fonts::coverage ring;

	if ( !report.expect ( fonts::icons_font_open ( bytes, icons ), "Lathe's icon font opens" ) )
		return;

	if ( !report.expect ( fonts::raster_glyph ( icons, fonts::face_glyph ( icons, 0xE710u ), 16.0f, 0.0f, work, add ), "the plus is drawn at 16 pixels" ) )
		return;

	auto at = [ & ] ( const fonts::coverage& made, int32_t x, int32_t y ) -> int32_t {

		int32_t column = x - made.left;
		int32_t row = y - 16 - made.top;

		if ( column < 0 || row < 0 || column >= made.width || row >= made.height )
			return 0;

		return made.values [ row * made.width + column ];

	};

	int32_t solid = 0;
	int32_t clear = 0;

	for ( int32_t y = 3; y <= 11; y++ ) {

		solid += at ( add, 7, y ) >= 250 ? 1 : 0;
		clear += at ( add, 6, y ) <= 4 && at ( add, 8, y ) <= 4 && y != 7 ? 1 : 0;

	}

	report.same ( solid, 9, "the upright stroke fills one whole column of pixels" );
	report.same ( clear, 8, "and leaves its neighbors empty" );
	report.expect ( at ( add, 3, 7 ) >= 250 && at ( add, 11, 7 ) >= 250 && at ( add, 3, 6 ) <= 4 && at ( add, 3, 8 ) <= 4, "the crossing stroke fills one whole row" );
	report.expect ( at ( add, 0, 7 ) <= 4 && at ( add, 15, 7 ) <= 4 && at ( add, 7, 15 ) <= 4, "the em's edge stays empty" );

	if ( !report.expect ( fonts::raster_glyph ( icons, fonts::face_glyph ( icons, 0xE7C8u ), 16.0f, 0.0f, work, ring ), "the record mark is drawn" ) )
		return;

	report.expect ( at ( ring, 7, 7 ) >= 250 && at ( ring, 7, 3 ) <= 40 && at ( ring, 7, 1 ) >= 180, "a ring keeps its hole while a dot sits inside" );

}

void tests::font_finding_tests ( suite& into ) {

	into.add ( "font_config_reads_folders_includes_and_prefixes", font_config_reads_folders_includes_and_prefixes );
	into.add ( "font_config_walk_follows_includes_once_in_order", font_config_walk_follows_includes_once_in_order );
	into.add ( "font_files_are_listed_once_with_font_extensions", font_files_are_listed_once_with_font_extensions );
	into.add ( "system_fonts_are_picked_by_family_then_style", system_fonts_are_picked_by_family_then_style );
	into.add ( "system_fonts_on_this_machine_give_text_code_and_icons", system_fonts_on_this_machine_give_text_code_and_icons );
	into.add ( "icon_font_has_an_outline_for_every_code_inside_the_em", icon_font_has_an_outline_for_every_code_inside_the_em );
	into.add ( "icon_font_strokes_land_on_whole_pixels", icon_font_strokes_land_on_whole_pixels );

}