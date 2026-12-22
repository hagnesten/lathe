#include "code/compile/link/pdb/types/types.h"

uint16_t code::pdb_read16 ( pdb_reader& r ) {

	const uint8_t* at = r.bytes + r.at;

	pdb_skip ( r, 2 );
	return r.fine ? coff_get16 ( at ) : 0;

}

uint32_t code::pdb_read32 ( pdb_reader& r ) {

	const uint8_t* at = r.bytes + r.at;

	pdb_skip ( r, 4 );
	return r.fine ? coff_get32 ( at ) : 0;

}

void code::pdb_skip ( pdb_reader& r, int64_t size ) {

	r.fine = r.fine && size >= 0 && size <= r.size - r.at;

	if ( r.fine )
		r.at += size;

}

const char* code::pdb_read_text ( pdb_reader& r ) {

	int64_t start = r.at;

	while ( r.at < r.size && r.bytes [ r.at ] != 0 )
		r.at++;

	pdb_skip ( r, 1 );
	return r.fine ? reinterpret_cast < const char* > ( r.bytes + start ) : "";

}

void code::pdb_skip_number ( pdb_reader& r ) {

	uint16_t kind = pdb_read16 ( r );
	const int32_t sizes [ 11 ] = { 1, 2, 2, 4, 4, -1, -1, -1, -1, 8, 8 };

	if ( kind < 0x8000 )
		return;

	r.fine = r.fine && kind - 0x8000 < 11 && sizes [ kind - 0x8000 ] > 0;

	if ( r.fine )
		pdb_skip ( r, sizes [ kind - 0x8000 ] );

}

void code::pdb_reference ( pdb_reader& r, stock::list < int32_t >& out ) {

	out.push ( static_cast < int32_t > ( r.at ) );
	pdb_skip ( r, 4 );

}

void code::pdb_member_references ( pdb_reader& r, stock::list < int32_t >& out ) {

	while ( r.fine && r.at < r.size ) {

		if ( r.bytes [ r.at ] >= 0xF0 ) {

			r.at++;
			continue;

		}

		uint16_t kind = pdb_read16 ( r );
		uint16_t marks = pdb_read16 ( r );

		if ( kind != CODEVIEW_NAMED_VALUE )
			pdb_reference ( r, out );

		switch ( kind ) {

			case CODEVIEW_BASE:
			case PDB_TYPES_INTERFACE_BASE:

				pdb_skip_number ( r );
				break;

			case CODEVIEW_SHARED_BASE:
			case CODEVIEW_FAR_SHARED_BASE:

				pdb_reference ( r, out );
				pdb_skip_number ( r );
				pdb_skip_number ( r );
				break;

			case CODEVIEW_NAMED_VALUE:
			case CODEVIEW_FIELD:

				pdb_skip_number ( r );
				pdb_read_text ( r );
				break;

			case CODEVIEW_ONE_METHOD:

				if ( ( marks & CODEVIEW_METHOD_KIND ) == CODEVIEW_NEW_VIRTUAL || ( marks & CODEVIEW_METHOD_KIND ) == CODEVIEW_NEW_PURE )
					pdb_skip ( r, 4 );

				pdb_read_text ( r );
				break;

			case CODEVIEW_STATIC_FIELD:
			case CODEVIEW_OVERLOADED:
			case PDB_TYPES_NESTED:
			case PDB_TYPES_NESTED_MORE:
			case PDB_TYPES_FRIEND_FUNCTION:

				pdb_read_text ( r );
				break;

			case PDB_TYPES_TABLE_OFFSET:

				pdb_skip ( r, 4 );
				break;

			case CODEVIEW_MORE_MEMBERS:
			case CODEVIEW_TABLE_POINTER:
			case PDB_TYPES_FRIEND:

				break;

			default:

				r.fine = false;
				break;

		}

	}

}

