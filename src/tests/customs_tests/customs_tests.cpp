#include "tests/customs_tests/customs_tests.h"
#include "gui/languages/customs/writing/writing.h"
#include "gui/languages/plurals/plurals.h"
#include "gui/languages/strings/strings.h"
#include "stock/strings/writer/writer.h"

stock::text tests::customs_filled ( const char* code, const char* pattern, lathe::ui_argument given ) {

	stock::writer out;

	gui::strings_fill ( stock::text ( pattern ), code, &given, 1, out );

	return out.take ( );

}

void tests::customs_numbers_follow_their_language ( check& report ) {

	const customs_case cases [ ] = {
		{ "en", "{0:number}", 1234567.5, "1,234,567.5" },
		{ "en", "{0:number.2}", -1234.5, "-1,234.50" },
		{ "en", "{0:number.0}", 999.0, "999" },
		{ "en", "{0:number.1}", -0.04, "0.0" },
		{ "en", "{0:number}", 0.1254, "0.125" },
		{ "en", "{0:percent}", 0.5, "50%" },
		{ "de", "{0:number}", 1234567.5, "1.234.567,5" },
		{ "de", "{0:percent.1}", 0.125, "12,5\xC2\xA0%" },
		{ "fr", "{0:number}", 1234567.5, "1\xE2\x80\xAF" "234\xE2\x80\xAF" "567,5" },
		{ "es", "{0:number}", 1234.0, "1234" },
		{ "es", "{0:number}", 12345.0, "12.345" },
		{ "es-419", "{0:number}", 1234.0, "1,234" },
		{ "pl", "{0:number}", 1234.0, "1234" },
		{ "pl", "{0:number}", 12345.0, "12\xC2\xA0" "345" },
		{ "sv", "{0:number}", -5.0, "\xE2\x88\x92" "5" },
		{ "tr", "{0:percent}", 0.5, "%50" },
		{ "tr", "{0:percent}", -0.5, "-%50" },
		{ "hi", "{0:number}", 123456789.0, "12,34,56,789" },
		{ "bn", "{0:number}", 1234.0, "\xE0\xA7\xA7,\xE0\xA7\xA8\xE0\xA7\xA9\xE0\xA7\xAA" },
		{ "sv-FI", "{0:number.1}", 1.5, "1,5" },
		{ "xx", "{0:number}", 1234.0, "1,234" }
	};

	for ( const customs_case& one : cases ) {

		stock::text said = customs_filled ( one.code, one.pattern, one.value );

		report.expect ( said == one.wanted, stock::writer ( ).add ( one.code ).letter ( ' ' ).add ( one.pattern ).add ( " gives " ).add ( said ).add ( ", not " ).add ( one.wanted ).get ( ) );

	}

}

void tests::customs_dates_follow_their_language ( check& report ) {

	const customs_case cases [ ] = {
		{ "en", "{0:date}", 0.0, "12/31/25" },
		{ "en", "{0:date.long}", 0.0, "December 31, 2025" },
		{ "en", "{0:time}", 0.0, "3:04\xE2\x80\xAFPM" },
		{ "en-GB", "{0:date}", 0.0, "31/12/2025" },
		{ "en-GB", "{0:time}", 0.0, "15:04" },
		{ "de", "{0:date}", 0.0, "31.12.25" },
		{ "de", "{0:date.long}", 0.0, "31. Dezember 2025" },
		{ "es", "{0:date.long}", 0.0, "31 de diciembre de 2025" },
		{ "sv", "{0:date}", 0.0, "2025-12-31" },
		{ "lv", "{0:date.long}", 0.0, "2025. gada 31. decembris" },
		{ "ja", "{0:date.long}", 0.0, "2025\xE5\xB9\xB4" "12\xE6\x9C\x88" "31\xE6\x97\xA5" },
		{ "zh-TW", "{0:time}", 0.0, "15:04" },
		{ "fi", "{0:time}", 0.0, "15.04" }
	};

	for ( const customs_case& one : cases ) {

		stock::text said = customs_filled ( one.code, one.pattern, static_cast < int64_t > ( CUSTOMS_AFTERNOON ) );

		report.expect ( said == one.wanted, stock::writer ( ).add ( one.code ).letter ( ' ' ).add ( one.pattern ).add ( " gives " ).add ( said ).add ( ", not " ).add ( one.wanted ).get ( ) );

	}

	report.expect ( customs_filled ( "en", "{0:time}", 0 ) == "12:00\xE2\x80\xAF" "AM", "midnight is twelve" );
	report.expect ( customs_filled ( "en", "{0:date}", static_cast < int64_t > ( -1 ) ) == "12/31/69", "times before 1970 count backward" );

}

