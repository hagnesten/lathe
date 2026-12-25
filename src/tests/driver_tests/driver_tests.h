#pragma once

#include "tests/suite/suite.h"
#include "code/build/driver/driver.h"
#include "code/build/checking/checking.h"
#include "code/loader/host/host.h"

namespace tests {

	struct driver_record {

		int32_t shapes = 0;
		int32_t lines = 0;
		int32_t texts = 0;
		int32_t pushes = 0;
		int32_t pops = 0;
		int32_t sounds = 0;
		lathe::online_request asked;
		stock::text context;
		lathe::pad_shake shaken;
		lathe::vector3 lit;
		lathe::pad_trigger pulled;
		lathe::pad_force steered;
		stock::text right;
		stock::text marked;
		stock::text reported;
		float last_size = 0.0f;
		float pitch = 0.0f;
		stock::text words;
		stock::text played;

	};

	struct driver_tally {

		int32_t came = 0;
		int32_t went = 0;
		float last = 0.0f;
		int32_t lit = 0;
		int32_t out = 0;
		int32_t slow = 0;
		int32_t living = 0;

	};

	struct driver_fuses {

		int32_t burnt = 0;
		int32_t kinds = 0;
		int64_t last = 0;

	};

	void driver_record_shape ( void* given, const lathe::shape& one );

	void driver_record_line ( void* given, float x0, float y0, float x1, float y1, float width, const float* color );

	float driver_record_text ( void* given, const char* words, float size, float x, float y, lathe::align how, const float* color );

	void driver_record_push ( void* given, const float* affine );

	void driver_record_pop ( void* given );

	void driver_record_context ( void* given, const char* name, bool on );

	bool driver_record_control ( void* given, const char* action, int32_t player, lathe::control& out );

	void driver_record_shake ( void* given, const lathe::pad_shake& one );

	bool driver_record_down ( void* given, const char* name, bool mouse );

	bool driver_record_pad ( void* given, int32_t pad, lathe::pad_look& out );

	void driver_record_light ( void* given, const lathe::vector3& color, int32_t pad );

	void driver_record_trigger ( void* given, const lathe::pad_trigger& one );

	void driver_record_phone ( void* given, uint32_t which, lathe::phone_look& out );

	void driver_record_force ( void* given, const lathe::pad_force& one );

	void driver_record_online ( void* given, const lathe::online_request& one );

	void driver_record_mark ( void* given, const char* name, float before, float after );

	void driver_record_report ( void* given, const code::module_report& one );

	bool driver_record_seat ( void* given, const lathe::seat_request& one );

	void driver_record_sound ( void* given, const char* name, float volume, float pitch );

	void driver_draws_and_plays_through_the_sdk ( check& report );

	void driver_writes_compile_commands_and_a_project ( check& report );

	void driver_describes_a_code_workspace ( check& report );

	const char* driver_header ( );

	const char* driver_code ( bool doubled );

	bool driver_prepare ( const char* test, code::toolset& tools, stock::text& sdk, stock::text& root );

	bool driver_samples ( stock::text& out );

	bool driver_sample ( const char* test, const char* relative, stock::text& out );

	bool driver_ship_sample ( const char* test, const char* sample, check& report, stock::text& root, stock::text& game );

	void driver_reads_dependency_files ( check& report );

	void driver_reads_clang_and_lld_diagnostics ( check& report );

	void driver_builds_loads_and_runs_a_module ( check& report );

	void driver_tells_what_components_came_and_went ( check& report );

	void driver_sends_events_after_a_time ( check& report );

	void driver_step ( world::world& game, world::schedule& plan, int64_t number );

	void driver_builds_only_what_changed ( check& report );

	bool driver_holds_number ( const stock::text& path, int32_t number );

	void driver_optimizes_across_files ( check& report );

	void driver_leaves_out_unused_code ( check& report );

	void driver_reports_errors_with_places ( check& report );

	void driver_checks_code_not_saved ( check& report );

	void driver_analyzes_a_module ( check& report );

	void driver_record_guard ( void* given, const code::module_report& one );

	void driver_guards_code_that_plays ( check& report );

	void driver_tests ( suite& into );

}