void code::pdb_references ( pdb_reader& r, uint16_t kind, stock::list < int32_t >& out ) {

	uint32_t count = 0;

	switch ( kind ) {

		case CODEVIEW_MODIFIER:
		case CODEVIEW_BITS:
		case CODEVIEW_TEXT_ID:
		case PDB_TYPES_MODULE_SOURCE_LINE:

			pdb_reference ( r, out );
			break;

		case CODEVIEW_POINTER:

			pdb_reference ( r, out );
			count = pdb_read32 ( r ) >> 5 & 7;

			if ( count == 2 || count == 3 )
				pdb_reference ( r, out );

			break;

		case CODEVIEW_ARRAY:
		case CODEVIEW_FUNCTION_ID:
		case CODEVIEW_METHOD_ID:
		case PDB_TYPES_SOURCE_LINE:
		case PDB_TYPES_TABLE:

			pdb_reference ( r, out );
			pdb_reference ( r, out );
			break;

		case CODEVIEW_CALLABLE:

			pdb_reference ( r, out );
			pdb_skip ( r, 4 );
			pdb_reference ( r, out );
			break;

		case CODEVIEW_METHOD_TYPE:

			pdb_reference ( r, out );
			pdb_reference ( r, out );
			pdb_reference ( r, out );
			pdb_skip ( r, 4 );
			pdb_reference ( r, out );
			break;

		case CODEVIEW_ARGUMENTS:
		case PDB_TYPES_TEXTS:
		case CODEVIEW_BUILD:

			count = kind == CODEVIEW_BUILD ? pdb_read16 ( r ) : pdb_read32 ( r );

			for ( uint32_t i = 0; i < count && r.fine; i++ )
				pdb_reference ( r, out );

			break;

		case CODEVIEW_CLASS:
		case CODEVIEW_STRUCT:
		case PDB_TYPES_INTERFACE:

			pdb_skip ( r, 4 );
			pdb_reference ( r, out );
			pdb_reference ( r, out );
			pdb_reference ( r, out );
			break;

		case CODEVIEW_UNION:

			pdb_skip ( r, 4 );
			pdb_reference ( r, out );
			break;

		case CODEVIEW_CHOICE:

			pdb_skip ( r, 4 );
			pdb_reference ( r, out );
			pdb_reference ( r, out );
			break;

		case CODEVIEW_OVERLOADS:

			while ( r.fine && r.size - r.at >= 8 ) {

				uint16_t marks = pdb_read16 ( r ) & CODEVIEW_METHOD_KIND;

				pdb_skip ( r, 2 );
				pdb_reference ( r, out );

				if ( marks == CODEVIEW_NEW_VIRTUAL || marks == CODEVIEW_NEW_PURE )
					pdb_skip ( r, 4 );

			}

			break;

		case CODEVIEW_MEMBERS:

			pdb_member_references ( r, out );
			break;

		case CODEVIEW_TABLE_SHAPE:
		case PDB_TYPES_LABEL:

			break;

		default:

			r.fine = false;
			break;

	}

}

uint32_t code::pdb_moved ( const stock::list < uint32_t >& map, uint32_t type ) {

	if ( type < CODEVIEW_FIRST_TYPE )
		return type;

	type -= CODEVIEW_FIRST_TYPE;
	return type < static_cast < uint32_t > ( map.count ( ) ) ? map [ static_cast < int32_t > ( type ) ] : 0;

}

uint32_t code::pdb_add_type ( pdb_types& types, const uint8_t* bytes, int32_t size ) {

	stock::text key ( reinterpret_cast < const char* > ( bytes ), size );
	const uint32_t* found = types.known.find ( key );

	if ( found )
		return *found;

	uint32_t made = CODEVIEW_FIRST_TYPE + static_cast < uint32_t > ( types.starts.count ( ) );

	types.known.set ( key, made );
	types.starts.push ( static_cast < uint32_t > ( types.records.count ( ) ) );
	types.records.add ( bytes, size );
	return made;

}

void code::pdb_merge_types ( const coff_object& object, pdb_types& types, pdb_types& ids, stock::list < uint32_t >& map ) {

	for ( const coff_section& section : object.sections ) {

		pdb_reader r { section.bytes.data ( ), section.bytes.count ( ) };

		if ( section.name != ".debug$T" || pdb_read32 ( r ) != CODEVIEW_VERSION )
			continue;

		while ( r.fine && r.at < r.size ) {

			int64_t start = r.at;
			int32_t size = pdb_read16 ( r ) + 2;
			uint16_t kind = pdb_read16 ( r );

			pdb_skip ( r, size - 4 );

			if ( !r.fine || kind == PDB_TYPES_FROM_ELSEWHERE || kind == PDB_TYPES_FROM_BEFORE )
				return;

			stock::list < uint8_t > record;
			stock::list < int32_t > places;

			record.add ( section.bytes.data ( ) + start, size );

			pdb_reader inside { record.data ( ), size, 4 };

			pdb_references ( inside, kind, places );

			for ( int32_t i = 0; i < places.count ( ) && inside.fine; i++ )
				coff_put32 ( record.data ( ) + places [ i ], pdb_moved ( map, coff_get32 ( record.data ( ) + places [ i ] ) ) );

			map.push ( inside.fine ? pdb_add_type ( kind >= PDB_TYPES_FIRST_ID && kind <= PDB_TYPES_LAST_ID ? ids : types, record.data ( ), size ) : 0 );

		}

	}

}

