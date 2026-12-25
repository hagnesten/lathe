#include "tests/reusing_tests/reusing_tests.h"
#include "tests/files_tests/files_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/paths/paths.h"

bool tests::reusing_ready_job ( check& report, const stock::text& folder, program::reusing_job& job ) {

	job.compiler = files_in ( folder, "compiler.bin" );
	job.names.push ( files_in ( folder, "one.cpp" ) );
	job.names.push ( files_in ( folder, "two.h" ) );
	os::file_save ( job.compiler, "compiler", 8 );
	os::file_save ( job.names [ 0 ], "int one;", 8 );
	os::file_save ( job.names [ 1 ], "int two;", 8 );

	return report.expect ( os::file_save ( files_in ( folder, REUSING_LISTING ), "listing", 7 ) == os::file_error::NONE, "the files of a compile are made" );

}

stock::text tests::reusing_begun_with ( check& report, const stock::text& folder, const program::reusing_job& job, const char* option ) {

	program::reusing_job other = job;

	other.options.push ( stock::text ( option ) );
	report.expect ( program::reusing_begin ( folder, other ), "a compile has a beginning" );

	return other.begun;

}

void tests::reusing_reads_the_names_a_compiler_lists ( check& report ) {

	const char* listed = "read: C:/lathe/src/a.cpp \\\r\n  C:\\lathe\\my\\ files\\b.h \\\n C:/lathe/$$c\\#.h\n";
	stock::list < stock::text > names;

	program::reusing_names ( listed, stock::length ( listed ), names );
	report.same ( names.count ( ), 3, "three names are read" );

	if ( names.count ( ) != 3 )
		return;

	report.same ( names [ 0 ], "C:/lathe/src/a.cpp", "a plain name" );
	report.same ( names [ 1 ], "C:\\lathe\\my files\\b.h", "a name with a space" );
	report.same ( names [ 2 ], "C:/lathe/$c#.h", "a name with a dollar and a hash" );

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	program::reusing_job job;
	program::reusing_job back;

	job.names = names;
	job.shadows.asks.push ( stock::text ( "src/a b.h" ) );
	program::reusing_names_add ( files_in ( folder, "names" ), job );
	report.expect ( program::reusing_names_load ( files_in ( folder, "names-0" ), back ), "saved names load" );
	report.same ( back.names.count ( ), 3, "every saved name comes back" );
	report.expect ( back.shadows.asks.count ( ) == 1 && back.shadows.asks [ 0 ] == "src/a b.h", "what the files ask for comes back" );
	program::reusing_names_add ( files_in ( folder, "names" ), job );
	report.expect ( !os::file_exists ( files_in ( folder, "names-1" ) ), "the same list is not kept twice" );

	for ( int32_t i = 0; i < REUSING_LISTS + 1; i++ ) {

		job.names.push ( stock::text ( "C:/lathe/more.h" ) );
		program::reusing_names_add ( files_in ( folder, "names" ), job );

	}

	report.expect ( program::reusing_names_load ( files_in ( folder, "names-0" ), back ) && back.names.count ( ) == REUSING_LISTS + 4, "the newest list comes first" );
	report.expect ( os::file_exists ( files_in ( folder, "names-3" ) ) && !os::file_exists ( files_in ( folder, "names-4" ) ), "only a few lists are kept" );

	for ( int32_t i = 0; i < back.names.count ( ) && i < 3; i++ )
		report.expect ( back.names [ i ] == names [ i ], "a saved name comes back the same" );

	report.expect ( !program::reusing_names_load ( files_in ( folder, "nothing" ), back ), "missing names do not load" );
	files_clean ( report, folder );

}

void tests::reusing_reads_one_compile_and_leaves_the_rest ( check& report ) {

	program::reusing_job job;

	job.given.push ( stock::text ( "/c" ) );
	job.given.push ( stock::text ( "/FoC:\\out\\" ) );
	job.given.push ( stock::text ( "/clang:C:\\out\\gathered.pch" ) );
	job.given.push ( stock::text ( "C:\\in\\group.cpp" ) );
	report.expect ( program::reusing_read ( job ), "one source is a compile to keep" );
	report.same ( job.output, "C:\\out\\group.obj", "the object is named after the source" );
	report.same ( job.header, "C:\\out\\gathered.pch", "the gathered header is found" );

	program::reusing_job two = job;

	two.options.clear ( );
	two.given.push ( stock::text ( "C:\\in\\other.cpp" ) );
	report.expect ( !program::reusing_read ( two ), "two sources are left to the compiler" );

	program::reusing_job version;

	version.given.push ( stock::text ( "--version" ) );
	report.expect ( !program::reusing_read ( version ), "a question is left to the compiler" );

	program::reusing_job missing;

	missing.given.push ( stock::text ( "@nowhere-to-be-found.rsp" ) );
	report.expect ( !program::reusing_read ( missing ), "a missing response file is left to the compiler" );

}

