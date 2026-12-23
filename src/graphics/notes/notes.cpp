#include "graphics/notes/notes.h"
#include "stock/strings/writer/writer.h"

void graphics::notes_say ( notes& into, const stock::text& words ) {

	if ( words.empty ( ) || into.said.count ( ) >= NOTES_MOST )
		return;

	for ( const stock::text& one : into.said )
		if ( one == words )
			return;

	into.said.push ( words );

}

void graphics::notes_limit ( notes& into, int32_t most, const char* what ) {

	notes_say ( into, stock::writer ( ).add ( "more than " ).number ( most ).letter ( ' ' ).add ( what ).add ( " are in use; the rest are not shown" ).take ( ) );

}

bool graphics::notes_next ( notes& from, stock::text& out ) {

	if ( from.told >= from.said.count ( ) )
		return false;

	out = from.said [ from.told++ ];

	return true;

}