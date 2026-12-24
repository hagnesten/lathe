#pragma once

#include "tests/suite/suite.h"
#include "code/compile/link/coff/coff.h"
#include "code/compile/link/linker/linker.h"
#include "code/build/tools/tools.h"

namespace tests {

	bool link_compile ( const char* letters, const char* name, code::coff_object& out, check& report, os::system_kind system = os::system_kind::WINDOWS );

	bool link_write ( const stock::text& path, const stock::list < uint8_t >& bytes );

	bool link_windows ( check& report );

	stock::text link_problems_text ( const code::problems& report );

	void coff_objects_survive_a_round_trip ( check& report );

	void coff_big_objects_survive_a_round_trip ( check& report );

	void archives_read_members_and_import_entries ( check& report );

	void link_makes_a_dll_the_system_loads ( check& report );

	void link_makes_a_program_that_runs ( check& report );

	void link_keeps_same_named_types_apart ( check& report );

	void link_runs ( check& report, const stock::list < code::coff_object >& objects, const char* name, int32_t expected, const char* what );

	void link_ends_main_with_zero ( check& report );

	void link_lets_files_share_one_copy ( check& report );

	void link_imports_from_system_libraries ( check& report );

	bool link_compile_with_clang ( const code::toolset& tools, const stock::text& root, const char* letters, stock::text& object_path, check& report, os::system_kind system = os::system_kind::WINDOWS );

	bool link_compile_with_cl ( const stock::text& compiler, const stock::text& root, const char* letters, stock::text& object_path, check& report );

	void link_reads_clang_objects_and_lld_reads_ours ( check& report );

	void link_across_compilers ( check& report, const char* shared, const char* const* halves, int32_t expected, const char* what );

	void link_builds_virtual_bases_across_compilers ( check& report );

	void link_deletes_through_a_second_base_across_compilers ( check& report );

	void link_joins_clang_cpp_by_msvc_names ( check& report );

	void link_reads_clang_rtti ( check& report );

	void link_shares_member_pointers_with_clang ( check& report );

	void link_reports_missing_and_doubled_symbols ( check& report );

	void link_survives_damaged_objects ( check& report );

	void link_keeps_lambdas_of_two_files_apart ( check& report );

	void link_keeps_constants_of_two_files_apart ( check& report );

	void link_shares_local_statics_across_compilers ( check& report );

	void link_names_local_statics_as_windows_does ( check& report );

	void link_names_lambdas_after_their_owner ( check& report );

	void compile_link_tests ( suite& into );

}