void tests::customs_places_are_read_safely ( check& report ) {

	const char* kept [ ] = { "{0:}", "{0:money}", "{0:number.x}", "{0:number.12}", "{0:date.short}", "{0:number", "{0 }", "{10}", "{", "{0" };

	for ( const char* one : kept )
		report.expect ( customs_filled ( "en", one, 5 ) == one, customs_filled ( "en", one, 5 ).get ( ) );

	report.expect ( customs_filled ( "de", "{0}", 1234567 ) == "1234567", "a plain place stays plain" );
	report.expect ( customs_filled ( "de", "{{0:number}} {0:number}", 1234 ) == "{0:number} 1.234", "doubled braces are words" );
	report.expect ( customs_filled ( "de", "{0:number}", "Mia" ) == "Mia", "words are left as they are" );
	report.expect ( customs_filled ( "de", "{3:number}", 5 ).empty ( ), "an argument that is not given says nothing" );
	report.expect ( !customs_filled ( "en", "{0:number}", 1e300 ).empty ( ) && !customs_filled ( "en", "{0:date}", 1e300 ).empty ( ), "numbers out of reach are still written" );

}

void tests::customs_rows_are_whole ( check& report ) {

	for ( const gui::custom_row& one : gui::customs_table ) {

		bool whole = *one.code && *one.point && *one.group && *one.minus && *one.day && *one.day_long && *one.time && *one.morning && *one.evening && one.least >= 1 && one.least <= 2 && ( one.grouped == 2 || one.grouped == 3 );

		for ( const char* month : one.months )
			whole = whole && month && *month;

		report.expect ( whole, one.code );
		report.expect ( &gui::customs_of ( one.code ) == &one, one.code );

	}

	for ( const gui::plural_language& one : gui::plurals_languages )
		report.expect ( gui::plurals_matches ( one.code, gui::customs_of ( one.code ).code ), one.code );

}

void tests::customs_reach_a_game_text ( check& report ) {

	gui::language_set set;
	gui::language_table table;
	stock::text why;
	stock::writer out;
	const char* words = "lathe strings 1\nlanguage de \"Deutsch\"\nplural coins one \"{0:number} Taler\" other \"{0:number} Taler am {1:date}\"\n";
	const lathe::ui_argument given [ 2 ] = { 12500, static_cast < int64_t > ( CUSTOMS_AFTERNOON ) };

	if ( !report.expect ( gui::strings_read ( words, stock::length ( words ), table, why ), why.get ( ) ) )
		return;

	set.tables.push ( table );
	set.current = 0;
	gui::strings_say ( set, "coins", given, 2, true, 12500, out );
	report.expect ( stock::equal ( out.get ( ), "12.500 Taler am 31.12.25" ), out.get ( ) );
	set.fallback = 0;
	out.clear ( );

	if ( !report.expect ( gui::strings_pick ( set, "en-XA" ), "the long test language is made" ) )
		return;

	gui::strings_say ( set, "coins", given, 2, true, 12500, out );
	report.expect ( stock::text ( out.get ( ) ).find ( "12,500" ) >= 0, out.get ( ) );

}

void tests::customs_tests ( suite& into ) {

	into.add ( "customs_numbers_follow_their_language", customs_numbers_follow_their_language );
	into.add ( "customs_dates_follow_their_language", customs_dates_follow_their_language );
	into.add ( "customs_places_are_read_safely", customs_places_are_read_safely );
	into.add ( "customs_rows_are_whole", customs_rows_are_whole );
	into.add ( "customs_reach_a_game_text", customs_reach_a_game_text );

}