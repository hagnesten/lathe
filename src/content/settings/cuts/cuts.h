#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "content/sidecars/sidecars.h"

#define CUTS_FIELDS 7
#define CUTS_SECONDS_MOST 1000000.0
#define CUTS_GAIN_LEAST -60.0
#define CUTS_GAIN_MOST 24.0

namespace content {

	struct sound_cut {

		double start = 0.0;
		double end = 0.0;
		double fade_in = 0.0;
		double fade_out = 0.0;
		double gain = 0.0;
		double loop_start = 0.0;
		double loop_end = 0.0;

		bool operator == ( const sound_cut& other ) const = default;

	};

	extern const char* const cuts_names [ CUTS_FIELDS ];

	double& cuts_field ( sound_cut& in, int32_t field );

	bool cuts_fits ( int32_t field, double value );

	void cuts_read ( const sidecar& from, sound_cut& out );

	void cuts_put ( sidecar& into, const sound_cut& from );

	stock::text cuts_words ( const sound_cut& from );

	void cuts_load ( const stock::text& source, sound_cut& out );

}