#include "tests/shadowing_tests/shadowing_tests.h"
#include "tests/files_tests/files_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/paths/paths.h"

program::shadowing tests::shadowing_of ( const char* words ) {

	program::shadowing made;

	program::shadowing_scan ( words, stock::length ( words ), made );

	return made;

}

void tests::shadowing_write ( const stock::text& folder, const char* name, const char* words ) {

	stock::text path = stock::path_join ( folder, name );

	os::folder_ready ( stock::path_parent ( path ) );
	os::file_save ( path, words, stock::length ( words ) );

}

void tests::shadowing_list ( const stock::text& folder, program::reusing_job& job ) {

	stock::text lines;

	program::reusing_listing ( folder, lines );
	program::shadowing_lines ( lines.get ( ), lines.size ( ), job.shadows.listing );

}

stock::text tests::shadowing_key ( check& report, const stock::text& folder, program::reusing_job& job ) {

	stock::text key;

	shadowing_list ( folder, job );
	report.expect ( program::reusing_key ( job, key ), "a compile has a key" );

	return key;

}

bool tests::shadowing_ready ( check& report, stock::text& folder, program::reusing_job& reads, program::reusing_job& other ) {

	if ( !files_scratch ( report, folder ) )
		return false;

	shadowing_write ( folder, "src/game/play.cpp", "#include \"tools/hammer.h\"\n" );
	shadowing_write ( folder, "src/tools/hammer.h", "int hammer;\n" );
	shadowing_write ( folder, "src/game/rest.cpp", "#include \"sdk/lathe/nail.h\"\n" );
	shadowing_write ( folder, "sdk/lathe/nail.h", "int nail;\n" );
	reads.source = stock::path_join ( folder, "src/game/play.cpp" );
	reads.names.push ( reads.source );
	reads.names.push ( stock::path_join ( folder, "src/tools/hammer.h" ) );
	other.source = stock::path_join ( folder, "src/game/rest.cpp" );
	other.names.push ( other.source );
	other.names.push ( stock::path_join ( folder, "sdk/lathe/nail.h" ) );

	program::reusing_job* const jobs [ ] = { &reads, &other };

	for ( program::reusing_job* job : jobs ) {

		job->shadows.root = program::shadowing_plain ( folder );
		job->shadows.folders.push ( program::shadowing_plain ( stock::path_join ( folder, "src" ) ) );
		job->shadows.folders.push ( job->shadows.root );

		if ( !report.expect ( program::reusing_scan ( *job ) && !job->shadows.unclear, "the includes of a source are read" ) )
			return false;

	}

	return true;

}

void tests::shadowing_reads_every_include ( check& report ) {

	program::shadowing plain = shadowing_of ( "#pragma once\n#include \"a/One.h\"\r\n  # include <b/two.h>\n#include \\\n\"c\\three.h\"\nint x; // text #include \"no/no.h\"\n#include \"C:\\in\\four.cpp\"" );

	report.expect ( !plain.unclear, "plain includes are clear" );

	if ( !report.expect ( plain.asks.count ( ) == 3 && plain.exact.count ( ) == 1, "three are asked for and one is named exactly" ) )
		return;

	report.same ( plain.asks [ 0 ], "a/one.h", "letters are made small" );
	report.same ( plain.asks [ 1 ], "b/two.h", "angle brackets are read" );
	report.same ( plain.asks [ 2 ], "c/three.h", "a line that goes on is read" );
	report.same ( plain.exact [ 0 ], "c:/in/four.cpp", "a whole path is exact" );

	program::shadowing asked = shadowing_of ( "#if __has_include ( \"a/b.h\" ) && !__has_include_next(<a/c.h>)\n#include_next <a/d.h>\n#endif\n" );

	report.expect ( !asked.unclear && asked.asks.count ( ) == 3 && asked.asks [ 1 ] == "a/c.h", "questions about files ask for them too" );
	report.expect ( !shadowing_of ( "/* a */ int b = 5 % 2; /* c */\n" ).unclear, "a note before code is clear" );
	report.expect ( !shadowing_of ( "const char* const words [ ] = { \"__has_include\", \"#include\" };" ).unclear, "words inside code are clear" );

}

