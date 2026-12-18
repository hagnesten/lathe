#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/writer/writer.h"

#define MEASURE_SUM_COUNT 33554432
#define MEASURE_ROUNDS 5

namespace program {

	int32_t measure ( const char* what );

	void measure_jobs ( stock::writer& out );

	void measure_sum ( stock::writer& out, const uint32_t* numbers, bool mixed );

	uint32_t measure_mix ( uint32_t value );

}