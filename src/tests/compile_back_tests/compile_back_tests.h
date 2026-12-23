#pragma once

#include "tests/suite/suite.h"
#include "code/compile/front/unit/unit.h"
#include "code/compile/back/encode/encode.h"
#include "code/compile/link/memory/memory.h"

namespace tests {

	struct back_access_case {

		const char* letters = nullptr;
		int32_t loads = 0;
		int32_t stores = 0;

	};

	struct back_case {

		code::machine_instruction one;
		const char* bytes = "";

	};

	struct back_pair {

		int32_t x = 0;
		int32_t y = 0;

	};

	struct back_big {

		double a = 1.0;
		double b = 2.0;
		double c = 3.0;

	};

	struct back_program {

		code::translation* unit = nullptr;
		code::generated_unit made;
		code::memory_image image;
		bool fine = false;

	};

	stock::text back_hex ( const uint8_t* bytes, int32_t count );

	code::machine_instruction back_make ( code::machine_op op, uint8_t size, const code::machine_operand& a, const code::machine_operand& b );

	code::machine_operand back_index ( int32_t base, int32_t index, uint8_t scale, int64_t displacement, uint8_t size );

	code::machine_operand back_symbol_immediate ( int32_t symbol );

	bool back_build ( const char* letters, back_program& out, check& report, bool optimize = true );

	void back_release ( back_program& program );

	void* back_function ( const back_program& program, const char* name );

	void encode_matches_the_intel_encodings ( check& report );

	void encode_refuses_impossible_operands ( check& report );

	void generated_integer_code_runs ( check& report );

	void generated_float_code_matches_the_host_bits ( check& report );

	void generated_code_passes_and_returns_by_the_windows_rules ( check& report );

	void generated_code_handles_control_flow_and_lambdas ( check& report );

	void generated_code_keeps_values_across_calls_and_spills ( check& report );

	void generated_code_keeps_floats_and_saved_registers_across_calls ( check& report );

	void generated_code_guards_stack_arrays ( check& report );

	void large_frames_touch_every_page ( check& report );

	void too_large_objects_and_frames_are_refused ( check& report );

	uint32_t back_word ( const stock::list < uint8_t >& bytes, int32_t at );

	void assemble_maps_calls_to_landing_pads ( check& report );

	void only_reached_functions_are_generated ( check& report );

	void volatile_objects_are_read_every_time ( check& report );

	void generated_code_fails_fast ( check& report );

	void compile_back_tests ( suite& into );

}