#include "workshop/querying/querying.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::querying_parse ( const stock::text& typed, content_query& out ) {

	int32_t from = 0;

	out = content_query ( );

	for ( int32_t i = 0; i <= typed.size ( ); i++ ) {

		if ( i < typed.size ( ) && typed [ i ] != ' ' && typed [ i ] != '\t' )
			continue;

		if ( i > from ) {

			stock::text word = typed.part ( from, i - from );
			int32_t colon = word.find ( ":" );
			stock::text key = colon > 0 ? word.part ( 0, colon ) : stock::text ( );
			stock::text value = colon > 0 ? word.part ( colon + 1, word.size ( ) - colon - 1 ) : stock::text ( );

			if ( stock::equal_folded ( key.get ( ), "kind" ) || stock::equal_folded ( key.get ( ), "t" ) ) {

				int32_t kind = querying_kind ( value );

				if ( kind >= 0 )
					out.kinds.push ( kind );
				else
					out.wrong.push ( word );

			} else if ( stock::equal_folded ( key.get ( ), "label" ) || stock::equal_folded ( key.get ( ), "l" ) ) {

				if ( value.empty ( ) )
					out.wrong.push ( word );
				else
					out.labels.push ( value );

			} else if ( stock::equal_folded ( key.get ( ), "note" ) || stock::equal_folded ( key.get ( ), "n" ) ) {

				int32_t equals = value.find ( "=" );
				content::asset_setting wanted;

				wanted.name = equals >= 0 ? value.part ( 0, equals ) : value;
				wanted.value = equals >= 0 ? value.part ( equals + 1, value.size ( ) - equals - 1 ) : stock::text ( );

				if ( wanted.name.empty ( ) )
					out.wrong.push ( word );
				else
					out.notes.push ( wanted );

			} else if ( stock::equal_folded ( key.get ( ), "in" ) && stock::equal_folded ( value.get ( ), "here" ) ) {

				out.here = true;

			} else if ( stock::equal_folded ( key.get ( ), "is" ) && stock::equal_folded ( value.get ( ), "unused" ) ) {

				out.unused = true;

			} else {

				out.words.push ( word );

			}

		}

		from = i + 1;

	}

}

bool workshop::querying_empty ( const content_query& query ) {

	return query.words.empty ( ) && query.kinds.empty ( ) && query.labels.empty ( ) && query.notes.empty ( ) && query.wrong.empty ( ) && !query.unused;

}

int32_t workshop::querying_kind ( const stock::text& name ) {

	for ( int32_t i = 0; i < LISTING_KINDS; i++ ) {

		const char* one = listing_kind_name ( static_cast < listing_kind > ( i ) );
		stock::text plural ( stock::writer ( ).add ( one ).letter ( 's' ).get ( ) );

		if ( stock::equal_folded ( name.get ( ), one ) || stock::equal_folded ( name.get ( ), plural.get ( ) ) )
			return i;

	}

	return -1;

}

bool workshop::querying_matches ( const content_query& query, const listing_entry& one, const stock::text& relative, const stock::list < stock::text >* labels, const stock::list < content::asset_setting >* notes ) {

	if ( !query.wrong.empty ( ) )
		return false;

	bool kind = query.kinds.empty ( );

	for ( int32_t wanted : query.kinds )
		kind = kind || static_cast < int32_t > ( one.kind ) == wanted;

	if ( !kind )
		return false;

	for ( const stock::text& word : query.words )
		if ( !stock::contains_folded ( relative.get ( ), word.get ( ) ) )
			return false;

	for ( const stock::text& label : query.labels ) {

		bool found = false;

		for ( int32_t i = 0; labels && i < labels->count ( ) && !found; i++ )
			found = stock::equal_folded ( ( *labels ) [ i ].get ( ), label.get ( ) );

		if ( !found )
			return false;

	}

	for ( const content::asset_setting& wanted : query.notes ) {

		bool found = false;

		for ( int32_t i = 0; notes && i < notes->count ( ) && !found; i++ )
			found = stock::equal_folded ( ( *notes ) [ i ].name.get ( ), wanted.name.get ( ) ) && stock::contains_folded ( ( *notes ) [ i ].value.get ( ), wanted.value.get ( ) );

		if ( !found )
			return false;

	}

	return true;

}

stock::text workshop::querying_relative ( const stock::text& root, const stock::text& path ) {

	stock::text whole = stock::path_normalize ( path );
	stock::text base = stock::path_normalize ( root );

	if ( whole.size ( ) > base.size ( ) && stock::path_holds ( base, whole ) )
		return whole.part ( base.size ( ) + 1, whole.size ( ) - base.size ( ) - 1 );

	return whole;

}

void workshop::querying_walk ( const stock::text& root, stock::list < listing_entry >& out ) {

	stock::list < os::folder_entry > found;

	out.clear ( );

	if ( root.empty ( ) || os::folder_walk ( root, found ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& entry : found ) {

		if ( entry.folder || entry.name.empty ( ) || entry.name [ 0 ] == '.' || entry.name.find ( "/." ) >= 0 || entry.name.find ( "\\." ) >= 0 )
			continue;

		listing_entry one;

		one.path = stock::path_join ( root, entry.name );
		one.name = stock::path_name ( entry.name );
		one.kind = listing_kind_of ( entry.name, false );
		one.size = entry.size;
		out.push ( one );

		if ( out.count ( ) >= QUERYING_MOST )
			return;

	}

}