void tests::shadowing_is_unclear_about_what_it_cannot_read ( check& report ) {

	const char* const lines [ ] = {

		"#include WHERE\n",
		"#include \"../up.h\"\n",
		"#include \"./here.h\"\n",
		"#include \"a/../b.h\"\n",
		"#include \"open.h\n",
		"#if __has_include ( WHERE )\n#endif\n",
		"#define ASKS __has_include\n",
		"#include_next WHERE\n",
		"#embed \"a/b.bin\"\n",
		"#import \"a/b.h\"\n",
		"#/**/include \"a/b.h\"\n",
		"#if 1 \\\n && __has_include ( WHERE )\n#endif\n",
		"#include \"a/\xC3\xA4.h\"\n",
		"#pragma include_alias ( \"a/b.h\", \"a/c.h\" )\n",
		"/* words */ " "#include \"a/b.h\"\n",
		"%:include \"a/b.h\"\n"

	};

	for ( const char* line : lines )
		report.expect ( shadowing_of ( line ).unclear, line );

	report.expect ( shadowing_of ( "\xEF\xBB\xBF#include \"a/b.h\"\n" ).asks.count ( ) == 1, "a mark at the start of a file hides nothing" );

	program::shadowing hidden = shadowing_of ( "int a;\n" );
	stock::list < stock::text > names;

	names.push ( stock::text ( "C:/in/a.cpp" ) );
	names.push ( stock::text ( "C:/in/a/b.h" ) );
	program::shadowing_explain ( names, names [ 0 ], stock::text ( "C:\\out\\b.pch" ), hidden );
	report.expect ( !hidden.unclear, "the source of the gathered header is known" );
	program::shadowing_explain ( names, names [ 0 ], stock::text ( ), hidden );
	report.expect ( hidden.unclear, "a file that no include explains is unclear" );

	stock::list < stock::text > options;

	options.push ( stock::text ( "/I" ) );
	options.push ( stock::text ( "C:\\in" ) );
	options.push ( stock::text ( "/IC:\\more\\" ) );
	hidden.unclear = false;
	program::shadowing_options ( options, hidden );
	report.expect ( !hidden.unclear && hidden.folders.count ( ) == 2 && hidden.folders [ 1 ] == "c:/more", "include folders are read from the options" );
	options.push ( stock::text ( "-imsvcC:\\system" ) );
	program::shadowing_options ( options, hidden );
	report.expect ( hidden.unclear, "other kinds of include folders are unclear" );

}

void tests::shadowing_new_files_in_the_way_change_only_their_readers ( check& report ) {

	const char* const places [ ] = { "src/game/tools/hammer.h", "src/tools/tools/hammer.h" };
	stock::text folder;
	program::reusing_job reads;
	program::reusing_job other;

	if ( !shadowing_ready ( report, folder, reads, other ) )
		return;

	stock::text first = shadowing_key ( report, folder, reads );
	stock::text rest = shadowing_key ( report, folder, other );

	for ( const char* place : places ) {

		shadowing_write ( folder, place, "int hammer;\n" );
		report.expect ( shadowing_key ( report, folder, reads ) != first, "a file found earlier changes the key of its reader" );
		report.expect ( shadowing_key ( report, folder, other ) == rest, "and no other key" );
		os::file_remove ( stock::path_join ( folder, place ) );
		report.expect ( shadowing_key ( report, folder, reads ) == first, "without it the old key is back" );

	}

	shadowing_write ( folder, "src/sdk/lathe/nail.h", "int nail;\n" );
	report.expect ( shadowing_key ( report, folder, other ) != rest && shadowing_key ( report, folder, reads ) == first, "the source folder comes before the root" );
	files_clean ( report, folder );

}

