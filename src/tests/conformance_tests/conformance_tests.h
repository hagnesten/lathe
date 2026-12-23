#pragma once

#include "tests/suite/suite.h"
#include "tests/compile_back_tests/compile_back_tests.h"
#include "code/reflect/problems/problems.h"

namespace tests {

	struct conform_race {

		int32_t ( *run ) ( int32_t ) = nullptr;
		int32_t argument = 0;
		int32_t result = 0;

	};

	struct conform_library {

		void* library = nullptr;
		stock::text root;

	};

	void conform_race_entry ( void* given );

	bool conform_dll ( const char* letters, conform_library& out, check& report );

	void conform_dll_release ( conform_library& one );

	bool conform_program ( const char* letters, int32_t& exit_code, check& report );

	void* conform_dll_find ( const conform_library& one, const char* name );

	bool conform_refused ( const char* letters, const char* message, int32_t line, int32_t column, check& report );

	void stmt_goto_jumps_forward_and_back ( check& report );

	void stmt_label_must_be_defined ( check& report );

	void namespace_nameless_members_have_internal_linkage ( check& report );

	void lex_hex_floats_round_correctly ( check& report );

	void lex_wide_and_unicode_strings_hold_their_units ( check& report );

	void stmt_for_conditions_end_every_time ( check& report );

	void stmt_ranges_find_begin_and_end_beside_the_class ( check& report );

	void except_spec_follows_members_and_bases ( check& report );

	void stmt_conditions_declare_and_start ( check& report );

	void stmt_values_are_told_from_declarations ( check& report );

	void over_postfix_increment_takes_an_int ( check& report );

	void class_ctor_builds_objects ( check& report );

	bool conform_sequence ( const back_program& program, const char* function, int32_t argument, const int32_t* wanted, int32_t count, const char* what, check& report );

	void class_dtor_runs_in_reverse_order ( check& report );

	void class_copy_and_move_run_their_constructors ( check& report );

	void class_derived_holds_its_bases ( check& report );

	void class_virtual_bases_are_shared ( check& report );

	void expr_conditional_reads_only_its_branch ( check& report );

	void expr_conditional_joins_pointer_qualifiers ( check& report );

	void class_virtual_calls_reach_the_final_overrider ( check& report );

	void class_virtual_calls_reach_every_base ( check& report );

	void class_overriders_may_return_a_derived_class ( check& report );

	void class_defaulted_copies_do_not_move ( check& report );

	void class_a_declared_move_takes_the_copies_away ( check& report );

	void class_windows_tables_hold_what_cl_puts_there ( check& report );

	void expr_new_and_delete_build_and_free_objects ( check& report );

	void class_static_members_live_once ( check& report );

	void class_conv_functions_convert_objects ( check& report );

	void stmt_static_locals_start_once ( check& report );

	void temp_variadic_packs_expand_and_fold ( check& report );

	void temp_alias_variable_and_derived_templates ( check& report );

	void expr_lambda_captures_this ( check& report );

	void expr_lambda_generic_calls_deduce ( check& report );

	void expr_const_constexpr_calls_run_at_compile_time ( check& report );

	void dcl_init_designated_members ( check& report );

	void cpp_embed_and_using_enum ( check& report );

	void class_compare_defaulted_and_rewritten ( check& report );

	void temp_concepts_constrain_templates ( check& report );

	void temp_template_template_parameters ( check& report );

	void basic_thread_local_has_one_copy_per_thread ( check& report );

	void basic_link_names_match_msvc ( check& report );

	void names_of_auto_values_carry_their_type ( check& report );

	void conform_names ( const char* letters, const char* const* names, int32_t count, const char* what, check& report );

	bool conform_names_in ( const char* letters, const char* const* names, int32_t count, const char* what, code::translation& unit, check& report );

	void names_of_arrays_match_msvc ( check& report );

	void names_of_const_parameters_match_msvc ( check& report );

	void comparisons_follow_the_standard ( check& report );

	void subscripts_take_any_number_of_values ( check& report );

	void object_parameters_are_named_and_deduced ( check& report );

	void dcl_const_parameters_cannot_change ( check& report );

	void expr_typeid_and_dynamic_cast_read_msvc_tables ( check& report );

	void conformance_tests ( suite& into );

}