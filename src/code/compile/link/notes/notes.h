#pragma once

#include "code/compile/link/linker/linker.h"

namespace code {

	struct link_note {

		stock::text name;
		stock::list < uint8_t > bytes;

	};

	struct note_place {

		int32_t note = -1;
		int64_t offset = 0;

	};

	void notes_gather ( const link_state& s, stock::list < link_note >& out );

	void notes_place ( const link_input& from, stock::list < link_note >& out, stock::list < note_place >& places );

	void notes_relocate ( const link_state& s, int32_t input, const stock::list < note_place >& places, stock::list < link_note >& out );

}