#include "content/teaching/teaching.h"
#include "os/threading/threads/threads.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit content::taught_readers content::teaching_now;

void content::teaching_add ( const taught_reader& one ) {

	os::write_hold hold ( teaching_now.lock );

	if ( !teaching_now.list )
		teaching_now.list = stock::create < stock::list < taught_reader* > > ( stock::memory_tag::ASSETS );

	taught_reader* before = teaching_last ( one.ending );

	if ( before && before->owner == one.owner && before->run == one.run && before->stamp == one.stamp && before->kind == one.kind )
		return;

	if ( !before || before->stamp != one.stamp || before->kind != one.kind )
		teaching_now.changes.add ( 1 );

	taught_reader* made = stock::create < taught_reader > ( stock::memory_tag::ASSETS );

	*made = one;
	made->busy = 0;
	made->gone = false;
	teaching_now.list->push ( made );
	teaching_now.count.store ( teaching_now.list->count ( ) );

}

void content::teaching_drop ( const void* owner ) {

	while ( owner && !teaching_leave ( owner ) )
		os::thread_yield ( );

}

bool content::teaching_leave ( const void* owner ) {

	os::write_hold hold ( teaching_now.lock );
	bool left = true;

	for ( int32_t i = teaching_now.list ? teaching_now.list->count ( ) - 1 : -1; i >= 0; i-- ) {

		taught_reader* one = ( *teaching_now.list ) [ i ];

		if ( one->owner != owner )
			continue;

		bool shown = !one->gone && teaching_last ( one->ending ) == one;

		one->gone = true;

		if ( shown ) {

			const taught_reader* next = teaching_last ( one->ending );

			if ( !next || next->stamp != one->stamp || next->kind != one->kind )
				teaching_now.changes.add ( 1 );

		}

		if ( one->busy > 0 ) {

			left = false;

			continue;

		}

		stock::destroy ( one );
		teaching_now.list->remove ( i );

	}

	if ( teaching_now.list && teaching_now.list->empty ( ) ) {

		stock::destroy ( teaching_now.list );
		teaching_now.list = nullptr;

	}

	teaching_now.count.store ( teaching_now.list ? teaching_now.list->count ( ) : 0 );

	return left;

}

content::taught_reader* content::teaching_last ( const stock::text& ending ) {

	for ( int32_t i = teaching_now.list ? teaching_now.list->count ( ) - 1 : -1; i >= 0; i-- ) {

		taught_reader* one = ( *teaching_now.list ) [ i ];

		if ( !one->gone && stock::equal_folded ( one->ending.get ( ), ending.get ( ) ) )
			return one;

	}

	return nullptr;

}

bool content::teaching_find ( const stock::text& path, taught_reader& out ) {

	if ( teaching_now.count.load ( ) == 0 )
		return false;

	os::read_hold hold ( teaching_now.lock );
	const taught_reader* found = teaching_last ( stock::path_extension ( path ) );

	if ( found )
		out = *found;

	return found != nullptr;

}

content::asset_kind content::teaching_kind ( const stock::text& ending ) {

	if ( teaching_now.count.load ( ) == 0 )
		return asset_kind::NONE;

	os::read_hold hold ( teaching_now.lock );
	const taught_reader* found = teaching_last ( ending );

	return found ? found->kind : asset_kind::NONE;

}

bool content::teaching_run ( const stock::text& path, const stock::list < uint8_t >& bytes, stock::list < uint8_t >& out, stock::text& why ) {

	taught_reader* found = nullptr;

	{

		os::write_hold hold ( teaching_now.lock );

		found = teaching_last ( stock::path_extension ( path ) );

		if ( found )
			found->busy++;

	}

	out.clear ( );

	if ( !found ) {

		why = stock::text ( "the game's code no longer reads this kind of file" );

		return false;

	}

	bool fine = found->make ( found->run, stock::path_name ( path ), bytes, out, why );

	if ( !fine )
		out.clear ( );

	os::write_hold hold ( teaching_now.lock );

	found->busy--;

	return fine;

}

stock::text content::teaching_words ( const taught_reader& one, const stock::text& path ) {

	return stock::writer ( ).add ( "taught " ).hex ( one.stamp, 16 ).letter ( ' ' ).add ( stock::path_name ( path ) ).take ( );

}

void content::teaching_list ( stock::list < taught_reader >& out ) {

	os::read_hold hold ( teaching_now.lock );

	out.clear ( );

	for ( int32_t i = 0; teaching_now.list && i < teaching_now.list->count ( ); i++ ) {

		taught_reader* one = ( *teaching_now.list ) [ i ];

		if ( teaching_last ( one->ending ) == one )
			out.push ( *one );

	}

}