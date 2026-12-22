#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/sidecars/sidecars.h"
#include "workshop/listing/listing.h"

#define QUERYING_MOST 4096

namespace workshop {

	struct content_query {

		stock::list < stock::text > words;
		stock::list < int32_t > kinds;
		stock::list < stock::text > labels;
		stock::list < content::asset_setting > notes;
		stock::list < stock::text > wrong;
		bool here = false;
		bool unused = false;

	};

	void querying_parse ( const stock::text& typed, content_query& out );

	bool querying_empty ( const content_query& query );

	int32_t querying_kind ( const stock::text& name );

	bool querying_matches ( const content_query& query, const listing_entry& one, const stock::text& relative, const stock::list < stock::text >* labels, const stock::list < content::asset_setting >* notes );

	void querying_walk ( const stock::text& root, stock::list < listing_entry >& out );

	stock::text querying_relative ( const stock::text& root, const stock::text& path );

}