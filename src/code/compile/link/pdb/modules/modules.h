#pragma once

#include "code/compile/link/linker/linker.h"
#include "code/compile/link/pdb/types/types.h"

#define PDB_SYMBOL_END 0x0006
#define PDB_SYMBOL_ANNOTATION 0x1019
#define PDB_SYMBOL_THUNK 0x1102
#define PDB_SYMBOL_LABEL 0x1105
#define PDB_SYMBOL_REGISTER 0x1106
#define PDB_SYMBOL_CONSTANT 0x1107
#define PDB_SYMBOL_NAMED_TYPE 0x1108
#define PDB_SYMBOL_FROM_FRAME 0x110B
#define PDB_SYMBOL_PUBLIC 0x110E
#define PDB_SYMBOL_LOCAL_FUNCTION 0x110F
#define PDB_SYMBOL_GLOBAL_FUNCTION 0x1110
#define PDB_SYMBOL_OLDER_COMPILER 0x1116
#define PDB_SYMBOL_SPACE 0x1124
#define PDB_SYMBOL_GLOBAL_REFERENCE 0x1125
#define PDB_SYMBOL_LOCAL_REFERENCE 0x1127
#define PDB_SYMBOL_APART 0x1132
#define PDB_SYMBOL_CALL 0x1139
#define PDB_SYMBOL_COOKIE 0x113A
#define PDB_SYMBOL_ENVIRONMENT 0x113D
#define PDB_SYMBOL_RANGE 0x113F
#define PDB_SYMBOL_LAST_RANGE 0x1145
#define PDB_SYMBOL_INLINED 0x114D
#define PDB_SYMBOL_INLINED_END 0x114E
#define PDB_SYMBOL_CALLEES 0x115A
#define PDB_SYMBOL_CALLERS 0x115B
#define PDB_SYMBOL_ALLOCATION 0x115E
#define PDB_SYMBOL_INLINEES 0x1168
#define PDB_INLINED_LINES 0xF6u

namespace code {

	struct pdb_shape {

		bool known = false;
		int32_t type_at = -1;
		int32_t place_at = -1;
		int32_t name_at = -1;
		bool opens = false;
		bool closes = false;
		bool whole = false;
		bool shared = false;
		bool lists = false;

	};

	struct pdb_module {

		stock::text name;
		stock::text from;
		stock::list < uint8_t > symbols;
		stock::list < uint8_t > lines;
		stock::list < stock::text > files;

	};

	struct pdb_globals {

		stock::list < uint8_t > records;
		stock::list < uint32_t > names;
		stock::list < uint32_t > publics;
		stock::list < uint32_t > public_names;
		stock::table < stock::text, int32_t > known;

	};

	struct pdb_writing {

		const link_state* s = nullptr;
		pdb_types types;
		pdb_types ids;
		hashes_names names;
		pdb_globals globals;
		stock::list < pdb_module > modules;

	};

	struct pdb_unit {

		int32_t module = -1;
		stock::list < uint32_t > map;
		stock::list < stock::list < uint8_t > > sections;
		stock::list < uint32_t > opened;

	};

	void modules_take ( pdb_writing& w, int32_t input );

	void modules_relocate ( const link_state& s, int32_t input, int32_t section, stock::list < uint8_t >& bytes );

	void modules_files ( pdb_writing& w, pdb_unit& u );

	void modules_section ( pdb_writing& w, pdb_unit& u, const stock::list < uint8_t >& bytes );

	pdb_shape modules_shape ( uint16_t kind );

	void modules_symbols ( pdb_writing& w, pdb_unit& u, const uint8_t* bytes, int32_t size );

	bool modules_named ( const pdb_shape& shape, const uint8_t* record, int32_t size );

	void modules_symbol ( pdb_writing& w, pdb_unit& u, stock::list < uint8_t >& record );

	uint16_t modules_plain_function ( const pdb_writing& w, stock::list < uint8_t >& record, uint16_t kind );

	void modules_global ( pdb_globals& globals, const stock::list < uint8_t >& record, int32_t name_at );

	void modules_refer ( pdb_writing& w, const pdb_unit& u, uint16_t kind, uint32_t at, const char* name );

	void modules_lines ( pdb_writing& w, pdb_unit& u, uint32_t kind, const uint8_t* bytes, int32_t size );

}