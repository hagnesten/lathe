#include "look/look.h"

void glean::look_tally ( const tally& state, const lathe::view& seen, lathe::draw out ) {

	const float pale [ 4 ] = { 0.9f, 0.92f, 0.96f, 1.0f };
	const float gold [ 4 ] = { 1.0f, 0.8f, 0.25f, 1.0f };
	float scale = lathe::max ( GLEAN_SCALE_LEAST, static_cast < float > ( seen.height ) / GLEAN_HEIGHT );
	float size = GLEAN_TEXT * scale;
	float margin = GLEAN_MARGIN * scale;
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
	out.text ( line, size, margin, margin, lathe::align::LEFT, state.done ? gold : pale );

	if ( !state.done )
		return;

	const char* gathered = "ALL GATHERED IN ";
	int32_t seconds = ( state.done_tick * 10 ) / GLEAN_RATE;

	at = 0;

	for ( int32_t i = 0; gathered [ i ]; i++ )
		line [ at++ ] = gathered [ i ];

	at = look_number ( line, at, seconds / 10 );
	line [ at++ ] = '.';
	at = look_number ( line, at, seconds % 10 );
	line [ at++ ] = ' ';
	line [ at++ ] = 'S';
	line [ at ] = 0;
	out.text ( line, size * 1.5f, static_cast < float > ( seen.width ) * 0.5f, static_cast < float > ( seen.height ) * 0.5f - size, lathe::align::CENTER, gold );

}

int32_t glean::look_number ( char* into, int32_t at, int32_t value ) {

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