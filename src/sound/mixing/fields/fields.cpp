#include "sound/mixing/fields/fields.h"
#include "sound/mixing/heads/heads.h"
#include "sound/mixing/levels/levels.h"
#include "sound/outputs/speakers/speakers.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

int32_t sound::fields_order ( int32_t channels ) {

	return channels == 4 ? 1 : channels == 9 ? 2 : channels == 16 ? 3 : 0;

}

int32_t sound::fields_degree ( int32_t channel ) {

	return channel == 0 ? 0 : channel < 4 ? 1 : channel < 9 ? 2 : 3;

}

stock::vector3 sound::fields_point ( int32_t index ) {

	const float parts [ 3 ] = { FIELDS_ONE, FIELDS_TWO, FIELDS_THREE };
	int32_t first = index / 8;
	int32_t signs = index & 3;
	bool swapped = ( index & 4 ) != 0;
	float x = ( signs & 1 ) ? -1.0f : 1.0f;
	float y = ( signs & 2 ) ? -1.0f : 1.0f;
	float z = swapped ? -x * y : x * y;
	float a = parts [ first ];
	float b = parts [ ( first + ( swapped ? 2 : 1 ) ) % 3 ];
	float c = parts [ ( first + ( swapped ? 1 : 2 ) ) % 3 ];

	return { a * x, b * y, c * z };

}

void sound::fields_spread ( const stock::vector3& toward, float* out ) {

	const float half_root_3 = 0.86602540f;
	const float root_15 = 3.87298335f;
	const float root_5_8 = 0.79056942f;
	const float root_3_8 = 0.61237244f;
	float x = -toward.z;
	float y = -toward.x;
	float z = toward.y;

	out [ 0 ] = 1.0f;
	out [ 1 ] = y;
	out [ 2 ] = z;
	out [ 3 ] = x;
	out [ 4 ] = 2.0f * half_root_3 * x * y;
	out [ 5 ] = 2.0f * half_root_3 * y * z;
	out [ 6 ] = 1.5f * z * z - 0.5f;
	out [ 7 ] = 2.0f * half_root_3 * x * z;
	out [ 8 ] = half_root_3 * ( x * x - y * y );
	out [ 9 ] = root_5_8 * y * ( 3.0f * x * x - y * y );
	out [ 10 ] = root_15 * x * y * z;
	out [ 11 ] = root_3_8 * y * ( 5.0f * z * z - 1.0f );
	out [ 12 ] = 0.5f * z * ( 5.0f * z * z - 3.0f );
	out [ 13 ] = root_3_8 * x * ( 5.0f * z * z - 1.0f );
	out [ 14 ] = 0.5f * root_15 * z * ( x * x - y * y );
	out [ 15 ] = root_5_8 * x * ( x * x - 3.0f * y * y );

}

float sound::fields_weight ( int32_t order, int32_t degree ) {

	const float weights [ 3 ] [ 4 ] = {
		{ 1.0f, 0.57735027f },
		{ 1.0f, 0.77459667f, 0.4f },
		{ 1.0f, 0.86113631f, 0.61233362f, 0.30474698f }
	};

	return weights [ order - 1 ] [ degree ] * static_cast < float > ( 2 * degree + 1 );

}

void sound::fields_level ( float* gains, int32_t channels, int32_t each, float asked ) {

	float power = 0.0f;

	for ( int32_t i = 0; i < channels * each; i++ )
		power += gains [ i ] * gains [ i ] / static_cast < float > ( 2 * fields_degree ( i / each ) + 1 );

	float scale = stock::sqrt ( asked / power );

	for ( int32_t i = 0; i < channels * each; i++ )
		gains [ i ] *= scale;

}