void tests::reusing_keys_follow_every_file_and_option ( check& report ) {

	stock::text folder;
	program::reusing_job job;

	if ( !files_scratch ( report, folder ) || !reusing_ready_job ( report, folder, job ) )
		return;

	stock::text plain = reusing_begun_with ( report, folder, job, "/O2" );

	report.expect ( plain == reusing_begun_with ( report, folder, job, "/O2" ), "the same compile begins the same" );
	report.expect ( plain != reusing_begun_with ( report, folder, job, "/O1" ), "another option begins another way" );
	os::file_save ( files_in ( folder, REUSING_LISTING ), "longer listing", 14 );
	report.expect ( plain == reusing_begun_with ( report, folder, job, "/O2" ), "a new file among the sources changes no beginning" );
	os::file_save ( job.compiler, "compiler two", 12 );
	report.expect ( plain != reusing_begun_with ( report, folder, job, "/O2" ), "another compiler begins another way" );

	stock::text first;
	stock::text second;
	stock::text third;
	stock::text header = files_in ( folder, "gathered.pch" );

	os::file_save ( header, "gathered one", 12 );
	report.expect ( program::reusing_header ( header, first ) && program::reusing_header ( header, second ) && first == second, "a gathered header is known again" );
	os::clock_rest ( FILES_PROOF_SETTLE );
	os::file_save ( header, "gathered two", 12 );
	report.expect ( program::reusing_header ( header, second ) && first != second, "a changed gathered header is told apart" );
	os::clock_rest ( FILES_PROOF_SETTLE );
	os::file_save ( header, "gathered one", 12 );
	report.expect ( program::reusing_header ( header, second ) && first == second, "only what is inside a gathered header counts" );
	report.expect ( !program::reusing_header ( files_in ( folder, "nothing.pch" ), second ), "a missing gathered header is not known" );

	job.begun = plain;
	report.expect ( program::reusing_key ( job, first ), "a compile has a key" );
	os::file_save ( job.names [ 1 ], "int too;", 8 );
	report.expect ( program::reusing_key ( job, second ) && first != second, "one letter in a header changes the key" );
	os::file_save ( job.names [ 1 ], "int two;", 8 );
	report.expect ( program::reusing_key ( job, third ) && first == third, "the old text has the old key" );
	job.begun = first;
	report.expect ( program::reusing_key ( job, third ) && first != third, "another beginning changes the key" );
	os::file_remove ( job.names [ 1 ] );
	report.expect ( !program::reusing_key ( job, third ), "a missing file has no key" );
	files_clean ( report, folder );

}

void tests::reusing_refuses_damaged_objects ( check& report ) {

	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	stock::text output = files_in ( folder, "made.obj" );
	stock::text kept = files_in ( folder, "kept" );
	stock::text back = files_in ( folder, "back.obj" );
	stock::list < uint8_t > bytes;

	os::file_save ( output, "an object of some size", 22 );
	report.expect ( program::reusing_keep ( kept, output ), "an object is kept" );
	report.expect ( program::reusing_take ( kept, back ) && files_holds ( back, "an object of some size" ), "a kept object comes back the same" );
	os::file_load ( kept, bytes );

	for ( int32_t i = 0; i < bytes.count ( ); i++ ) {

		stock::list < uint8_t > bad = bytes;

		bad [ i ] ^= 1;
		os::file_save ( kept, bad );
		report.expect ( !program::reusing_take ( kept, back ), "one changed bit is refused" );

	}

	bytes.pop ( );
	os::file_save ( kept, bytes );
	report.expect ( !program::reusing_take ( kept, back ), "a cut object is refused" );
	os::file_save ( kept, "short", 5 );
	report.expect ( !program::reusing_take ( kept, back ), "a tiny object is refused" );
	report.expect ( !program::reusing_take ( files_in ( folder, "nothing" ), back ), "a missing object is refused" );
	files_clean ( report, folder );

}

void tests::reusing_keeps_only_what_stood_still ( check& report ) {

	stock::text folder;
	program::reusing_job job;

	if ( !files_scratch ( report, folder ) || !reusing_ready_job ( report, folder, job ) )
		return;

	int64_t now = os::calendar_now ( );

	report.expect ( program::reusing_settled ( job, folder, now + REUSING_PROOF_WHILE ), "files older than the compile are settled" );
	report.expect ( !program::reusing_settled ( job, folder, now - REUSING_PROOF_WHILE ), "files changed during the compile are not" );
	report.expect ( !program::reusing_settled ( job, files_in ( folder, "inside" ), now + REUSING_PROOF_WHILE ), "files from elsewhere are not" );
	os::file_remove ( job.names [ 0 ] );
	report.expect ( !program::reusing_settled ( job, folder, now + REUSING_PROOF_WHILE ), "files gone since are not" );
	files_clean ( report, folder );

}

void tests::reusing_trims_the_oldest_first ( check& report ) {

	const char* const names [ ] = { "first", "second", "third" };
	stock::text folder;

	if ( !files_scratch ( report, folder ) )
		return;

	for ( const char* name : names ) {

		os::file_save ( files_in ( folder, name ), "ten bytes.", 10 );
		os::clock_rest ( FILES_PROOF_SETTLE );

	}

	program::reusing_trim ( folder, 30 );
	report.expect ( os::file_exists ( files_in ( folder, "first" ) ), "nothing goes while there is room" );
	program::reusing_trim ( folder, 15 );
	report.expect ( !os::file_exists ( files_in ( folder, "first" ) ) && !os::file_exists ( files_in ( folder, "second" ) ), "the oldest go first" );
	report.expect ( os::file_exists ( files_in ( folder, "third" ) ), "the newest stays" );
	files_clean ( report, folder );

}

void tests::reusing_tests ( suite& into ) {

	into.add ( "reusing_reads_the_names_a_compiler_lists", reusing_reads_the_names_a_compiler_lists );
	into.add ( "reusing_reads_one_compile_and_leaves_the_rest", reusing_reads_one_compile_and_leaves_the_rest );
	into.add ( "reusing_keys_follow_every_file_and_option", reusing_keys_follow_every_file_and_option );
	into.add ( "reusing_refuses_damaged_objects", reusing_refuses_damaged_objects );
	into.add ( "reusing_keeps_only_what_stood_still", reusing_keeps_only_what_stood_still );
	into.add ( "reusing_trims_the_oldest_first", reusing_trims_the_oldest_first );

}