#include "sound/outputs/speakers/speakers.h"
#include "sound/mixing/levels/levels.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/text/text.h"

constinit const sound::speaker_layout sound::speakers_layouts [ SPEAKERS_LAYOUTS ] = {
	{ "mono", 1, { { 0.0f } } },
	{ "stereo", 2, { { -30.0f }, { 30.0f } } },
	{ SPEAKERS_HEADPHONES, 2, { { -30.0f }, { 30.0f } } },
	{ "quad", 4, { { -45.0f }, { 45.0f }, { -135.0f }, { 135.0f } } },
	{ "5.1", 6, { { -30.0f }, { 30.0f }, { 0.0f }, { 0.0f, speaker_ring::NONE }, { -110.0f }, { 110.0f } } },
	{ "7.1", 8, { { -30.0f }, { 30.0f }, { 0.0f }, { 0.0f, speaker_ring::NONE }, { -150.0f }, { 150.0f }, { -90.0f }, { 90.0f } } },
	{ "7.1.4", 12, { { -30.0f }, { 30.0f }, { 0.0f }, { 0.0f, speaker_ring::NONE }, { -150.0f }, { 150.0f }, { -90.0f }, { 90.0f }, { -45.0f, speaker_ring::TOP }, { 45.0f, speaker_ring::TOP }, { -135.0f, speaker_ring::TOP }, { 135.0f, speaker_ring::TOP } } }
};

const sound::speaker_layout* sound::speakers_named ( const char* name ) {

	for ( const speaker_layout& one : speakers_layouts )
		if ( stock::equal ( one.name, name ) )
			return &one;

	return nullptr;

}

const sound::speaker_layout* sound::speakers_with ( int32_t channels ) {

	for ( const speaker_layout& one : speakers_layouts )
		if ( one.channels == channels )
			return &one;

	return nullptr;

}

void sound::speakers_place ( const speaker_layout& in, const stock::vector3& toward, float* gains ) {

	float far = stock::length ( toward );
	float flat = stock::sqrt ( toward.x * toward.x + toward.z * toward.z );
	float height = stock::clamp ( stock::atan2 ( toward.y, flat ) / stock::quarter_pi_float, 0.0f, 1.0f );
	bool tops = in.of [ in.channels - 1 ].ring == speaker_ring::TOP;
	float over = tops ? height * height * ( 3.0f - 2.0f * height ) : 0.0f;
	float turned = far > 0.0f ? stock::min ( 2.0f * flat / far, 1.0f ) * stock::min ( far, 1.0f ) : 0.0f;

	for ( int32_t c = 0; c < in.channels; c++ )
		gains [ c ] = 0.0f;

	speakers_ring ( in, speaker_ring::EAR, toward, 1.0f - over, turned, gains );

	if ( tops )
		speakers_ring ( in, speaker_ring::TOP, toward, over, turned, gains );

	for ( int32_t c = 0; c < in.channels; c++ )
		gains [ c ] = stock::sqrt ( gains [ c ] );

}
void sound::speakers_ring ( const speaker_layout& in, speaker_ring ring, const stock::vector3& toward, float level, float turned, float* squares ) {

	const float turn = 2.0f * stock::pi_float;
	float angle = stock::atan2 ( toward.x, -toward.z );
	int32_t count = 0;
	float before = turn;
	float after = turn;
	int32_t left = -1;
	int32_t right = -1;

	for ( int32_t c = 0; c < in.channels; c++ ) {

		if ( in.of [ c ].ring != ring )
			continue;

		float back = angle - stock::radians ( in.of [ c ].angle );

		count++;
		back -= stock::floor ( back / turn ) * turn;

		if ( back < before || left < 0 ) {

			before = back;
			left = c;

		}

		if ( turn - back <= after || right < 0 ) {

			after = turn - back;
			right = c;

		}

	}

	float share = before + after > 0.0f ? before / ( before + after ) * stock::half_pi_float : 0.0f;
	float one = stock::cos ( share );
	float two = stock::sin ( share );

	squares [ left ] += one * one * level * turned;
	squares [ right ] += two * two * level * turned;

	for ( int32_t c = 0; c < in.channels; c++ )
		if ( in.of [ c ].ring == ring )
			squares [ c ] += level * ( 1.0f - turned ) / static_cast < float > ( count );

}

void sound::speakers_fold ( int32_t from, int32_t to, float* gains ) {

	const speaker_layout* source = speakers_with ( from );
	const speaker_layout* wanted = speakers_with ( to );

	for ( int32_t i = 0; i < from * to; i++ )
		gains [ i ] = 0.0f;

	for ( int32_t c = 0; c < from; c++ ) {

		float* row = gains + c * to;

		if ( from == to || !source || !wanted ) {

			if ( c < to )
				row [ c ] = 1.0f;

			continue;

		}

		if ( source->of [ c ].ring != speaker_ring::NONE )
			speakers_fold_one ( source->of [ c ], *wanted, row );
		else if ( to > SPEAKERS_LOW && wanted->of [ SPEAKERS_LOW ].ring == speaker_ring::NONE )
			row [ SPEAKERS_LOW ] = 1.0f;

	}

}

void sound::speakers_fold_one ( const speaker& one, const speaker_layout& to, float* gains ) {

	bool behind = stock::abs ( one.angle ) > 90.0f;
	bool side = stock::abs ( one.angle ) == 90.0f;
	bool lowered = behind || side || one.ring == speaker_ring::TOP;

	if ( to.channels == 1 ) {

		gains [ 0 ] = one.angle == 0.0f ? 1.0f : SPEAKERS_BEHIND;

		return;

	}

	for ( int32_t c = 0; c < to.channels; c++ ) {

		if ( to.of [ c ].ring != one.ring || to.of [ c ].angle != one.angle )
			continue;

		gains [ c ] = 1.0f;

		return;

	}

	if ( to.channels == 2 ) {

		if ( one.angle == 0.0f )
			pan_gains ( 0.0f, gains [ 0 ], gains [ 1 ] );
		else
			gains [ one.angle < 0.0f ? 0 : 1 ] = lowered ? SPEAKERS_BEHIND : 1.0f;

		return;

	}

	if ( one.ring == speaker_ring::EAR && one.angle != 0.0f && !side ) {

		for ( int32_t c = 0; c < to.channels; c++ )
			if ( to.of [ c ].ring == speaker_ring::EAR && to.of [ c ].angle * one.angle > 0.0f && ( stock::abs ( to.of [ c ].angle ) > 90.0f ) == behind )
				gains [ c ] = 1.0f;

		return;

	}

	float angle = stock::radians ( one.angle );

	speakers_place ( to, { stock::sin ( angle ), 0.0f, -stock::cos ( angle ) }, gains );

}