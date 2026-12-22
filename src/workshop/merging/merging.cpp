#include "workshop/merging/merging.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::merging_split ( const stock::text& from, stock::list < merging_line >& out ) {

	const char* letters = from.get ( );

	for ( int32_t at = 0; at < from.size ( ); ) {

		merging_line one;
		int32_t spaces = 0;

		one.letters = letters + at;

		while ( at + one.size < from.size ( ) && one.letters [ one.size ] != '\n' ) {

			if ( one.letters [ one.size ] == ' ' && ++spaces == 2 )
				one.name = one.size;

			one.size++;

		}

		if ( spaces < 2 )
			one.name = one.size;

		at += one.size + 1;
		out.push ( one );

	}

}

const workshop::merging_line* workshop::merging_find ( const stock::list < merging_line >& in, const merging_line& like ) {

	for ( const merging_line& one : in )
		if ( one.name == like.name && stock::bytes_equal ( one.letters, like.letters, like.name ) )
			return &one;

	return nullptr;

}

bool workshop::merging_same ( const merging_line* a, const merging_line* b ) {

	if ( !a || !b )
		return a == b;

	return a->size == b->size && stock::bytes_equal ( a->letters, b->letters, a->size );

}

stock::text workshop::merging_values ( const stock::text& from, const stock::text& to, const stock::text& now, bool careful ) {

	if ( from == now )
		return to;

	if ( to.empty ( ) )
		return careful ? now : to;

	if ( now.empty ( ) )
		return from.empty ( ) ? to : now;

	stock::list < merging_line > were;
	stock::list < merging_line > wanted;
	stock::list < merging_line > are;
	stock::writer out;

	merging_split ( from, were );
	merging_split ( to, wanted );
	merging_split ( now, are );

	for ( const merging_line& one : are ) {

		const merging_line* was = merging_find ( were, one );
		const merging_line* next = merging_find ( wanted, one );
		bool changes = !merging_same ( was, next ) && ( !careful || merging_same ( was, &one ) );
		const merging_line* kept = changes ? next : &one;

		if ( kept )
			out.add ( kept->letters, kept->size ).letter ( '\n' );

	}

	for ( const merging_line& one : wanted )
		if ( !merging_find ( are, one ) && !merging_find ( were, one ) )
			out.add ( one.letters, one.size ).letter ( '\n' );

	return out.take ( );

}

stock::text workshop::merging_file ( const stock::text& from, const stock::text& to, const stock::text& now ) {

	return from == now ? to : now;

}

bool workshop::merging_about ( const stock::text& values, uint64_t id, const stock::text& type ) {

	stock::writer head;
	stock::list < merging_line > lines;

	head.letter ( '@' ).natural ( id ).letter ( ' ' );
	head.add ( type );
	merging_split ( values, lines );

	for ( const merging_line& one : lines ) {

		if ( one.size < head.size ( ) || !stock::bytes_equal ( one.letters, head.get ( ), head.size ( ) ) )
			return false;

		if ( !type.empty ( ) && one.size > head.size ( ) && one.letters [ head.size ( ) ] != '.' )
			return false;

	}

	return true;

}