#pragma once

#include "code/compile/front/unit/unit.h"

#define CONSTRAINTS_MOST_CLAUSES 256

namespace code {

	struct constraint_form {

		stock::list < stock::list < uint64_t > > any;
		stock::list < stock::list < uint64_t > > all;

	};

	void constraints_nothing ( constraint_form& out );

	void constraints_product ( stock::list < stock::list < uint64_t > >& into, const stock::list < stock::list < uint64_t > >& other );

	void constraints_join ( constraint_form& into, const constraint_form& other, bool both );

	bool constraints_names_template ( const translation& t, int32_t at );

	int32_t constraints_after ( const translation& t, int32_t at );

	bool constraints_chooses ( const translation& t, int32_t end );

	int32_t constraints_atom_end ( const translation& t, int32_t end );

	void constraints_read ( translation& t, int32_t end, constraint_form& out );

	void constraints_read_both ( translation& t, int32_t end, constraint_form& out );

	void constraints_read_one ( translation& t, int32_t end, constraint_form& out );

	void constraints_read_concept ( translation& t, int32_t concept_index, const stock::list < template_argument >& arguments, constraint_form& out );

	void constraints_read_parameter ( translation& t, const template_parameter& parameter, int32_t index, constraint_form& out );

	void constraints_of_template ( translation& t, int32_t template_index, constraint_form& out );

	void constraints_of_function ( translation& t, int32_t function_index, constraint_form& out );

	bool constraints_implies ( const constraint_form& left, const constraint_form& right );

	int32_t constraints_order ( const constraint_form& left, const constraint_form& right );

	int32_t constraints_order_templates ( translation& t, int32_t a, int32_t b );

	int32_t constraints_order_functions ( translation& t, int32_t a, int32_t b );

}