#include "sound/effects/catalog/catalog.h"
#include "stock/strings/text/text.h"

constinit const sound::effect_about sound::catalog_effects [ CATALOG_KINDS ] = {

	{ "none", false, 0, { } },
	{ "low_pass", false, 2, { { "frequency", "Hz", 10.0f, 22000.0f, 1000.0f }, { "q", "", 0.1f, 20.0f, 0.7071f } } },
	{ "high_pass", false, 2, { { "frequency", "Hz", 10.0f, 22000.0f, 200.0f }, { "q", "", 0.1f, 20.0f, 0.7071f } } },
	{ "band_pass", false, 2, { { "frequency", "Hz", 10.0f, 22000.0f, 1000.0f }, { "q", "", 0.1f, 20.0f, 1.0f } } },
	{ "peak", false, 3, { { "frequency", "Hz", 10.0f, 22000.0f, 1000.0f }, { "q", "", 0.1f, 20.0f, 1.0f }, { "gain", "dB", -24.0f, 24.0f, 0.0f } } },
	{ "low_shelf", false, 3, { { "frequency", "Hz", 10.0f, 22000.0f, 200.0f }, { "q", "", 0.1f, 20.0f, 0.7071f }, { "gain", "dB", -24.0f, 24.0f, 0.0f } } },
	{ "high_shelf", false, 3, { { "frequency", "Hz", 10.0f, 22000.0f, 4000.0f }, { "q", "", 0.1f, 20.0f, 0.7071f }, { "gain", "dB", -24.0f, 24.0f, 0.0f } } },
	{ "compressor", true, 6, { { "threshold", "dB", -60.0f, 0.0f, -18.0f }, { "ratio", "", 1.0f, 30.0f, 4.0f }, { "attack", "ms", 0.1f, 500.0f, 10.0f }, { "release", "ms", 5.0f, 5000.0f, 150.0f }, { "knee", "dB", 0.0f, 24.0f, 6.0f }, { "makeup", "dB", 0.0f, 24.0f, 0.0f } } },
	{ "reverb", false, 4, { { "size", "", 0.0f, 1.0f, 0.5f }, { "damping", "", 0.0f, 1.0f, 0.5f }, { "mix", "", 0.0f, 1.0f, 1.0f }, { "predelay", "ms", 0.0f, 250.0f, 0.0f } } },
	{ "delay", false, 3, { { "time", "ms", 1.0f, 2000.0f, 250.0f }, { "feedback", "", 0.0f, 0.95f, 0.35f }, { "mix", "", 0.0f, 1.0f, 0.3f } } },
	{ "chorus", false, 5, { { "rate", "Hz", 0.05f, 10.0f, 0.8f }, { "depth", "ms", 0.0f, 20.0f, 3.0f }, { "delay", "ms", 1.0f, 50.0f, 12.0f }, { "feedback", "", 0.0f, 0.9f, 0.0f }, { "mix", "", 0.0f, 1.0f, 0.5f } } },
	{ "distortion", false, 4, { { "drive", "dB", 0.0f, 48.0f, 12.0f }, { "tone", "Hz", 200.0f, 20000.0f, 8000.0f }, { "level", "dB", -24.0f, 24.0f, -6.0f }, { "mix", "", 0.0f, 1.0f, 1.0f } } },
	{ "pitch", false, 1, { { "semitones", "", -24.0f, 24.0f, 0.0f } } },
	{ "room", false, 5, { { "low", "s", 0.05f, 20.0f, 1.0f }, { "middle", "s", 0.05f, 20.0f, 0.8f }, { "high", "s", 0.05f, 20.0f, 0.5f }, { "span", "m", 1.0f, 20.0f, 8.0f }, { "level", "dB", -60.0f, 12.0f, -6.0f } } },
	{ "convolution", false, 3, { { "mix", "", 0.0f, 1.0f, 1.0f }, { "level", "dB", -60.0f, 24.0f, 0.0f }, { "predelay", "ms", 0.0f, 250.0f, 0.0f } }, true },
	{ "block", false, 0, { }, false, true }

};

const sound::effect_about& sound::catalog_about ( effect_kind kind ) {

	return catalog_effects [ static_cast < int32_t > ( kind ) ];

}

sound::effect_kind sound::catalog_named ( const char* name ) {

	for ( int32_t k = 1; k < CATALOG_KINDS; k++ )
		if ( stock::equal ( catalog_effects [ k ].name, name ) )
			return static_cast < effect_kind > ( k );

	return effect_kind::NONE;

}

int32_t sound::catalog_parameter ( effect_kind kind, const char* name ) {

	const effect_about& about = catalog_about ( kind );

	for ( int32_t p = 0; p < about.count; p++ )
		if ( stock::equal ( about.parameters [ p ].name, name ) )
			return p;

	return -1;

}

void sound::catalog_usual ( effect_kind kind, float* values ) {

	for ( int32_t p = 0; p < CATALOG_VALUES_MOST; p++ )
		values [ p ] = catalog_about ( kind ).parameters [ p ].usual;

}

float sound::catalog_fit ( effect_kind kind, int32_t parameter, float value ) {

	if ( catalog_about ( kind ).coded )
		return value;

	const effect_parameter& one = catalog_about ( kind ).parameters [ parameter ];

	return value < one.least ? one.least : ( value > one.most ? one.most : value );

}