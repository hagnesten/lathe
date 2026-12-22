#pragma once

#include "code/compile/debug/codeview/codeview.h"
#include "code/compile/link/pdb/hashes/hashes.h"

#define PDB_TYPES_VERSION 20040203u
#define PDB_TYPES_HEADER 56
#define PDB_TYPES_BUCKETS 0x3FFFFu
#define PDB_TYPES_STRIDE 8192
#define PDB_TYPES_FROM_ELSEWHERE 0x1515
#define PDB_TYPES_FROM_BEFORE 0x1509
#define PDB_TYPES_INTERFACE 0x1519
#define PDB_TYPES_FIRST_ID 0x1601
#define PDB_TYPES_LAST_ID 0x1607
#define PDB_TYPES_SOURCE_LINE 0x1606
#define PDB_TYPES_MODULE_SOURCE_LINE 0x1607
#define PDB_TYPES_TEXTS 0x1604
#define PDB_TYPES_TABLE 0x151D
#define PDB_TYPES_INTERFACE_BASE 0x151A
#define PDB_TYPES_NESTED 0x1510
#define PDB_TYPES_NESTED_MORE 0x1512
#define PDB_TYPES_FRIEND 0x140A
#define PDB_TYPES_FRIEND_FUNCTION 0x150C
#define PDB_TYPES_TABLE_OFFSET 0x140C
#define PDB_TYPES_LABEL 0x000E

namespace code {

	struct pdb_reader {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool fine = true;

	};

	struct pdb_types {

		stock::list < uint8_t > records;
		stock::list < uint32_t > starts;
		stock::table < stock::text, uint32_t > known;

	};

	uint16_t pdb_read16 ( pdb_reader& r );

	uint32_t pdb_read32 ( pdb_reader& r );

	void pdb_skip ( pdb_reader& r, int64_t size );

	const char* pdb_read_text ( pdb_reader& r );

	void pdb_skip_number ( pdb_reader& r );

	void pdb_reference ( pdb_reader& r, stock::list < int32_t >& out );

	void pdb_references ( pdb_reader& r, uint16_t kind, stock::list < int32_t >& out );

	void pdb_member_references ( pdb_reader& r, stock::list < int32_t >& out );

	uint32_t pdb_moved ( const stock::list < uint32_t >& map, uint32_t type );

	uint32_t pdb_add_type ( pdb_types& types, const uint8_t* bytes, int32_t size );

	void pdb_merge_types ( const coff_object& object, pdb_types& types, pdb_types& ids, stock::list < uint32_t >& map );

	uint32_t pdb_type_hash ( const uint8_t* bytes, int32_t size );

	void pdb_write_types ( const pdb_types& types, uint16_t hash_stream, stock::list < uint8_t >& out, stock::list < uint8_t >& hashes );

}