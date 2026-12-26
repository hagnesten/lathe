#include "play/enrolling/enrolling.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/folders/folders.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/containers/table/table.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/assets/assets.h"
#include "world/curves/curves.h"

bool play::enrolling_load ( world::world& into, const stock::text& root, const stock::text& only, stock::list < enroll_note >& notes ) {

	bool fine = true;

	for ( int32_t type = 0; type < into.types.types.count ( ); type++ ) {

		const world::type_record& record = into.types.types [ type ];
		world::roster* made = nullptr;
		content::grid read;

		if ( record.role != world::type_role::ROW || ( !only.empty ( ) && !enrolling_holds ( record, only ) ) )
			continue;

		bool found = enrolling_apart ( record ) ? enrolling_folder ( record, root, read, notes ) : enrolling_table ( record, root, read, notes );

		if ( found )
			made = enrolling_make ( into, type, read, notes );

		if ( made ) {

			world::rosters_mark ( *made );
			world::rosters_put ( into, made );

		}

		fine = fine && made;

	}

	return fine;

}

bool play::enrolling_reads ( const world::world& in, const stock::text& path ) {

	for ( const world::type_record& record : in.types.types )
		if ( record.role == world::type_role::ROW && enrolling_holds ( record, path ) )
			return true;

	return false;

}

bool play::enrolling_holds ( const world::type_record& record, const stock::text& path ) {

	if ( !enrolling_apart ( record ) )
		return record.roster == path;

	return path.starts ( record.roster.get ( ) ) && path.size ( ) > record.roster.size ( ) + 5 && path.ends ( ".json" );

}

bool play::enrolling_apart ( const world::type_record& record ) {

	return record.roster.ends ( "/" );

}

stock::text play::enrolling_key ( const world::type_record& record, const stock::text& path ) {

	int32_t from = record.roster.size ( );

	return path.part ( from, path.size ( ) - from - 5 );

}

stock::text play::enrolling_file ( const world::type_record& record, const stock::text& key ) {

	return stock::writer ( ).add ( record.roster ).add ( key ).add ( ".json" ).take ( );

}

void play::enrolling_files ( const world::type_record& record, const stock::text& root, stock::list < stock::text >& keys ) {

	stock::list < content::billet_entry > packed;
	stock::list < os::folder_entry > loose;
	stock::group < stock::text > known;

	keys.clear ( );
	content::mounting_entries ( root, packed );

	for ( const content::billet_entry& one : packed )
		if ( !one.gone && enrolling_holds ( record, one.path ) && known.add ( one.path ) )
			keys.push ( enrolling_key ( record, one.path ) );

	os::folder_walk ( stock::path_join ( root, record.roster ), loose );

	for ( const os::folder_entry& one : loose ) {

		stock::text path = stock::writer ( ).add ( record.roster ).add ( one.name ).take ( );

		if ( !one.folder && enrolling_holds ( record, path ) && known.add ( path ) )
			keys.push ( enrolling_key ( record, path ) );

	}

	stock::sort_in_place ( keys, enrolling_before );

}

bool play::enrolling_before ( const stock::text& a, const stock::text& b ) {

	return a < b;

}

bool play::enrolling_table ( const world::type_record& record, const stock::text& root, content::grid& out, stock::list < enroll_note >& notes ) {

	stock::text path = stock::path_join ( root, record.roster );
	stock::list < uint8_t > bytes;
	stock::text why;
	int64_t size = 0;

	if ( content::mounting_size ( path, size ) != os::file_error::NONE || size > ENROLLING_FILE_MOST || content::mounting_load ( path, bytes ) != os::file_error::NONE ) {

		enrolling_note ( notes, record.roster, stock::writer ( ).add ( "cannot be read; " ).add ( record.name ).add ( " takes its rows from it" ).take ( ), true );

		return false;

	}

	if ( content::grids_read ( record.roster, bytes.data ( ), bytes.count ( ), out, why ) )
		return true;

	enrolling_note ( notes, record.roster, why, true );

	return false;

}

bool play::enrolling_folder ( const world::type_record& record, const stock::text& root, content::grid& out, stock::list < enroll_note >& notes ) {

	stock::list < stock::text > keys;
	stock::list < uint8_t > bytes;
	content::grid_filler filler;
	bool fine = true;

	out = content::grid ( );
	out.format = content::grid_format::JSON;
	filler.into = &out;
	enrolling_files ( record, root, keys );

	for ( const stock::text& key : keys ) {

		stock::text file = enrolling_file ( record, key );
		stock::text path = stock::path_join ( root, file );
		int64_t size = 0;

		if ( content::mounting_size ( path, size ) != os::file_error::NONE || size > ENROLLING_FILE_MOST || content::mounting_load ( path, bytes ) != os::file_error::NONE )
			filler.problem = stock::text ( "cannot be read" );
		else if ( content::grids_read_object ( key, bytes.data ( ), bytes.count ( ), filler ) )
			continue;

		enrolling_note ( notes, file, filler.problem, true );
		fine = false;

	}

	for ( content::grid_row& row : out.rows )
		while ( row.cells.count ( ) < out.columns.count ( ) )
			row.cells.emplace ( );

	return fine;

}

