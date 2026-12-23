#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "play/saving/saving.h"

#define SLOTS_START 20
#define SLOTS_HEAD_MOST ( SAVING_PICTURE_MOST + 4096 )
#define SLOTS_ASIDE ".old"

namespace play {

	struct slot_entry {

		stock::text name;
		stock::text problem;
		save_head head;
		int64_t size = 0;
		int64_t modified = 0;

	};

	stock::text slots_file ( const stock::text& folder, const stock::text& slot );

	bool slots_keep ( const stock::text& folder, const stock::text& slot, const stock::list < uint8_t >& bytes, stock::text& why );

	bool slots_take ( const stock::text& folder, const stock::text& slot, stock::list < uint8_t >& bytes, stock::text& why );

	bool slots_top ( const stock::text& path, stock::list < uint8_t >& bytes, stock::text& why );

	bool slots_newer ( const slot_entry& a, const slot_entry& b );

	void slots_list ( const stock::text& folder, stock::list < slot_entry >& out );

	bool slots_drop ( const stock::text& folder, const stock::text& slot, stock::text& why );

	bool slots_restore ( const stock::text& folder, const stock::text& slot, stock::text& why );

}