#pragma once

#include "code/compile/back/registers/ranges/ranges.h"
#include "code/compile/middle/pairing/pairing.h"

#define PIECES_UNKNOWN -2

namespace code {

	struct register_piece {

		int32_t loop = -1;
		int32_t value = -1;
		bool stores = false;
		bool leaves = false;
		bool writes = false;

	};

	struct register_plan {

		int32_t value = -1;
		register_traits traits;
		bool by_use = false;
		bool remade = false;
		bool makers_differ = false;
		machine_instruction maker;
		int32_t around = PIECES_UNKNOWN;
		stock::list < register_piece > loops;
		int32_t block = -1;
		int32_t inner = -1;
		int32_t touches = 0;
		int32_t touches_left = 0;
		int32_t writes_left = 0;
		int32_t piece = -1;
		int32_t touched_at = PIECES_UNKNOWN;

	};

	struct register_split {

		stock::list < register_plan > plans;
		stock::list < int32_t > plan_of;
		stock::list < uint8_t > closed;
		stock::list < stock::list < int32_t > > exits;
		stock::list < machine_instruction > code;
		stock::list < machine_instruction > after;

	};

	void pieces_run ( register_state& s, bool by_use );

	void pieces_plan ( const register_state& s, register_split& p, bool by_use );

	void pieces_loops ( const register_state& s, register_split& p );

	void pieces_study ( const register_state& s, register_split& p );

	void pieces_study_write ( register_plan& plan, const machine_instruction& one );

	int32_t pieces_around ( const register_state& s, int32_t loop, int32_t block );

	bool pieces_can_remake ( const machine_instruction& one );

	bool pieces_same_maker ( const machine_instruction& a, const machine_instruction& b );

	void pieces_slots ( register_state& s, register_split& p );

	int32_t pieces_plans_of ( const register_split& p, const machine_instruction& one, int32_t* out );

	bool pieces_is_own ( const register_plan& plan, const machine_instruction& one );

	int32_t pieces_inner ( const register_state& s, const register_split& p, const register_plan& plan, int32_t block );

	void pieces_count ( const register_state& s, register_split& p, int32_t b );

	void pieces_block ( register_state& s, register_split& p, int32_t b );

	void pieces_touch ( register_state& s, register_split& p, register_plan& plan, machine_instruction& one, const machine_instruction* next, int32_t at );

	void pieces_touch_loop ( register_state& s, register_split& p, register_plan& plan, machine_instruction& one, bool writes, bool overwritten );

	void pieces_touch_use ( register_state& s, register_split& p, register_plan& plan, machine_instruction& one, const machine_instruction* next, int32_t at, bool reads, bool writes );

	int32_t pieces_new ( register_state& s, const register_plan& plan, register_part part, int32_t loop, bool kept );

	bool pieces_touches ( const machine_instruction& one, int32_t reg );

	bool pieces_writes ( const machine_instruction& one, int32_t reg );

	bool pieces_reads_memory ( machine_op op );

	bool pieces_is_sum ( machine_op op );

	bool pieces_fold ( const register_state& s, const register_plan& plan, machine_instruction& one, bool reads, bool writes );

	bool pieces_fold_maker ( const register_plan& plan, machine_instruction& one );

	uint8_t pieces_size ( const register_state& s, const register_plan& plan );

	machine_op pieces_move ( const register_state& s, const register_plan& plan );

	machine_instruction pieces_load ( const register_state& s, const register_plan& plan, int32_t to, int32_t place );

	machine_instruction pieces_store ( const register_state& s, const register_plan& plan, int32_t from, int32_t place );

	void pieces_enter ( register_state& s, const register_plan& plan );

	bool pieces_can_leave ( const register_state& s, const register_split& p, int32_t loop );

	void pieces_leave ( register_state& s, const register_split& p, const register_plan& plan );

}