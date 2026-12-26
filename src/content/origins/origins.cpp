#include "content/origins/origins.h"
#include "content/cooking/cache/cache.h"
#include "content/database/database.h"
#include "content/ids/ids.h"
#include "content/kinds/kinds.h"
#include "content/parcels/parcels.h"
#include "content/sidecars/sidecars.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void content::origins_load ( const stock::text& root, origin_book& out ) {

	stock::list < uint8_t > bytes;
	stock::lines_document read;

	if ( os::file_load ( stock::path_join ( root, ORIGINS_FILE ), bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read ) || !stock::lines_heads ( read, "origins" ) )
		return;

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ )
		origins_line ( read, line, out );

}

void content::origins_line ( const stock::lines_document& from, int32_t line, origin_book& out ) {

	origin made;
	int64_t* numbers [ 4 ] = { &made.source.size, &made.source.modified, &made.own.size, &made.own.modified };

	made.packed = stock::lines_word_is ( from, line, 0, "packed" );

	if ( ( !made.packed && !stock::lines_word_is ( from, line, 0, "file" ) ) || !stock::lines_words ( from, line, 1, made.at ) || !stock::lines_words ( from, line, 2, made.from ) || !stock::lines_words ( from, line, 3, made.folder ) || !stock::lines_words ( from, line, 4, made.id ) )
		return;

	for ( int32_t i = 0; i < 4; i++ )
		if ( !stock::lines_whole ( from, line, 5 + i, -1, LATHE_INT64_MOST, *numbers [ i ] ) )
			return;

	if ( made.at.empty ( ) || made.from.empty ( ) || made.at.find ( ".." ) >= 0 || made.at.find ( ":" ) >= 0 || made.at.starts ( "/" ) )
		return;

	origins_set ( out, made );

}

bool content::origins_save ( const stock::text& root, const origin_book& book ) {

	stock::text path = stock::path_join ( root, ORIGINS_FILE );
	stock::lines_writer to;

	stock::lines_word ( to, "lathe" );
	stock::lines_word ( to, "origins" );
	stock::lines_integer ( to, ORIGINS_VERSION );
	stock::lines_end ( to );

	for ( const origin& one : book.rows ) {

		stock::lines_word ( to, one.packed ? "packed" : "file" );
		stock::lines_text ( to, one.at.get ( ), one.at.size ( ) );
		stock::lines_text ( to, one.from.get ( ), one.from.size ( ) );
		stock::lines_text ( to, one.folder.get ( ), one.folder.size ( ) );
		stock::lines_text ( to, one.id.get ( ), one.id.size ( ) );
		stock::lines_integer ( to, one.source.size );
		stock::lines_integer ( to, one.source.modified );
		stock::lines_integer ( to, one.own.size );
		stock::lines_integer ( to, one.own.modified );
		stock::lines_end ( to );

	}

	cache_ignore ( stock::path_parent ( stock::path_parent ( path ) ) );

	return os::folder_ready ( stock::path_parent ( path ) ) && os::file_replace ( path, to.out.get ( ), to.out.size ( ), false ) == os::file_error::NONE;

}

void content::origins_set ( origin_book& book, const origin& one ) {

	const int32_t* found = book.places.find ( importing_folded ( one.at ) );
	int32_t index = found ? *found : book.rows.count ( );

	if ( !found && index >= ORIGINS_MOST )
		return;

	if ( found )
		book.rows [ index ] = one;
	else
		book.rows.push ( one );

	book.places.set ( importing_folded ( one.at ), index );
	book.sources.set ( importing_folded ( one.from ), index );

	if ( !one.id.empty ( ) )
		book.ids.set ( one.id, index );

}

int32_t content::origins_find ( const origin_book& book, const stock::text& root, const stock::text& path ) {

	stock::text relative;
	stock::text why;
	sidecar side;

	if ( kinds_of ( path ) != asset_kind::NONE && sidecars_load ( path, side, why ) ) {

		const int32_t* known = book.ids.find ( ids_text ( side.id ) );

		if ( known && book.rows [ *known ].id == ids_text ( side.id ) )
			return *known;

	}

	const int32_t* found = stock::path_within ( path, root, relative ) ? book.places.find ( importing_folded ( relative ) ) : nullptr;

	return found && ( book.rows [ *found ].id.empty ( ) || ids_empty ( side.id ) ) ? *found : -1;

}

