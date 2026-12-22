#include "sound/effects/line/line.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

sound::delay_line::~delay_line ( ) {

	clear ( );

}

bool sound::delay_line::make ( int32_t channel_count, int32_t frames ) {

	clear ( );

	if ( channel_count < 1 || channel_count > LINE_CHANNELS_MOST || frames < 4 )
		return false;

	memory = static_cast < float* > ( stock::allocate_zeroed ( static_cast < int64_t > ( frames ) * channel_count * static_cast < int64_t > ( sizeof ( float ) ), stock::memory_tag::SOUND ) );

	if ( !memory )
		return false;

	channels = channel_count;
	room = frames;

	for ( int32_t c = 0; c < channels; c++ )
		lanes [ c ] = memory + static_cast < int64_t > ( c ) * room;

	return true;

}

void sound::delay_line::clear ( ) {

	stock::release ( memory );
	memory = nullptr;
	room = 0;
	at = 0;
	channels = 0;

	for ( int32_t c = 0; c < LINE_CHANNELS_MOST; c++ )
		lanes [ c ] = nullptr;

}

void sound::delay_line::reset ( ) {

	if ( memory )
		stock::bytes_zero ( memory, static_cast < int64_t > ( room ) * channels * static_cast < int64_t > ( sizeof ( float ) ) );

	at = 0;

}

void sound::delay_line::write ( int32_t channel, float value ) {

	lanes [ channel ] [ at ] = value;

}

void sound::delay_line::step ( ) {

	at = at + 1 < room ? at + 1 : 0;

}

float sound::delay_line::tap ( int32_t channel, double behind ) const {

	double read = static_cast < double > ( at ) - behind;

	if ( read < 0.0 )
		read += static_cast < double > ( room );

	const float* lane = lanes [ channel ];
	int32_t whole = static_cast < int32_t > ( read );
	int32_t next = whole + 1 < room ? whole + 1 : 0;
	float part = static_cast < float > ( read - static_cast < double > ( whole ) );

	return lane [ whole ] + part * ( lane [ next ] - lane [ whole ] );

}

float sound::delay_line::tap_smooth ( int32_t channel, double behind ) const {

	double read = static_cast < double > ( at ) - behind;

	if ( read < 0.0 )
		read += static_cast < double > ( room );

	const float* lane = lanes [ channel ];
	int32_t whole = static_cast < int32_t > ( read );
	float part = static_cast < float > ( read - static_cast < double > ( whole ) );
	float before = lane [ whole > 0 ? whole - 1 : room - 1 ];
	float here = lane [ whole ];
	float next = lane [ whole + 1 < room ? whole + 1 : whole + 1 - room ];
	float after = lane [ whole + 2 < room ? whole + 2 : whole + 2 - room ];
	float slope = ( next - before ) * 0.5f;
	float bend = before - 2.5f * here + 2.0f * next - 0.5f * after;
	float twist = ( after - before ) * 0.5f + ( here - next ) * 1.5f;

	return here + part * ( slope + part * ( bend + part * twist ) );

}