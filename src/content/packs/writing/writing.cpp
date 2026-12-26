#include "content/packs/writing/writing.h"
#include "content/cooking/serving/serving.h"
#include "jobs/loops/loops.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/codecs/pressing/pressing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

bool content::billet_write ( const stock::text& to, stock::list < billet_source >& files, const billet* below, billet_report& report, stock::text& why, const stock::text& part ) {

	stock::text unfinished = stock::writer ( ).add ( to ).add ( ".part" ).take ( );
	os::file out;
	jobs::pool on;
	os::file_error made = out.open ( unfinished, os::file_mode::CREATE );

	report = billet_report ( );

	if ( made != os::file_error::NONE )
		return billet_say ( why, "cannot write ", unfinished, made );

	on.start ( );

	bool fine = billet_write_open ( out, on, to, files, below, report, why, part );

	on.stop ( );
	out.close ( );

	if ( fine )
		made = os::file_rename ( unfinished, to, true );

	if ( fine && made == os::file_error::NONE )
		return true;

	os::file_remove ( unfinished );

	return fine ? billet_say ( why, "cannot write ", to, made ) : false;

}

bool content::billet_write_open ( os::file& out, jobs::pool& on, const stock::text& to, stock::list < billet_source >& files, const billet* below, billet_report& report, stock::text& why, const stock::text& part ) {

	billet_list list;
	uint64_t turns [ 256 ];
	uint8_t head [ BILLET_HEAD ] = { };
	stock::table < uint64_t, int32_t > known;
	stock::group < stock::text > there;
	int64_t at = BILLET_HEAD;

	billet_turns ( turns );
	list.below = below ? below->list.hash : 0;
	stock::sort_stable ( files, [ ] ( const billet_source& a, const billet_source& b ) { return a.path < b.path; } );

	for ( billet_source& one : files ) {

		os::file_error looked = os::file_size ( one.file, one.size );

		if ( looked != os::file_error::NONE )
			return billet_say ( why, "cannot read ", one.file, looked );

		if ( !one.lent && ( !billet_path_fits ( one.path ) || !there.add ( billet_key ( one.path ) ) ) )
			return billet_say ( why, "a file needs a place of its own inside the game: ", one.path, os::file_error::NONE );

	}

	os::file_error put = out.write ( head, BILLET_HEAD );

	for ( int32_t from = 0; from < files.count ( ) && put == os::file_error::NONE; ) {

		stock::list < billet_work > works;
		int32_t end = from;
		int64_t taken = 0;

		while ( end < files.count ( ) && ( end == from || taken + files [ end ].size <= BILLET_BATCH_BYTES ) )
			taken += files [ end++ ].size;

		works.resize ( end - from );
		jobs::parallel_for ( on, works.count ( ), 1, [ & ] ( const jobs::piece& some ) {

			for ( int64_t i = some.begin; i < some.end; i++ )
				billet_prepare ( files [ from + static_cast < int32_t > ( i ) ], below, turns, works [ static_cast < int32_t > ( i ) ] );

		} );

		for ( int32_t i = 0; i < works.count ( ) && put == os::file_error::NONE; i++ ) {

			billet_work& work = works [ i ];
			const billet_source& source = files [ from + i ];
			const billet_entry* before = billet_find_below ( below, source.path, part );

			if ( !work.why.empty ( ) ) {

				why = stock::writer ( ).add ( "cannot read " ).add ( source.file ).add ( ": " ).add ( work.why ).take ( );

				return false;

			}

			if ( work.error != os::file_error::NONE )
				return billet_say ( why, "cannot read ", source.file, work.error );

			if ( source.lent ) {

				for ( billet_piece& piece : work.pieces ) {

					if ( piece.block.packed == 0 || known.find ( piece.block.first ) || put != os::file_error::NONE )
						continue;

					piece.block.from = at;
					at += piece.block.packed;
					put = out.write ( piece.packed.data ( ), piece.packed.count ( ) );
					known.set ( piece.block.first, list.blocks.count ( ) );
					list.blocks.push ( piece.block );
					report.blocks++;

				}

				continue;

			}

			report.files++;
			report.raw += work.size;

			billet_size& weight = report.sizes.push ( billet_size { source.path, work.size, 0 } );

			for ( const billet_piece& piece : work.pieces )
				weight.packed += piece.stored;

			if ( before && before->hash == work.hash && before->size == work.size && before->id == source.id )
				continue;

			billet_entry entry;

			entry.path = source.path;
			entry.id = source.id;
			entry.hash = work.hash;
			entry.size = work.size;
			entry.first = list.blocks.count ( );
			entry.count = work.pieces.count ( );
			report.changed++;

			for ( billet_piece& piece : work.pieces ) {

				const int32_t* same = known.find ( piece.block.first );

				if ( same && list.blocks [ *same ].second == piece.block.second ) {

					billet_block again = list.blocks [ *same ];

					list.blocks.push ( again );
					report.shared++;

					continue;

				}

				if ( piece.block.packed > 0 ) {

					piece.block.from = at;
					at += piece.block.packed;
					put = out.write ( piece.packed.data ( ), piece.packed.count ( ) );
					known.set ( piece.block.first, list.blocks.count ( ) );
					report.blocks++;

				} else
					report.shared++;

				list.blocks.push ( piece.block );

				if ( put != os::file_error::NONE )
					break;

			}

			list.entries.push ( stock::move ( entry ) );

		}

		from = end;

	}

	stock::group < stock::text > left_out;

	for ( const billet* under = below; under; under = under->below ) {

		if ( !( under->part == part ) )
			continue;

		for ( const billet_entry& entry : under->list.entries ) {

			stock::text key = billet_key ( entry.path );
			const billet_entry* now = billet_find_below ( below, entry.path, part );

			if ( !now || there.has ( key ) || !left_out.add ( key ) )
				continue;

			billet_entry gone;

			gone.path = entry.path;
			gone.gone = true;
			list.entries.push ( stock::move ( gone ) );
			report.gone++;

		}

	}

	stock::list < uint8_t > listed;

	billet_list_write ( list, at, listed, head );
	report.written = at + listed.count ( );

	if ( put == os::file_error::NONE )
		put = out.write ( listed.data ( ), listed.count ( ) );

	if ( put == os::file_error::NONE )
		put = out.write_at ( 0, head, BILLET_HEAD );

	return put == os::file_error::NONE || billet_say ( why, "cannot write ", to, put );

}

