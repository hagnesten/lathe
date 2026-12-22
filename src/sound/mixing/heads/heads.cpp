#include "sound/mixing/heads/heads.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

sound::head_pool::~head_pool ( ) {

	clear ( );

}

void sound::head_pool::make ( int32_t wanted, int32_t rate ) {

	clear ( );
	count = wanted;
	sample_rate = rate;
	room = 64;

	while ( static_cast < double > ( room ) < rate * HEADS_SECONDS + HEADS_MARGIN )
		room *= 2;

	all = static_cast < head* > ( stock::allocate ( static_cast < int64_t > ( count ) * static_cast < int64_t > ( sizeof ( head ) ), stock::memory_tag::SOUND ) );
	tapes = static_cast < float* > ( stock::allocate_zeroed ( static_cast < int64_t > ( count ) * room * static_cast < int64_t > ( sizeof ( float ) ), stock::memory_tag::SOUND ) );

	for ( int32_t i = 0; i < count; i++ )
		stock::construct < head > ( all + i );

}

void sound::head_pool::clear ( ) {

	stock::release ( all );
	stock::release ( tapes );
	all = nullptr;
	tapes = nullptr;
	count = 0;

}

void sound::head_pool::start ( int32_t slot, bool heard, const stock::vector3& toward ) {

	all [ slot ].level = 0.0f;
	place ( slot, heard, toward );
	all [ slot ].level = all [ slot ].level_wanted;

}

void sound::head_pool::place ( int32_t slot, bool heard, const stock::vector3& toward ) {

	head& one = all [ slot ];

	one.level_wanted = heard ? 1.0f : 0.0f;

	if ( !heard )
		return;

	one.wanted = heads_shape ( toward, sample_rate );

	if ( one.level > 0.0f )
		return;

	one.now = one.wanted;
	one.into [ 0 ] = one.into [ 1 ] = 0.0f;
	one.out [ 0 ] = one.out [ 1 ] = 0.0f;
	stock::bytes_zero ( tapes + static_cast < int64_t > ( slot ) * room, static_cast < int64_t > ( room ) * static_cast < int64_t > ( sizeof ( float ) ) );

}

bool sound::head_pool::heard ( int32_t slot ) const {

	return count > 0 && ( all [ slot ].level > 0.0f || all [ slot ].level_wanted > 0.0f );

}

void sound::head_pool::run ( int32_t slot, const float* const* from, int32_t channels, float level, float* left, float* right, int32_t frames ) {

	const float echo_gains [ HEADS_ECHOES ] = { 0.5f, -1.0f, 0.5f, -0.25f, 0.25f };
	head& one = all [ slot ];
	float* tape = tapes + static_cast < int64_t > ( slot ) * room;
	float* sides [ 2 ] = { left, right };
	float share = 1.0f / static_cast < float > ( frames );
	float gain = HEADS_CENTER * level / stock::sqrt ( static_cast < float > ( channels ) );
	int32_t mask = room - 1;
	bool leaves = one.level_wanted < one.level;

	for ( int32_t i = 0; i < frames; i++ ) {

		float way = static_cast < float > ( i + 1 ) * share;
		float loud = one.level + ( one.level_wanted - one.level ) * way;
		float sum = 0.0f;

		for ( int32_t c = 0; c < channels; c++ )
			sum += from [ c ] [ i ];

		tape [ one.at ] = sum * gain * ( leaves ? 1.0f : loud );

		for ( int32_t e = 0; e < 2; e++ ) {

			const head_ear& was = one.now.ears [ e ];
			const head_ear& goes = one.wanted.ears [ e ];
			float behind = was.delay + ( goes.delay - was.delay ) * way;
			float heard = heads_read ( tape, mask, one.at, behind );

			for ( int32_t k = 0; k < HEADS_ECHOES; k++ )
				heard += echo_gains [ k ] * heads_read ( tape, mask, one.at, behind + one.now.echoes [ k ] + ( one.wanted.echoes [ k ] - one.now.echoes [ k ] ) * way );

			float made = ( was.direct + ( goes.direct - was.direct ) * way ) * heard + ( was.before + ( goes.before - was.before ) * way ) * one.into [ e ] + goes.back * one.out [ e ];

			one.into [ e ] = heard;
			one.out [ e ] = made;
			sides [ e ] [ i ] += leaves ? made * loud : made;

		}

		one.at = ( one.at + 1 ) & mask;

	}

	one.now = one.wanted;
	one.level = one.level_wanted;

}

