#include "content/cooking/serving/serving.h"
#include "content/cooking/cache/cache.h"
#include "content/cooking/pictures/pictures.h"
#include "content/cooking/sounds/sounds.h"
#include "content/settings/defaults/defaults.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"

constinit content::served_roots content::serving_now;

content::serving_hold::~serving_hold ( ) {

	close ( );

}

void content::serving_hold::open ( const stock::text& folder ) {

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

		return;

	}

	serving_now.list->push ( served_root { root, 1 } );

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

}

bool content::serving_root ( const stock::text& path, stock::text& out ) {

	os::read_hold hold ( serving_now.lock );

	for ( int32_t i = 0; serving_now.list && i < serving_now.list->count ( ); i++ ) {

		if ( !stock::path_holds ( ( *serving_now.list ) [ i ].root, path ) )
			continue;

		out = ( *serving_now.list ) [ i ].root;

		return true;

	}

	return false;

}

os::file_error content::serving_load ( const stock::text& path, stock::list < uint8_t >& out ) {

	os::file_error loaded = os::file_load ( path, out );
	stock::text whole = stock::path_normalize ( path );
	asset_kind kind = kinds_of ( path );
	stock::text root;

	if ( loaded != os::file_error::NONE || !known_has ( kind ) || !serving_root ( whole, root ) || ( kind == asset_kind::PICTURE && !pictures_fit ( out.data ( ), out.count ( ) ) ) )
		return loaded;

	stock::list < settled_setting > settled;

	defaults_settle ( root, whole, kind, settled );

	stock::text words = defaults_words ( settled );

	if ( words.empty ( ) )
		return loaded;

	stock::text folder = stock::path_join ( root, CACHE_FOLDER );
	cache_key key = cache_key_of ( out.data ( ), out.count ( ), kind, words );
	stock::list < uint8_t > made;

	if ( cache_load ( folder, key, made ) ) {

		serving_now.reused.add ( 1 );
		out = stock::move ( made );

		return loaded;

	}

	bool fine = kind == asset_kind::PICTURE ? pictures_cook ( out.data ( ), out.count ( ), settled, made ) : sounds_cook ( out.data ( ), out.count ( ), settled, made );

	if ( !fine )
		return loaded;

	serving_now.cooked.add ( 1 );
	cache_save ( folder, key, made );
	out = stock::move ( made );

	return loaded;

}