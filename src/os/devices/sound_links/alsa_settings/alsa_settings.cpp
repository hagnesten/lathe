#include "os/devices/sound_links/alsa_settings/alsa_settings.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void os::alsa_open_all ( alsa_hw_params& params ) {

	params = alsa_hw_params ( );

	for ( alsa_mask& each : params.masks )
		for ( uint32_t& word : each.bits )
			word = 0xFFFFFFFFu;

	for ( alsa_interval& each : params.intervals ) {

		each.least = 0;
		each.most = 0xFFFFFFFFu;
		each.flags = 0;

	}

	params.asked = 0xFFFFFFFFu;
	params.info = 0xFFFFFFFFu;

}

void os::alsa_mask_only ( alsa_hw_params& params, int32_t which, uint32_t value ) {

	if ( which < 0 || which >= ALSA_MASKS || value >= ALSA_MASK_WORDS * 32 )
		return;

	alsa_mask& mask = params.masks [ which ];

	for ( uint32_t& word : mask.bits )
		word = 0;

	mask.bits [ value / 32 ] = 1u << ( value % 32 );
	params.asked |= 1u << which;

}

bool os::alsa_mask_has ( const alsa_hw_params& params, int32_t which, uint32_t value ) {

	if ( which < 0 || which >= ALSA_MASKS || value >= ALSA_MASK_WORDS * 32 )
		return false;

	return ( params.masks [ which ].bits [ value / 32 ] & ( 1u << ( value % 32 ) ) ) != 0;

}

void os::alsa_limit ( alsa_hw_params& params, int32_t which, uint32_t least, uint32_t most ) {

	int32_t at = which - ALSA_FIRST_INTERVAL;

	if ( at < 0 || at >= ALSA_INTERVALS )
		return;

	alsa_interval& range = params.intervals [ at ];

	range.least = least;
	range.most = most;
	range.flags = 0;
	params.asked |= 1u << which;

}

const os::alsa_interval& os::alsa_range ( const alsa_hw_params& params, int32_t which ) {

	int32_t at = stock::clamp ( which - ALSA_FIRST_INTERVAL, 0, ALSA_INTERVALS - 1 );

	return params.intervals [ at ];

}

uint32_t os::alsa_least ( const alsa_interval& range ) {

	return ( range.flags & ALSA_OPEN_LEAST ) != 0 && range.least < 0xFFFFFFFFu ? range.least + 1 : range.least;

}

uint32_t os::alsa_most ( const alsa_interval& range ) {

	return ( range.flags & ALSA_OPEN_MOST ) != 0 && range.most > 0 ? range.most - 1 : range.most;

}

uint32_t os::alsa_nearest ( const alsa_interval& range, uint32_t wanted ) {

	uint32_t least = alsa_least ( range );
	uint32_t most = alsa_most ( range );

	if ( ( range.flags & ALSA_EMPTY ) != 0 || least > most )
		return 0;

	return stock::clamp ( wanted, least, most );

}

int32_t os::alsa_pick_format ( const alsa_hw_params& refined ) {

	const int32_t liked [ 3 ] = { ALSA_FORMAT_FLOAT, ALSA_FORMAT_S32, ALSA_FORMAT_S16 };

	for ( int32_t format : liked )
		if ( alsa_mask_has ( refined, ALSA_FORMAT, static_cast < uint32_t > ( format ) ) )
			return format;

	return -1;

}

int32_t os::alsa_sample_bytes ( int32_t format ) {

	if ( format == ALSA_FORMAT_S16 )
		return 2;

	if ( format == ALSA_FORMAT_S32 || format == ALSA_FORMAT_FLOAT )
		return 4;

	return 0;

}

bool os::alsa_choose ( const alsa_hw_params& refined, int32_t channels, int32_t rate, int32_t period, alsa_choice& out ) {

	out = alsa_choice ( );

	if ( !alsa_mask_has ( refined, ALSA_ACCESS, ALSA_ACCESS_INTERLEAVED ) )
		return false;

	out.format = alsa_pick_format ( refined );
	out.channels = static_cast < int32_t > ( alsa_nearest ( alsa_range ( refined, ALSA_CHANNELS ), static_cast < uint32_t > ( channels > 0 ? channels : ALSA_USUAL_CHANNELS ) ) );
	out.rate = static_cast < int32_t > ( alsa_nearest ( alsa_range ( refined, ALSA_RATE ), static_cast < uint32_t > ( rate > 0 ? rate : ALSA_USUAL_RATE ) ) );

	if ( out.format < 0 || out.channels <= 0 || out.rate <= 0 )
		return false;

	int32_t wanted = period > 0 ? period : out.rate / ALSA_USUAL_PERIOD_DIVISOR;

	out.period = static_cast < int32_t > ( alsa_nearest ( alsa_range ( refined, ALSA_PERIOD_SIZE ), static_cast < uint32_t > ( stock::max ( wanted, 1 ) ) ) );

	if ( out.period <= 0 )
		return false;

	const alsa_interval& buffer = alsa_range ( refined, ALSA_BUFFER_SIZE );

	out.buffer_least = static_cast < int32_t > ( alsa_nearest ( buffer, static_cast < uint32_t > ( out.period ) * ALSA_PERIODS_LEAST ) );
	out.buffer_most = static_cast < int32_t > ( alsa_nearest ( buffer, static_cast < uint32_t > ( out.period ) * ALSA_PERIODS_MOST ) );

	return out.buffer_least > 0 && out.buffer_most >= out.buffer_least;

}

