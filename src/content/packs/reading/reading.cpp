#include "content/packs/reading/reading.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool content::billet_open ( const stock::text& path, const billet* below, billet& out, stock::text& why ) {

	os::file_error opened = out.file.open ( path, os::map_mode::READ );

	if ( opened != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot open " ).add ( path ).add ( ": " ).add ( os::file_error_name ( opened ) ).take ( );

		return false;

	}

	if ( !billet_list_read ( out.file.data, out.file.size, out.list ) ) {

		why = stock::writer ( ).add ( path ).add ( " is damaged or not a billet" ).take ( );

		return false;

	}

	if ( out.list.below != 0 && !billet_follows ( below, out.list.below ) ) {

		why = stock::writer ( ).add ( path ).add ( " is a patch for another version of the game" ).take ( );

		return false;

	}

	out.below = out.list.below != 0 ? below : nullptr;

	for ( int32_t i = 0; i < out.list.entries.count ( ); i++ ) {

		const billet_entry& entry = out.list.entries [ i ];

		out.paths.set ( billet_key ( entry.path ), i );

		if ( !entry.gone && !ids_empty ( entry.id ) )
			out.ids.set ( entry.id, i );

	}

	for ( int32_t i = 0; i < out.list.blocks.count ( ); i++ ) {

		uint32_t packed = 0;

		if ( out.list.blocks [ i ].packed > 0 )
			out.blocks.set ( out.list.blocks [ i ].first, i );
		else if ( !billet_block_at ( out, out.list.blocks [ i ], packed ) ) {

			why = stock::writer ( ).add ( path ).add ( " needs a block the game does not have" ).take ( );

			return false;

		}

	}

	return true;

}

bool content::billet_follows ( const billet* below, uint64_t hash ) {

	for ( const billet* under = below; under; under = under->below )
		if ( under->list.hash == hash )
			return true;

	return false;

}

const content::billet_entry* content::billet_find ( const billet& in, const stock::text& path ) {

	const int32_t* at = in.paths.find ( billet_key ( path ) );

	return at ? &in.list.entries [ *at ] : nullptr;

}

const uint8_t* content::billet_block_at ( const billet& in, const billet_block& wanted, uint32_t& packed ) {

	if ( wanted.packed > 0 ) {

		packed = wanted.packed;

		return in.file.data + wanted.from;

	}

	for ( const billet* under = in.below; under; under = under->below ) {

		const int32_t* at = under->blocks.find ( wanted.first );

		if ( !at )
			continue;

		const billet_block& found = under->list.blocks [ *at ];

		packed = found.packed;

		return found.second == wanted.second && found.raw == wanted.raw ? under->file.data + found.from : nullptr;

	}

	return nullptr;

}

bool content::billet_block_read ( const billet& in, const billet_block& wanted, uint8_t* to, stock::press_room& room ) {

	uint32_t packed = 0;
	uint64_t second = 0;
	const uint8_t* bytes = billet_block_at ( in, wanted, packed );
	int32_t raw = static_cast < int32_t > ( wanted.raw );

	if ( !bytes )
		return false;

	if ( packed == wanted.raw )
		stock::bytes_copy ( to, bytes, raw );
	else if ( !stock::unpress_block ( bytes, static_cast < int32_t > ( packed ), to, raw, room ) )
		return false;

	return billet_hash ( to, raw, second ) == wanted.first && second == wanted.second;

}

bool content::billet_load ( const billet& from, const billet_entry& entry, stock::list < uint8_t >& out ) {

	stock::list < stock::press_room > room;
	int32_t made = 0;

	room.resize ( 1 );
	out.clear ( );
	out.resize ( static_cast < int32_t > ( entry.size ) );

	for ( int32_t i = entry.first; i < entry.first + entry.count; i++ ) {

		if ( !billet_block_read ( from, from.list.blocks [ i ], out.data ( ) + made, room [ 0 ] ) )
			return false;

		made += static_cast < int32_t > ( from.list.blocks [ i ].raw );

	}

	return true;

}