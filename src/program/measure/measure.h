#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/writer/writer.h"

#define MEASURE_SUM_COUNT 33554432
#define MEASURE_ROUNDS 5
#define MEASURE_MEMORY_THREADS 16
#define MEASURE_MEMORY_RING 256
#define MEASURE_MEMORY_STEPS 2000000
#define MEASURE_SPRITES_WIDTH 1920
#define MEASURE_SPRITES_HEIGHT 1080
#define MEASURE_SPRITES_FRAMES 30

namespace program {

	struct measure_memory_hand {

		int64_t steps = 0;
		uint64_t random = 0;

	};

	int32_t measure ( const char* what );

	void measure_memory ( stock::writer& out );

	void measure_memory_run ( void* given );

	void measure_jobs ( stock::writer& out );

	void measure_sprites ( stock::writer& out );

	void measure_sum ( stock::writer& out, const uint32_t* numbers, bool mixed );

	uint32_t measure_mix ( uint32_t value );

}