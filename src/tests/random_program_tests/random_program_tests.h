#pragma once

#include "tests/suite/suite.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

#define RANDOM_PROGRAM_CLASSES 4
#define RANDOM_PROGRAM_NUMBERS 4
#define RANDOM_PROGRAM_OBJECTS 5
#define RANDOM_PROGRAM_SHARED 8
#define RANDOM_PROGRAM_CASES 300

namespace tests {

	struct random_field {

		int32_t kind = 0;
		int32_t held = -1;
		int32_t count = 0;

	};

	struct random_program {

		stock::random_state from;
		stock::writer text;
		stock::list < random_field > classes [ RANDOM_PROGRAM_CLASSES ];
		int32_t objects [ RANDOM_PROGRAM_OBJECTS ] = { };
		int32_t functions = 0;
		int32_t loops = 0;

	};

	void random_class ( random_program& p, int32_t index );

	void random_fold ( random_program& p, int32_t index );

	int32_t random_place ( random_program& p, int32_t depth );

	int32_t random_object ( random_program& p, int32_t wanted );

	void random_value ( random_program& p, int32_t depth );

	void random_real ( random_program& p, int32_t depth );

	void random_assign ( random_program& p, int32_t depth );

	void random_step ( random_program& p, int32_t depth );

	void random_body ( random_program& p, int32_t steps );

	void random_write ( random_program& p, uint64_t seed );

	void random_programs_mean_the_same_optimized ( check& report );

	void random_program_tests ( suite& into );

}