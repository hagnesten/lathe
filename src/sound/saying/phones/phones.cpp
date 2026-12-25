#include "sound/saying/phones/phones.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/text/text.h"

constinit const sound::phone_shape sound::phone_shapes [ PHONES ] = {

	{ "rest", phone_kind::SILENCE, { 500.0f, 1500.0f, 2500.0f }, { 500.0f, 1500.0f, 2500.0f }, 0.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.06f },
	{ "ee", phone_kind::VOWEL, { 300.0f, 2200.0f, 2900.0f }, { 280.0f, 2270.0f, 2950.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.14f },
	{ "ih", phone_kind::VOWEL, { 400.0f, 1920.0f, 2560.0f }, { 420.0f, 1880.0f, 2550.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.1f },
	{ "ey", phone_kind::VOWEL, { 480.0f, 1850.0f, 2520.0f }, { 340.0f, 2180.0f, 2700.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.17f },
	{ "eh", phone_kind::VOWEL, { 550.0f, 1780.0f, 2500.0f }, { 570.0f, 1720.0f, 2500.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.12f },
	{ "ae", phone_kind::VOWEL, { 680.0f, 1700.0f, 2450.0f }, { 670.0f, 1600.0f, 2450.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.17f },
	{ "aa", phone_kind::VOWEL, { 720.0f, 1130.0f, 2480.0f }, { 710.0f, 1150.0f, 2480.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.17f },
	{ "ao", phone_kind::VOWEL, { 590.0f, 880.0f, 2500.0f }, { 600.0f, 940.0f, 2500.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.17f },
	{ "oh", phone_kind::VOWEL, { 520.0f, 1050.0f, 2350.0f }, { 380.0f, 850.0f, 2300.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.17f },
	{ "uu", phone_kind::VOWEL, { 450.0f, 1070.0f, 2300.0f }, { 460.0f, 1130.0f, 2300.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.1f },
	{ "oo", phone_kind::VOWEL, { 330.0f, 1050.0f, 2250.0f }, { 310.0f, 900.0f, 2230.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.15f },
	{ "uh", phone_kind::VOWEL, { 630.0f, 1220.0f, 2550.0f }, { 610.0f, 1240.0f, 2550.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.11f },
	{ "er", phone_kind::VOWEL, { 470.0f, 1280.0f, 1650.0f }, { 450.0f, 1300.0f, 1600.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.15f },
	{ "ax", phone_kind::VOWEL, { 500.0f, 1420.0f, 2450.0f }, { 500.0f, 1420.0f, 2450.0f }, 0.85f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.06f },
	{ "ay", phone_kind::VOWEL, { 720.0f, 1200.0f, 2500.0f }, { 400.0f, 1980.0f, 2600.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.2f },
	{ "ow", phone_kind::VOWEL, { 720.0f, 1280.0f, 2450.0f }, { 430.0f, 930.0f, 2350.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.2f },
	{ "oy", phone_kind::VOWEL, { 550.0f, 850.0f, 2400.0f }, { 400.0f, 1900.0f, 2500.0f }, 1.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.22f },
	{ "p", phone_kind::STOP, { 350.0f, 900.0f, 2200.0f }, { 350.0f, 900.0f, 2200.0f }, 0.0f, 0.5f, 0.35f, 1100.0f, 1600.0f, 0.09f },
	{ "b", phone_kind::STOP, { 280.0f, 900.0f, 2200.0f }, { 280.0f, 900.0f, 2200.0f }, 0.3f, 0.0f, 0.2f, 1000.0f, 1500.0f, 0.075f },
	{ "t", phone_kind::STOP, { 350.0f, 1750.0f, 2650.0f }, { 350.0f, 1750.0f, 2650.0f }, 0.0f, 0.45f, 0.7f, 4300.0f, 2200.0f, 0.085f },
	{ "d", phone_kind::STOP, { 280.0f, 1750.0f, 2650.0f }, { 280.0f, 1750.0f, 2650.0f }, 0.3f, 0.0f, 0.4f, 4100.0f, 2200.0f, 0.065f },
	{ "k", phone_kind::STOP, { 320.0f, 1850.0f, 2350.0f }, { 320.0f, 1850.0f, 2350.0f }, 0.0f, 0.5f, 0.6f, 2100.0f, 900.0f, 0.09f },
	{ "g", phone_kind::STOP, { 280.0f, 1850.0f, 2350.0f }, { 280.0f, 1850.0f, 2350.0f }, 0.3f, 0.0f, 0.35f, 2000.0f, 900.0f, 0.075f },
	{ "ch", phone_kind::STOP, { 320.0f, 1800.0f, 2600.0f }, { 320.0f, 1800.0f, 2600.0f }, 0.0f, 0.2f, 0.85f, 2900.0f, 1500.0f, 0.14f },
	{ "j", phone_kind::STOP, { 280.0f, 1800.0f, 2600.0f }, { 280.0f, 1800.0f, 2600.0f }, 0.35f, 0.0f, 0.55f, 2800.0f, 1500.0f, 0.11f },
	{ "f", phone_kind::HISS, { 340.0f, 1100.0f, 2300.0f }, { 340.0f, 1100.0f, 2300.0f }, 0.0f, 0.05f, 0.24f, 6500.0f, 6000.0f, 0.1f },
	{ "v", phone_kind::HISS, { 300.0f, 1100.0f, 2300.0f }, { 300.0f, 1100.0f, 2300.0f }, 0.5f, 0.0f, 0.12f, 6000.0f, 6000.0f, 0.065f },
	{ "th", phone_kind::HISS, { 340.0f, 1400.0f, 2600.0f }, { 340.0f, 1400.0f, 2600.0f }, 0.0f, 0.05f, 0.2f, 5800.0f, 5000.0f, 0.1f },
	{ "dh", phone_kind::HISS, { 300.0f, 1400.0f, 2600.0f }, { 300.0f, 1400.0f, 2600.0f }, 0.55f, 0.0f, 0.08f, 5500.0f, 5000.0f, 0.05f },
	{ "s", phone_kind::HISS, { 330.0f, 1650.0f, 2600.0f }, { 330.0f, 1650.0f, 2600.0f }, 0.0f, 0.0f, 0.8f, 6200.0f, 2600.0f, 0.11f },
	{ "z", phone_kind::HISS, { 290.0f, 1650.0f, 2600.0f }, { 290.0f, 1650.0f, 2600.0f }, 0.45f, 0.0f, 0.5f, 6000.0f, 2600.0f, 0.08f },
	{ "sh", phone_kind::HISS, { 320.0f, 1800.0f, 2550.0f }, { 320.0f, 1800.0f, 2550.0f }, 0.0f, 0.0f, 0.85f, 2900.0f, 1500.0f, 0.12f },
	{ "zh", phone_kind::HISS, { 290.0f, 1800.0f, 2550.0f }, { 290.0f, 1800.0f, 2550.0f }, 0.45f, 0.0f, 0.5f, 2800.0f, 1500.0f, 0.08f },
	{ "h", phone_kind::HISS, { 500.0f, 1500.0f, 2500.0f }, { 500.0f, 1500.0f, 2500.0f }, 0.0f, 0.8f, 0.0f, 3000.0f, 1000.0f, 0.065f },
	{ "m", phone_kind::NASAL, { 270.0f, 1050.0f, 2200.0f }, { 270.0f, 1050.0f, 2200.0f }, 0.55f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.075f },
	{ "n", phone_kind::NASAL, { 280.0f, 1550.0f, 2550.0f }, { 280.0f, 1550.0f, 2550.0f }, 0.55f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.07f },
	{ "ng", phone_kind::NASAL, { 280.0f, 1950.0f, 2600.0f }, { 280.0f, 1950.0f, 2600.0f }, 0.55f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.08f },
	{ "l", phone_kind::GLIDE, { 370.0f, 1050.0f, 2700.0f }, { 370.0f, 1050.0f, 2700.0f }, 0.7f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.07f },
	{ "r", phone_kind::GLIDE, { 350.0f, 1180.0f, 1600.0f }, { 350.0f, 1180.0f, 1600.0f }, 0.75f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.07f },
	{ "w", phone_kind::GLIDE, { 310.0f, 700.0f, 2200.0f }, { 310.0f, 700.0f, 2200.0f }, 0.7f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.065f },
	{ "y", phone_kind::GLIDE, { 280.0f, 2200.0f, 2950.0f }, { 280.0f, 2200.0f, 2950.0f }, 0.7f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.06f },
	{ "flap", phone_kind::GLIDE, { 330.0f, 1700.0f, 2600.0f }, { 330.0f, 1700.0f, 2600.0f }, 0.35f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.03f },
	{ "break", phone_kind::SILENCE, { 500.0f, 1500.0f, 2500.0f }, { 500.0f, 1500.0f, 2500.0f }, 0.0f, 0.0f, 0.0f, 3000.0f, 1000.0f, 0.3f }

};

const sound::phone_shape& sound::phone_of ( phone which ) {

	int32_t at = static_cast < int32_t > ( which );

	return phone_shapes [ at < PHONES ? at : 0 ];

}

bool sound::phone_find ( const char* letters, int32_t count, phone& out ) {

	stock::text wanted ( letters, count );

	for ( int32_t i = 0; i < PHONES; i++ ) {

		if ( wanted != phone_shapes [ i ].name )
			continue;

		out = static_cast < phone > ( i );

		return true;

	}

	return false;

}

bool sound::phone_rings ( phone which ) {

	return phone_of ( which ).kind == phone_kind::VOWEL;

}