void sound::fields_seat ( int32_t channels, int32_t speakers, stock::list < float >& out ) {

	const speaker_layout* layout = speakers_with ( speakers );
	int32_t order = fields_order ( channels );

	out.resize ( channels * speakers );
	stock::bytes_zero ( out.data ( ), static_cast < int64_t > ( out.count ( ) ) * 4 );

	for ( int32_t p = 0; p < FIELDS_POINTS * FIELDS_TURNS; p++ ) {

		float shares [ SPEAKERS_MOST ] = { 1.0f };
		float spread [ FIELDS_CHANNELS_MOST ];
		float half = stock::pi_float * 0.25f * static_cast < float > ( p / FIELDS_POINTS / 2 ) / static_cast < float > ( FIELDS_TURNS / 2 );
		stock::vector3 toward = stock::rotate ( { 0.0f, stock::sin ( half ), 0.0f, stock::cos ( half ) }, fields_point ( p % FIELDS_POINTS ) );

		toward.x = p / FIELDS_POINTS % 2 == 1 ? -toward.x : toward.x;

		if ( layout && speakers > 2 )
			speakers_place ( *layout, toward, shares );
		else if ( speakers == 2 )
			pan_gains ( toward.x, shares [ 0 ], shares [ 1 ] );

		fields_spread ( toward, spread );

		for ( int32_t c = 0; c < channels; c++ )
			for ( int32_t o = 0; o < speakers; o++ )
				out [ c * speakers + o ] += fields_weight ( order, fields_degree ( c ) ) * spread [ c ] * shares [ o ];

	}

	fields_level ( out.data ( ), channels, speakers, 1.0f );

}
void sound::fields_turn ( int32_t channels, const stock::quaternion& facing, float* turn ) {

	for ( int32_t i = 0; i < channels * channels; i++ )
		turn [ i ] = 0.0f;

	for ( int32_t p = 0; p < FIELDS_POINTS; p++ ) {

		float heard [ FIELDS_CHANNELS_MOST ];
		float held [ FIELDS_CHANNELS_MOST ];

		fields_spread ( fields_point ( p ), heard );
		fields_spread ( stock::rotate ( facing, fields_point ( p ) ), held );

		for ( int32_t i = 0; i < channels * channels; i++ ) {

			int32_t degree = fields_degree ( i / channels );

			if ( degree == fields_degree ( i % channels ) )
				turn [ i ] += heard [ i / channels ] * held [ i % channels ] * static_cast < float > ( 2 * degree + 1 ) / FIELDS_POINTS;

		}

	}

}

void sound::fields_ears ( int32_t channels, int32_t taps, int32_t sample_rate, stock::list < float >& out ) {

	head_pool model;
	stock::list < float > click;
	stock::list < float > left;
	stock::list < float > right;
	const float* from [ 1 ];
	int32_t order = fields_order ( channels );
	float asked = 0.0f;

	model.make ( 1, sample_rate );
	click.resize ( taps );
	left.resize ( taps );
	right.resize ( taps );
	out.resize ( channels * taps );
	stock::bytes_zero ( click.data ( ), static_cast < int64_t > ( taps ) * 4 );
	stock::bytes_zero ( out.data ( ), static_cast < int64_t > ( channels ) * taps * 4 );
	click [ 0 ] = 1.0f;
	from [ 0 ] = click.data ( );

	for ( int32_t p = 0; p < FIELDS_POINTS; p++ ) {

		float spread [ FIELDS_CHANNELS_MOST ];

		stock::bytes_zero ( left.data ( ), static_cast < int64_t > ( taps ) * 4 );
		model.start ( 0, false, fields_point ( p ) );
		model.start ( 0, true, fields_point ( p ) );
		model.run ( 0, from, 1, 1.0f, left.data ( ), right.data ( ), taps );
		fields_spread ( fields_point ( p ), spread );

		for ( int32_t t = 0; t < taps; t++ )
			asked += left [ t ] * left [ t ] / FIELDS_POINTS;

		for ( int32_t c = 0; c < channels; c++ )
			for ( int32_t t = 0; t < taps; t++ )
				out [ c * taps + t ] += fields_weight ( order, fields_degree ( c ) ) * spread [ c ] * left [ t ];

	}

	fields_level ( out.data ( ), channels, taps, asked );

}

void sound::field_pool::make ( int32_t speaker_count, int32_t block_frames, int32_t sample_rate ) {

	clear ( );
	speakers = speaker_count;

	for ( int32_t order = 1; order <= 3; order++ )
		fields_seat ( ( order + 1 ) * ( order + 1 ), speakers, seats [ order - 1 ] );

	if ( speakers != 2 )
		return;

	block = block_frames;
	taps = static_cast < int32_t > ( HEADS_SECONDS * sample_rate ) + FIELDS_RING;
	middle.resize ( block );
	side.resize ( block );

	for ( int32_t order = 1; order <= 3; order++ )
		fields_ears ( ( order + 1 ) * ( order + 1 ), taps, sample_rate, ears [ order - 1 ] );

	for ( field_head& one : heads )
		one.lines.resize ( FIELDS_CHANNELS_MOST * ( taps + block ) );

}

void sound::field_pool::clear ( ) {

	for ( field_head& one : heads )
		one = field_head ( );

	taps = 0;

}