void content::billet_prepare ( const billet_source& from, const billet* below, const uint64_t* turns, billet_work& out ) {

	stock::list < uint8_t > bytes;

	out.error = from.whole ? os::file_load ( from.file, bytes ) : serving_load ( from.file, bytes, &out.why );
	out.hash = stock::hash_bytes ( bytes.data ( ), bytes.count ( ) );
	out.size = bytes.count ( );

	for ( int32_t at = 0; at < bytes.count ( ); ) {

		billet_piece& piece = out.pieces.push ( billet_piece ( ) );
		int32_t raw = billet_cut ( bytes.data ( ) + at, bytes.count ( ) - at, turns );
		uint32_t packed = 0;
		billet under;

		piece.block.first = billet_hash ( bytes.data ( ) + at, raw, piece.block.second );
		piece.block.raw = static_cast < uint32_t > ( raw );
		under.below = below;

		if ( !below || !billet_block_at ( under, piece.block, packed ) ) {

			stock::press_block ( bytes.data ( ) + at, raw, piece.packed );

			if ( piece.packed.count ( ) >= raw ) {

				piece.packed.clear ( );
				piece.packed.add ( bytes.data ( ) + at, raw );

			}

			piece.block.packed = static_cast < uint32_t > ( piece.packed.count ( ) );

		}

		piece.stored = piece.block.packed > 0 ? piece.block.packed : packed;
		at += raw;

	}

}

const content::billet_entry* content::billet_find_below ( const billet* below, const stock::text& path, const stock::text& part ) {

	for ( const billet* under = below; under; under = under->below ) {

		const billet_entry* found = under->part == part ? billet_find ( *under, path ) : nullptr;

		if ( found )
			return found->gone ? nullptr : found;

	}

	return nullptr;

}

void content::billet_report_add ( const billet_report& one, billet_report& out ) {

	out.files += one.files;
	out.changed += one.changed;
	out.gone += one.gone;
	out.raw += one.raw;
	out.written += one.written;
	out.blocks += one.blocks;
	out.shared += one.shared;
	out.sizes.add ( one.sizes.data ( ), one.sizes.count ( ) );

}

bool content::billet_say ( stock::text& why, const char* what, const stock::text& path, os::file_error error ) {

	stock::writer out;

	out.add ( what ).add ( path );

	if ( error != os::file_error::NONE )
		out.add ( ": " ).add ( os::file_error_name ( error ) );

	why = out.take ( );

	return false;

}