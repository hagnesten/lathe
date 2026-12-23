#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "shade/spirv/words/words.h"
#include "shade/checker/checker.h"

#define EMIT_PLAIN 0
#define EMIT_STD140 1
#define EMIT_STD430 2

namespace shade {

	struct emit_type {

		const type* of = nullptr;
		int32_t layout = EMIT_PLAIN;
		uint32_t id = 0;

	};

	struct emit_pointer {

		uint32_t storage = 0;
		uint32_t pointee = 0;
		uint32_t id = 0;

	};

	struct emit_shape {

		uint32_t words [ CHECKER_PARAMETERS_MOST + 1 ] = { };
		int32_t count = 0;
		uint32_t id = 0;

	};

	struct emit_constant {

		uint32_t type_id = 0;
		uint32_t bits = 0;
		uint32_t id = 0;

	};

	struct emit_place {

		variable* of = nullptr;
		uint32_t pointer = 0;
		uint32_t storage = 0;
		uint32_t type_id = 0;
		const type* holds = nullptr;
		bool handle = false;

	};

	struct emit_function {

		function* of = nullptr;
		uint32_t id = 0;
		bool written = false;

	};

	struct emit_loop {

		uint32_t merge = 0;
		uint32_t next = 0;

	};

	struct emit_output {

		uint32_t pointer = 0;
		uint32_t type_id = 0;
		const type* of = nullptr;
		built_in built = built_in::NONE;
		bool in_block = false;

	};

	struct emitter {

		checker* state = nullptr;
		problems* report = nullptr;
		reflection* reflect = nullptr;
		uint32_t next = 1;
		spirv_words head;
		spirv_words notes;
		spirv_words globals;
		spirv_words code;
		spirv_words locals;
		uint32_t glsl = 0;
		bool query = false;
		bool extended = false;
		bool demotes = false;
		bool tables = false;
		uint32_t ray_query = 0;
		stock::list < emit_type > types;
		stock::list < emit_pointer > pointers;
		stock::list < emit_shape > shapes;
		stock::list < emit_constant > constants;
		stock::list < emit_place > places;
		stock::list < emit_function > functions;
		stock::list < emit_loop > loops;
		stock::list < uint32_t > interface;
		stock::list < uint32_t > sampled_images;
		stock::list < uint32_t > sampled_of;
		function* current = nullptr;
		uint32_t block = 0;
		bool open = false;
		bool depth_written = false;

	};

	uint32_t emit_id ( emitter& out );

	uint32_t emit_type_of ( emitter& out, const type* of, int32_t layout );

	uint32_t emit_pointer_of ( emitter& out, uint32_t storage, uint32_t pointee );

	uint32_t emit_shape_of ( emitter& out, uint32_t returns, const uint32_t* kinds, int32_t count );

	uint32_t emit_constant_of ( emitter& out, const type* of, uint32_t bits );

	uint32_t emit_whole ( emitter& out, int32_t value );

	uint32_t emit_natural ( emitter& out, uint32_t value );

	uint32_t emit_real ( emitter& out, float value );

	uint32_t emit_spread ( emitter& out, const type* of, uint32_t scalar_id );

	uint32_t emit_sampled_image_type ( emitter& out, uint32_t image_type );

	void emit_member_layout ( emitter& out, uint32_t struct_id, const type* record, int32_t layout );

	emit_place* emit_place_of ( emitter& out, variable* of );

	emit_place* emit_global ( emitter& out, variable* of );

	uint32_t emit_function_id ( emitter& out, function* of );

	void emit_function_body ( emitter& out, function* of, uint32_t id );

	void emit_entry ( emitter& out, function* entry );

	uint32_t emit_entry_input ( emitter& out, const type* of, built_in built, int32_t location, stage of_stage, bool flat );

	void emit_entry_output ( emitter& out, uint32_t value, const type* of, built_in built, int32_t location, stage of_stage );

	bool emit_spirv ( checker& state, function* entry, reflection& reflect, stock::list < uint32_t >& words, problems& report );

}