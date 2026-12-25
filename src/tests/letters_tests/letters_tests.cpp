#include "tests/letters_tests/letters_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/cooking_tests/cooking_tests.h"
#include "tests/font_file_tests/font_file_tests.h"
#include "content/cooking/letters/letters.h"
#include "content/cooking/serving/serving.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "play/interface/interface.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

void tests::letters_swaps ( stock::list < uint8_t >& out ) {

	const uint32_t words [ ] = {

		1, 0, 0, 0, 10,
		3, 8, 30, 62,
		1, 0, 1, 8,
		2, 8, 1, 3,
		1, 1, 1,
		4, 0, 1, 8,
		1, 8, 1, 14,
		1, 1, 1,
		1, 4,
		4, 2, 2,
		7, 0, 1, 8,
		1, 2, 0, 8,
		1, 8, 1, 14,
		1, 1, 6,
		1, 5

	};

	out.clear ( );

	for ( uint32_t word : words )
		fonts::builder_u16 ( out, word );

}

void tests::letters_font ( bool cff, bool swaps, stock::list < uint8_t >& out ) {

	fonts::font_builder sample;
	stock::list < uint8_t > table;

	font_sample ( sample, cff );

	if ( swaps ) {

		letters_swaps ( table );
		fonts::builder_table_add ( sample, fonts::tag ( "GSUB" ), table );

	}

	table.fill ( 5000, 7 );
	fonts::builder_table_add ( sample, fonts::tag ( "fpgm" ), table );
	fonts::builder_write ( sample, out );

}

bool tests::letters_cut ( const stock::list < uint8_t >& from, const char* kept, stock::list < uint8_t >& out, fonts::face& font ) {

	stock::list < fonts::trimming_span > wanted;

	content::letters_typed ( stock::text ( kept ), wanted );

	return fonts::trimming_write ( font_view ( from ), wanted, out ) && fonts::face_open ( font_view ( out ), 0, font );

}

bool tests::letters_same ( const fonts::face& one, const fonts::face& other, uint32_t glyph ) {

	fonts::outline first;
	fonts::outline second;

	fonts::face_outline ( one, glyph, first );
	fonts::face_outline ( other, glyph, second );

	bool same = fonts::outline_area ( first ) == fonts::outline_area ( second ) && fonts::face_glyph_metrics ( one, glyph ).advance == fonts::face_glyph_metrics ( other, glyph ).advance;

	return same && fonts::outline_area ( first ) != 0.0f;

}

bool tests::letters_empty ( const fonts::face& font, uint32_t glyph ) {

	fonts::outline shape;

	fonts::face_outline ( font, glyph, shape );

	return fonts::outline_area ( shape ) == 0.0f;

}

void tests::letters_keep_their_shapes ( check& report ) {

	for ( int32_t cff = 0; cff < 2; cff++ ) {

		stock::list < uint8_t > whole;
		stock::list < uint8_t > cut;
		fonts::face before;
		fonts::face after;

		letters_font ( cff == 1, false, whole );
		fonts::face_open ( font_view ( whole ), 0, before );

		if ( !report.expect ( letters_cut ( whole, "EA\xF0\x9F\x98\x80", cut, after ), "a font is cut down to three characters" ) )
			continue;

		report.expect ( cut.count ( ) < whole.count ( ) - 5000, "and is smaller, without its hinting" );
		report.expect ( fonts::face_glyph ( after, 'A' ) == 1 && fonts::face_glyph ( after, 'E' ) == 5 && fonts::face_glyph ( after, 0x1F600 ) == 4 && fonts::face_glyph ( after, 'C' ) == 0 && fonts::face_glyph ( after, 'B' ) == 0, "only the kept characters are found" );
		report.expect ( letters_same ( before, after, 0 ) && letters_same ( before, after, 1 ) && letters_same ( before, after, 5 ) && letters_same ( before, after, 4 ), "with the shapes and widths they had, one made of two others too" );
		report.expect ( letters_empty ( after, 3 ) && fonts::face_family ( after ) == fonts::face_family ( before ) && fonts::face_kerning ( after, 1, 2 ) == -50, "the rest is gone, its name and kerning are not" );

	}

}

