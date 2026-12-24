#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "workshop/docking/docking.h"
#include "workshop/journal/journal.h"

#define RETRACING_MOST 64

namespace workshop {

	struct dock_step {

		dock_layout before;
		dock_layout after;
		int32_t mark = 0;

	};

	struct dock_past {

		stock::list < dock_step > done;
		stock::list < dock_step > undone;
		dock_layout sized;
		int64_t sized_at = 0;
		bool sizing = false;

	};

	int32_t retracing_mark ( const document* doc );

	void retracing_note ( dock_past* past, const document* doc, const dock_layout& before, const dock_layout& after );

	void retracing_size ( dock_past& past, const dock_layout& layout, int64_t frame );

	void retracing_size_end ( dock_past& past, const document* doc, const dock_layout& layout, int64_t frame );

	bool retracing_undoes ( const dock_past* past, const document* doc );

	bool retracing_redoes ( const dock_past* past, const document* doc );

	void retracing_undo ( dock_past& past, dock_layout& layout );

	void retracing_redo ( dock_past& past, dock_layout& layout );

	void retracing_put ( dock_layout& layout, const dock_layout& expected, const dock_layout& wanted );

}