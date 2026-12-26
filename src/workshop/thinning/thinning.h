#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/journal/journal.h"

#define THINNING_LEAST 65536

namespace workshop {

	bool thinning_thin ( const journal_op& op );

	void thinning_op ( journal_op& op );

	stock::text thinning_joined ( const stock::text& whole, const journal_op& op, const stock::text& middle );

	bool thinning_text ( const document& doc, const journal_op& op, bool forward, stock::text& out );

	bool thinning_fill ( document& doc );

}