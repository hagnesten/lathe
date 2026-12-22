#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/effects/bands/bands.h"
#include "world/world/world.h"
#include "sdk/lathe/lathe.h"

#define AIR_SOUND_SPEED 343.2f
#define AIR_ZERO 273.15
#define AIR_ROOM 293.15
#define AIR_TRIPLE 273.16
#define AIR_PRESSURE 101.325
#define AIR_COLDEST -100.0f
#define AIR_HOTTEST 100.0f

namespace play {

	struct air {

		float speed = AIR_SOUND_SPEED;
		float loss [ BANDS_COUNT ] = { };

	};

	float air_pitch_of ( int32_t band );

	double air_absorption ( double frequency, double temperature, double humidity, double pressure );

	float air_sound_speed ( float temperature );

	air air_make ( const lathe::air_3d& facts );

	air air_find ( world::world& in );

	void air_dull ( const air& around, float distance, float amount, sound::band_levels& levels );

}