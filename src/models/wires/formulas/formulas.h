#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "shade/checker/checker.h"
#include "shade/program/program.h"
#include "shade/syntax/syntax.h"

#define FORMULAS_LETTERS_MOST 1024

namespace models {

	struct formula_port {

		stock::text name;
		int32_t width = 1;
		bool given = true;

	};

	struct formula_shape {

		stock::text name;
		stock::list < formula_port > ports;

	};

	bool formulas_say ( const stock::list < shade::error >& errors, stock::text& why );

	bool formulas_name_fits ( const stock::text& name, stock::text& why );

	shade::node* formulas_parse ( const stock::text& formula, shade::store& memory, shade::problems& report );

	bool formulas_gather ( const shade::node* from, stock::list < stock::text >& names, stock::text& why );

	bool formulas_names ( const stock::text& formula, stock::list < stock::text >& names, stock::text& why );

	bool formulas_width ( const stock::text& formula, const stock::list < stock::text >& names, const stock::list < int32_t >& widths, int32_t& width, stock::text& why );

	int32_t formulas_written_width ( const shade::type_table& types, const shade::node* written );

	bool formulas_function ( const stock::text& source, const stock::text& wanted, formula_shape& out, stock::text& why );

}