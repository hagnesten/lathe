#include "content/following/following.h"
#include "os/files/files/files.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"

constinit content::followed_folders content::following_now;

void content::following_start ( const stock::text& root, const stock::text& source ) {

	following_stop ( root );

	os::write_hold hold ( following_now.lock );
	followed_folder made;

	if ( !following_now.list )
		following_now.list = stock::create < stock::list < followed_folder > > ( stock::memory_tag::ASSETS );

	made.root = stock::path_normalize ( root );
	made.source = stock::path_normalize ( source );
	following_now.list->push ( stock::move ( made ) );
	following_now.count.store ( following_now.list->count ( ) );

}

void content::following_stop ( const stock::text& root ) {

	os::write_hold hold ( following_now.lock );
	stock::text place = stock::path_normalize ( root );

	if ( !following_now.list )
		return;

	for ( int32_t i = following_now.list->count ( ) - 1; i >= 0; i-- )
		if ( ( *following_now.list ) [ i ].root == place )
			following_now.list->remove ( i );

	following_now.count.store ( following_now.list->count ( ) );

	if ( !following_now.list->empty ( ) )
		return;

	stock::destroy ( following_now.list );
	following_now.list = nullptr;

}

bool content::following_place ( const stock::text& path, stock::text& out ) {

	if ( following_now.count.load ( ) == 0 )
		return false;

	os::read_hold hold ( following_now.lock );
	stock::text whole = stock::path_normalize ( path );

	for ( int32_t i = 0; following_now.list && i < following_now.list->count ( ); i++ ) {

		const followed_folder& one = ( *following_now.list ) [ i ];
		stock::text inside;

		if ( !stock::path_relative_to ( whole, one.root, inside ) )
			continue;

		stock::text loose = stock::path_join ( one.source, inside );

		if ( !os::file_exists ( loose ) )
			continue;

		out = loose;

		return true;

	}

	return false;

}