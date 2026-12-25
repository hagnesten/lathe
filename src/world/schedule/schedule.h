#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/commands/commands.h"
#include "jobs/pool/pool.h"
#include "jobs/graph/graph.h"

#define SCHEDULE_PHASES 8
#define SCHEDULE_ALL 0x40000000u
#define SCHEDULE_BUFFERS 0x40000001u
#define SCHEDULE_OUTSIDE 0x40000002u
#define SCHEDULE_WAIT_MOST 1.0e15
#define SCHEDULE_WAIT_SLACK 1.0e-6

namespace world {

	enum class phase : uint8_t {

		INPUT,
		BEFORE_TICK,
		TICK,
		AFTER_TICK,
		FRAME,
		DRAW,
		BEFORE_SWAP,
		AFTER_SWAP

	};

	struct system_context;

	typedef void ( *system_run ) ( system_context& context );

	struct system_record {

		stock::text name;
		phase when = phase::TICK;
		system_run run = nullptr;
		void* given = nullptr;
		stock::list < int32_t > reads;
		stock::list < int32_t > writes;
		stock::list < stock::text > before;
		stock::list < stock::text > after;
		int32_t module = 0;
		int32_t declared = 0;
		int32_t every = 1;
		int32_t offset = 0;
		stock::text scene_file;
		uint64_t scene = 0;
		bool off = false;
		bool ahead = false;
		bool ordered = false;
		bool always = false;
		bool keeps = false;

	};

	struct system_context {

		world* in = nullptr;
		command_list* commands = nullptr;
		const system_record* record = nullptr;
		jobs::pool* workers = nullptr;
		uint32_t position = 0;
		jobs::pool* on = nullptr;
		const char* marked = nullptr;
		uint32_t marked_in = 0;

	};

	struct schedule {

		stock::list < system_record > systems;
		stock::list < int32_t > order [ SCHEDULE_PHASES ];
		stock::list < command_list > lists;
		stock::list < system_context > contexts;
		jobs::pool* workers = nullptr;
		bool built = false;
		bool held = false;
		stock::text problem;

	};

	const char* phase_name ( phase which );

	bool phase_ticks ( phase which );

	bool phase_swaps ( phase which );

	int32_t schedule_add ( schedule& into, const system_record& record );

	int32_t schedule_find ( const schedule& of, const char* name );

	bool schedule_build ( schedule& of );

	bool schedule_order_phase ( schedule& of, int32_t phase_index );

	bool schedule_run_phase ( schedule& of, world& in, phase which, jobs::pool* on );

	bool schedule_run_order ( schedule& of, world& in, const stock::list < int32_t >& order, jobs::pool* on, phase which );

	bool schedule_alone ( const system_record& one );

	void schedule_resources ( world& in, const system_record& one );

	bool schedule_keeps ( const world& in, const system_record& one );

	void schedule_touches ( const world& in, const system_record& one, stock::list < uint32_t >& reads, stock::list < uint32_t >& writes );

	int64_t schedule_tick_number ( const world& in );

	int64_t schedule_ticks_in ( const world& in, double seconds );

	bool schedule_paused ( const world& in );

	bool schedule_runs_now ( const system_record& one, int64_t tick, bool held );

	bool schedule_runs_here ( const world& in, const system_record& one, int64_t tick, bool held );

	bool schedule_tick ( schedule& of, world& in, jobs::pool* on );

	void schedule_system_job ( void* given );

}