#include "workshop/contrasting/contrasting.h"
#include "workshop/naming/naming.h"
#include "stock/codecs/hashing/hashing.h"

bool workshop::contrasting_can ( const stock::text& file ) {

	return contrasting_numbered ( file ) || file.ends ( CONTRASTING_MACHINE );

}

bool workshop::contrasting_entities ( const stock::text& file ) {

	return file.empty ( ) || file.ends ( CONTRASTING_SCENE ) || file.ends ( CONTRASTING_PATTERN );

}

bool workshop::contrasting_numbered ( const stock::text& file ) {

	return contrasting_entities ( file ) || file.ends ( CONTRASTING_WIRES );

}

bool workshop::contrasting_read ( const stock::text& file, const char* letters, int32_t size, stock::list < compared_entity >& out, stock::text& why ) {

	if ( file.ends ( CONTRASTING_MACHINE ) )
		return contrasting_machine ( letters, size, out, why );

	if ( file.ends ( CONTRASTING_WIRES ) )
		contrasting_wires ( letters, size, out );
	else
		comparing_split ( letters, size, out );

	return true;

}

void workshop::contrasting_wires ( const char* letters, int32_t size, stock::list < compared_entity >& out ) {

	comparing_split ( letters, size, out );

	for ( compared_entity& one : out ) {

		if ( one.parts.empty ( ) )
			continue;

		int32_t named = comparing_part ( one, "name" );
		stock::writer called;

		called.add ( naming_label ( one.parts [ 0 ].type.get ( ) ) );

		if ( named > 0 ) {

			const stock::text& line = one.parts [ named ].lines;
			int32_t from = line.find ( "\"" );
			int32_t to = from < 0 ? -1 : line.find ( "\"", from + 1 );

			if ( to > from + 1 )
				called.letter ( ' ' ).add ( line.part ( from + 1, to - from - 1 ) );

		}

		one.name = called.take ( );

	}

}

bool workshop::contrasting_machine ( const char* letters, int32_t size, stock::list < compared_entity >& out, stock::text& why ) {

	stock::json_document document;
	contrasting_reading r;

	out.clear ( );

	if ( !stock::json_read ( letters, size, document ) || stock::json_kind_of ( document, 0 ) != stock::json_kind::OBJECT ) {

		why = stock::writer ( ).add ( "the state machine cannot be read" ).add ( document.problem.empty ( ) ? "" : ": " ).add ( document.problem ).take ( );

		return false;

	}

	r.from = &document;
	r.out = &out;
	contrasting_object ( r, 0, stock::text ( CONTRASTING_WHOLE ), stock::text ( ), true );

	return true;

}

bool workshop::contrasting_holds_parts ( const contrasting_reading& r, int32_t node ) {

	return stock::json_kind_of ( *r.from, node ) == stock::json_kind::LIST && stock::json_kind_of ( *r.from, stock::json_item ( *r.from, node, 0 ) ) == stock::json_kind::OBJECT;

}

void workshop::contrasting_object ( const contrasting_reading& r, int32_t node, const stock::text& name, const stock::text& within, bool splits ) {

	compared_entity made;
	const stock::json_node* object = stock::json_at ( *r.from, node );

	made.name = name;

	for ( int32_t at = object ? object->first : JSON_NO_NODE; at != JSON_NO_NODE; at = stock::json_at ( *r.from, at )->next ) {

		if ( splits && contrasting_holds_parts ( r, at ) )
			continue;

		compared_part part;
		stock::json_writer value;

		stock::json_write_node ( value, *r.from, at );
		part.type = stock::text ( stock::json_key_of ( *r.from, at ) );
		part.lines = stock::writer ( ).add ( part.type ).letter ( ' ' ).add ( value.out.get ( ), value.out.size ( ) ).letter ( '\n' ).take ( );
		made.whole = stock::writer ( ).add ( made.whole ).add ( part.lines ).take ( );
		made.parts.push ( stock::move ( part ) );

	}

	made.id = contrasting_id ( r, name );
	r.out->push ( stock::move ( made ) );

	for ( int32_t at = object && splits ? object->first : JSON_NO_NODE; at != JSON_NO_NODE; at = stock::json_at ( *r.from, at )->next )
		if ( contrasting_holds_parts ( r, at ) )
			contrasting_items ( r, at, within );

}

void workshop::contrasting_items ( const contrasting_reading& r, int32_t node, const stock::text& within ) {

	stock::text key ( stock::json_key_of ( *r.from, node ) );
	bool layers = key == CONTRASTING_LAYERS;
	const stock::json_node* items = stock::json_at ( *r.from, node );

	for ( int32_t at = items->first; at != JSON_NO_NODE; at = stock::json_at ( *r.from, at )->next ) {

		stock::text called = contrasting_called ( r, at, key.get ( ) );
		stock::text whole = within.empty ( ) ? called : stock::writer ( ).add ( within ).add ( ": " ).add ( called ).take ( );

		contrasting_object ( r, at, whole, whole, layers );

	}

}

stock::text workshop::contrasting_called ( const contrasting_reading& r, int32_t item, const char* key ) {

	const char* name = stock::json_text_of ( *r.from, stock::json_member ( *r.from, item, "name" ) );
	const char* from = stock::json_text_of ( *r.from, stock::json_member ( *r.from, item, "from" ) );
	const char* to = stock::json_text_of ( *r.from, stock::json_member ( *r.from, item, "to" ) );
	const char* clip = stock::json_text_of ( *r.from, stock::json_member ( *r.from, item, "clip" ) );
	stock::text kind = naming_label ( key );
	stock::writer out;

	out.add ( kind.ends ( "s" ) ? kind.part ( 0, kind.size ( ) - 1 ) : kind );

	if ( name && name [ 0 ] )
		out.letter ( ' ' ).add ( name );

	if ( to && to [ 0 ] )
		out.letter ( ' ' ).add ( from && from [ 0 ] ? from : "any" ).add ( " to " ).add ( to );

	if ( clip && clip [ 0 ] && stock::json_member ( *r.from, item, "time" ) != JSON_NO_NODE )
		out.add ( " on " ).add ( clip );

	return out.take ( );

}

uint64_t workshop::contrasting_id ( const contrasting_reading& r, const stock::text& name ) {

	uint64_t seen = 0;

	for ( const compared_entity& one : *r.out )
		if ( one.name == name )
			seen++;

	return stock::hash_bytes ( name.get ( ), name.size ( ), seen + 1u ) | 1ull << CONTRASTING_ORDER_SHIFT;

}