void tests::letters_keep_what_they_turn_into ( check& report ) {

	for ( int32_t cff = 0; cff < 2; cff++ ) {

		stock::list < uint8_t > whole;
		stock::list < uint8_t > cut;
		fonts::face before;
		fonts::face font;

		letters_font ( cff == 1, true, whole );
		fonts::face_open ( font_view ( whole ), 0, before );
		report.expect ( letters_cut ( whole, "A", cut, font ) && letters_same ( before, font, 3 ) && letters_empty ( font, 2 ), "a form one glyph can be swapped for is kept with it" );
		report.expect ( letters_cut ( whole, "B", cut, font ) && letters_empty ( font, 3 ) && letters_empty ( font, 4 ), "a ligature is left out when one of its parts is" );
		report.expect ( letters_cut ( whole, "AB", cut, font ) && letters_same ( before, font, 4 ), "and kept when all of them are" );
		report.expect ( letters_cut ( whole, " ", cut, font ) && letters_same ( before, font, 5 ), "tables behind a long offset are followed, and the parts of what they give" );

	}

}

void tests::letters_come_in_sets ( check& report ) {

	const char* names [ 5 ] = { "typed", "english", "western", "latin", "european" };
	int64_t last = 0;
	bool grows = true;

	for ( const char* name : names ) {

		stock::list < fonts::trimming_span > spans;
		int64_t count = 0;

		content::letters_named ( stock::text ( name ), spans );

		for ( const fonts::trimming_span& span : spans )
			count += static_cast < int64_t > ( span.last ) - span.first + 1;

		grows = grows && count > last;
		last = count;

	}

	report.expect ( grows, "each set of characters holds more than the one before it" );

}

