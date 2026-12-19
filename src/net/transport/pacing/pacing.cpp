#include "net/transport/pacing/pacing.h"

void net::pace_start ( pace_state& of, int32_t rate, int64_t now ) {

	of = pace_state ( );
	of.rate = rate;
	of.refilled = now;
	of.judged = now;
	of.tokens = static_cast < double > ( rate ) * PACING_BURST_SECONDS;

	if ( of.tokens < PACING_BURST_LEAST )
		of.tokens = PACING_BURST_LEAST;

}

void net::pace_refill ( pace_state& of, int64_t now ) {

	if ( now <= of.refilled )
		return;

	double burst = static_cast < double > ( of.rate ) * PACING_BURST_SECONDS;

	if ( burst < PACING_BURST_LEAST )
		burst = PACING_BURST_LEAST;

	of.tokens += static_cast < double > ( of.rate ) * static_cast < double > ( now - of.refilled ) / 1.0e9;
	of.refilled = now;

	if ( of.tokens > burst )
		of.tokens = burst;

}

bool net::pace_can ( const pace_state& of, int32_t bytes ) {

	return of.tokens >= static_cast < double > ( bytes );

}

void net::pace_spend ( pace_state& of, int32_t bytes ) {

	of.tokens -= static_cast < double > ( bytes );

}

void net::pace_outcome ( pace_state& of, bool lost, int64_t sent ) {

	if ( sent < of.cut_at )
		return;

	if ( lost )
		of.window_lost++;
	else
		of.window_acked++;

}

void net::pace_judge ( pace_state& of, int64_t now, int64_t rtt, int32_t least, int32_t most ) {

	int64_t every = rtt > PACING_JUDGE_LEAST ? rtt : PACING_JUDGE_LEAST;

	if ( now - of.judged < every )
		return;

	int32_t resolved = of.window_lost + of.window_acked;
	double lost = resolved > 0 ? static_cast < double > ( of.window_lost ) / static_cast < double > ( resolved ) : 0.0;

	if ( of.window_lost >= PACING_LOST_LEAST && lost > PACING_LOSS_CUT ) {

		of.rate = static_cast < int32_t > ( static_cast < double > ( of.rate ) * PACING_CUT );
		of.cut_at = now;
		of.cuts++;

	} else if ( of.window_lost == 0 && of.limited ) {

		of.rate += static_cast < int32_t > ( static_cast < double > ( most ) * PACING_GROW );
		of.grows++;

	}

	if ( of.rate < least )
		of.rate = least;

	if ( of.rate > most )
		of.rate = most;

	of.judged = now;
	of.window_lost = 0;
	of.window_acked = 0;
	of.limited = false;

}