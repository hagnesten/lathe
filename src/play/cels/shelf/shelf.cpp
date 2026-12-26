#include "play/cels/shelf/shelf.h"
#include "sdk/lathe/lathe.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/packs/mounting/mounting.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

constinit play::cel_hold play::cel_now;

const play::cel_file* play::cel_find ( const char* path ) {

	if ( !path || !path [ 0 ] )
		return nullptr;

	stock::text full = animation::shelf_full ( path );
	stock::spin_hold held ( cel_now.guard );

	if ( !cel_now.open )
		cel_now.open = stock::create < cel_shelf > ( stock::memory_tag::ASSETS );

	for ( const cel_file* one : cel_now.open->files )
		if ( one->full == full )
			return one;

	cel_file* made = stock::create < cel_file > ( stock::memory_tag::ASSETS );
	stock::list < uint8_t > bytes;

	made->full = full;

	if ( content::mounting_load ( full, bytes ) != os::file_error::NONE )
		made->problem = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );
	else if ( !cel_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), made->made, made->problem ) )
		made->made = cel_sheet ( );

	cel_now.open->files.push ( made );

	return made;

}

void play::cel_forget ( const stock::text& full ) {

	stock::spin_hold held ( cel_now.guard );

	for ( int32_t i = 0; cel_now.open && i < cel_now.open->files.count ( ); i++ ) {

		if ( cel_now.open->files [ i ]->full != full )
			continue;

		stock::destroy ( cel_now.open->files [ i ] );
		cel_now.open->files.remove_fast ( i );
		cel_now.forgotten++;

		return;

	}

}

void play::cel_close ( ) {

	stock::spin_hold held ( cel_now.guard );

	if ( !cel_now.open )
		return;

	for ( cel_file* one : cel_now.open->files )
		stock::destroy ( one );

	stock::destroy ( cel_now.open );
	cel_now.open = nullptr;

}

const play::cel_clip* play::cel_clip_of ( const cel_sheet& from, uint32_t key, const char* name ) {

	uint32_t wanted = key != 0 ? key : lathe::event_key ( name );

	for ( const cel_clip& clip : from.clips )
		if ( clip.key == wanted )
			return &clip;

	return key == 0 && ( !name || !name [ 0 ] ) && !from.clips.empty ( ) ? &from.clips [ 0 ] : nullptr;

}

int32_t play::cel_cell_of ( const cel_sheet& from, uint32_t key, const char* name ) {

	uint32_t wanted = key != 0 ? key : name && name [ 0 ] ? lathe::event_key ( name ) : 0;

	if ( wanted == 0 || wanted == lathe::CELS_2D_CLIPS )
		return CEL_NONE;

	for ( int32_t i = 0; i < from.frames.count ( ); i++ )
		if ( from.frames [ i ].key == wanted )
			return i;

	return CEL_NONE;

}

const play::cel_look* play::cel_look_of ( const cel_sheet& from, uint32_t key, const char* name ) {

	uint32_t wanted = key != 0 ? key : lathe::event_key ( name );

	for ( const cel_look& look : from.looks )
		if ( lathe::event_key ( look.name.get ( ) ) == wanted )
			return &look;

	return key == 0 && ( !name || !name [ 0 ] ) && !from.looks.empty ( ) ? &from.looks [ 0 ] : nullptr;

}