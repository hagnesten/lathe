#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "content/links/links.h"

namespace content {

	struct replace_plan {

		int32_t from = -1;
		stock::text now;
		stock::text id;

	};

	struct replace_count {

		int32_t changed = 0;
		int32_t left = 0;

	};

	bool replacing_plan ( asset_links& links, const stock::text& old, const stock::text& now, replace_plan& out, stock::text& why );

	bool replacing_text ( const asset_links& links, const link_file& one, const replace_plan& plan, const stock::text& before, stock::text& after, replace_count& out );

	bool replacing_words ( const asset_links& links, const link_file& one, const replace_plan& plan, const stock::text& words, stock::text& out, bool& named );

	int64_t replacing_id ( const uint8_t* bytes, int64_t size, int64_t end );

}