world::roster* play::enrolling_make ( world::world& into, int32_t type, const content::grid& given, stock::list < enroll_note >& notes ) {

	const world::type_record& record = into.types.types [ type ];
	stock::list < enroll_column > columns;
	stock::list < enroll_label > labels;
	const char* place = given.format == content::grid_format::JSON ? "row " : "line ";
	world::roster* made = stock::create < world::roster > ( stock::memory_tag::WORLD );
	bool fine = world::rosters_make ( record, given.rows.count ( ), *made );

	if ( !fine )
		enrolling_note ( notes, record.roster, stock::text ( "there is no memory for its rows" ), true );

	for ( int32_t c = 0; fine && c < given.columns.count ( ); c++ ) {

		enroll_column found;

		if ( !enrolling_column ( into.types, record, given.columns [ c ], 0, 0, found ) && c > 0 )
			enrolling_note ( notes, record.roster, stock::writer ( ).add ( record.name ).add ( " has no field for the column " ).add ( given.columns [ c ] ).add ( ", which is left out" ).take ( ), false );

		columns.push ( stock::move ( found ) );

	}

	for ( const world::field_record& field : record.fields )
		if ( fine && field.kind == world::field_kind::LABEL )
			made->letters.add ( field.words.get ( ), field.words.size ( ) + 1 );

	for ( int32_t r = 0; fine && r < given.rows.count ( ); r++ ) {

		const content::grid_row& row = given.rows [ r ];
		uint8_t* cell = made->first + static_cast < int64_t > ( r ) * record.size;
		int32_t before = 0;

		for ( const world::field_record& field : record.fields ) {

			if ( field.kind != world::field_kind::LABEL )
				continue;

			labels.push ( enroll_label { static_cast < int64_t > ( r ) * record.size + field.offset, before } );
			before += field.words.size ( ) + 1;

		}

		for ( int32_t c = 0; fine && c < columns.count ( ); c++ ) {

			const enroll_column& column = columns [ c ];
			const content::grid_cell& one = row.cells [ c ];
			stock::text why;

			if ( column.parts.empty ( ) || one.kind == content::grid_kind::NOTHING || one.kind == content::grid_kind::LIST || one.kind == content::grid_kind::OBJECT )
				continue;

			if ( column.parts.count ( ) == 1 && column.parts [ 0 ].field.kind == world::field_kind::LABEL ) {

				if ( one.words.size ( ) >= 2147483647 - made->letters.count ( ) ) {

					enrolling_note ( notes, record.roster, stock::text ( "has more than 2 GB of words" ), true );
					fine = false;

					continue;

				}

				labels.push ( enroll_label { static_cast < int64_t > ( r ) * record.size + column.parts [ 0 ].offset, made->letters.count ( ) } );
				made->letters.add ( one.words.get ( ), one.words.size ( ) + 1 );

				continue;

			}

			if ( one.words.empty ( ) )
				continue;

			content::grid_cell plain;
			bool pointed = given.separator != ',' && enrolling_decimals ( column, one, plain );

			if ( enrolling_cell ( into, column, pointed ? plain : one, cell, why ) )
				continue;

			fine = false;

			if ( enrolling_apart ( record ) ) {

				enrolling_note ( notes, enrolling_file ( record, row.cells [ 0 ].words ), stock::writer ( ).add ( given.columns [ c ] ).add ( ": " ).add ( why ).take ( ), true );

				continue;

			}

			enrolling_note ( notes, record.roster, stock::writer ( ).add ( place ).number ( row.line ).add ( ", " ).add ( given.columns [ c ] ).add ( " of " ).add ( row.cells [ 0 ].words ).add ( ": " ).add ( why ).take ( ), true );

		}

		made->places.set ( row.cells [ 0 ].words, r );
		made->keys.push ( row.cells [ 0 ].words );

	}

	if ( !fine ) {

		stock::destroy ( made );

		return nullptr;

	}

	for ( const enroll_label& one : labels ) {

		const char* words = made->letters.data ( ) + one.from;

		stock::bytes_copy ( made->first + one.offset, &words, 8 );

	}

	return made;

}

