#include "content/packs/mounting/mounting.h"
#include "content/cooking/serving/serving.h"
#include "content/following/following.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"

constinit content::mounted_folders content::mounting_now;

bool content::mounting_add ( const stock::text& root, const stock::text& path, stock::text& why ) {

	os::write_hold hold ( mounting_now.lock );
	stock::text place = stock::path_normalize ( root );
	mounted_folder* folder = nullptr;

	for ( int32_t i = 0; mounting_now.list && i < mounting_now.list->count ( ); i++ )
		if ( ( *mounting_now.list ) [ i ]->root == place )
			folder = ( *mounting_now.list ) [ i ];

	billet* added = stock::create < billet > ( stock::memory_tag::ASSETS );

	if ( !billet_open ( path, folder ? folder->billets.back ( ) : nullptr, *added, why ) ) {

		stock::destroy ( added );

		return false;

	}

	if ( !mounting_now.list )
		mounting_now.list = stock::create < stock::list < mounted_folder* > > ( stock::memory_tag::ASSETS );

	if ( !folder ) {

		folder = stock::create < mounted_folder > ( stock::memory_tag::ASSETS );
		folder->root = place;
		mounting_now.list->push ( folder );

	}

	folder->billets.push ( added );

	return true;

}

void content::mounting_drop ( const stock::text& root ) {

	os::write_hold hold ( mounting_now.lock );
	stock::text place = stock::path_normalize ( root );

	if ( !mounting_now.list )
		return;

	for ( int32_t i = mounting_now.list->count ( ) - 1; i >= 0; i-- ) {

		mounted_folder* folder = ( *mounting_now.list ) [ i ];

		if ( !( folder->root == place ) )
			continue;

		for ( billet* one : folder->billets )
			stock::destroy ( one );

		stock::destroy ( folder );
		mounting_now.list->remove ( i );

	}

	if ( !mounting_now.list->empty ( ) )
		return;

	stock::destroy ( mounting_now.list );
	mounting_now.list = nullptr;

}

const content::billet_entry* content::mounting_find ( const stock::text& path, const billet*& from ) {

	if ( !mounting_now.list )
		return nullptr;

	stock::text whole = stock::path_normalize ( path );

	for ( const mounted_folder* folder : *mounting_now.list ) {

		stock::text inside;

		if ( !stock::path_relative_to ( whole, folder->root, inside ) )
			continue;

		for ( int32_t i = folder->billets.count ( ) - 1; i >= 0; i-- ) {

			const billet_entry* found = billet_find ( *folder->billets [ i ], inside );

			if ( !found )
				continue;

			from = folder->billets [ i ];

			return found->gone ? nullptr : found;

		}

	}

	return nullptr;

}

void content::mounting_entries ( const stock::text& root, stock::list < billet_entry >& out ) {

	os::read_hold hold ( mounting_now.lock );
	stock::text place = stock::path_normalize ( root );
	stock::group < stock::text > seen;

	out.clear ( );

	for ( int32_t i = 0; mounting_now.list && i < mounting_now.list->count ( ); i++ ) {

		const mounted_folder& folder = *( *mounting_now.list ) [ i ];

		if ( !( folder.root == place ) )
			continue;

		for ( int32_t k = folder.billets.count ( ) - 1; k >= 0; k-- )
			for ( const billet_entry& entry : folder.billets [ k ]->list.entries )
				if ( seen.add ( billet_key ( entry.path ) ) && !entry.gone )
					out.push ( entry );

	}

}

os::file_error content::mounting_load ( const stock::text& path, stock::list < uint8_t >& out ) {

	stock::text loose;

	if ( following_place ( path, loose ) )
		return serving_load ( loose, out );

	os::read_hold hold ( mounting_now.lock );
	const billet* from = nullptr;
	const billet_entry* found = mounting_find ( path, from );

	if ( !found )
		return serving_load ( path, out );

	return billet_load ( *from, *found, out ) ? os::file_error::NONE : os::file_error::FAILED;

}

os::file_error content::mounting_size ( const stock::text& path, int64_t& out ) {

	stock::text loose;

	if ( following_place ( path, loose ) )
		return os::file_size ( loose, out );

	os::read_hold hold ( mounting_now.lock );
	const billet* from = nullptr;
	const billet_entry* found = mounting_find ( path, from );

	if ( !found )
		return os::file_size ( path, out );

	out = found->size;

	return os::file_error::NONE;

}

bool content::mounting_exists ( const stock::text& path ) {

	int64_t size = 0;

	return mounting_size ( path, size ) == os::file_error::NONE || os::file_is_folder ( path );

}

bool content::mounting_holds ( const stock::text& path ) {

	stock::text loose;

	if ( following_place ( path, loose ) )
		return false;

	os::read_hold hold ( mounting_now.lock );
	const billet* from = nullptr;

	return mounting_find ( path, from ) != nullptr;

}