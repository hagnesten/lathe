#include "tests/bringing_tests/bringing_tests.h"
#include "code/build/bringing/bringing.h"
#include "code/build/driver/driver.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

void tests::bringing_unpacks_what_was_packed ( check& report ) {

	stock::text root;
	stock::text sdk;
	stock::text opened;
	stock::list < os::folder_entry > wanted;
	stock::list < os::folder_entry > got;
	stock::list < uint8_t > whole;

	if ( !report.expect ( os::folder_temp_make ( "lathe-bringing", root ) == os::file_error::NONE && code::build_sdk_folder ( sdk ), "a temporary folder is made and the SDK is found" ) )
		return;

	stock::text program = stock::path_join ( root, stock::text ( "program" ) );
	stock::text home = stock::path_join ( root, stock::text ( "home" ) );
	stock::text from = stock::path_parent ( sdk );

	os::file_save ( program, "a program", 9 );
	report.expect ( !code::bringing_open ( program, home, opened ), "a program that carries nothing opens nothing" );
	report.expect ( code::bringing_add ( program, from ) && code::bringing_add ( program, from ), "the SDK goes into a program, and again in place of the first" );
	report.expect ( code::bringing_open ( program, home, opened ) && os::file_exists ( stock::path_join ( opened, stock::text ( "lathe.h" ) ) ), "a program on its own unpacks it" );

	report.expect ( code::bringing_fits ( sdk ) && code::bringing_fits ( opened ) && !code::bringing_fits ( root ), "an SDK of this version fits, and a folder without one does not" );
	os::file_save ( stock::path_join ( root, stock::text ( "lathe.h" ) ), "#pragma once", 12 );
	os::file_save ( stock::path_join ( root, stock::text ( "basics.h" ) ), "#define LATHE_SDK_VERSION 1u\n", 29 );
	report.expect ( !code::bringing_fits ( root ), "nor does one of another version" );

	os::folder_walk ( from, wanted );
	os::folder_walk ( stock::path_parent ( opened ), got );
	os::folder_sort ( wanted );
	os::folder_sort ( got );
	report.same ( got.count ( ), wanted.count ( ), "every file and folder is there" );

	bool same = got.count ( ) == wanted.count ( );

	for ( int32_t i = 0; i < wanted.count ( ) && same; i++ ) {

		stock::list < uint8_t > a;
		stock::list < uint8_t > b;

		same = got [ i ].name == wanted [ i ].name;

		if ( wanted [ i ].folder || !same )
			continue;

		os::file_load ( stock::path_join ( from, wanted [ i ].name ), a );
		os::file_load ( stock::path_join ( stock::path_parent ( opened ), got [ i ].name ), b );
		same = a.count ( ) == b.count ( ) && stock::bytes_equal ( a.data ( ), b.data ( ), a.count ( ) );

	}

	report.expect ( same, "and each holds what it held" );
	report.expect ( code::bringing_drop ( program ) && os::file_load ( program, whole ) == os::file_error::NONE && whole.count ( ) == 9, "taking it out leaves the program as it was" );
	os::folder_remove_tree ( root );

}

void tests::bringing_refuses_a_damaged_program ( check& report ) {

	stock::text root;
	stock::text opened;
	stock::list < uint8_t > bytes;

	if ( !report.expect ( os::folder_temp_make ( "lathe-bringing", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text program = stock::path_join ( root, stock::text ( "program" ) );
	stock::text home = stock::path_join ( root, stock::text ( "home" ) );
	stock::text from = stock::path_join ( root, stock::text ( "sdk" ) );

	os::folder_ready ( stock::path_join ( from, stock::text ( "lathe" ) ) );
	os::file_save ( stock::path_join ( from, stock::text ( "lathe/lathe.h" ) ), "#pragma once", 12 );
	os::file_save ( program, "a program", 9 );
	report.expect ( code::bringing_add ( program, from ) && os::file_load ( program, bytes ) == os::file_error::NONE, "a small SDK goes in" );

	bytes [ 20 ] ^= 1;
	os::file_save ( program, bytes );
	report.expect ( !code::bringing_open ( program, home, opened ), "one changed byte and it is refused" );
	report.expect ( !os::file_exists ( stock::path_join ( home, stock::text ( "sdk" ) ) ), "with nothing written" );

	const char outside [ ] = "\x09\0\0\0\x01\0\0\0../out.hx";

	bytes.clear ( );
	bytes.add ( reinterpret_cast < const uint8_t* > ( outside ), 18 );
	report.expect ( !code::bringing_unpack ( bytes, from ) && !os::file_exists ( stock::path_join ( root, stock::text ( "out.h" ) ) ), "and a name that leads out of the folder is refused" );
	os::folder_remove_tree ( root );

}

void tests::bringing_tests ( suite& into ) {

	into.add ( "bringing_unpacks_what_was_packed", bringing_unpacks_what_was_packed );
	into.add ( "bringing_refuses_a_damaged_program", bringing_refuses_a_damaged_program );

}