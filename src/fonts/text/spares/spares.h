#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/strings/text/text.h"
#include "os/files/mapping/mapping.h"
#include "fonts/file/face/face.h"

#define SPARES_NAMES 24
#define SPARES_MOST 8192
#define SPARES_FACE_FIRST 0x4000u
#define SPARES_WEIGHT_MOST 500

namespace fonts {

	struct spare_font {

		stock::text path;
		os::file_map file;
		face font;
		uint32_t id = 0;
		bool tried = false;
		bool ready = false;

	};

	struct spare_fonts {

		stock::list < spare_font > fonts;
		stock::lookup found;
		bool listed = false;

	};

	extern const char* const spares_names [ SPARES_NAMES ];

	void spares_add ( spare_fonts& into, const stock::text& path );

	void spares_order ( spare_fonts& into, const stock::list < stock::text >& files );

	void spares_list ( spare_fonts& into );

	bool spares_open ( spare_font& one );

	int32_t spares_find ( const face& font, uint32_t code );

	const face& spares_face ( const face& font, int32_t spare );

	uint32_t spares_face_id ( const face& font, uint32_t face_id, int32_t spare );

	void spares_lend ( spare_fonts& into, const face& font, uint32_t id );

}