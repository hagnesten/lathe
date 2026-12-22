#include "play/spatial/air/air.h"
#include "world/queries/queries.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

float play::air_pitch_of ( int32_t band ) {

	return band == 0 ? 250.0f : band == 1 ? 1500.0f : 8000.0f;

}

double play::air_absorption ( double frequency, double temperature, double humidity, double pressure ) {

	double kelvin = temperature + AIR_ZERO;
	double press = pressure / AIR_PRESSURE;
	double warmth = kelvin / AIR_ROOM;
	double steam = stock::exp2 ( stock::log2 ( 10.0 ) * ( 4.6151 - 6.8346 * stock::pow ( AIR_TRIPLE / kelvin, 1.261 ) ) );
	double wet = humidity * steam / press;
	double oxygen = press * ( 24.0 + 40400.0 * wet * ( 0.02 + wet ) / ( 0.391 + wet ) );
	double nitrogen = press / stock::sqrt ( warmth ) * ( 9.0 + 280.0 * wet * stock::exp ( -4.17 * ( stock::pow ( warmth, -1.0 / 3.0 ) - 1.0 ) ) );
	double square = frequency * frequency;
	double still = 1.84e-11 / press * stock::sqrt ( warmth );
	double shaken = 0.01275 * stock::exp ( -2239.1 / kelvin ) / ( oxygen + square / oxygen ) + 0.1068 * stock::exp ( -3352.0 / kelvin ) / ( nitrogen + square / nitrogen );

	return 8.686 * square * ( still + stock::pow ( warmth, -2.5 ) * shaken );

}

float play::air_sound_speed ( float temperature ) {

	return static_cast < float > ( 331.3 * stock::sqrt ( 1.0 + static_cast < double > ( temperature ) / AIR_ZERO ) );

}

play::air play::air_make ( const lathe::air_3d& facts ) {

	air made;
	float warm = stock::clamp ( facts.temperature, AIR_COLDEST, AIR_HOTTEST );
	double wet = static_cast < double > ( stock::clamp ( facts.humidity, 0.0f, 100.0f ) );
	double press = static_cast < double > ( stock::clamp ( facts.pressure, 1.0f, 1000.0f ) );

	made.speed = air_sound_speed ( warm );

	for ( int32_t b = 0; b < BANDS_COUNT; b++ )
		made.loss [ b ] = static_cast < float > ( air_absorption ( static_cast < double > ( air_pitch_of ( b ) ), static_cast < double > ( warm ), wet, press ) ) * stock::max ( facts.loss, 0.0f );

	return made;

}

play::air play::air_find ( world::world& in ) {

	world::query_walk walk;
	world::query_chunk chunk;
	lathe::air_3d facts;

	while ( world::query_each ( in, in.types.air_3d, walk, chunk ) ) {

		if ( chunk.count <= 0 )
			continue;

		stock::bytes_copy ( &facts, world::world_read ( in, chunk.ids [ 0 ], in.types.air_3d ), sizeof ( facts ) );

		return air_make ( facts );

	}

	return air ( );

}

void play::air_dull ( const air& around, float distance, float amount, sound::band_levels& levels ) {

	for ( int32_t b = 0; b < BANDS_COUNT; b++ )
		levels.of [ b ] *= stock::pow ( 10.0f, around.loss [ b ] * distance * stock::max ( amount, 0.0f ) * -0.05f );

}