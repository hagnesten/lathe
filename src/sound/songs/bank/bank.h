#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define BANK_EXTENSION ".sf2"
#define BANK_VALUES 60
#define BANK_TABLES 9
#define BANK_REGIONS_MOST 200000
#define BANK_DRUMS 128

namespace sound {

	enum class bank_value : int32_t {

		START = 0,
		END = 1,
		LOOP_START = 2,
		LOOP_END = 3,
		START_FAR = 4,
		SHAKE_PITCH = 5,
		WAVER_PITCH = 6,
		SWEEP_PITCH = 7,
		CUT = 8,
		SHARP = 9,
		SHAKE_CUT = 10,
		SWEEP_CUT = 11,
		END_FAR = 12,
		SHAKE_LEVEL = 13,
		PAN = 17,
		SHAKE_DELAY = 21,
		SHAKE_RATE = 22,
		WAVER_DELAY = 23,
		WAVER_RATE = 24,
		SWEEP_DELAY = 25,
		SWEEP_ATTACK = 26,
		SWEEP_HOLD = 27,
		SWEEP_DECAY = 28,
		SWEEP_SUSTAIN = 29,
		SWEEP_RELEASE = 30,
		SWEEP_HOLD_KEY = 31,
		SWEEP_DECAY_KEY = 32,
		LEVEL_DELAY = 33,
		LEVEL_ATTACK = 34,
		LEVEL_HOLD = 35,
		LEVEL_DECAY = 36,
		LEVEL_SUSTAIN = 37,
		LEVEL_RELEASE = 38,
		LEVEL_HOLD_KEY = 39,
		LEVEL_DECAY_KEY = 40,
		INSTRUMENT = 41,
		KEYS = 43,
		FORCES = 44,
		LOOP_START_FAR = 45,
		KEY = 46,
		FORCE = 47,
		SOFTER = 48,
		LOOP_END_FAR = 50,
		COARSE = 51,
		FINE = 52,
		SAMPLE = 53,
		MODES = 54,
		SCALE = 56,
		CHOKES = 57,
		ROOT = 58

	};

	struct bank_rule {

		int32_t usual = 0;
		bool adds = false;

	};

	struct bank_region {

		uint8_t keys [ 2 ] = { 0, 127 };
		uint8_t forces [ 2 ] = { 0, 127 };
		int32_t start = 0;
		int32_t end = 0;
		int32_t loop_start = 0;
		int32_t loop_end = 0;
		int32_t rate = 0;
		int32_t root = 60;
		int32_t tuned = 0;
		int32_t values [ BANK_VALUES ] = { };

	};

	struct bank_preset {

		stock::text name;
		int32_t bank = 0;
		int32_t program = 0;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct bank_table {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int32_t stride = 1;
		int32_t rows = 0;

	};

	struct bank_zone {

		int32_t values [ BANK_VALUES ] = { };
		bool given [ BANK_VALUES ] = { };

	};

	struct instrument_bank {

		stock::list < uint8_t > bytes;
		const uint8_t* samples = nullptr;
		int64_t sample_count = 0;
		stock::list < bank_preset > presets;
		stock::list < bank_region > regions;

	};

	bank_rule bank_rule_of ( int32_t value );

	bool bank_read ( stock::list < uint8_t >& bytes, instrument_bank& out, stock::text& why );

	bool bank_tables ( instrument_bank& bank, bank_table* tables, stock::text& why );

	bool bank_preset_read ( instrument_bank& bank, const bank_table* tables, int32_t row );

	bool bank_zone_read ( const bank_table& bags, const bank_table& values, int32_t bag, bank_zone& zone );

	bool bank_join ( instrument_bank& bank, const bank_table* tables, const bank_zone& above, const bank_zone& below );

	const bank_preset* bank_find ( const instrument_bank& bank, int32_t number, int32_t program );

}