void tests::letters_follow_a_font_in_the_game ( check& report ) {

	cooking_bench bench;
	stock::list < uint8_t > whole;
	stock::list < uint8_t > served;
	stock::list < stock::text > paths;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	fonts::face font;
	stock::text why;

	if ( !cooking_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text path = stock::path_join ( bench.game, "art/title.ttf" );

	letters_font ( false, true, whole );
	os::file_save ( path, whole );
	paths.push ( path );
	workshop::actions_builtin ( registry );
	at.game = &opened;
	content::mounting_load ( path, served );
	report.same ( served.count ( ), whole.count ( ), "a font with no settings is loaded as it is" );

	uint64_t stamp = play::interface_fonts_stamp ( paths );
	workshop::action_result done = workshop::actions_command ( registry, at, "import_set files=art kind=font name=letters value=typed" );

	report.expect ( done.fine, done.message.get ( ) );
	done = workshop::actions_command ( registry, at, "import_set files=art/title.ttf name=also value=\"C \\\"\"" );
	report.expect ( !done.fine, "a font that was never brought in has no settings of its own yet" );
	done = workshop::actions_command ( registry, at, "import_set files=art kind=font name=also value=\"C \\\"\"" );
	report.expect ( done.fine, done.message.get ( ) );
	report.expect ( play::interface_fonts_stamp ( paths ) != stamp, "a game's interface sees that its font is made another way" );
	content::mounting_load ( path, served );
	report.expect ( served.count ( ) < whole.count ( ) - 5000 && fonts::face_open ( font_view ( served ), 0, font ) && fonts::face_glyph ( font, 'C' ) == 3 && fonts::face_glyph ( font, 'A' ) == 0, "and loads only the characters typed" );
	done = workshop::actions_command ( registry, at, "import_preset_save files=art kind=font name=title" );
	report.expect ( done.fine, done.message.get ( ) );
	done = workshop::actions_command ( registry, at, "import_preset_apply files=. kind=font name=title" );
	report.expect ( done.fine, done.message.get ( ) );
	done = workshop::actions_command ( registry, at, "import_settings files=. kind=font" );
	report.expect ( done.value == "letters\ttyped\t.\nalso\tC \"\t.\n", done.value.get ( ) );
	done = workshop::actions_command ( registry, at, "import_set files=. kind=font name=letters value=some" );
	report.expect ( !done.fine && done.message == "letters is one of: all game english western latin european typed", done.message.get ( ) );

}

void tests::letters_follow_the_languages ( check& report ) {

	cooking_bench bench;
	fonts::font_builder sample;
	stock::list < content::folder_default > chosen;
	stock::list < uint8_t > whole;
	stock::list < uint8_t > served;
	fonts::face font;
	stock::text why;
	const uint32_t more [ ] = { 0x104, 0x105, 0x3042, 0x44F, 0x660 };

	if ( !cooking_make ( bench, report ) )
		return;

	stock::text path = stock::path_join ( bench.game, "art/title.ttf" );
	stock::text strings = stock::path_join ( bench.game, "strings" );

	font_sample ( sample, false );

	for ( uint32_t code : more )
		fonts::builder_map ( sample, code, 1 );

	fonts::builder_write ( sample, whole );
	os::file_save ( path, whole );
	build_write ( bench.game, "strings/en.strings", "lathe strings 1\nlanguage en \"English\"\nstring title \"A\"\n" );
	build_write ( bench.game, "strings/pl.strings", "lathe strings 1\nlanguage pl \"Polski\"\nstring title \"\xC4\x85\"\n" );
	content::defaults_set ( chosen, content::asset_kind::FONT, "letters", "game" );
	report.expect ( content::defaults_save ( stock::path_join ( bench.game, "art" ), chosen, why ), why.get ( ) );
	content::mounting_load ( path, served );
	report.same ( served.count ( ), whole.count ( ), "a game with no string tables keeps the whole font" );
	content::serving_speak ( bench.game, strings );
	content::mounting_load ( path, served );
	report.expect ( fonts::face_open ( font_view ( served ), 0, font ) && fonts::face_glyph ( font, 'B' ) != 0 && fonts::face_glyph ( font, 0x105 ) != 0 && fonts::face_glyph ( font, 0x104 ) != 0, "English and the texts' letters are kept, as capitals too" );
	report.expect ( fonts::face_glyph ( font, 0x3042 ) == 0 && fonts::face_glyph ( font, 0x44F ) == 0 && fonts::face_glyph ( font, 0x660 ) == 0, "and letters no language uses are not" );
	build_write ( bench.game, "strings/ja.strings", "lathe strings 1\nlanguage ja \"JA\"\nstring title \"\xE3\x81\x82\"\n" );
	content::mounting_load ( path, served );
	report.expect ( fonts::face_open ( font_view ( served ), 0, font ) && fonts::face_glyph ( font, 0x3042 ) != 0 && fonts::face_glyph ( font, 0x105 ) != 0, "a new language brings its letters with it" );
	build_write ( bench.game, "strings/ru.strings", "lathe strings 1\nlanguage ru \"RU\"\nstring title \"A\"\n" );
	content::mounting_load ( path, served );
	report.expect ( fonts::face_open ( font_view ( served ), 0, font ) && fonts::face_glyph ( font, 0x44F ) != 0, "and the letters its dates are written with" );

}

void tests::letters_survive_damage ( check& report ) {

	stock::random_state random = stock::random_seeded ( 327 );
	stock::list < fonts::trimming_span > wanted;
	stock::list < uint8_t > whole [ 2 ];
	int32_t cut = 0;

	letters_font ( false, true, whole [ 0 ] );
	letters_font ( true, true, whole [ 1 ] );
	content::letters_named ( stock::text ( "european" ), wanted );

	for ( int32_t round = 0; round < LETTERS_ROUNDS; round++ ) {

		stock::list < uint8_t > broken = whole [ round & 1 ];
		stock::list < uint8_t > out;

		for ( int32_t i = 0; i < 1 + round % 8; i++ )
			broken [ static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) - 1 ) ) ] = static_cast < uint8_t > ( stock::random_range ( random, 0, 255 ) );

		if ( round % 5 == 0 )
			broken.cut ( static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) ) ) );

		if ( !fonts::trimming_write ( font_view ( broken ), wanted, out ) )
			continue;

		cut++;
		font_exercise ( font_view ( out ) );

	}

	report.expect ( cut > 0 && cut < LETTERS_ROUNDS, stock::writer ( ).number ( cut ).add ( " of " ).number ( LETTERS_ROUNDS ).add ( " damaged fonts are still cut down, the rest are left as they are" ).get ( ) );

}

void tests::letters_tests ( suite& into ) {

	into.add ( "letters_keep_their_shapes", letters_keep_their_shapes );
	into.add ( "letters_keep_what_they_turn_into", letters_keep_what_they_turn_into );
	into.add ( "letters_come_in_sets", letters_come_in_sets );
	into.add ( "letters_follow_a_font_in_the_game", letters_follow_a_font_in_the_game );
	into.add ( "letters_follow_the_languages", letters_follow_the_languages );
	into.add ( "letters_survive_damage", letters_survive_damage );

}