void tests::shadowing_unrelated_files_change_nothing ( check& report ) {

	stock::text folder;
	program::reusing_job reads;
	program::reusing_job other;

	if ( !shadowing_ready ( report, folder, reads, other ) )
		return;

	stock::text first = shadowing_key ( report, folder, reads );
	stock::text rest = shadowing_key ( report, folder, other );

	shadowing_write ( folder, "src/tools/saw.h", "int saw;\n" );
	shadowing_write ( folder, "src/game/more.cpp", "#include \"tools/saw.h\"\n" );
	shadowing_write ( folder, "src/far/hammer.h", "int hammer;\n" );
	shadowing_write ( folder, "src/far/tools/hammer.h", "int hammer;\n" );
	shadowing_write ( folder, "sdk/lathe/saw.h", "int saw;\n" );
	report.expect ( shadowing_key ( report, folder, reads ) == first, "new files that no search finds change nothing" );
	report.expect ( shadowing_key ( report, folder, other ) == rest, "for the other source too" );
	os::file_remove ( stock::path_join ( folder, "src/tools/saw.h" ) );
	report.expect ( shadowing_key ( report, folder, reads ) == first, "nor does removing one" );
	files_clean ( report, folder );

}

void tests::shadowing_sees_files_outside_the_listing ( check& report ) {

	stock::text folder;
	program::reusing_job reads;
	program::reusing_job other;

	if ( !shadowing_ready ( report, folder, reads, other ) )
		return;

	stock::text first = shadowing_key ( report, folder, reads );
	stock::text rest = shadowing_key ( report, folder, other );

	shadowing_write ( folder, "tools/saw.h", "int saw;\n" );
	report.expect ( shadowing_key ( report, folder, reads ) == first, "a folder beside the sources without the include changes nothing" );
	shadowing_write ( folder, "tools/hammer.h", "int hammer;\n" );
	report.expect ( shadowing_key ( report, folder, reads ) != first, "a folder beside the sources with the include changes the key" );
	report.expect ( shadowing_key ( report, folder, other ) == rest, "and no other key" );
	files_clean ( report, folder );

}

void tests::shadowing_unclear_sources_are_never_kept ( check& report ) {

	stock::text folder;
	program::reusing_job reads;
	program::reusing_job other;

	if ( !shadowing_ready ( report, folder, reads, other ) )
		return;

	shadowing_write ( folder, "src/game/play.cpp", "#include \"tools/hammer.h\"\n#include WHERE\n" );
	shadowing_list ( folder, reads );
	report.expect ( program::reusing_scan ( reads ) && reads.shadows.unclear, "an include named by a macro is unclear" );
	report.expect ( !program::reusing_settled ( reads, folder, os::calendar_now ( ) + 1000000000ll ), "an unclear source is compiled every time" );
	files_clean ( report, folder );

}

void tests::shadowing_files_that_come_or_go_during_a_compile_are_not_kept ( check& report ) {

	stock::text folder;
	program::reusing_job reads;
	program::reusing_job other;

	if ( !shadowing_ready ( report, folder, reads, other ) )
		return;

	int64_t later = os::calendar_now ( ) + 1000000000ll;

	shadowing_list ( folder, reads );
	report.expect ( program::reusing_settled ( reads, folder, later ), "a quiet compile is kept" );

	program::reusing_job came = reads;

	shadowing_write ( folder, "src/game/tools/hammer.h", "int hammer;\n" );
	came.names [ 1 ] = stock::path_join ( folder, "src/game/tools/hammer.h" );
	report.expect ( !program::reusing_settled ( came, folder, later ), "a file read but never listed is not" );
	shadowing_list ( folder, reads );
	os::file_remove ( stock::path_join ( folder, "src/game/tools/hammer.h" ) );
	report.expect ( !program::reusing_settled ( reads, folder, later ), "a listed file in the way that is gone is not" );
	files_clean ( report, folder );

}

void tests::shadowing_tests ( suite& into ) {

	into.add ( "shadowing_reads_every_include", shadowing_reads_every_include );
	into.add ( "shadowing_is_unclear_about_what_it_cannot_read", shadowing_is_unclear_about_what_it_cannot_read );
	into.add ( "shadowing_new_files_in_the_way_change_only_their_readers", shadowing_new_files_in_the_way_change_only_their_readers );
	into.add ( "shadowing_unrelated_files_change_nothing", shadowing_unrelated_files_change_nothing );
	into.add ( "shadowing_sees_files_outside_the_listing", shadowing_sees_files_outside_the_listing );
	into.add ( "shadowing_unclear_sources_are_never_kept", shadowing_unclear_sources_are_never_kept );
	into.add ( "shadowing_files_that_come_or_go_during_a_compile_are_not_kept", shadowing_files_that_come_or_go_during_a_compile_are_not_kept );

}