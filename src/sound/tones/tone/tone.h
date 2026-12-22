#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "stock/formats/scanning/scanning.h"
#include "sound/blocks/block/block.h"

#define TONE_EXTENSION ".tone"
#define TONE_VERSION 1
#define TONE_KINDS 15
#define TONE_NODES_MOST 64
#define TONE_INPUTS_MOST 6
#define TONE_WAVES_MOST 8
#define TONE_PARTS_MOST 64
#define TONE_SECONDS_MOST 600.0f
#define TONE_HERTZ_MOST 20000.0f
#define TONE_LEVEL_MOST 8.0f
#define TONE_NUMBER_MOST 1000000.0f
#define TONE_PLACE_MOST 100000.0f

namespace sound {

	enum class tone_kind : int32_t {

		SINE,
		TRIANGLE,
		SAW,
		SQUARE,
		WAVE,
		NOISE,
		GRAINS,
		STEPS,
		LINE,
		ENVELOPE,
		LOWPASS,
		HIGHPASS,
		BANDPASS,
		MIX,
		BEND

	};

	struct tone_input_about {

		const char* name = nullptr;
		float least = 0.0f;
		float most = 1.0f;
		float usual = 0.0f;

	};

	struct tone_about {

		const char* name = nullptr;
		const char* shown = nullptr;
		const char* tip = nullptr;
		int32_t count = 0;
		tone_input_about inputs [ TONE_INPUTS_MOST ] = { };

	};

	struct tone_input {

		stock::text source;
		float times = 1.0f;
		float plus = 0.0f;

	};

	struct tone_node {

		stock::text name;
		tone_kind kind = tone_kind::SINE;
		stock::text from;
		tone_input inputs [ TONE_INPUTS_MOST ];
		float x = 0.0f;
		float y = 0.0f;

	};

	struct tone_knob {

		stock::text name;
		float least = 0.0f;
		float most = 1.0f;
		float usual = 0.0f;

	};

	struct tone_wave {

		stock::text name;
		stock::list < float > parts;

	};

	struct tone {

		float seconds = 0.0f;
		stock::list < tone_knob > knobs;
		stock::list < tone_wave > waves;
		stock::list < tone_node > nodes;
		stock::text out [ 2 ];

	};

	extern const tone_about tone_abouts [ TONE_KINDS ];

	bool tone_known ( const stock::text& path );

	tone_node tone_fresh ( tone_kind kind, const stock::text& name );

	int32_t tone_find ( const tone& in, const char* name );

	int32_t tone_find_knob ( const tone& in, const char* name );

	int32_t tone_find_wave ( const tone& in, const char* name );

	bool tone_taken ( const tone& in, const char* name );

	bool tone_read ( const char* letters, int32_t size, tone& out, stock::text& why );

	bool tone_read_line ( stock::lines_scan& reader, tone& out );

	bool tone_read_name ( stock::lines_scan& reader, const tone& in, stock::text& out );

	bool tone_read_knob ( stock::lines_scan& reader, tone& out );

	bool tone_read_wave ( stock::lines_scan& reader, tone& out );

	bool tone_read_node ( stock::lines_scan& reader, tone& out );

	bool tone_read_input ( stock::lines_scan& reader, const tone& in, const tone_input_about& about, tone_input& out );

	bool tone_read_out ( stock::lines_scan& reader, tone& out );

	stock::text tone_write ( const tone& from );

}