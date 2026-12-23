#pragma once

#include "code/compile/back/machine/machine.h"

#define ACCESSES_MOST 48

namespace code {

	struct register_accesses {

		int32_t reads [ ACCESSES_MOST ];
		int32_t writes [ ACCESSES_MOST ];
		int32_t read_count = 0;
		int32_t write_count = 0;

	};

	void accesses_of ( const machine_instruction& one, register_accesses& out );

	void accesses_read ( register_accesses& out, int32_t reg );

	void accesses_write ( register_accesses& out, int32_t reg );

	bool accesses_has ( const int32_t* list, int32_t count, int32_t reg );

	void accesses_rename ( machine_instruction& one, int32_t from, int32_t to );

	bool accesses_is_copy ( const machine_instruction& one );

	void accesses_rename_all ( machine_function& into, const stock::list < int32_t >& to );

}