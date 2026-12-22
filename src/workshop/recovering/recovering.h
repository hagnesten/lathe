#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/writing/writing.h"

#define RECOVERING_FOLDER ".lathe/recovery"
#define RECOVERING_ENDING ".recover"
#define RECOVERING_HEADER "lathe recovery 1\n"
#define RECOVERING_EVERY 2000000000ll
#define RECOVERING_IGNORE "*\n"

namespace workshop {

	struct recovered_file {

		stock::text path;
		stock::text letters;
		stock::text kept;

	};

	stock::text recovering_folder ( const stock::text& root );

	stock::text recovering_name ( const stock::text& folder, const stock::text& path );

	bool recovering_home ( const stock::text& home );

	bool recovering_keep ( const stock::text& folder, const text_document& doc );

	bool recovering_drop ( const stock::text& folder, const stock::text& path );

	void recovering_find ( const stock::text& folder, stock::list < recovered_file >& out );

	void recovering_clear ( const stock::text& folder );

}