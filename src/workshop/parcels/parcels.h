#pragma once

#include "content/importing/importing.h"
#include "content/links/links.h"
#include "workshop/actions/actions.h"

#define PARCELS_FOLDER "build/exports"

namespace workshop {

	struct parcel_clash {

		stock::text path;
		stock::text folder;
		stock::text first;
		int32_t count = 0;
		int32_t code = 0;

	};

	void parcels_register ( action_registry& registry );

	bool parcels_export ( action_context& at, const action_values& given, action_result& out );

	bool parcels_send ( const content::asset_links& links, const stock::list < stock::text >& picked, const stock::text& to, stock::text& said );

	bool parcels_clash_of ( const stock::list < content::import_result >& done, parcel_clash& out );

	bool parcels_answer ( const char* words, content::import_clash& out );

}