#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "code/errands/errands.h"

#define PANING_KEPT_MOST 1024
#define PANING_LINES_MOST 64

namespace workshop {

	struct pane_number {

		stock::text pane;
		stock::text key;
		double value = 0.0;

	};

	struct pane_words {

		stock::text pane;
		stock::text key;
		stock::text value;

	};

	struct pane_line {

		stock::text pane;
		stock::text line;

	};

	struct pane_state {

		stock::text shown;
		stock::list < pane_number* > numbers;
		stock::list < pane_words* > words;
		stock::list < pane_words* > answers;
		stock::list < pane_line > lines;
		double spare = 0.0;

		pane_state ( ) = default;

		pane_state ( const pane_state& ) = delete;

		pane_state& operator = ( const pane_state& ) = delete;

		~pane_state ( );

	};

	void paning_register ( action_registry& registry );

	void paning_list ( stock::list < stock::text >& names, stock::list < stock::text >& titles );

	const code::errand* paning_inspector ( const stock::text& type );

	double* paning_keep ( pane_state& state, const stock::text& pane, const char* key, double fallback );

	pane_words* paning_words ( stock::list < pane_words* >& list, const stock::text& pane, const char* key, const char* fallback );

	bool paning_show ( action_context& at, const action_values& given, action_result& out );

}