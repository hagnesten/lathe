#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/exr/reading/reading.h"

#define DWA_NUMBERS 11
#define DWA_HEAD 88
#define DWA_NEWEST 2
#define DWA_BLOCK 64
#define DWA_RUN 0xFF00
#define DWA_CURVE 65536
#define DWA_CURVE_POWER 2.2f

namespace image {

	enum class dwa_scheme : int32_t {

		PACKED,
		WAVES,
		RUNS

	};

	enum class dwa_number : int32_t {

		VERSION,
		PACKED_WHOLE,
		PACKED_SIZE,
		WAVES_SIZE,
		MEANS_SIZE,
		RUNS_SIZE,
		RUNS_WHOLE,
		RUNS_RAW,
		WAVES_COUNT,
		MEANS_COUNT,
		WAVES_PACKING

	};

	struct dwa_rule {

		stock::text ending;
		int32_t place = -1;
		dwa_scheme scheme = dwa_scheme::PACKED;
		exr_sample kind = exr_sample::HALF;
		bool any_case = false;

	};

	struct dwa_channel {

		stock::text layer;
		dwa_scheme scheme = dwa_scheme::PACKED;
		int32_t place = -1;
		int32_t wide = 0;
		int32_t high = 0;
		int32_t target = 0;
		int32_t source = 0;
		bool done = false;

	};

	struct dwa_reader {

		stock::list < dwa_rule > rules;
		stock::list < dwa_channel > channels;
		stock::list < uint8_t > packed;
		stock::list < uint8_t > runs;
		stock::list < uint8_t > means;
		stock::list < uint16_t > waves;
		int64_t numbers [ DWA_NUMBERS ] = { };
		int32_t wave_at = 0;
		int32_t mean_at = 0;

	};

	bool dwa_unpack ( const exr_part& part, const exr_box& box, const uint8_t* from, int32_t size, stock::list < uint16_t >& curve, stock::list < uint8_t >& planes );

	bool dwa_rules_read ( dwa_reader& in, const uint8_t* from, int32_t size );

	void dwa_rules_old ( dwa_reader& in );

	void dwa_channels_sort ( dwa_reader& in, const exr_part& part, const exr_box& box );

	bool dwa_parts_read ( dwa_reader& in, const exr_part& part, const uint8_t* from );

	bool dwa_trio ( const dwa_reader& in, const exr_part& part, int32_t* which );

	bool dwa_waves ( dwa_reader& in, const exr_part& part, const int32_t* which, int32_t count, const uint16_t* curve, uint8_t* planes );

	bool dwa_block ( dwa_reader& in, uint16_t mean, float* out );

	void dwa_turn ( float* values, int32_t step );

	void dwa_curve ( stock::list < uint16_t >& curve );

}