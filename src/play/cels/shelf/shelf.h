#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "play/cels/reading/reading.h"

namespace play {

	struct cel_file {

		stock::text full;
		cel_sheet made;
		stock::text problem;

	};

	struct cel_shelf {

		stock::list < cel_file* > files;

	};

	struct cel_hold {

		cel_shelf* open = nullptr;
		int64_t forgotten = 0;
		stock::spin guard;

	};

	extern cel_hold cel_now;

	const cel_file* cel_find ( const char* path );

	void cel_forget ( const stock::text& full );

	void cel_close ( );

	const cel_clip* cel_clip_of ( const cel_sheet& from, uint32_t key, const char* name );

	const cel_look* cel_look_of ( const cel_sheet& from, uint32_t key, const char* name );

	int32_t cel_cell_of ( const cel_sheet& from, uint32_t key, const char* name );

}