uint32_t code::pdb_type_hash ( const uint8_t* bytes, int32_t size ) {

	uint16_t kind = coff_get16 ( bytes + 2 );
	bool record = kind == CODEVIEW_CLASS || kind == CODEVIEW_STRUCT || kind == PDB_TYPES_INTERFACE;

	if ( kind == PDB_TYPES_SOURCE_LINE || kind == PDB_TYPES_MODULE_SOURCE_LINE )
		return hashes_text ( reinterpret_cast < const char* > ( bytes ) + 4, 4 );

	if ( !record && kind != CODEVIEW_UNION && kind != CODEVIEW_CHOICE )
		return hashes_record ( bytes, size );

	pdb_reader r { bytes, size, 6 };
	uint16_t marks = pdb_read16 ( r );

	pdb_skip ( r, record ? 12 : kind == CODEVIEW_UNION ? 4 : 8 );

	if ( kind != CODEVIEW_CHOICE )
		pdb_skip_number ( r );

	stock::text name ( pdb_read_text ( r ) );
	stock::text unique ( marks & CODEVIEW_UNIQUE ? pdb_read_text ( r ) : "" );
	bool nameless = !unique.empty ( ) && ( name.ends ( "<unnamed-tag>" ) || name.ends ( "__unnamed" ) );

	if ( !r.fine || ( marks & CODEVIEW_FORWARD ) || nameless || ( ( marks & CODEVIEW_INSIDE_CODE ) && unique.empty ( ) ) )
		return hashes_record ( bytes, size );

	const stock::text& said = marks & CODEVIEW_INSIDE_CODE ? unique : name;

	return hashes_text ( said.get ( ), said.size ( ) );

}

void code::pdb_write_types ( const pdb_types& types, uint16_t hash_stream, stock::list < uint8_t >& out, stock::list < uint8_t >& hashes ) {

	stock::list < uint8_t > places;
	int32_t count = types.starts.count ( );
	uint32_t next = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t start = types.starts [ i ];
		uint32_t end = i + 1 < count ? types.starts [ i + 1 ] : static_cast < uint32_t > ( types.records.count ( ) );

		coff_push32 ( hashes, pdb_type_hash ( types.records.data ( ) + start, static_cast < int32_t > ( end - start ) ) % PDB_TYPES_BUCKETS );

		if ( start < next )
			continue;

		coff_push32 ( places, CODEVIEW_FIRST_TYPE + static_cast < uint32_t > ( i ) );
		coff_push32 ( places, start );
		next = start + PDB_TYPES_STRIDE;

	}

	uint32_t hashed = static_cast < uint32_t > ( hashes.count ( ) );

	hashes.add ( places.data ( ), places.count ( ) );
	coff_push32 ( out, PDB_TYPES_VERSION );
	coff_push32 ( out, PDB_TYPES_HEADER );
	coff_push32 ( out, CODEVIEW_FIRST_TYPE );
	coff_push32 ( out, CODEVIEW_FIRST_TYPE + static_cast < uint32_t > ( count ) );
	coff_push32 ( out, static_cast < uint32_t > ( types.records.count ( ) ) );
	coff_push16 ( out, hash_stream );
	coff_push16 ( out, 0xFFFF );
	coff_push32 ( out, 4 );
	coff_push32 ( out, PDB_TYPES_BUCKETS );
	coff_push32 ( out, 0 );
	coff_push32 ( out, hashed );
	coff_push32 ( out, hashed );
	coff_push32 ( out, static_cast < uint32_t > ( places.count ( ) ) );
	coff_push32 ( out, static_cast < uint32_t > ( hashes.count ( ) ) );
	coff_push32 ( out, 0 );
	out.add ( types.records.data ( ), types.records.count ( ) );

}