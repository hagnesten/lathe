#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/strings/text/text.h"
#include "os/files/mapping/mapping.h"
#include "fonts/file/face/face.h"

#define SPARES_NAMES 25
#define SPARES_BLANK 0xFFFF
#define SPARES_COLORED 0xFE0F
#define SPARES_LEANINGS 3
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
		stock::text leaning;
		int32_t favored = -1;
		bool listed = false;

	};

	struct spare_leaning {

		const char* language = nullptr;
		const char* name = nullptr;

	};

	extern const char* const spares_names [ SPARES_NAMES ];

	extern const spare_leaning spares_leanings [ SPARES_LEANINGS ];

	void spares_lean ( spare_fonts& into, const char* language );

	void spares_add ( spare_fonts& into, const stock::text& path );

	void spares_order ( spare_fonts& into, const stock::list < stock::text >& files );

	void spares_list ( spare_fonts& into );

	bool spares_open ( spare_font& one );

	int32_t spares_find ( const face& font, uint32_t code );

	int32_t spares_colored ( const face& font, uint32_t code );

	const face& spares_face ( const face& font, int32_t spare );

	uint32_t spares_face_id ( const face& font, uint32_t face_id, int32_t spare );

	void spares_lend ( spare_fonts& into, const face& font, uint32_t id );

}