bool play::enrolling_column ( const world::type_registry& types, const world::type_record& record, const stock::text& column, int32_t depth, int32_t base, enroll_column& out ) {

	stock::text name = content::grids_segment ( column, depth );
	int32_t segments = content::grids_segments ( column );
	const world::field_record* found = nullptr;

	for ( const world::field_record& field : record.fields )
		if ( field.name == name || ( !found && !field.was.empty ( ) && field.was == name ) )
			found = &field;

	if ( !found )
		return false;

	const world::type_record* nested = found->kind == world::field_kind::RECORD ? world::types_at ( types, found->record ) : nullptr;
	int32_t step = nested ? nested->size : world::field_size ( found->kind );
	int32_t offset = base + found->offset;
	int32_t next = depth + 1;

	if ( next == segments ) {

		enrolling_parts ( types, *found, offset, out );
		out.color = found->color && found->count == 1;
		out.curve = nested && found->record == types.curve && found->count == 1;

		return true;

	}

	if ( found->count > 1 ) {

		stock::text segment = content::grids_segment ( column, next );
		int32_t index = 0;

		if ( !content::grids_counted ( segment ) || !stock::scan_number ( segment.get ( ), segment.size ( ), index ).fine || index >= found->count )
			return false;

		offset += index * step;
		next++;

	}

	if ( nested && next < segments )
		return enrolling_column ( types, *nested, column, next, offset, out );

	if ( next < segments )
		return false;

	world::field_record single = *found;

	single.count = 1;
	enrolling_parts ( types, single, offset, out );
	out.color = found->color;
	out.curve = nested && found->record == types.curve;

	return true;

}

void play::enrolling_parts ( const world::type_registry& types, const world::field_record& field, int32_t offset, enroll_column& out ) {

	const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( types, field.record ) : nullptr;
	int32_t step = nested ? nested->size : world::field_size ( field.kind );

	for ( int32_t i = 0; i < field.count; i++ ) {

		if ( !nested ) {

			out.parts.push ( enroll_part { field, offset + i * step } );

			continue;

		}

		for ( const world::field_record& inner : nested->fields )
			enrolling_parts ( types, inner, offset + i * step + inner.offset, out );

	}

}

bool play::enrolling_decimals ( const enroll_column& column, const content::grid_cell& cell, content::grid_cell& out ) {

	stock::writer words;
	bool found = false;

	for ( const enroll_part& part : column.parts )
		if ( part.field.kind != world::field_kind::FLOAT32 && part.field.kind != world::field_kind::FLOAT64 )
			return false;

	for ( int32_t i = 0; i < cell.words.size ( ); i++ ) {

		bool comma = cell.words [ i ] == ',' && i + 1 < cell.words.size ( ) && stock::scan_digit ( cell.words [ i + 1 ] );

		found = found || comma;
		words.letter ( comma ? '.' : cell.words [ i ] );

	}

	out.kind = cell.kind;
	out.words = words.take ( );

	return found;

}

