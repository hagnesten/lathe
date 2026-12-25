#include "tests/reference_tests/reference_tests.h"
#include "tests/build_tests/build_tests.h"
#include "code/build/driver/driver.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::reference_prepare ( const char* test, stock::text& sdk, code::reference_page& page, check& report ) {

	stock::text why;

	if ( !code::build_sdk_folder ( sdk ) ) {

		build_skipped ( test, "the SDK is not beside this program" );

		return false;

	}

	return report.expect ( code::reference_gather ( sdk, page, why ), why.get ( ) );

}

void tests::reference_describes_every_name ( check& report ) {

	stock::text sdk;
	code::reference_page page;

	if ( !reference_prepare ( "reference_describes_every_name", sdk, page, report ) )
		return;

	for ( const stock::text& name : page.missing )
		report.expect ( false, name.get ( ) );

	for ( const stock::text& name : page.unknown )
		report.expect ( false, name.get ( ) );

	report.expect ( page.named > 2000, "the headers hold thousands of names" );

}

void tests::reference_page_matches_the_headers ( check& report ) {

	stock::text sdk;
	stock::writer wanted;
	code::reference_page page;
	stock::list < uint8_t > bytes;

	if ( !reference_prepare ( "reference_page_matches_the_headers", sdk, page, report ) )
		return;

	stock::text root = stock::path_parent ( stock::path_parent ( sdk ) );
	stock::text file = stock::path_join ( root, "docs/manual/reference.md" );

	if ( !os::file_exists ( file ) ) {

		build_skipped ( "reference_page_matches_the_headers", "the manual is not beside this program" );

		return;

	}

	code::reference_write ( page, wanted );

	report.expect ( os::file_load ( file, bytes ) == os::file_error::NONE, "the page can be read" );

	int64_t at = 0;

	for ( uint8_t letter : bytes ) {

		if ( letter == '\r' )
			continue;

		if ( at >= wanted.size ( ) || static_cast < uint8_t > ( wanted.get ( ) [ at ] ) != letter )
			break;

		at++;

	}

	report.same ( at, wanted.size ( ), "write the page again with lathe reference --out docs/manual/reference.md" );

}

void tests::reference_tests ( suite& into ) {

	into.add ( "reference_describes_every_name", reference_describes_every_name );
	into.add ( "reference_page_matches_the_headers", reference_page_matches_the_headers );

}