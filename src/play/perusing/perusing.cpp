#include "play/perusing/perusing.h"
#include "content/packs/mounting/mounting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const content::held_kind play::perusing_kind = { perusing_make, nullptr, perusing_drop };

play::perusal::~perusal ( ) {

	perusing_clear ( *this );

}

bool play::perusing_make ( const stock::text& path, content::held_made& out ) {

	perused_file* made = stock::create < perused_file > ( stock::memory_tag::ASSETS );
	int64_t size = 0;

	made->path = stock::path_normalize ( path );
	made->there = content::mounting_size ( path, size ) == os::file_error::NONE && size <= PERUSING_FILE_MOST && content::mounting_load ( path, made->bytes ) == os::file_error::NONE;

	if ( !made->there ) {

		made->bytes.clear ( );
		out.why = stock::writer ( ).add ( path ).add ( size > PERUSING_FILE_MOST ? " is larger than 1 GB" : " cannot be read" ).take ( );

	}

	made->bytes.push ( 0 );
	out.data = made;

	return made->there;

}

void play::perusing_drop ( void* data ) {

	stock::destroy ( static_cast < perused_file* > ( data ) );

}

const uint8_t* play::perusing_read ( perusal& all, const stock::text& path, bool ahead, int64_t& size ) {

	stock::text key = stock::path_normalize ( path );
	os::lock_hold hold ( all.lock );
	perused_file* found = nullptr;

	for ( perused_file* one : all.files )
		if ( one->path == key )
			found = one;

	if ( !found ) {

		void* data = nullptr;

		if ( ahead )
			content::holding_take ( key, data, true );

		if ( !data ) {

			content::held_made made;

			perusing_make ( key, made );
			data = made.data;

		}

		found = static_cast < perused_file* > ( data );
		all.files.push ( found );

	}

	size = found->bytes.count ( ) - 1;

	return found->there ? found->bytes.data ( ) : nullptr;

}

bool play::perusing_forget ( perusal& all, const stock::text& path ) {

	stock::text key = stock::path_normalize ( path );
	os::lock_hold hold ( all.lock );

	for ( int32_t i = 0; i < all.files.count ( ); i++ ) {

		if ( !( all.files [ i ]->path == key ) )
			continue;

		all.gone.push ( all.files [ i ] );
		all.files.remove_fast ( i );

		return true;

	}

	return false;

}

void play::perusing_sweep ( perusal& all ) {

	os::lock_hold hold ( all.lock );

	for ( perused_file* one : all.gone )
		stock::destroy ( one );

	all.gone.clear ( );

}

void play::perusing_clear ( perusal& all ) {

	{

		os::lock_hold hold ( all.lock );

		for ( perused_file* one : all.files )
			all.gone.push ( one );

		all.files.clear ( );

	}

	perusing_sweep ( all );

}