content::origin_stamp content::origins_stamp ( const stock::text& path ) {

	os::file_facts facts;
	origin_stamp made;

	if ( os::file_look ( path, facts ) == os::file_error::NONE && !facts.folder ) {

		made.size = facts.size;
		made.modified = facts.modified;

	}

	return made;

}

void content::origins_keep ( const stock::text& root, const stock::text& folder, const stock::list < import_result >& brought ) {

	stock::text whole = stock::path_normalize ( root );
	origin_book book;
	bool any = false;

	for ( const import_result& one : brought )
		any = any || ( one.fine && !one.folder && !( one.from == one.to ) );

	if ( !any )
		return;

	origins_load ( whole, book );

	for ( const import_result& one : brought )
		if ( !one.folder && ( one.fine || one.left == import_left::SAME || one.left == import_left::KEPT ) )
			origins_note ( book, whole, folder, one );

	origins_save ( whole, book );

}

void content::origins_note ( origin_book& book, const stock::text& root, const stock::text& folder, const import_result& one ) {

	origin made;
	stock::text to = stock::path_normalize ( one.to );

	if ( one.to.empty ( ) || one.from.empty ( ) || one.from == one.to || !stock::path_within ( to, root, made.at ) || made.at.empty ( ) )
		return;

	if ( one.packed && !stock::path_within ( stock::path_normalize ( folder ), root, made.folder ) )
		return;

	made.from = one.from;
	made.packed = one.packed;
	made.id = ids_empty ( one.id ) ? stock::text ( ) : ids_text ( one.id );
	made.source = origins_stamp ( one.from );
	made.own = origins_stamp ( to );
	origins_set ( book, made );

}

int32_t content::origins_again ( const stock::list < stock::text >& files, stock::list < import_result >& out, const import_site& site ) {

	stock::text root = stock::path_normalize ( site.root );
	origin_run run = { site, { }, { out } };
	stock::list < int32_t > asked;
	stock::list < origin > packed;
	int32_t fine = 0;

	out.clear ( );
	run.named = !files.empty ( );
	origins_load ( root, run.book );

	for ( const stock::text& one : files ) {

		int32_t found = origins_find ( run.book, root, stock::path_normalize ( one ) );

		if ( found >= 0 ) {

			asked.push ( found );

			continue;

		}

		import_result& made = out.emplace ( );

		made.to = one;
		made.why = stock::writer ( ).add ( "where " ).add ( stock::path_name ( one ) ).add ( " came from is not known on this PC; import it once with its new file" ).take ( );

	}

	if ( !run.named )
		for ( int32_t i = 0; i < run.book.rows.count ( ); i++ )
			asked.push ( i );

	origins_packed ( run, asked, packed );

	for ( int32_t index : asked )
		if ( !run.book.rows [ index ].packed )
			origins_one ( run, index );

	origins_save ( root, run.book );

	for ( const origin& one : packed ) {

		stock::list < stock::text > source;
		stock::list < import_result > brought;

		source.push ( one.from );
		importing_files ( source, stock::path_join ( root, one.folder ), brought, nullptr, &site );
		out.add ( brought.data ( ), brought.count ( ) );

	}

	for ( const import_result& one : out )
		fine += one.fine && !one.folder ? 1 : 0;

	return fine;

}

stock::text content::origins_place ( const origin_run& run, const origin& one ) {

	stock::text root = stock::path_normalize ( run.site.root );
	stock::text usual = stock::path_join ( root, one.at );
	asset_id id;
	sidecar side;
	stock::text why;

	if ( one.id.empty ( ) || !ids_read ( one.id.get ( ), one.id.size ( ), id ) || ( os::file_exists ( usual ) && sidecars_load ( usual, side, why ) && side.id == id ) )
		return usual;

	const asset_record* found = run.site.base ? database_find ( *run.site.base, id ) : nullptr;

	return found ? stock::path_join ( root, found->path ) : usual;

}

