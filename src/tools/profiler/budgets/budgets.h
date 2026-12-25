#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/formats/lines/lines.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/text/text.h"

#define BUDGETS_TAGS static_cast < int32_t > ( stock::memory_tag::COUNT )
#define BUDGETS_WORD "memory"
#define BUDGETS_FIELD "memory."
#define BUDGETS_LARGEST 1048576
#define BUDGETS_MEGABYTE 1048576ll

namespace tools {

	struct memory_budgets {

		int32_t megabytes [ BUDGETS_TAGS ] = { };

	};

	struct budget_watch {

		bool over [ BUDGETS_TAGS ] = { };

	};

	int32_t budgets_tag ( const stock::text& name );

	int64_t budgets_most ( const memory_budgets& of, int32_t tag );

	bool budgets_over ( const memory_budgets& of, int32_t tag, int64_t bytes );

	void budgets_write ( const memory_budgets& of, stock::lines_writer& out );

	bool budgets_read ( const stock::lines_document& document, int32_t line, memory_budgets& out, stock::text& why );

	bool budgets_set ( memory_budgets& out, const stock::text& field, const stock::text& value, stock::text& why );

	void budgets_look ( const memory_budgets& of, budget_watch& watch, const int64_t* bytes, stock::list < stock::text >& said );

}