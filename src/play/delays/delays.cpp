#include "play/delays/delays.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const play::delays_names [ DELAYS_STAGES ] = { "device", "frame", "drawing", "tick", "simulation", "sending", "server" };

void play::delays_read ( delay_watch& of, const input::change_log& log, int64_t now ) {

	if ( of.read > 0 && now - of.read > DELAYS_GIVEN_UP )
		of.read = 0;

	if ( of.read > 0 )
		return;

	for ( int32_t i = 0; i < log.count; i++ ) {

		const input::device_change& one = log.changes [ i ];

		if ( !one.down || one.time <= of.pressed || ( one.kind != input::change_kind::KEY && one.kind != input::change_kind::MOUSE ) )
			continue;

		of.pressed = one.time;
		of.read = now;
		of.ran = 0;
		of.number = -1;
		of.shown = false;
		of.answered = false;
		of.stages [ static_cast < int32_t > ( delay_stage::DEVICE ) ] = now - one.time;

		return;

	}

}

void play::delays_tick ( delay_watch& of, int64_t until, int64_t began, int64_t ended, int64_t number ) {

	if ( of.read == 0 || of.ran > 0 || of.pressed >= until )
		return;

	of.ran = ended;
	of.number = number;
	of.stages [ static_cast < int32_t > ( delay_stage::TICK ) ] = began - of.pressed;
	of.stages [ static_cast < int32_t > ( delay_stage::SIMULATION ) ] = ended - began;

	if ( number < 0 ) {

		of.stages [ static_cast < int32_t > ( delay_stage::SENDING ) ] = 0;
		of.stages [ static_cast < int32_t > ( delay_stage::SERVER ) ] = 0;
		of.answered = true;

	}

}

void play::delays_picture ( delay_watch& of, int64_t began, int64_t ended ) {

	if ( of.read == 0 || of.shown || ( of.ran == 0 && !of.ahead ) )
		return;

	of.stages [ static_cast < int32_t > ( delay_stage::FRAME ) ] = began - of.read;
	of.stages [ static_cast < int32_t > ( delay_stage::DRAWING ) ] = ended - began;
	of.shown = true;
	delays_settle ( of );

}

void play::delays_answer ( delay_watch& of, int64_t newest, int64_t trip, int64_t now ) {

	if ( of.read == 0 || of.answered || of.ran == 0 || newest < of.number )
		return;

	int64_t sending = stock::min ( trip, now - of.ran );

	of.stages [ static_cast < int32_t > ( delay_stage::SENDING ) ] = sending;
	of.stages [ static_cast < int32_t > ( delay_stage::SERVER ) ] = now - of.ran - sending;
	of.answered = true;
	delays_settle ( of );

}

void play::delays_settle ( delay_watch& of ) {

	if ( !of.shown || !of.answered )
		return;

	for ( int32_t i = 0; i < DELAYS_STAGES; i++ )
		of.last [ i ] = of.stages [ i ];

	of.known = true;
	of.read = 0;

}

int64_t play::delays_sum ( const int64_t* stages, bool picture ) {

	int64_t sum = 0;

	for ( int32_t i = picture ? 0 : DELAYS_PICTURE_STAGES; i < ( picture ? DELAYS_PICTURE_STAGES : DELAYS_STAGES ); i++ )
		sum += stages [ i ];

	return sum;

}