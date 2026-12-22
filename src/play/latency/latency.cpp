#include "play/latency/latency.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void play::latency_filled ( latency_state& state, int64_t now, int64_t frame, int32_t sample_rate ) {

	state.origin.store ( now - frame / sample_rate * LATENCY_SECOND - frame % sample_rate * LATENCY_SECOND / sample_rate );

}

double play::latency_reach ( const latency_state& state, int64_t now, double mixed ) {

	double played = static_cast < double > ( now - state.origin.load ( ) ) / static_cast < double > ( LATENCY_SECOND );

	return stock::clamp ( played, 0.0, mixed ) - state.system;

}

void play::latency_follow ( latency_state& state, int64_t now, double reach ) {

	double passed = static_cast < double > ( now - state.looked ) / static_cast < double > ( LATENCY_SECOND );
	double off = reach - state.heard - passed;

	if ( state.looked == 0 || stock::abs ( off ) > LATENCY_JUMP ) {

		state.spent += reach - state.heard - ( state.looked == 0 ? 0.0 : passed );
		state.heard = reach;

	} else {

		state.heard += passed + stock::clamp ( off * ( 1.0 - stock::exp ( -passed / LATENCY_SETTLE ) ), -passed * LATENCY_BEND, passed * LATENCY_BEND );

	}

	state.looked = now;

}

int64_t play::latency_spend ( latency_state& state ) {

	double passed = stock::max ( state.heard - state.spent, 0.0 );

	state.spent = stock::max ( state.heard, state.spent );

	return static_cast < int64_t > ( passed * static_cast < double > ( LATENCY_SECOND ) );

}

bool play::latency_begin ( latency_state& state, const sound::mixer& mixer, bool silent, float pace ) {

	double rate = mixer.settings.sample_rate;

	if ( !( pace >= LATENCY_PACE_LEAST && pace <= LATENCY_PACE_MOST ) )
		return false;

	if ( !state.click.samples && state.click.make ( 1, LATENCY_CLICK_RATE, LATENCY_CLICK_FRAMES ) ) {

		for ( int32_t i = 0; i < LATENCY_CLICK_FRAMES; i++ ) {

			float second = static_cast < float > ( i ) / LATENCY_CLICK_RATE;

			state.click.plane ( 0 ) [ i ] = 0.5f * stock::cos ( stock::tau_float * LATENCY_CLICK_TONE * second ) * stock::exp ( -second / LATENCY_CLICK_FALL );

		}

	}

	state.test = latency_test ( );
	state.test.on = true;
	state.test.silent = silent;
	state.test.period = 60.0 / static_cast < double > ( pace );
	state.test.first = mixer.now ( ) + static_cast < int64_t > ( rate * state.test.period );
	state.test.begins = static_cast < double > ( state.test.first ) / rate;

	return true;

}

void play::latency_clicks ( latency_state& state, sound::mixer& mixer ) {

	double rate = mixer.settings.sample_rate;

	if ( !state.test.on || state.test.silent )
		return;

	for ( ;; ) {

		sound::voice_settings how;

		how.start_at = state.test.first + static_cast < int64_t > ( state.test.period * static_cast < double > ( state.test.made ) * rate + 0.5 );

		if ( static_cast < double > ( how.start_at - mixer.now ( ) ) > LATENCY_AHEAD * rate )
			return;

		mixer.play ( state.click, how );
		state.test.made++;

	}

}

bool play::latency_tap ( latency_state& state, double seconds_ago ) {

	latency_test& test = state.test;

	if ( !test.on )
		return false;

	double since = state.heard - seconds_ago - test.begins;
	double click = stock::floor ( since / test.period + 0.5 );

	if ( click < 0.0 )
		return false;

	if ( test.taps.count ( ) == LATENCY_TAPS_MOST )
		test.taps.remove ( 0 );

	test.taps.push ( since - click * test.period );

	return true;

}

bool play::latency_set ( latency_state& state, float sound, float input ) {

	if ( !( stock::abs ( sound ) <= LATENCY_LATE_MOST && stock::abs ( input ) <= LATENCY_LATE_MOST ) )
		return false;

	state.sound = sound;
	state.input = input;

	return true;

}

double play::latency_middle ( stock::list < double > values ) {

	int32_t count = values.count ( );

	stock::sort_stable ( values, [ ] ( double a, double b ) {

		return a < b;

	} );

	return count == 0 ? 0.0 : ( values [ ( count - 1 ) / 2 ] + values [ count / 2 ] ) * 0.5;

}

lathe::latency_facts play::latency_look ( const latency_state& state ) {

	lathe::latency_facts out;
	const latency_test& test = state.test;
	stock::list < double > away;
	double middle = latency_middle ( test.taps );

	for ( double one : test.taps )
		away.push ( stock::abs ( one - middle ) );

	out.testing = test.on;
	out.taps = test.taps.count ( );
	out.offset = static_cast < float > ( middle );
	out.spread = static_cast < float > ( latency_middle ( stock::move ( away ) ) );
	out.system = static_cast < float > ( state.system );
	out.sound = state.sound;
	out.input = state.input;

	if ( !test.on )
		return out;

	double since = state.heard - test.begins;

	out.click = since < 0.0 ? -1 : static_cast < int32_t > ( since / test.period );
	out.since = static_cast < float > ( since < 0.0 ? test.period : since - static_cast < double > ( out.click ) * test.period );

	return out;

}

int64_t play::latency_frame ( const latency_state& state, int32_t sample_rate ) {

	return static_cast < int64_t > ( stock::max ( state.heard - static_cast < double > ( state.sound ), 0.0 ) * sample_rate + 0.5 );

}

void play::latency_stop ( latency_state& state ) {

	state.test = latency_test ( );
	state.heard = 0.0;
	state.spent = 0.0;
	state.system = 0.0;
	state.looked = 0;
	state.origin.store ( 0 );

}