void content::origins_one ( origin_run& run, int32_t index ) {

	origin one = run.book.rows [ index ];
	origin_stamp source = origins_stamp ( one.from );
	import_result made;

	if ( !run.done.add ( index ) )
		return;

	made.from = one.from;
	made.to = origins_place ( run, one );

	if ( !os::file_exists ( made.to ) || ( !run.named && ( source.size < 0 || ( source.size == one.source.size && source.modified == one.source.modified ) ) ) )
		return;

	made.kind = kinds_of ( made.to );
	ids_read ( one.id.get ( ), one.id.size ( ), made.id );

	if ( source.size < 0 ) {

		made.why = stock::writer ( ).add ( one.from ).add ( ", which " ).add ( stock::path_name ( made.to ) ).add ( " came from, is not there any more" ).take ( );
		run.plan.out.push ( made );

		return;

	}

	if ( importing_same ( made.from, made.to ) )
		made.left = import_left::SAME;
	else
		made.fine = origins_put ( run, one, made );

	if ( made.fine || made.left != import_left::NONE ) {

		one.source = source;

		if ( made.left != import_left::KEPT )
			one.own = origins_stamp ( made.to );

		stock::path_within ( made.to, stock::path_normalize ( run.site.root ), one.at );
		run.book.rows [ index ] = one;

	}

	stock::text from = made.from;
	stock::text to = made.to;
	bool sides = made.fine || made.left == import_left::SAME;

	run.plan.out.push ( made );

	if ( sides && ( made.kind == asset_kind::MAP || made.kind == asset_kind::MODEL ) )
		origins_beside ( run, from, to );

}

bool content::origins_put ( origin_run& run, origin& one, import_result& made ) {

	origin_stamp own = origins_stamp ( made.to );
	stock::list < uint8_t > bytes;
	bool changed = own.size != one.own.size || own.modified != one.own.modified;

	if ( changed && run.site.clash == import_clash::KEEP ) {

		made.left = import_left::KEPT;

		return false;

	}

	if ( changed && run.site.clash == import_clash::STOP ) {

		made.why = stock::writer ( ).add ( made.to ).add ( " was changed in the game too; clash=keep keeps it, clash=take takes the new one and puts yours in " PARCELS_REPLACED ).take ( );

		return false;

	}

	if ( os::file_load ( made.from, bytes ) != os::file_error::NONE ) {

		made.why = stock::writer ( ).add ( "cannot read " ).add ( made.from ).take ( );

		return false;

	}

	if ( ( changed && !parcels_set_aside ( stock::path_normalize ( run.site.root ), made.to ) ) || os::file_replace ( made.to, bytes.data ( ), bytes.count ( ), false ) != os::file_error::NONE ) {

		made.why = stock::writer ( ).add ( "cannot write " ).add ( made.to ).take ( );

		return false;

	}

	return true;

}

void content::origins_beside ( origin_run& run, const stock::text& from, const stock::text& to ) {

	stock::list < stock::text > beside;

	importing_sides ( from, beside );

	for ( const stock::text& name : beside ) {

		if ( name.find ( ".." ) >= 0 || name.find ( ":" ) >= 0 || name.starts ( "/" ) || run.plan.out.count ( ) >= IMPORTING_FILES_MOST )
			continue;

		import_result made;

		made.from = stock::path_normalize ( stock::path_join ( stock::path_parent ( from ), name ) );
		made.to = stock::path_join ( stock::path_parent ( to ), name );

		const int32_t* known = run.book.sources.find ( importing_folded ( made.from ) );

		if ( known && run.book.rows [ *known ].from == made.from && os::file_exists ( origins_place ( run, run.book.rows [ *known ] ) ) ) {

			origins_one ( run, *known );

			continue;

		}

		if ( !os::file_exists ( made.from ) || os::file_exists ( made.to ) || !importing_folders ( stock::path_parent ( made.to ) ) )
			continue;

		importing_copy ( made );
		run.plan.out.push ( made );

		if ( made.fine )
			origins_note ( run.book, stock::path_normalize ( run.site.root ), stock::text ( ), made );

	}

}

void content::origins_packed ( const origin_run& run, const stock::list < int32_t >& asked, stock::list < origin >& out ) {

	stock::group < stock::text > seen;

	for ( int32_t index : asked ) {

		const origin& one = run.book.rows [ index ];

		if ( !one.packed || !seen.add ( stock::writer ( ).add ( one.from ).letter ( '\n' ).add ( one.folder ).take ( ) ) )
			continue;

		origin_stamp source = origins_stamp ( one.from );

		if ( run.named || ( os::file_exists ( one.from ) && ( source.size < 0 || source.size != one.source.size || source.modified != one.source.modified ) ) )
			out.push ( one );

	}

}