#include "content/ids/ids.h"
#include "os/random/entropy/entropy.h"
#include "os/time/clock/clock.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool content::ids_make ( asset_id& out ) {

	uint64_t words [ 2 ] = { 0, 0 };

	if ( !os::entropy_fill ( words, sizeof ( words ) ) ) {

		uint64_t now = static_cast < uint64_t > ( os::clock_now ( ) );

		words [ 0 ] = stock::hash_fold ( stock::hash_of ( now ), reinterpret_cast < uint64_t > ( &out ) );
		words [ 1 ] = stock::hash_fold ( words [ 0 ], stock::hash_of ( now ^ 0x9e3779b97f4a7c15ull ) );

	}

	out.high = words [ 0 ];
	out.low = words [ 1 ];

	if ( ids_empty ( out ) )
		out.low = 1;

	return true;

}

bool content::ids_empty ( const asset_id& id ) {

	return id.high == 0 && id.low == 0;

}

uint64_t content::hash_of ( const asset_id& id ) {

	return stock::hash_fold ( id.high ^ HASH_FIRST, id.low ^ HASH_SECOND );

}

stock::text content::ids_text ( const asset_id& id ) {

	return stock::text ( stock::writer ( ).hex ( id.high, 16 ).hex ( id.low, 16 ).get ( ) );

}

bool content::ids_read ( const char* letters, int32_t size, asset_id& out ) {

	if ( !letters || size != IDS_LETTERS )
		return false;

	uint64_t words [ 2 ] = { 0, 0 };

	for ( int32_t i = 0; i < IDS_LETTERS; i++ ) {

		int32_t value = stock::scan_hex_digit ( letters [ i ] );

		if ( value < 0 )
			return false;

		words [ i / 16 ] = ( words [ i / 16 ] << 4 ) | static_cast < uint64_t > ( value );

	}

	out.high = words [ 0 ];
	out.low = words [ 1 ];

	return !ids_empty ( out );

}

content::asset_id content::ids_part ( const asset_id& whole, const stock::text& name ) {

	asset_id made;
	uint64_t named = stock::hash_of ( name );

	made.high = stock::hash_fold ( whole.high, named );
	made.low = stock::hash_fold ( whole.low, stock::hash_of ( named ^ whole.high ) );

	if ( ids_empty ( made ) )
		made.low = 1;

	return made;

}