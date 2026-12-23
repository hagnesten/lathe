#include "models/finishing/finishing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void models::finishing_add ( finishing_line& line, const char* letters, int32_t size ) {

	line.full = line.full || line.size + size > FINISHING_LETTERS_MOST;

	if ( line.full )
		return;

	stock::bytes_copy ( line.letters + line.size, letters, size );
	line.size += size;

}

void models::finishing_step ( finishing_line& line, int32_t value ) {

	char digits [ 12 ];
	int32_t from = 12;
	uint32_t left = value < 0 ? 0u - static_cast < uint32_t > ( value ) : static_cast < uint32_t > ( value );

	do {

		digits [ --from ] = static_cast < char > ( '0' + left % 10u );
		left /= 10u;

	} while ( left > 0 );

	if ( value < 0 )
		digits [ --from ] = '-';

	finishing_add ( line, "|", 1 );
	finishing_add ( line, digits + from, 12 - from );

}

int32_t models::finishing_steps ( float value ) {

	return static_cast < int32_t > ( stock::round ( stock::clamp ( value, -1000.0f, 1000.0f ) * FINISHING_STEPS ) );

}

stock::name models::finishing_name ( const finishing& from ) {

	finishing_line line;
	bool stuck = false;

	for ( const finishing_sticker& one : from.stickers )
		stuck = stuck || !one.picture.empty ( );

	if ( from.paint.empty ( ) && !stuck )
		return from.material;

	finishing_add ( line, from.material.get ( ), from.material.size ( ) );
	finishing_add ( line, "|", 1 );
	finishing_add ( line, from.paint.get ( ), from.paint.size ( ) );
	finishing_step ( line, finishing_steps ( stock::saturate ( from.wear ) ) );
	finishing_step ( line, from.seed );
	finishing_step ( line, stock::min ( stock::max ( from.detail, FINISHING_DETAIL_LEAST ), FINISHING_DETAIL_MOST ) );
	finishing_step ( line, finishing_steps ( stock::saturate ( from.sticker_rough ) ) );

	for ( const finishing_sticker& one : from.stickers ) {

		if ( one.picture.empty ( ) )
			continue;

		finishing_add ( line, "|", 1 );
		finishing_add ( line, one.picture.get ( ), one.picture.size ( ) );

		for ( float part : one.place )
			finishing_step ( line, finishing_steps ( part ) );

		finishing_step ( line, finishing_steps ( stock::saturate ( one.scrape ) ) );

	}

	if ( line.full )
		return stock::name ( stock::writer ( ).add ( from.material.get ( ) ).letter ( '|' ).take ( ) );

	stock::name made;

	made.at = stock::names_find ( line.letters, line.size );

	return made;

}

bool models::finishing_is ( stock::name path ) {

	for ( const char* at = path.get ( ); *at; at++ )
		if ( *at == '|' )
			return true;

	return false;

}

bool models::finishing_read ( stock::name path, finishing& out ) {

	stock::text parts [ FINISHING_PARTS ];
	int32_t count = 0;
	const char* from = path.get ( );

	out = finishing ( );

	for ( const char* at = from; ; at++ ) {

		if ( *at && *at != '|' )
			continue;

		if ( count >= FINISHING_PARTS )
			return false;

		parts [ count++ ] = stock::text ( from, static_cast < int32_t > ( at - from ) );
		from = at + 1;

		if ( !*at )
			break;

	}

	if ( count < FINISHING_FIRST || ( count - FINISHING_FIRST ) % 6 != 0 )
		return false;

	out.material = stock::name ( parts [ 0 ] );
	out.paint = stock::name ( parts [ 1 ] );
	out.wear = static_cast < float > ( finishing_number ( parts [ 2 ] ) ) / FINISHING_STEPS;
	out.seed = finishing_number ( parts [ 3 ] );
	out.detail = finishing_number ( parts [ 4 ] );
	out.sticker_rough = static_cast < float > ( finishing_number ( parts [ 5 ] ) ) / FINISHING_STEPS;

	for ( int32_t s = 0; s < ( count - FINISHING_FIRST ) / 6; s++ ) {

		const stock::text* of = parts + FINISHING_FIRST + s * 6;

		out.stickers [ s ].picture = stock::name ( of [ 0 ] );

		for ( int32_t i = 0; i < 4; i++ )
			out.stickers [ s ].place [ i ] = static_cast < float > ( finishing_number ( of [ i + 1 ] ) ) / FINISHING_STEPS;

		out.stickers [ s ].scrape = static_cast < float > ( finishing_number ( of [ 5 ] ) ) / FINISHING_STEPS;

	}

	return true;

}

int32_t models::finishing_number ( const stock::text& from ) {

	bool below = from.starts ( "-" );
	uint32_t made = 0;

	for ( int32_t i = below ? 1 : 0; i < from.size ( ); i++ )
		made = made * 10u + static_cast < uint32_t > ( from [ i ] - '0' );

	return static_cast < int32_t > ( below ? 0u - made : made );

}