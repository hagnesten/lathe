#include "sound/effects/unit/unit.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

bool sound::unit_make ( effect_unit& unit, effect_kind kind, int32_t channels, int32_t sample_rate ) {

	if ( kind == effect_kind::NONE || channels < 1 || channels > BIQUAD_CHANNELS_MOST || sample_rate < 8000 )
		return false;

	unit.kind = kind;
	unit.channels = channels;
	unit.sample_rate = sample_rate;
	catalog_usual ( kind, unit.values );
	catalog_usual ( kind, unit.targets );

	if ( ( kind == effect_kind::REVERB || kind == effect_kind::ROOM ) && !unit.room.make ( sample_rate ) )
		return false;

	if ( kind == effect_kind::DELAY && !unit.echo.make ( channels, sample_rate ) )
		return false;

	if ( kind == effect_kind::CHORUS && !unit.crowd.make ( channels, sample_rate ) )
		return false;

	if ( kind == effect_kind::PITCH && !unit.pitch.make ( channels, sample_rate ) )
		return false;

	return true;

}

void sound::unit_set ( effect_unit& unit, int32_t which, float value, int32_t glide_frames ) {

	if ( which == UNIT_ENABLED ) {

		unit_enable ( unit, value != 0.0f, glide_frames );

		return;

	}

	unit.targets [ which ] = catalog_fit ( unit.kind, which, value );
	unit.left [ which ] = stock::max ( glide_frames, 0 );
	unit.stale = true;

	if ( glide_frames > 0 )
		unit.steps [ which ] = ( unit.targets [ which ] - unit.values [ which ] ) / static_cast < float > ( glide_frames );
	else
		unit.values [ which ] = unit.targets [ which ];

}

void sound::unit_enable ( effect_unit& unit, bool enabled, int32_t glide_frames ) {

	float wanted = enabled ? 1.0f : 0.0f;

	if ( unit.presence_wanted == wanted && ( glide_frames > 0 || unit.presence_left == 0 ) )
		return;

	unit.presence_wanted = wanted;
	unit.presence_left = stock::max ( glide_frames, 0 );

	if ( glide_frames > 0 ) {

		unit.presence_step = ( wanted - unit.presence ) / static_cast < float > ( glide_frames );

		return;

	}

	unit.presence = wanted;

	if ( !enabled )
		unit_rest ( unit );

}

void sound::unit_advance ( effect_unit& unit, int32_t frames ) {

	for ( int32_t p = 0; p < CATALOG_VALUES_MOST; p++ ) {

		if ( unit.left [ p ] == 0 )
			continue;

		int32_t moved = stock::min ( frames, unit.left [ p ] );

		unit.left [ p ] -= moved;
		unit.values [ p ] = unit.left [ p ] == 0 ? unit.targets [ p ] : unit.values [ p ] + unit.steps [ p ] * static_cast < float > ( moved );
		unit.stale = true;

	}

}

void sound::unit_apply ( effect_unit& unit ) {

	const float* v = unit.values;

	switch ( unit.kind ) {

		case effect_kind::COMPRESSOR:

			unit.squeeze.shape ( v [ 0 ], v [ 1 ], v [ 4 ], v [ 5 ], static_cast < double > ( v [ 2 ] ) * 0.001, static_cast < double > ( v [ 3 ] ) * 0.001, unit.sample_rate );

			break;

		case effect_kind::REVERB:

			unit.room.shape ( v [ 0 ], v [ 1 ], v [ 2 ], static_cast < double > ( v [ 3 ] ) * 0.001 );

			break;

		case effect_kind::DELAY:

			unit.echo.shape ( static_cast < double > ( v [ 0 ] ) * 0.001, v [ 1 ], v [ 2 ] );

			break;

		case effect_kind::CHORUS:

			unit.crowd.shape ( v [ 0 ], static_cast < double > ( v [ 1 ] ) * 0.001, static_cast < double > ( v [ 2 ] ) * 0.001, v [ 3 ], v [ 4 ] );

			break;

		case effect_kind::DISTORTION:

			unit.grit.shape ( v [ 0 ], v [ 1 ], v [ 2 ], v [ 3 ], unit.sample_rate );

			break;

		case effect_kind::ROOM: {

			const double decays [ BANDS_COUNT ] = { v [ 0 ], v [ 1 ], v [ 2 ] };

			unit.room.shape_bands ( decays, static_cast < double > ( v [ 3 ] ) / UNIT_SOUND_SPEED, stock::pow ( 10.0, static_cast < double > ( v [ 4 ] ) * 0.05 ) );

			break;

		}

		case effect_kind::CONVOLUTION:

			unit.place.shape ( v [ 0 ], stock::pow ( 10.0, static_cast < double > ( v [ 1 ] ) * 0.05 ), static_cast < double > ( v [ 2 ] ) * 0.001 );

			break;

		case effect_kind::BLOCK:

			break;

		case effect_kind::PITCH:

			unit.pitch.shape ( v [ 0 ] );

			break;

		default:

			unit.filter.design ( unit_shape ( unit.kind ), v [ 0 ], v [ 1 ], v [ 2 ], unit.sample_rate );

			break;

	}

	unit.stale = false;

}

