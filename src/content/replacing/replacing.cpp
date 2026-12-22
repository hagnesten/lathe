#include "content/replacing/replacing.h"
#include "content/sidecars/sidecars.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"

bool content::replacing_plan ( asset_links& links, const stock::text& old, const stock::text& now, replace_plan& out, stock::text& why ) {

	stock::text whole [ 2 ];
	const stock::text* given [ 2 ] = { &old, &now };
	sidecar side;
	stock::text unread;

	for ( int32_t i = 0; i < 2; i++ )
		whole [ i ] = stock::path_normalize ( stock::path_is_absolute ( *given [ i ] ) ? *given [ i ] : stock::path_join ( links.root, *given [ i ] ) );

	int32_t next = links_find ( links, whole [ 1 ] );

	out.from = links_find ( links, whole [ 0 ] );

	if ( next < 0 )
		why = stock::writer ( ).add ( "there is no " ).add ( now ).add ( " in the game's folder" ).take ( );
	else if ( next == out.from )
		why = stock::text ( "name two different files" );
	else if ( kinds_of ( whole [ 0 ] ) != kinds_of ( whole [ 1 ] ) || links_role ( whole [ 0 ] ) != links_role ( whole [ 1 ] ) )
		why = stock::writer ( ).add ( now ).add ( " is another kind of file than " ).add ( old ).take ( );

	if ( !why.empty ( ) )
		return false;

	if ( out.from < 0 ) {

		link_file gone;

		gone.path = whole [ 0 ];
		out.from = links.files.count ( );
		links.places.set ( links_key ( gone.path ), out.from );
		links.files.push ( stock::move ( gone ) );

	}

	out.now = links.files [ next ].path;

	if ( sidecars_load ( out.now, side, unread ) )
		out.id = ids_text ( side.id );

	return true;

}

bool content::replacing_text ( const asset_links& links, const link_file& one, const replace_plan& plan, const stock::text& before, stock::text& after, replace_count& out ) {

	const uint8_t* bytes = reinterpret_cast < const uint8_t* > ( before.get ( ) );
	int64_t size = before.size ( );
	int64_t from = 0;
	int64_t end = 0;
	int64_t kept = 0;
	stock::writer made;
	int32_t changed = 0;

	for ( int64_t at = 1; links_span ( bytes, size, at, from, end ); ) {

		stock::text words ( before.get ( ) + from, static_cast < int32_t > ( end - from ) );
		stock::text written;
		bool named = false;

		if ( from < kept || ( one.role == link_role::CODE && ( from == 0 || bytes [ from - 1 ] != '"' ) ) )
			continue;

		if ( !replacing_words ( links, one, plan, words, written, named ) ) {

			out.left += named ? 1 : 0;

			continue;

		}

		made.add ( before.get ( ) + kept, static_cast < int32_t > ( from - kept ) ).add ( written );
		kept = end;
		changed++;

		int64_t id = plan.id.empty ( ) ? -1 : replacing_id ( bytes, size, end );

		if ( id < 0 )
			continue;

		made.add ( before.get ( ) + kept, static_cast < int32_t > ( id - kept ) ).add ( plan.id );
		kept = id + plan.id.size ( );

	}

	if ( changed == 0 )
		return false;

	made.add ( before.get ( ) + kept, static_cast < int32_t > ( size - kept ) );
	after = made.take ( );
	out.changed += changed;

	return true;

}

bool content::replacing_words ( const asset_links& links, const link_file& one, const replace_plan& plan, const stock::text& words, stock::text& out, bool& named ) {

	stock::text plain = links_unescape ( words );
	stock::text spelled;
	stock::writer made;
	int32_t start = 0;
	bool beside = false;
	bool escaped = false;
	int32_t found = links_resolve_words ( links, one, words, start, beside );

	if ( found < 0 && plain.size ( ) < words.size ( ) ) {

		found = links_resolve_words ( links, one, plain, start, beside );
		escaped = true;

	}

	named = found == plan.from;

	if ( !named || ( escaped && start > 0 ) )
		return false;

	if ( stock::path_is_absolute ( plain.part ( start, plain.size ( ) - start ) ) )
		spelled = plan.now;
	else if ( !stock::path_relative_to ( plan.now, beside ? stock::path_parent ( one.path ) : links.root, spelled ) )
		return false;

	if ( spelled.starts ( ".." ) && one.kind != asset_kind::MAP && ( one.role == link_role::ASSET || one.role == link_role::PART || !stock::path_relative_to ( plan.now, links.root, spelled ) ) )
		return false;

	for ( int32_t i = 0; i < spelled.size ( ); i++ ) {

		if ( !links_letter ( static_cast < uint8_t > ( spelled [ i ] ) ) )
			return false;

		if ( escaped && ( spelled [ i ] == ' ' || spelled [ i ] == '%' ) )
			made.letter ( '%' ).hex ( static_cast < uint8_t > ( spelled [ i ] ), 2 );
		else
			made.letter ( spelled [ i ] );

	}

	out = stock::writer ( ).add ( words.part ( 0, start ) ).add ( made.get ( ), made.size ( ) ).take ( );

	return true;

}

int64_t content::replacing_id ( const uint8_t* bytes, int64_t size, int64_t end ) {

	while ( end < size && links_letter ( bytes [ end ] ) )
		end++;

	if ( size - end < IDS_LETTERS + 4 || bytes [ end ] != '"' || bytes [ end + 1 ] != ' ' || bytes [ end + 2 ] != '"' || bytes [ end + 3 + IDS_LETTERS ] != '"' )
		return -1;

	for ( int32_t i = 0; i < IDS_LETTERS; i++ )
		if ( !links_plain ( bytes [ end + 3 + i ] ) )
			return -1;

	return end + 3;

}