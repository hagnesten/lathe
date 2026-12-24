#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void language_runs ( const char* letters, const char* what, check& report );

	void templates_defined_after_their_declaration ( check& report );

	void atomics_and_built_in_functions_give_known_values ( check& report );

	void references_live_in_fields_and_globals ( check& report );

	void temporaries_are_built_and_destroyed_once ( check& report );

	void temporaries_end_with_their_full_expression ( check& report );

	void returned_locals_are_built_in_place ( check& report );

	void variadic_functions_read_their_arguments ( check& report );

	void globals_are_filled_by_constexpr_functions ( check& report );

	void lambdas_copy_what_they_capture ( check& report );

	void lambdas_become_function_pointers ( check& report );

	void function_names_stand_for_pointers ( check& report );

	void braced_arguments_choose_overloads ( check& report );

	void overloads_follow_the_ranking_rules ( check& report );

	void declarations_keep_their_scope ( check& report );

	void small_classes_return_as_msvc_returns_them ( check& report );

	void imported_functions_are_called_through_their_slot ( check& report );

	void crowded_loops_keep_their_values ( check& report );

	void consteval_calls_run_while_compiling ( check& report );

	void consteval_calls_need_values_known_while_compiling ( check& report );

	void static_casts_only_do_what_they_may ( check& report );

	void conversions_that_tie_are_refused ( check& report );

	void constant_evaluation_makes_and_deletes_objects ( check& report );

	void constant_arrays_come_from_variable_templates ( check& report );

	void constant_locals_are_values ( check& report );

	void local_declarations_reach_their_namespace ( check& report );

	void switches_take_ranges_and_initializers ( check& report );

	void assignments_evaluate_their_right_side_first ( check& report );

	void braces_keep_every_value ( check& report );

	void braces_refuse_lost_values ( check& report );

	void linkage_blocks_and_attributes_reach_only_their_names ( check& report );

	void final_and_override_are_checked ( check& report );

	void literal_operators_are_called ( check& report );

	void characters_have_the_type_of_their_spelling ( check& report );

	void operators_and_defaults_take_classes ( check& report );

	void enums_may_be_defined_later ( check& report );

	void spellings_of_other_compilers_mean_the_same ( check& report );

	void packs_are_read_by_index ( check& report );

	void auto_copies_a_value ( check& report );

	void deleted_functions_give_their_reason ( check& report );

	void escapes_take_their_digits_in_braces ( check& report );

	void ranges_take_an_init_statement ( check& report );

	void static_asserts_say_what_an_object_holds ( check& report );

	void conditions_may_bind_names ( check& report );

	void words_spell_operators ( check& report );

	void alignas_takes_a_pack ( check& report );

	void overloaded_logical_operators_are_called ( check& report );

	void constant_pointers_are_known_while_compiling ( check& report );

	void default_values_start_from_zero ( check& report );

	void conversion_functions_beside_explicit_constructors ( check& report );

	void generic_lambdas_reach_members_around_them ( check& report );

	void packs_expand_inside_packs ( check& report );

	void operators_of_enums_are_found ( check& report );

	void lambdas_outside_functions_are_one_each ( check& report );

	void concepts_are_worked_out_once_per_type ( check& report );

	void noexcept_is_worked_out_once_per_function ( check& report );

	void ranges_that_are_iterators_end_once ( check& report );

	void defaulted_moves_hold_beside_a_destructor ( check& report );

	void braces_fill_only_open_classes ( check& report );

	void names_are_declared_once_in_a_block ( check& report );

	void copies_are_worked_out_once_per_class ( check& report );

	void language_tests ( suite& into );

}