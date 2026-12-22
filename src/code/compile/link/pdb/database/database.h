#pragma once

#include "code/compile/link/pdb/modules/modules.h"

#define DATABASE_INFO 1
#define DATABASE_TYPES 2
#define DATABASE_PROGRAM 3
#define DATABASE_IDS 4
#define DATABASE_LINK_INFO 5
#define DATABASE_NAMES 6
#define DATABASE_TYPE_HASHES 7
#define DATABASE_ID_HASHES 8
#define DATABASE_GLOBALS 9
#define DATABASE_PUBLICS 10
#define DATABASE_RECORDS 11
#define DATABASE_SECTIONS 12
#define DATABASE_FIRST_MODULE 13
#define DATABASE_VERSION 20000404u
#define DATABASE_FEATURES 20140508u
#define DATABASE_PROGRAM_VERSION 19990903u
#define DATABASE_PIECES_VERSION 0xF12EBA2Du
#define DATABASE_BUILD 0x8E0B
#define DATABASE_ID_AT 12
#define DATABASE_ID_SIZE 16
#define DATABASE_LINKER "* Linker *"
#define DATABASE_MARK 0x53445352u
#define DATABASE_ENTRY_SIZE 28
#define DATABASE_FUNCTION 2

namespace code {

	struct database_public {

		uint32_t at = 0;
		uint16_t section = 0;
		uint32_t offset = 0;

	};

	void database_write ( link_state& s, stock::list < uint8_t >& out );

	stock::text database_path ( const stock::text& output );

	int64_t database_entry_size ( const stock::text& path );

	void database_sign ( link_state& s, const uint8_t* id );

	void database_info ( stock::list < uint8_t >& out );

	void database_publics ( pdb_writing& w, stock::list < uint8_t >& out );

	void database_globals ( const pdb_writing& w, stock::list < uint8_t >& out );

	void database_program ( pdb_writing& w, stock::list < uint8_t >& out );

	void database_piece ( const link_state& s, const link_piece* piece, int32_t module, stock::list < uint8_t >& out );

	void database_modules ( pdb_writing& w, stock::list < uint8_t >& out );

	void database_pieces ( const pdb_writing& w, stock::list < uint8_t >& out );

	void database_section_map ( const link_state& s, stock::list < uint8_t >& out );

	void database_files ( const pdb_writing& w, stock::list < uint8_t >& out );

}