#include "content/cooking/serving/serving.h"
#include "content/cooking/cache/cache.h"
#include "content/cooking/letters/letters.h"
#include "content/cooking/noting/noting.h"
#include "content/cooking/pictures/pictures.h"
#include "content/cooking/sounds/sounds.h"
#include "content/following/following.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit content::served_roots content::serving_now;

content::serving_hold::~serving_hold ( ) {

	close ( );

}

void content::serving_hold::open ( const stock::text& folder, const stock::text& shared ) {

	close ( );

	if ( folder.empty ( ) )
		return;

	root = stock::path_normalize ( folder );

	os::write_hold hold ( serving_now.lock );

	if ( !serving_now.list )
		serving_now.list = stock::create < stock::list < served_root > > ( stock::memory_tag::ASSETS );

	for ( served_root& one : *serving_now.list ) {

		if ( !( one.root == root ) )
			continue;

		one.users++;

		if ( !shared.empty ( ) )
			one.shared = shared;

		return;

	}

	serving_now.list->push ( served_root { root, shared, 1 } );

}

void content::serving_hold::close ( ) {

	if ( root.empty ( ) )
		return;

	os::write_hold hold ( serving_now.lock );

	for ( int32_t i = serving_now.list->count ( ) - 1; i >= 0; i-- )
		if ( ( *serving_now.list ) [ i ].root == root && --( *serving_now.list ) [ i ].users == 0 )
			serving_now.list->remove ( i );

	root = stock::text ( );

	if ( !serving_now.list->empty ( ) )
		return;

	stock::destroy ( serving_now.list );
	serving_now.list = nullptr;
	noting_clear ( );

}

void content::serving_share ( const stock::text& root, const stock::text& shared ) {

	stock::text whole = stock::path_normalize ( root );

	os::write_hold hold ( serving_now.lock );

	serving_now.looked.store ( 0 );

	for ( int32_t i = 0; serving_now.list && i < serving_now.list->count ( ); i++ )
		if ( ( *serving_now.list ) [ i ].root == whole )
			( *serving_now.list ) [ i ].shared = shared;

}

bool content::serving_found ( const stock::text& path, served_root& out ) {

	os::read_hold hold ( serving_now.lock );

	for ( int32_t i = 0; serving_now.list && i < serving_now.list->count ( ); i++ ) {

		if ( !stock::path_holds ( ( *serving_now.list ) [ i ].root, path ) )
			continue;

		out = ( *serving_now.list ) [ i ];

		return true;

	}

	return false;

}

bool content::serving_root ( const stock::text& path, stock::text& out ) {

	served_root found;

	if ( !serving_found ( path, found ) )
		return false;

	out = found.root;

	return true;

}

bool content::serving_there ( const stock::text& shared ) {

	int64_t now = os::clock_now ( );

	if ( shared.empty ( ) )
		return false;

	if ( serving_now.looked.load ( ) == 0 || now - serving_now.looked.load ( ) > SERVING_LOOK_AGAIN ) {

		serving_now.away.store ( os::file_is_folder ( shared ) ? 0 : 1 );
		serving_now.looked.store ( now );

	}

	return serving_now.away.load ( ) == 0;

}

bool content::serving_make ( const stock::list < uint8_t >& from, asset_kind kind, const stock::list < settled_setting >& settled, const sound_cut& cut, stock::list < uint8_t >& out ) {

	if ( kind == asset_kind::FONT )
		return letters_cook ( from.data ( ), from.count ( ), settled, out );

	return kind == asset_kind::PICTURE ? pictures_cook ( from.data ( ), from.count ( ), settled, out ) : sounds_cook ( from.data ( ), from.count ( ), settled, cut, out );

}

bool content::serving_words ( const stock::text& root, const stock::text& whole, asset_kind kind, stock::list < settled_setting >& settled, sound_cut& cut, stock::text& words ) {

	defaults_settle ( root, whole, kind, settled );

	if ( kind == asset_kind::SOUND )
		cuts_load ( whole, cut );

	words = stock::writer ( ).add ( defaults_words ( settled ) ).add ( cuts_words ( cut ) ).take ( );

	return !words.empty ( );

}

bool content::serving_cooks ( asset_kind kind ) {

	return kind == asset_kind::PICTURE || kind == asset_kind::SOUND || kind == asset_kind::FONT;

}

bool content::serving_settled ( const stock::text& path, stock::list < settled_setting >& out ) {

	stock::text loose;
	stock::text whole = stock::path_normalize ( following_place ( path, loose ) ? loose : path );
	asset_kind kind = kinds_of ( path );
	sound_cut cut;
	stock::text root;
	stock::text words;

	out.clear ( );

	return known_has ( kind ) && serving_root ( whole, root ) && serving_words ( root, whole, kind, out, cut, words );

}

bool content::serving_changes ( const stock::text& path ) {

	stock::list < settled_setting > settled;

	return serving_cooks ( kinds_of ( path ) ) && serving_settled ( path, settled );

}

os::file_error content::serving_load ( const stock::text& path, stock::list < uint8_t >& out ) {

	os::file_error loaded = os::file_load ( path, out );
	asset_kind kind = kinds_of ( path );
	stock::list < settled_setting > settled;
	served_root found;

	if ( loaded != os::file_error::NONE || !serving_cooks ( kind ) || ( kind == asset_kind::PICTURE && !pictures_fit ( out.data ( ), out.count ( ) ) ) )
		return loaded;

	stock::text whole = stock::path_normalize ( path );
	stock::text words;
	sound_cut cut;

	if ( !serving_found ( whole, found ) || !serving_words ( found.root, whole, kind, settled, cut, words ) )
		return loaded;

	stock::text folder = stock::path_join ( found.root, CACHE_FOLDER );
	cache_key key = cache_key_of ( out.data ( ), out.count ( ), kind, words );
	stock::list < uint8_t > made;
	noted_file note;
	int64_t started = os::clock_now ( );
	bool there = false;

	note.path = path;
	note.kind = kind;
	note.from = out.count ( );
	note.how = noted_how::KEPT;

	if ( !cache_load ( folder, key, made ) ) {

		there = serving_there ( found.shared );
		note.how = there && cache_load ( found.shared, key, made ) ? noted_how::SHARED : serving_make ( out, kind, settled, cut, made ) ? noted_how::MADE : noted_how::FAILED;

	}

	note.to = made.count ( );
	note.took = os::clock_now ( ) - started;
	noting_add ( note );

	if ( note.how == noted_how::FAILED )
		return loaded;

	if ( note.how == noted_how::KEPT )
		serving_now.reused.add ( 1 );

	if ( note.how == noted_how::SHARED )
		serving_now.fetched.add ( 1 );

	if ( note.how == noted_how::MADE )
		serving_now.cooked.add ( 1 );

	if ( note.how != noted_how::KEPT && cache_save ( folder, key, made ) )
		cache_ignore ( folder );

	if ( note.how == noted_how::MADE && there )
		cache_save ( found.shared, key, made );

	out = stock::move ( made );

	return loaded;

}