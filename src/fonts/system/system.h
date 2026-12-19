#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "fonts/file/face/face.h"

#define SYSTEM_TEXT_FILE "segoeui.ttf"
#define SYSTEM_STRONG_FILE "seguisb.ttf"
#define SYSTEM_ICONS_FILE "SegoeIcons.ttf"
#define SYSTEM_ICONS_OLDER_FILE "segmdl2.ttf"
#define SYSTEM_ICON_TEST 0xE710u
#define SYSTEM_CODE_FILE "consola.ttf"
#define SYSTEM_TEXT_FAMILIES 18
#define SYSTEM_CODE_FAMILIES 17
#define SYSTEM_PLAIN_STYLES 5
#define SYSTEM_ODD_STYLES 8
#define SYSTEM_FACES_MOST 64
#define SYSTEM_FILES_MOST 50000
#define SYSTEM_LINKED_MOST 64
#define SYSTEM_FAMILY_SCORE 100000
#define SYSTEM_FAMILY_STEP 1000
#define SYSTEM_LIKELY_SCORE 5000
#define SYSTEM_OTHER_SCORE 2000
#define SYSTEM_LAST_SCORE 100
#define SYSTEM_WEIGHT_STEP 30
#define SYSTEM_WIDTH_STEP 2000
#define SYSTEM_ITALIC_COST 50000
#define SYSTEM_ODD_COST 20000
#define SYSTEM_PLAIN_GAIN 50

namespace fonts {

	enum class system_role : uint8_t {

		TEXT,
		CODE

	};

	struct system_face {

		stock::text path;
		stock::text family;
		stock::text style;
		int32_t index = 0;
		int32_t weight = 400;
		int32_t width = 5;
		bool italic = false;
		bool mono = false;
		bool latin = false;
		int32_t score = 0;

	};

	extern const char* const system_text_families [ SYSTEM_TEXT_FAMILIES ];

	extern const char* const system_code_families [ SYSTEM_CODE_FAMILIES ];

	extern const char* const system_plain_styles [ SYSTEM_PLAIN_STYLES ];

	extern const char* const system_odd_styles [ SYSTEM_ODD_STYLES ];

	bool system_open ( const char* file, stock::list < uint8_t >& bytes, face& out );

	bool system_text ( stock::list < uint8_t >& bytes, face& out );

	bool system_icons ( stock::list < uint8_t >& bytes, face& out );

	bool system_code ( stock::list < uint8_t >& bytes, face& out );

	bool system_search ( system_role role, stock::list < uint8_t >& bytes, face& out );

	bool system_font_file ( const stock::text& name );

	void system_files ( const stock::list < stock::text >& folders, stock::list < stock::text >& out );

	bool system_inside ( const stock::list < stock::text >& folders, int32_t at );

	bool system_mono ( const face& font );

	bool system_describe ( const face& font, system_face& out );

	int32_t system_score ( const system_face& one, system_role role );

	void system_weigh ( const stock::text& path, system_role role, system_face& best );

	bool system_find ( const stock::list < stock::text >& folders, system_role role, system_face& out );

	bool system_load ( const system_face& chosen, stock::list < uint8_t >& bytes, face& out );

}