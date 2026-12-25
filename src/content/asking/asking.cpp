#include "content/asking/asking.h"
#include "os/threading/threads/threads.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"

constinit content::asked_checks content::asking_now;

void content::asking_add ( const asked_check& one ) {

	os::write_hold hold ( asking_now.lock );

	if ( !asking_now.list )
		asking_now.list = stock::create < stock::list < asked_check* > > ( stock::memory_tag::ASSETS );

	asked_check* made = stock::create < asked_check > ( stock::memory_tag::ASSETS );

	*made = one;
	made->busy = 0;
	made->gone = false;
	asking_now.list->push ( made );
	asking_now.count.store ( asking_now.list->count ( ) );

}

void content::asking_drop ( const void* owner ) {

	while ( owner && !asking_leave ( owner ) )
		os::thread_yield ( );

}

bool content::asking_leave ( const void* owner ) {

	os::write_hold hold ( asking_now.lock );
	bool left = true;

	for ( int32_t i = asking_now.list ? asking_now.list->count ( ) - 1 : -1; i >= 0; i-- ) {

		asked_check* one = ( *asking_now.list ) [ i ];

		if ( one->owner != owner )
			continue;

		one->gone = true;

		if ( one->busy > 0 ) {

			left = false;

			continue;

		}

		stock::destroy ( one );
		asking_now.list->remove ( i );

	}

	if ( asking_now.list && asking_now.list->empty ( ) ) {

		stock::destroy ( asking_now.list );
		asking_now.list = nullptr;

	}

	asking_now.count.store ( asking_now.list ? asking_now.list->count ( ) : 0 );

	return left;

}

uint64_t content::asking_stamp ( const stock::text& path ) {

	if ( asking_now.count.load ( ) == 0 )
		return 0;

	os::read_hold hold ( asking_now.lock );
	stock::text ending = stock::path_extension ( path );
	stock::list < uint64_t > stamps;

	for ( int32_t i = 0; asking_now.list && i < asking_now.list->count ( ); i++ ) {

		const asked_check* one = ( *asking_now.list ) [ i ];

		if ( !one->gone && stock::equal_folded ( one->ending.get ( ), ending.get ( ) ) )
			stamps.push ( one->stamp );

	}

	return stamps.empty ( ) ? 0 : stock::hash_bytes ( stamps.data ( ), stamps.count ( ) * static_cast < int64_t > ( sizeof ( uint64_t ) ) ) | 1;

}

void content::asking_run ( const stock::text& path, const stock::text& name, const stock::list < uint8_t >& bytes, stock::list < asked_note >& out ) {

	stock::list < asked_check* > found;
	stock::text ending = stock::path_extension ( path );

	out.clear ( );

	{

		os::write_hold hold ( asking_now.lock );

		for ( int32_t i = 0; asking_now.list && i < asking_now.list->count ( ); i++ ) {

			asked_check* one = ( *asking_now.list ) [ i ];

			if ( one->gone || !stock::equal_folded ( one->ending.get ( ), ending.get ( ) ) )
				continue;

			one->busy++;
			found.push ( one );

		}

	}

	for ( asked_check* one : found )
		one->make ( one->run, name, bytes, out );

	os::write_hold hold ( asking_now.lock );

	for ( asked_check* one : found )
		one->busy--;

}