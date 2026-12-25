#include "code/build/outside/outside.h"
#include "os/files/files/files.h"
#include "os/process/machine/machine.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const char* code::outside_system ( ) {

	return os::system_now ( ) == os::system_kind::WINDOWS ? "windows" : "linux";

}

bool code::outside_system_known ( const stock::lines_document& document, int32_t line ) {

	return stock::lines_word_is ( document, line, 1, "windows" ) || stock::lines_word_is ( document, line, 1, "linux" );

}

bool code::outside_fail ( const build_request& asked, int32_t line, const stock::writer& said, problems& report ) {

	report.add ( problem_level::ERROR, asked.outside.get ( ), line, 1, said );

	return false;

}

bool code::outside_line ( build_request& asked, const stock::lines_document& document, int32_t line, problems& report ) {

	int32_t number = document.lines [ line ].number;
	bool include = stock::lines_word_is ( document, line, 0, "include" );
	bool link = stock::lines_word_is ( document, line, 0, "link" );
	bool ship = stock::lines_word_is ( document, line, 0, "ship" );
	int32_t at = include ? 1 : 2;
	stock::text path;

	if ( !include && !link && !ship )
		return outside_fail ( asked, number, stock::writer ( ).add ( "a line starts with include, link or ship" ), report );

	if ( !include && !outside_system_known ( document, line ) )
		return outside_fail ( asked, number, stock::writer ( ).add ( "after link or ship comes windows or linux" ), report );

	if ( stock::lines_tokens ( document, line ) != at + 1 || !stock::lines_words ( document, line, at, path ) || path.empty ( ) )
		return outside_fail ( asked, number, stock::writer ( ).add ( "the line ends with one path in quotes" ), report );

	if ( !include && !stock::lines_word_is ( document, line, 1, outside_system ( ) ) )
		return true;

	stock::text full = build_absolute ( stock::path_join ( stock::path_parent ( asked.outside ), path ) );

	if ( include ? !os::file_is_folder ( full ) : !os::file_exists ( full ) )
		return outside_fail ( asked, number, stock::writer ( ).add ( include ? "there is no folder " : "there is no file " ).add ( full ), report );

	if ( include )
		asked.includes.push ( stock::move ( full ) );
	else if ( link )
		asked.links.push ( stock::move ( full ) );
	else
		asked.ships.push ( stock::move ( full ) );

	return true;

}

bool code::outside_apply ( build_request& asked, problems& report ) {

	stock::list < uint8_t > bytes;
	stock::lines_document document;

	if ( asked.outside.empty ( ) )
		return true;

	if ( os::file_load ( asked.outside, bytes ) != os::file_error::NONE )
		return outside_fail ( asked, 0, stock::writer ( ).add ( "cannot read the list of outside libraries" ), report );

	if ( !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) )
		return outside_fail ( asked, document.line, stock::writer ( ).add ( document.problem ), report );

	if ( !stock::lines_heads ( document, OUTSIDE_KIND ) || stock::lines_version ( document ) != OUTSIDE_VERSION )
		return outside_fail ( asked, 1, stock::writer ( ).add ( "the first line is lathe " OUTSIDE_KIND " " ).number ( OUTSIDE_VERSION ), report );

	bool fine = true;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ )
		fine = outside_line ( asked, document, line, report ) && fine;

	return fine;

}

bool code::outside_place ( const build_request& asked, build_result& out ) {

	for ( const stock::text& one : asked.ships ) {

		stock::text beside = stock::path_join ( asked.folder, stock::path_name ( one ) );
		stock::list < uint8_t > wanted;
		stock::list < uint8_t > there;

		if ( os::file_load ( one, wanted ) != os::file_error::NONE )
			return outside_fail ( asked, 0, stock::writer ( ).add ( "cannot read " ).add ( one ), out.report );

		bool same = os::file_load ( beside, there ) == os::file_error::NONE && there.count ( ) == wanted.count ( ) && stock::bytes_equal ( there.data ( ), wanted.data ( ), wanted.count ( ) );

		if ( !same && os::file_replace ( beside, wanted ) != os::file_error::NONE )
			return outside_fail ( asked, 0, stock::writer ( ).add ( "cannot write " ).add ( beside ).add ( "; a running game may be using it" ), out.report );

		out.ships.push ( stock::move ( beside ) );

	}

	return true;

}