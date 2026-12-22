#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/comparing/comparing.h"
#include "workshop/journal/journal.h"
#include "world/lines/lines.h"
#include "world/world/world.h"

#define ADOPTING_TITLE "Change made outside"

namespace workshop {

	struct adopted_count {

		int32_t changed = 0;
		int32_t kept = 0;

	};

	bool adopting_merge ( document& doc, const stock::text& base, const stock::text& now, adopted_count& out, stock::text& why );

	bool adopting_scene ( document& doc, const stock::text& base, const stock::text& now, adopted_count& out, stock::text& why );

	bool adopting_read ( const world::world& like, const char* name, const stock::text& text, world::world& into, stock::list < compared_entity >& out, stock::text& why );

	void adopting_note ( document& doc, uint64_t id, const stock::text& type, const stock::text& after );

	stock::text adopting_now ( const document& doc, const journal_op& op );

	void adopting_remove ( document& doc, const stock::list < uint64_t >& leaving, adopted_count& out );

}