bool play::enrolling_cell ( world::world& into, const enroll_column& column, const content::grid_cell& cell, uint8_t* row, stock::text& why ) {

	stock::list < stock::text > words;
	float color [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	if ( column.parts.count ( ) == 1 )
		return enrolling_value ( into, column.parts [ 0 ].field, cell.words, row + column.parts [ 0 ].offset, why );

	if ( column.curve && cell.words.find ( ":" ) >= 0 ) {

		world::curve curve;

		if ( !world::curve_scan ( cell.words, curve, why ) )
			return false;

		world::curve_write ( curve, row + column.parts [ 0 ].offset );

		return true;

	}

	if ( column.color && cell.words.starts ( "#" ) ) {

		if ( !enrolling_color ( cell.words, color ) ) {

			why = stock::writer ( ).add ( "a color is # and 6 or 8 hex digits, not " ).add ( cell.words ).take ( );

			return false;

		}

		for ( int32_t i = 0; i < 4 && i < column.parts.count ( ); i++ )
			stock::bytes_copy ( row + column.parts [ i ].offset, &color [ i ], 4 );

		return true;

	}

	for ( int32_t i = 0; i < cell.words.size ( ); ) {

		int32_t from = i;

		while ( i < cell.words.size ( ) && cell.words [ i ] != ' ' )
			i++;

		if ( i > from )
			words.push ( cell.words.part ( from, i - from ) );

		while ( i < cell.words.size ( ) && cell.words [ i ] == ' ' )
			i++;

	}

	if ( words.count ( ) != column.parts.count ( ) && !( column.color && words.count ( ) == 3 ) ) {

		why = stock::writer ( ).add ( "takes " ).number ( column.parts.count ( ) ).add ( " values with spaces between them, not " ).number ( words.count ( ) ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < words.count ( ); i++ )
		if ( !enrolling_value ( into, column.parts [ i ].field, words [ i ], row + column.parts [ i ].offset, why ) )
			return false;

	return true;

}

bool play::enrolling_color ( const stock::text& words, float* out ) {

	uint32_t value = 0;
	int32_t digits = words.size ( ) - 1;

	if ( ( digits != 6 && digits != 8 ) || stock::scan_hex ( words.get ( ) + 1, digits, value ).used != digits )
		return false;

	if ( digits == 6 )
		value = value << 8 | 255u;

	for ( int32_t i = 0; i < 4; i++ )
		out [ i ] = static_cast < float > ( value >> ( 24 - i * 8 ) & 255u ) / 255.0f;

	return true;

}

bool play::enrolling_value ( world::world& into, const world::field_record& field, const stock::text& words, uint8_t* at, stock::text& why ) {

	const char* yes [ 3 ] = { "true", "yes", "1" };
	const char* no [ 3 ] = { "false", "no", "0" };

	if ( field.kind == world::field_kind::BOOLEAN ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			if ( !stock::equal_folded ( words.get ( ), yes [ i ] ) && !stock::equal_folded ( words.get ( ), no [ i ] ) )
				continue;

			at [ 0 ] = stock::equal_folded ( words.get ( ), yes [ i ] ) ? 1 : 0;

			return true;

		}

		why = stock::writer ( ).add ( "takes true or false, not " ).add ( words ).take ( );

		return false;

	}

	if ( field.kind == world::field_kind::ASSET ) {

		uint64_t key = world::assets_read ( into, words );

		stock::bytes_copy ( at, &key, 8 );

		return true;

	}

	if ( field.kind == world::field_kind::FLOAT32 || field.kind == world::field_kind::FLOAT64 ) {

		double real = 0.0;
		float narrow = 0.0f;
		bool wide = field.kind == world::field_kind::FLOAT64;
		stock::scanned read = wide ? stock::scan_real ( words.get ( ), words.size ( ), real ) : stock::scan_real ( words.get ( ), words.size ( ), narrow );

		if ( !read.fine || read.used != words.size ( ) ) {

			why = stock::writer ( ).add ( "takes a number, not " ).add ( words ).take ( );

			return false;

		}

		if ( wide )
			stock::bytes_copy ( at, &real, 8 );
		else
			stock::bytes_copy ( at, &narrow, 4 );

		return true;

	}

	for ( int32_t i = 0; i < field.names.count ( ); i++ ) {

		if ( !stock::equal_folded ( field.names [ i ].get ( ), words.get ( ) ) )
			continue;

		int64_t value = i;

		stock::bytes_copy ( at, &value, world::field_size ( field.kind ) );

		return true;

	}

	if ( enrolling_whole ( field, words, at, why ) )
		return true;

	stock::writer said;

	for ( int32_t i = 0; i < field.names.count ( ); i++ )
		said.add ( i == 0 ? "takes one of " : ", " ).add ( field.names [ i ] );

	if ( !field.names.empty ( ) )
		why = said.add ( ", not " ).add ( words ).take ( );

	return false;

}

bool play::enrolling_whole ( const world::field_record& field, const stock::text& words, uint8_t* at, stock::text& why ) {

	int64_t least = 0;
	int64_t most = 0;
	int64_t value = 0;
	uint64_t natural = 0;

	switch ( field.kind ) {

		case world::field_kind::INT8: least = -128; most = 127; break;
		case world::field_kind::UINT8: most = 255; break;
		case world::field_kind::INT16: least = -32768; most = 32767; break;
		case world::field_kind::UINT16: most = 65535; break;
		case world::field_kind::INT32:
		case world::field_kind::ENUM: least = -2147483647ll - 1; most = 2147483647ll; break;
		case world::field_kind::UINT32: most = 4294967295ll; break;
		case world::field_kind::INT64: least = -9223372036854775807ll - 1; most = 9223372036854775807ll; break;
		default: break;

	}

	if ( field.kind == world::field_kind::UINT64 ) {

		stock::scanned read = stock::scan_natural ( words.get ( ), words.size ( ), natural );

		stock::bytes_copy ( at, &natural, 8 );

		if ( read.fine && read.used == words.size ( ) )
			return true;

		why = stock::writer ( ).add ( "takes a whole number from 0, not " ).add ( words ).take ( );

		return false;

	}

	stock::scanned read = stock::scan_number ( words.get ( ), words.size ( ), value );

	if ( !read.fine || read.used != words.size ( ) || value < least || value > most ) {

		why = stock::writer ( ).add ( "takes a whole number from " ).number ( least ).add ( " to " ).number ( most ).add ( ", not " ).add ( words ).take ( );

		return false;

	}

	stock::bytes_copy ( at, &value, world::field_size ( field.kind ) );

	return true;

}

void play::enrolling_note ( stock::list < enroll_note >& notes, const stock::text& path, const stock::text& words, bool failed ) {

	enroll_note one;

	one.path = path;
	one.words = words;
	one.failed = failed;
	notes.push ( stock::move ( one ) );

}