void sound::unit_run ( effect_unit& unit, float* const* planes, const float* const* key, int32_t frames ) {

	unit_advance ( unit, frames );

	if ( !unit_heard ( unit ) )
		return;

	if ( unit.stale )
		unit_apply ( unit );

	if ( unit.presence_left == 0 )
		unit_work ( unit, planes, key, frames );
	else
		unit_blend ( unit, planes, key, frames );

}

void sound::unit_work ( effect_unit& unit, float* const* planes, const float* const* key, int32_t frames ) {

	switch ( unit.kind ) {

		case effect_kind::COMPRESSOR:

			unit.squeeze.process ( planes, key, unit.channels, frames );
			unit.reduction_shown.store ( stock::float_bits ( static_cast < float > ( unit.squeeze.deepest ) ) );

			break;

		case effect_kind::REVERB:
		case effect_kind::ROOM:

			unit.room.process ( planes, unit.channels, frames );

			break;

		case effect_kind::DELAY:

			unit.echo.process ( planes, frames );

			break;

		case effect_kind::CHORUS:

			unit.crowd.process ( planes, frames );

			break;

		case effect_kind::DISTORTION:

			unit.grit.process ( planes, unit.channels, frames );

			break;

		case effect_kind::PITCH:

			unit.pitch.process ( planes, frames );

			break;

		case effect_kind::CONVOLUTION:

			unit.place.process ( planes, frames );

			break;

		case effect_kind::BLOCK:

			unit_run_code ( unit, planes, frames );

			break;

		default:

			unit.filter.process ( planes, unit.channels, frames );

			break;

	}

}

void sound::unit_run_code ( effect_unit& unit, float* const* planes, int32_t frames ) {

	bool ended = false;

	if ( !unit.code.kind )
		return;

	for ( int32_t k = 0; k < unit.code.kind->knob_count; k++ )
		unit.code.values [ k ] = block_fit ( *unit.code.kind, k, unit.values [ k ] );

	block_run ( unit.code, planes, unit.channels, frames, static_cast < float > ( unit.sample_rate ), ended );

}

void sound::unit_blend ( effect_unit& unit, float* const* planes, const float* const* key, int32_t frames ) {

	float plain [ BIQUAD_CHANNELS_MOST ] [ UNIT_CHUNK ];
	float* parts [ BIQUAD_CHANNELS_MOST ] = { };
	const float* keys [ BIQUAD_CHANNELS_MOST ] = { };

	for ( int32_t at = 0; at < frames; at += UNIT_CHUNK ) {

		int32_t count = stock::min ( UNIT_CHUNK, frames - at );

		for ( int32_t c = 0; c < unit.channels; c++ ) {

			parts [ c ] = planes [ c ] + at;
			keys [ c ] = key ? key [ c ] + at : nullptr;

			for ( int32_t i = 0; i < count; i++ )
				plain [ c ] [ i ] = parts [ c ] [ i ];

		}

		unit_work ( unit, parts, key ? keys : nullptr, count );

		for ( int32_t i = 0; i < count; i++ ) {

			if ( unit.presence_left > 0 ) {

				unit.presence_left--;
				unit.presence = unit.presence_left == 0 ? unit.presence_wanted : unit.presence + unit.presence_step;

			}

			for ( int32_t c = 0; c < unit.channels; c++ )
				parts [ c ] [ i ] = plain [ c ] [ i ] + ( parts [ c ] [ i ] - plain [ c ] [ i ] ) * unit.presence;

		}

	}

	if ( !unit_heard ( unit ) )
		unit_rest ( unit );

}

void sound::unit_rest ( effect_unit& unit ) {

	unit.filter.reset ( );
	unit.squeeze.reset ( );
	unit.room.reset ( );
	unit.echo.reset ( );
	unit.crowd.reset ( );
	unit.grit.reset ( );
	unit.pitch.reset ( );
	unit.place.reset ( );
	block_reset ( unit.code );
	unit.reduction_shown.store ( stock::float_bits ( 0.0f ) );

}

bool sound::unit_heard ( const effect_unit& unit ) {

	return unit.presence_left > 0 || unit.presence > 0.0f;

}

float sound::unit_reduction ( const effect_unit& unit ) {

	return stock::float_from_bits ( unit.reduction_shown.load ( ) );

}

sound::biquad_shape sound::unit_shape ( effect_kind kind ) {

	switch ( kind ) {

		case effect_kind::HIGH_PASS:

			return biquad_shape::HIGH_PASS;

		case effect_kind::BAND_PASS:

			return biquad_shape::BAND_PASS;

		case effect_kind::PEAK:

			return biquad_shape::PEAK;

		case effect_kind::LOW_SHELF:

			return biquad_shape::LOW_SHELF;

		case effect_kind::HIGH_SHELF:

			return biquad_shape::HIGH_SHELF;

		default:

			return biquad_shape::LOW_PASS;

	}

}