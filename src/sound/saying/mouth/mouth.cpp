#include "sound/saying/mouth/mouth.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void sound::mouth_tube::tune ( double frequency, double width, double rate ) {

	double held = stock::clamp ( frequency, 50.0, rate * 0.45 );
	double shrink = stock::exp ( -stock::pi * width / rate );

	c = -shrink * shrink;
	b = 2.0 * shrink * stock::cos ( 2.0 * stock::pi * held / rate );
	a = 1.0 - b - c;

}

double sound::mouth_tube::pass ( double value ) {

	double made = a * value + b * first + c * second;

	second = first;
	first = made;

	return made;

}

double sound::mouth_pulse ( double phase ) {

	if ( phase >= MOUTH_OPEN )
		return 0.0;

	double x = phase / MOUTH_OPEN;

	return 2.0 * x - 3.0 * x * x;

}

sound::mouth_pose sound::mouth_aim ( const spoken_phone& one, double at ) {

	const phone_shape& shape = phone_of ( one.which );
	mouth_pose out;
	double seconds = static_cast < double > ( one.seconds );
	double share = seconds > 0.0 ? stock::clamp ( at / seconds, 0.0, 1.0 ) : 0.0;

	for ( int32_t i = 0; i < PHONES_FORMANTS; i++ )
		out.formants [ i ] = static_cast < double > ( shape.from [ i ] ) + ( static_cast < double > ( shape.to [ i ] ) - static_cast < double > ( shape.from [ i ] ) ) * share;

	out.voice = static_cast < double > ( shape.voice * one.weight );
	out.breath = static_cast < double > ( shape.breath );
	out.hiss = static_cast < double > ( shape.hiss );
	out.hiss_at = static_cast < double > ( shape.hiss_at );
	out.hiss_wide = static_cast < double > ( shape.hiss_wide );
	out.pitch = static_cast < double > ( one.pitch );

	if ( shape.kind != phone_kind::STOP )
		return out;

	double opens = seconds * MOUTH_CLOSED;
	bool rubs = one.which == phone::CH || one.which == phone::J;

	if ( at < opens || ( !rubs && at > opens + MOUTH_BURST ) )
		out.hiss = 0.0;

	if ( at < opens )
		out.breath = 0.0;

	return out;

}

void sound::mouth_near ( mouth_pose& now, const mouth_pose& aim, double share, bool sharp ) {

	double quick = sharp ? 1.0 : stock::min ( share * 2.5, 1.0 );

	for ( int32_t i = 0; i < PHONES_FORMANTS; i++ )
		now.formants [ i ] += ( aim.formants [ i ] - now.formants [ i ] ) * share;

	now.voice += ( aim.voice - now.voice ) * share;
	now.breath += ( aim.breath - now.breath ) * quick;
	now.hiss += ( aim.hiss - now.hiss ) * quick;
	now.pitch += ( aim.pitch - now.pitch ) * share * 0.4;

	if ( aim.hiss > 0.0 ) {

		now.hiss_at = aim.hiss_at;
		now.hiss_wide = aim.hiss_wide;

	}

}

bool sound::mouth_say ( const stock::list < spoken_phone >& line, const mouth_voice& voice, int32_t rate, stock::list < float >& out ) {

	const double widths [ MOUTH_TUBES ] = { 70.0, 95.0, 140.0, 240.0, 320.0 };
	mouth_tube tubes [ MOUTH_TUBES ];
	mouth_tube rubbing;
	mouth_pose now;
	double total = 0.0;

	out.clear ( );

	if ( rate < MOUTH_RATE_LEAST || rate > MOUTH_RATE_MOST || !( voice.pitch >= 40.0f && voice.pitch <= 500.0f ) || !( voice.size >= 0.6f && voice.size <= 1.6f ) )
		return false;

	for ( const spoken_phone& one : line ) {

		if ( !( one.seconds >= 0.0f ) || !stock::is_finite ( one.seconds ) || !stock::is_finite ( one.pitch ) || !stock::is_finite ( one.weight ) )
			return false;

		total += static_cast < double > ( one.seconds );

	}

	if ( total > MOUTH_SECONDS_MOST )
		return false;

	double hertz = static_cast < double > ( rate );
	double size = static_cast < double > ( voice.size );
	int32_t step = stock::max ( static_cast < int32_t > ( hertz * MOUTH_STEP ), 1 );
	double share = 1.0 - stock::exp ( -static_cast < double > ( step ) / ( hertz * MOUTH_GLIDE ) );
	int32_t frames = static_cast < int32_t > ( total * hertz );
	uint32_t seed = 0x6C617468u;
	double phase = 0.0;
	double drift = 0.0;
	double started = 0.0;
	int32_t at = 0;

	out.resize ( frames );

	for ( int32_t i = 0; i < frames; i++ ) {

		double seconds = static_cast < double > ( i ) / hertz;

		while ( at + 1 < line.count ( ) && seconds >= started + static_cast < double > ( line [ at ].seconds ) ) {

			started += static_cast < double > ( line [ at ].seconds );
			at++;

		}

		if ( i % step == 0 ) {

			mouth_near ( now, mouth_aim ( line [ at ], seconds - started ), share, phone_of ( line [ at ].which ).kind == phone_kind::STOP );

			for ( int32_t k = 0; k < MOUTH_TUBES; k++ )
				tubes [ k ].tune ( ( k < PHONES_FORMANTS ? now.formants [ k ] : k == PHONES_FORMANTS ? 3400.0 : 4300.0 ) / size, widths [ k ], hertz );

			rubbing.tune ( now.hiss_at, now.hiss_wide, hertz );
			drift = stock::sin ( seconds * 31.0 ) * 0.6 + stock::sin ( seconds * 17.3 + 1.0 ) * 0.4;

		}

		seed ^= seed << 13;
		seed ^= seed >> 17;
		seed ^= seed << 5;

		double noise = static_cast < double > ( static_cast < int32_t > ( seed ) ) / 2147483648.0;

		phase += static_cast < double > ( voice.pitch ) * now.pitch * ( 1.0 + drift * static_cast < double > ( voice.shake ) ) / hertz;
		phase -= phase >= 1.0 ? 1.0 : 0.0;

		double open = phase < MOUTH_OPEN ? 1.0 : 0.35;
		double air = noise * open * ( now.breath * 0.35 + now.voice * static_cast < double > ( voice.breath ) );
		double heard = mouth_pulse ( phase ) * now.voice + air;

		for ( int32_t k = MOUTH_TUBES; k > 0; k-- )
			heard = tubes [ k - 1 ].pass ( heard );

		out [ i ] = static_cast < float > ( heard + ( rubbing.pass ( noise ) - rubbing.second * 0.6 ) * now.hiss * 0.5 );

	}

	float peak = 0.0f;

	for ( float one : out )
		peak = stock::max ( peak, stock::abs ( one ) );

	for ( float& one : out )
		one = peak > 0.0f ? one * MOUTH_PEAK / peak : 0.0f;

	return true;

}