#include "net/transport/acks/acks.h"

bool net::sequence_newer ( uint16_t a, uint16_t b ) {

	return a != b && static_cast < uint16_t > ( a - b ) < 32768u;

}

bool net::received_note ( received_window& window, uint16_t sequence ) {

	if ( !window.any ) {

		window.any = true;
		window.latest = sequence;
		window.bits = 0;

		return true;

	}

	if ( sequence == window.latest )
		return false;

	if ( sequence_newer ( sequence, window.latest ) ) {

		uint32_t shift = static_cast < uint16_t > ( sequence - window.latest );

		if ( shift < ACKS_BITS )
			window.bits = ( window.bits << shift ) | ( 1u << ( shift - 1 ) );
		else if ( shift == ACKS_BITS )
			window.bits = 1u << ( ACKS_BITS - 1 );
		else
			window.bits = 0;

		window.latest = sequence;

		return true;

	}

	uint32_t back = static_cast < uint16_t > ( window.latest - sequence );

	if ( back > ACKS_BITS )
		return false;

	uint32_t bit = 1u << ( back - 1 );

	if ( ( window.bits & bit ) != 0 )
		return false;

	window.bits |= bit;

	return true;

}

bool net::received_seen ( const received_window& window, uint16_t sequence ) {

	if ( !window.any )
		return false;

	if ( sequence == window.latest )
		return true;

	if ( sequence_newer ( sequence, window.latest ) )
		return false;

	uint32_t back = static_cast < uint16_t > ( window.latest - sequence );

	return back <= ACKS_BITS && ( window.bits & ( 1u << ( back - 1 ) ) ) != 0;

}

void net::rtt_note ( rtt_state& state, int64_t sample ) {

	double value = static_cast < double > ( sample < 0 ? 0 : sample );

	if ( !state.known ) {

		state.smooth = value;
		state.spread = value * 0.5;
		state.known = true;

		return;

	}

	double off = value - state.smooth;

	state.spread += ( ( off < 0.0 ? -off : off ) - state.spread ) * ACKS_SPREAD_SMOOTHING;
	state.smooth += off * ACKS_RTT_SMOOTHING;

}

void net::loss_note ( rtt_state& state, bool lost ) {

	state.loss += ( ( lost ? 1.0 : 0.0 ) - state.loss ) * ACKS_LOSS_SMOOTHING;

	if ( lost )
		state.lost++;
	else
		state.acked++;

}

int64_t net::rtt_value ( const rtt_state& state ) {

	return state.known ? static_cast < int64_t > ( state.smooth ) : ACKS_RTT_ASSUMED;

}

int64_t net::rtt_resend_wait ( const rtt_state& state ) {

	int64_t wait = state.known ? static_cast < int64_t > ( state.smooth * 1.25 + state.spread * 2.0 ) + 5000000ll : ACKS_RTT_ASSUMED * 2;

	return wait < ACKS_RESEND_LEAST ? ACKS_RESEND_LEAST : wait > ACKS_RESEND_MOST ? ACKS_RESEND_MOST : wait;

}

int64_t net::rtt_loss_wait ( const rtt_state& state, int64_t keep_alive ) {

	int64_t wait = state.known ? static_cast < int64_t > ( state.smooth * 1.5 + state.spread * 4.0 ) : ACKS_RTT_ASSUMED * 3;

	wait += keep_alive;

	return wait < ACKS_LOSS_LEAST ? ACKS_LOSS_LEAST : wait;

}