void os::alsa_apply ( alsa_hw_params& params, const alsa_choice& choice ) {

	alsa_open_all ( params );
	alsa_mask_only ( params, ALSA_ACCESS, ALSA_ACCESS_INTERLEAVED );
	alsa_mask_only ( params, ALSA_FORMAT, static_cast < uint32_t > ( choice.format ) );
	alsa_mask_only ( params, ALSA_SUBFORMAT, ALSA_SUBFORMAT_STANDARD );
	alsa_limit ( params, ALSA_CHANNELS, static_cast < uint32_t > ( choice.channels ), static_cast < uint32_t > ( choice.channels ) );
	alsa_limit ( params, ALSA_RATE, static_cast < uint32_t > ( choice.rate ), static_cast < uint32_t > ( choice.rate ) );

	if ( choice.period > 0 ) {

		alsa_limit ( params, ALSA_PERIOD_SIZE, static_cast < uint32_t > ( choice.period ), 0xFFFFFFFFu );
		alsa_limit ( params, ALSA_PERIODS, ALSA_PERIODS_LEAST, ALSA_PERIODS_MOST );

	}

}

void os::alsa_software ( alsa_sw_params& out, int32_t wake, int32_t start, int32_t buffer ) {

	out = alsa_sw_params ( );
	out.wake_least = static_cast < uint64_t > ( stock::max ( wake, 1 ) );
	out.start_at = static_cast < uint64_t > ( stock::max ( start, 1 ) );
	out.stop_at = static_cast < uint64_t > ( stock::max ( buffer, 1 ) );
	out.boundary = out.stop_at;

	while ( out.boundary * 2 <= ALSA_LONG_MOST - out.stop_at )
		out.boundary *= 2;

}

void os::alsa_from_float ( const float* from, void* to, int64_t samples, int32_t format ) {

	if ( format == ALSA_FORMAT_FLOAT ) {

		stock::bytes_copy ( to, from, samples * static_cast < int64_t > ( sizeof ( float ) ) );

		return;

	}

	for ( int64_t i = 0; i < samples; i++ ) {

		float value = stock::clamp ( from [ i ], -1.0f, 1.0f );

		if ( format == ALSA_FORMAT_S16 )
			static_cast < int16_t* > ( to ) [ i ] = static_cast < int16_t > ( value * 32767.0f );
		else
			static_cast < int32_t* > ( to ) [ i ] = static_cast < int32_t > ( static_cast < double > ( value ) * 2147483647.0 );

	}

}

void os::alsa_to_float ( const void* from, float* to, int64_t samples, int32_t format ) {

	if ( format == ALSA_FORMAT_FLOAT ) {

		stock::bytes_copy ( to, from, samples * static_cast < int64_t > ( sizeof ( float ) ) );

		return;

	}

	for ( int64_t i = 0; i < samples; i++ ) {

		if ( format == ALSA_FORMAT_S16 )
			to [ i ] = static_cast < float > ( static_cast < const int16_t* > ( from ) [ i ] ) / 32768.0f;
		else
			to [ i ] = static_cast < float > ( static_cast < double > ( static_cast < const int32_t* > ( from ) [ i ] ) / 2147483648.0 );

	}

}

stock::text os::alsa_device_name ( int32_t card, int32_t device ) {

	return stock::writer ( ).add ( "hw:" ).number ( card ).letter ( ',' ).number ( device ).take ( );

}

bool os::alsa_device_parse ( const char* name, int32_t& card, int32_t& device ) {

	card = -1;
	device = -1;

	if ( !name || !stock::starts ( name, "hw:" ) )
		return false;

	int32_t at = 3;
	int32_t numbers [ 2 ] = { 0, 0 };

	for ( int32_t part = 0; part < 2; part++ ) {

		int32_t digits = 0;

		while ( name [ at ] >= '0' && name [ at ] <= '9' && digits < 4 ) {

			numbers [ part ] = numbers [ part ] * 10 + ( name [ at ] - '0' );
			at++;
			digits++;

		}

		if ( digits == 0 )
			return false;

		if ( part == 0 && name [ at++ ] != ',' )
			return false;

	}

	if ( name [ at ] != 0 )
		return false;

	card = numbers [ 0 ];
	device = numbers [ 1 ];

	return true;

}

stock::text os::alsa_text ( const char* letters, int32_t room ) {

	int32_t size = 0;

	while ( size < room && letters [ size ] )
		size++;

	return stock::text ( letters, size );

}