int32_t sound::field_pool::find ( int32_t voice ) const {

	for ( int32_t i = 0; i < FIELDS_HEADS; i++ )
		if ( heads [ i ].voice == voice )
			return i;

	return -1;

}

void sound::field_pool::start ( int32_t voice, bool heard, int32_t channels, const stock::quaternion& facing ) {

	int32_t at = taps > 0 ? find ( -1 ) : -1;

	if ( at < 0 )
		return;

	field_head& one = heads [ at ];

	one.voice = voice;
	one.level = heard ? 1.0f : 0.0f;
	stock::bytes_zero ( one.lines.data ( ), static_cast < int64_t > ( one.lines.count ( ) ) * 4 );
	place ( voice, heard, channels, facing );
	stock::bytes_copy ( one.turn_now, one.turn_wanted, sizeof ( one.turn_now ) );

}

void sound::field_pool::place ( int32_t voice, bool heard, int32_t channels, const stock::quaternion& facing ) {

	int32_t at = find ( voice );

	if ( at < 0 )
		return;

	heads [ at ].level_wanted = heard ? 1.0f : 0.0f;
	fields_turn ( channels, facing, heads [ at ].turn_wanted );

}

void sound::field_pool::leave ( int32_t voice ) {

	int32_t at = find ( voice );

	if ( at >= 0 )
		heads [ at ].voice = -1;

}

void sound::field_pool::lay ( int32_t channels, const stock::quaternion& facing, float* gains ) const {

	float turn [ FIELDS_CHANNELS_MOST * FIELDS_CHANNELS_MOST ];
	const float* ahead = seats [ fields_order ( channels ) - 1 ].data ( );

	fields_turn ( channels, facing, turn );

	for ( int32_t c = 0; c < channels; c++ ) {

		for ( int32_t o = 0; o < speakers; o++ ) {

			float sum = 0.0f;

			for ( int32_t k = 0; k < channels; k++ )
				sum += turn [ k * channels + c ] * ahead [ k * speakers + o ];

			gains [ c * speakers + o ] = sum;

		}

	}

}

bool sound::field_pool::heard ( int32_t voice ) const {

	int32_t at = find ( voice );

	return at >= 0 && ( heads [ at ].level > 0.0f || heads [ at ].level_wanted > 0.0f );

}

void sound::field_pool::run ( int32_t voice, const float* const* from, int32_t channels, float level, float* left, float* right, int32_t frames ) {

	field_head& one = heads [ find ( voice ) ];
	const float* shapes = ears [ fields_order ( channels ) - 1 ].data ( );
	float share = 1.0f / static_cast < float > ( frames );
	int32_t before = taps - 1;

	stock::bytes_zero ( middle.data ( ), static_cast < int64_t > ( frames ) * 4 );
	stock::bytes_zero ( side.data ( ), static_cast < int64_t > ( frames ) * 4 );

	for ( int32_t c = 0; c < channels; c++ ) {

		int32_t degree = fields_degree ( c );
		float* line = one.lines.data ( ) + static_cast < int64_t > ( c ) * ( taps + block );
		float* into = c < degree * degree + degree ? side.data ( ) : middle.data ( );

		stock::bytes_zero ( line + before, static_cast < int64_t > ( frames ) * 4 );

		for ( int32_t k = degree * degree; k < ( degree + 1 ) * ( degree + 1 ); k++ ) {

			float begin = one.turn_now [ c * channels + k ] * one.level * level;
			float step = ( one.turn_wanted [ c * channels + k ] * one.level_wanted * level - begin ) * share;

			for ( int32_t i = 0; i < frames; i++ )
				line [ before + i ] += from [ k ] [ i ] * ( begin + step * static_cast < float > ( i + 1 ) );

		}

		for ( int32_t t = 0; t < taps; t++ ) {

			float gain = shapes [ c * taps + t ];
			const float* late = line + before - t;

			for ( int32_t i = 0; i < frames; i++ )
				into [ i ] += late [ i ] * gain;

		}

		stock::bytes_move ( line, line + frames, static_cast < int64_t > ( before ) * 4 );

	}

	for ( int32_t i = 0; i < frames; i++ ) {

		left [ i ] += middle [ i ] + side [ i ];
		right [ i ] += middle [ i ] - side [ i ];

	}

	stock::bytes_copy ( one.turn_now, one.turn_wanted, sizeof ( one.turn_now ) );
	one.level = one.level_wanted;

}