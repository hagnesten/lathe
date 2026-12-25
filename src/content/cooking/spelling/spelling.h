#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gui/languages/strings/strings.h"
#include "os/files/folders/folders.h"

#define SPELLING_ENDING ".strings"
#define SPELLING_DIGITS 10

namespace content {

	struct spelled_letters {

		stock::text folder;
		uint64_t stamp = 0;
		stock::text letters;

	};

	bool spelling_shown ( uint32_t code );

	void spelling_add ( const stock::text& words, stock::list < uint32_t >& out );

	void spelling_customs ( const stock::text& code, stock::list < uint32_t >& out );

	void spelling_table ( const gui::language_table& table, stock::list < uint32_t >& out );

	void spelling_settle ( stock::list < uint32_t >& codes );

	uint64_t spelling_stamp ( const stock::list < os::folder_entry >& files );

	void spelling_folder ( const stock::text& folder, const stock::list < os::folder_entry >& files, stock::text& out );

	void spelling_look ( const stock::text& folder, spelled_letters& known );

}