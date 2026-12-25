#include "content/packs/mounting/mounting.h"
#include "content/cooking/serving/serving.h"
#include "content/following/following.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit content::mounted_folders content::mounting_now;

bool content::mounting_add ( const stock::text& root, const stock::text& path, stock::text& why, const stock::text& part, bool extra ) {

	os::write_hold hold ( mounting_now.lock );
	stock::text place = stock::path_normalize ( root );
	mounted_folder* folder = nullptr;

	for ( int32_t i = 0; mounting_now.list && i < mounting_now.list->count ( ); i++ )
		if ( ( *mounting_now.list ) [ i ]->root == place )
			folder = ( *mounting_now.list ) [ i ];

	int32_t at = !folder ? 0 : extra ? folder->billets.count ( ) : folder->own;
	billet* added = stock::create < billet > ( stock::memory_tag::ASSETS );

	if ( !billet_open ( path, at > 0 ? folder->billets [ at - 1 ] : nullptr, *added, why ) ) {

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

	added->part = part;
	folder->billets.insert ( at, added );
	folder->own += extra ? 0 : 1;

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

const content::billet_entry* content::mounting_inside ( const mounted_folder& folder, const stock::text& path, const billet*& from ) {

	const billet* gone = nullptr;

	for ( int32_t i = folder.billets.count ( ) - 1; i >= 0; i-- ) {

		const billet* one = folder.billets [ i ];
		const billet_entry* found = gone && gone->part == one->part ? nullptr : billet_find ( *one, path );

		if ( !found )
			continue;

		if ( !found->gone ) {

			from = one;

			return found;

		}

		if ( one->part.empty ( ) )
			return nullptr;

		gone = one;

	}

	return nullptr;

}

const content::billet_entry* content::mounting_find ( const stock::text& path, const billet*& from ) {

	if ( !mounting_now.list )
		return nullptr;

	stock::text whole = stock::path_normalize ( path );

	for ( const mounted_folder* folder : *mounting_now.list ) {

		stock::text inside;

		if ( !stock::path_relative_to ( whole, folder->root, inside ) )
			continue;

		if ( const billet_entry* found = mounting_inside ( *folder, inside, from ) )
			return found;

	}

	return nullptr;

}

void content::mounting_entries ( const stock::text& root, stock::list < billet_entry >& out ) {

	os::read_hold hold ( mounting_now.lock );
	stock::text place = stock::path_normalize ( root );

	out.clear ( );

	for ( int32_t i = 0; mounting_now.list && i < mounting_now.list->count ( ); i++ ) {

		const mounted_folder& folder = *( *mounting_now.list ) [ i ];

		if ( !( folder.root == place ) )
			continue;

		for ( int32_t k = folder.billets.count ( ) - 1; k >= 0; k-- )
			for ( const billet_entry& entry : folder.billets [ k ]->list.entries ) {

				const billet* from = nullptr;

				if ( mounting_inside ( folder, entry.path, from ) == &entry )
					out.push ( entry );

			}

	}

}

os::file_error content::mounting_load ( const stock::text& path, stock::list < uint8_t >& out, stock::text* why ) {

	stock::text loose;

	if ( following_place ( path, loose ) )
		return serving_load ( loose, out, why );

	os::read_hold hold ( mounting_now.lock );
	const billet* from = nullptr;
	const billet_entry* found = mounting_find ( path, from );

	if ( !found )
		return serving_load ( path, out, why );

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

bool content::mounting_print ( const stock::text& path, uint64_t& hash, int64_t& size ) {

	stock::text loose;

	if ( following_place ( path, loose ) )
		return false;

	os::read_hold hold ( mounting_now.lock );
	const billet* from = nullptr;
	const billet_entry* found = mounting_find ( path, from );

	if ( !found )
		return false;

	hash = found->hash;
	size = found->size;

	return true;

}

bool content::mounting_fits ( const stock::text& path, int64_t most, const char* what, stock::text& why ) {

	int64_t size = 0;

	if ( mounting_size ( path, size ) != os::file_error::NONE || size <= most )
		return true;

	why = stock::writer ( ).add ( stock::path_name ( path ) ).add ( " is " ).bytes ( size ).add ( "; " ).add ( what ).add ( " is at most " ).bytes ( most ).take ( );

	return false;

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

bool content::mounting_fetch ( const stock::text& path, const char* kind, int64_t most, stock::list < uint8_t >& out, stock::text& why, const char* named ) {

	int64_t size = 0;

	out.clear ( );

	if ( mounting_size ( path, size ) == os::file_error::NONE && size > most ) {

		why = stock::writer ( ).add ( named ? named : path.get ( ) ).add ( " is " ).bytes ( size ).add ( "; " ).add ( kind ).add ( " is at most " ).bytes ( most ).take ( );

		return false;

	}

	if ( mounting_load ( path, out ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot read " ).add ( named ? named : path.get ( ) ).take ( );

	return false;

}