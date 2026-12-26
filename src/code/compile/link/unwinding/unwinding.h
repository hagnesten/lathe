#pragma once

#include "code/compile/link/linker/linker.h"

#define UNWINDING_SEGMENT 0x6474E550u
#define UNWINDING_TABLE_HEADER 12
#define UNWINDING_TABLE_ENTRY 8
#define UNWINDING_FORMS 0x3B031B01u
#define UNWINDING_BEGIN 8

namespace code {

	struct unwinding_place {

		int64_t begin = 0;
		int64_t at = 0;

	};

	bool unwinding_wanted ( const link_state& s );

	int32_t unwinding_relocation ( const coff_section& frames, int64_t from, int64_t end, int64_t exact );

	bool unwinding_read ( link_state& s, int32_t input );

	void unwinding_find ( link_state& s );

	void unwinding_sizes ( link_state& s );

	void unwinding_copy ( link_state& s, const link_frame& one, int64_t from, int64_t size, int64_t to );

	void unwinding_write ( link_state& s );

}