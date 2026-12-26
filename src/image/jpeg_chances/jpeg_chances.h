#pragma once

#include "stock/essentials/integers/integers.h"

#define JPEG_CHANCE_STEPS 113
#define JPEG_CHANCE_TABLES 4
#define JPEG_CHANCE_DC 64
#define JPEG_CHANCE_AC 256

namespace image {

	struct jpeg_chance_step {

		uint16_t size;
		uint8_t rare;
		uint8_t usual;
		bool turn;

	};

	struct jpeg_chance {

		uint8_t step = 0;
		bool likely = false;

	};

	struct jpeg_chances {

		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		uint32_t code = 0;
		uint32_t span = 0;
		int32_t ready = 0;
		bool marked = false;
		bool short_of = false;
		uint8_t dc_low [ JPEG_CHANCE_TABLES ] = { };
		uint8_t dc_high [ JPEG_CHANCE_TABLES ] = { 1, 1, 1, 1 };
		uint8_t ac_near [ JPEG_CHANCE_TABLES ] = { 5, 5, 5, 5 };
		jpeg_chance dc [ JPEG_CHANCE_TABLES ] [ JPEG_CHANCE_DC ];
		jpeg_chance ac [ JPEG_CHANCE_TABLES ] [ JPEG_CHANCE_AC ];
		jpeg_chance even;

	};

	bool jpeg_chances_tables ( jpeg_chances& to, const uint8_t* at, int32_t length );

	void jpeg_chances_start ( jpeg_chances& to, const uint8_t* data, int64_t size, int64_t at );

	void jpeg_chances_byte ( jpeg_chances& of );

	bool jpeg_chances_next ( jpeg_chances& of, jpeg_chance& by );

	bool jpeg_chances_sign ( jpeg_chances& of );

	int32_t jpeg_chances_rest ( jpeg_chances& of, jpeg_chance* by, int32_t top );

	bool jpeg_chances_dc ( jpeg_chances& of, int32_t table, int32_t& habit, int32_t& step );

	bool jpeg_chances_ac ( jpeg_chances& of, int32_t table, int32_t first, int32_t last, int32_t low, const uint8_t* order, int16_t* out );

	bool jpeg_chances_refine ( jpeg_chances& of, int32_t table, int32_t first, int32_t last, int32_t low, const uint8_t* order, int16_t* out );

}