#pragma once

#include "code/compile/middle/ir/ir.h"

#define INLINING_NEVER -1
#define INLINING_CALL_WEIGHT 5
#define INLINING_MOST_WEIGHT 60
#define INLINING_MOST_ROOM 512
#define INLINING_MOST_MOVES 1000
#define INLINING_MOST_VALUES 20000
#define INLINING_MOST_DEPTH 100

namespace code {

	struct inlining_copy {

		ir_function* into = nullptr;
		const ir_function* from = nullptr;
		ir_instruction call;
		stock::list < int32_t > value_of;
		stock::list < int32_t > first_of;
		stock::list < int32_t > last_of;
		stock::list < int32_t > made;
		stock::list < int32_t > blocks;
		stock::list < int32_t > thrown_from;

	};

	void inlining_prepare ( ir_module& module, int32_t index, int32_t depth );

	int32_t inlining_cost ( const ir_instruction& one );

	int32_t inlining_weigh ( const ir_function& from );

	void inlining_save ( ir_function& from );

	int32_t inlining_saving ( const ir_function& from, const ir_function& into, const ir_instruction& call );

	bool inlining_may_fit ( const ir_function& from );

	bool inlining_fits ( const ir_module& module, const ir_function& into, int32_t call );

	void inlining_splice ( ir_function& into, const ir_function& from, int32_t call );

	void inlining_values ( inlining_copy& c );

	void inlining_blocks ( inlining_copy& c );

	int32_t inlining_place ( inlining_copy& c, const ir_instruction& one, int32_t block );

	void inlining_connect ( inlining_copy& c, int32_t at );

	void inlining_leave ( inlining_copy& c, int32_t call, int32_t after );

	void inlining_land ( inlining_copy& c, int32_t before );

	void inlining_lay_out ( ir_function& into, int32_t before, const stock::list < int32_t >& blocks );

	void inlining_join ( ir_function& into );

	void inlining_come_from ( ir_function& into, int32_t block, int32_t before, int32_t after );

}