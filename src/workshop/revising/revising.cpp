#include "workshop/revising/revising.h"
#include "workshop/journal/journal.h"
#include "os/files/files/files.h"
#include "stock/containers/list/list.h"
#include "stock/strings/writer/writer.h"

bool workshop::revising_load ( const stock::text& path, stock::text& out ) {

	stock::list < uint8_t > bytes;
	int64_t size = 0;

	out = stock::text ( );

	if ( os::file_size ( path, size ) != os::file_error::NONE || size > REVISING_MOST || os::file_load ( path, bytes ) != os::file_error::NONE )
		return false;

	out = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return true;

}

bool workshop::revising_write ( const stock::text& path, const stock::text& text, stock::text& why ) {

	os::file_error put = text.empty ( ) ? os::file_remove ( path ) : os::file_replace ( path, text.get ( ), text.size ( ) );

	if ( put == os::file_error::NONE || ( text.empty ( ) && put == os::file_error::NOT_FOUND ) )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( path ).add ( ": " ).add ( os::file_error_name ( put ) ).take ( );

	return false;

}

bool workshop::revising_store ( action_context& at, const stock::text& path, const stock::text& after, const char* title, stock::text& why ) {

	stock::text before;

	revising_load ( path, before );

	if ( before == after )
		return true;

	if ( !at.doc )
		return revising_write ( path, after, why );

	if ( journal_file ( *at.doc, path.get ( ), before, after, revising_write, title ) )
		return true;

	why = at.doc->problem;

	return false;

}