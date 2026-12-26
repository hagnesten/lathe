#include "workshop/drafting/drafting.h"
#include "workshop/journal/journal.h"
#include "workshop/machining/machining.h"
#include "workshop/making/making.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/files/files.h"
#include "stock/strings/writer/writer.h"

bool workshop::drafting_load ( const draft_kind& kind, const char* path, stock::text& out, stock::text& why ) {

	stock::list < uint8_t > bytes;
	int64_t size = 0;

	if ( !path [ 0 ] ) {

		why = stock::writer ( ).add ( "the " ).add ( kind.noun ).add ( " needs a path" ).take ( );

		return false;

	}

	stock::text full = animation::shelf_full ( path );

	if ( os::file_size ( full, size ) == os::file_error::NONE && size > kind.size_most ) {

		why = stock::writer ( ).add ( path ).add ( " is " ).bytes ( size ).add ( "; a " ).add ( kind.noun ).add ( " is at most " ).bytes ( kind.size_most ).take ( );

		return false;

	}

	if ( os::file_load ( full, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "there is no " ).add ( kind.noun ).add ( " at " ).add ( path ).add ( "; " ).add ( kind.maker ).add ( " makes one" ).take ( );

		return false;

	}

	out.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return true;

}

bool workshop::drafting_store ( action_context& at, const stock::text& path, const stock::text& before, const stock::text& after, const char* title, action_result& out ) {

	if ( after == before || journal_file ( *at.doc, path.get ( ), before, after, machining_write, title ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

bool workshop::drafting_free ( const draft_kind& kind, const char* path, action_result& out ) {

	if ( path [ 0 ] && !making_inside ( path, out.message ) )
		return false;

	if ( path [ 0 ] && !os::file_exists ( animation::shelf_full ( path ) ) )
		return true;

	if ( path [ 0 ] )
		out.message = stock::writer ( ).add ( "there is already a file at " ).add ( path ).take ( );
	else
		out.message = stock::writer ( ).add ( "the " ).add ( kind.noun ).add ( " needs a path" ).take ( );

	return false;

}

bool workshop::drafting_give ( action_context& at, const draft_kind& kind, const char* path, uint64_t id, bool had, action_result& out ) {

	if ( ( had || journal_add ( *at.doc, id, kind.component ) ) && journal_set ( *at.doc, id, kind.field, actions_quoted ( stock::text ( path ) ).get ( ) ) )
		return true;

	out.message = at.doc->problem;

	return false;

}