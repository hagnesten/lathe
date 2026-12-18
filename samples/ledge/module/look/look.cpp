#include "look/look.h"

void ledge::look_tally ( const tally& state, const lathe::view& seen, lathe::draw out ) {

	const float pale [ 4 ] = { 0.96f, 0.96f, 0.92f, 1.0f };
	const float gold [ 4 ] = { 1.0f, 0.82f, 0.3f, 1.0f };
	const float shade [ 4 ] = { 0.08f, 0.12f, 0.24f, 0.6f };
	float scale = lathe::max ( LEDGE_SCALE_LEAST, static_cast < float > ( seen.height ) / LEDGE_HEIGHT );
	float size = LEDGE_TEXT * scale;
	float margin = LEDGE_MARGIN * scale;
	char line [ 64 ];
	int32_t at = 0;
	const char* coins = "COINS ";

	for ( int32_t i = 0; coins [ i ]; i++ )
		line [ at++ ] = coins [ i ];

	at = look_number ( line, at, state.taken );
	line [ at++ ] = ' ';
	line [ at++ ] = '/';
	line [ at++ ] = ' ';
	at = look_number ( line, at, state.taken + state.left );
	line [ at ] = 0;
	out.text ( line, size, margin + LEDGE_SHADOW * scale, margin + LEDGE_SHADOW * scale, lathe::align::LEFT, shade );
	out.text ( line, size, margin, margin, lathe::align::LEFT, state.done ? gold : pale );

	if ( !state.done )
		return;

	const char* cleared = "LEVEL CLEARED IN ";
	int32_t tenths = ( state.done_tick * 10 ) / LEDGE_RATE;

	at = 0;

	for ( int32_t i = 0; cleared [ i ]; i++ )
		line [ at++ ] = cleared [ i ];

	at = look_number ( line, at, tenths / 10 );
	line [ at++ ] = '.';
	at = look_number ( line, at, tenths % 10 );
	line [ at++ ] = ' ';
	line [ at++ ] = 'S';
	line [ at ] = 0;
	out.text ( line, size * 1.5f, static_cast < float > ( seen.width ) * 0.5f + LEDGE_SHADOW * scale, static_cast < float > ( seen.height ) * 0.5f - size + LEDGE_SHADOW * scale, lathe::align::CENTER, shade );
	out.text ( line, size * 1.5f, static_cast < float > ( seen.width ) * 0.5f, static_cast < float > ( seen.height ) * 0.5f - size, lathe::align::CENTER, gold );

}

int32_t ledge::look_number ( char* into, int32_t at, int32_t value ) {

	char digits [ 12 ];
	int32_t count = 0;
	uint32_t left = value < 0 ? 0u : static_cast < uint32_t > ( value );

	do {

		digits [ count++ ] = static_cast < char > ( '0' + left % 10u );
		left /= 10u;

	} while ( left > 0u && count < 12 );

	while ( count > 0 )
		into [ at++ ] = digits [ --count ];

	return at;

}