#pragma once

#include "tests/suite/suite.h"
#include "tests/compile_back_tests/compile_back_tests.h"

namespace tests {

	struct calling_floats {

		float x;
		float y;
		float z;

	};

	struct calling_mixed {

		double real;
		int32_t whole;

	};

	struct calling_turned {

		int32_t whole;
		double real;

	};

	struct calling_big {

		int64_t a;
		int64_t b;
		int64_t c;

	};

	struct calling_tall {

		int64_t a;
		int16_t b;
		int8_t c;

	};

	struct calling_bytes {

		int8_t all [ 5 ];

	};

	struct calling_counted {

		int32_t* alive;
		int32_t value;

		calling_counted ( int32_t* counter, int32_t given );
		calling_counted ( const calling_counted& other );
		~calling_counted ( );

	};

	using calling_crowd = int64_t ( * ) ( int32_t, calling_mixed, calling_big, calling_floats, calling_tall, calling_bytes, calling_turned, int16_t, int8_t, calling_big, double, calling_mixed, int32_t );

	calling_floats calling_step ( calling_floats given );

	calling_mixed calling_step ( calling_mixed given );

	calling_turned calling_step ( calling_turned given );

	calling_big calling_step ( calling_big given );

	calling_tall calling_step ( calling_tall given );

	calling_bytes calling_step ( calling_bytes given );

	__int128 calling_step ( __int128 given );

	int64_t calling_crowded ( int32_t a, calling_mixed b, calling_big c, calling_floats d, calling_tall e, calling_bytes f, calling_turned g, int16_t h, int8_t i, calling_big j, double k, calling_mixed l, int32_t m );

	double calling_rest ( int32_t count, const char* kinds, ... );

	int32_t calling_count ( calling_counted one, int32_t times );

	void* calling_find ( const back_program& program, const char* name );

	void classes_travel_between_both_compilers ( check& report );

	void crowded_calls_agree_between_both_compilers ( check& report );

	void variable_arguments_travel_between_both_compilers ( check& report );

	void returned_classes_leave_their_neighbors_alone ( check& report );

	void counted_classes_are_destroyed_once ( check& report );

	void type_sizes_follow_the_system ( check& report );

	void calling_tests ( suite& into );

}