float sound::heads_read ( const float* tape, int32_t mask, int32_t at, float behind ) {

	int32_t whole = static_cast < int32_t > ( behind );
	float part = behind - static_cast < float > ( whole );
	float after = tape [ ( at - whole + 1 ) & mask ];
	float here = tape [ ( at - whole ) & mask ];
	float next = tape [ ( at - whole - 1 ) & mask ];
	float last = tape [ ( at - whole - 2 ) & mask ];
	float slope = ( next - after ) * 0.5f;
	float bend = after - 2.5f * here + 2.0f * next - 0.5f * last;
	float twist = ( last - after ) * 0.5f + ( here - next ) * 1.5f;

	return here + part * ( slope + part * ( bend + part * twist ) );

}

sound::head_shape sound::heads_shape ( const stock::vector3& toward, int32_t sample_rate ) {

	const double swings [ HEADS_ECHOES ] = { 1.0, 5.0, 5.0, 5.0, 5.0 };
	const double rests [ HEADS_ECHOES ] = { 2.0, 4.0, 7.0, 11.0, 13.0 };
	const double turns [ HEADS_ECHOES ] = { 1.0, 0.5, 0.5, 0.5, 0.5 };
	double far = stock::length ( toward );
	double side = far > 0.0 ? stock::clamp ( toward.x / far, -1.0, 1.0 ) : 0.0;
	double lateral = stock::half_pi - stock::acos ( side );
	double over = far > 0.0 ? stock::atan2 ( static_cast < double > ( toward.y ), static_cast < double > ( -toward.z ) ) : 0.0;
	head_shape made;

	over += over < -stock::half_pi ? stock::tau : 0.0;
	heads_ear ( made.ears [ 0 ], stock::half_pi + lateral, sample_rate );
	heads_ear ( made.ears [ 1 ], stock::half_pi - lateral, sample_rate );

	for ( int32_t k = 0; k < HEADS_ECHOES; k++ )
		made.echoes [ k ] = static_cast < float > ( stock::max ( swings [ k ] * stock::cos ( lateral * 0.5 ) * stock::sin ( turns [ k ] * ( stock::half_pi - over ) ) + rests [ k ], 0.0 ) * sample_rate / HEADS_ECHO_RATE );

	return made;

}

void sound::heads_ear ( head_ear& out, double angle, int32_t sample_rate ) {

	const double crossing = HEADS_RADIUS / HEADS_SOUND_SPEED;
	double corner = 2.0 / crossing;
	double twice = 2.0 * sample_rate;
	double bright = 1.0 + HEADS_SHADOW_LEAST * 0.5 + ( 1.0 - HEADS_SHADOW_LEAST * 0.5 ) * stock::cos ( angle / stock::radians ( HEADS_SHADOW_ANGLE ) * stock::pi );
	double way = angle < stock::half_pi ? 1.0 - stock::cos ( angle ) : 1.0 + angle - stock::half_pi;

	out.delay = static_cast < float > ( crossing * way * sample_rate ) + 1.0f;
	out.direct = static_cast < float > ( ( bright * twice + corner ) / ( twice + corner ) );
	out.before = static_cast < float > ( ( corner - bright * twice ) / ( twice + corner ) );
	out.back = static_cast < float > ( ( twice - corner ) / ( twice + corner ) );

}