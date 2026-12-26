#include "graphics/packs/packs.h"
#include "content/packs/mounting/mounting.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "image/resize/resize.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::pack_care_names [ static_cast < int32_t > ( pack_care::COUNT ) ] = { "plain", "quick", "good", "best" };

bool graphics::packs_care_read ( const stock::text& name, pack_care& out ) {

	for ( int32_t i = 0; i < static_cast < int32_t > ( pack_care::COUNT ); i++ ) {

		if ( !( name == pack_care_names [ i ] ) )
			continue;

		out = static_cast < pack_care > ( i );

		return true;

	}

	return false;

}

stock::text graphics::packs_key ( const stock::list < uint8_t >& source, bool shown, models::material_packing how, pack_blocks blocks, float cut ) {

	uint64_t seed = static_cast < uint64_t > ( stock::clamp ( cut, 0.0f, 1.0f ) * 255.0f + 0.5f ) * 4096u + PACKS_VERSION * 32u + static_cast < uint64_t > ( blocks ) * 8u + static_cast < uint64_t > ( how ) * 2u + ( shown ? 1u : 0u );

	return stock::text ( stock::writer ( ).hex ( stock::hash_bytes ( source.data ( ), source.count ( ), seed ), 16 ).hex ( stock::hash_bytes ( source.data ( ), source.count ( ), ~seed ), 16 ).get ( ) );

}

stock::text graphics::packs_path ( const stock::text& folder, const stock::text& key ) {

	return stock::path_join ( folder, stock::text ( stock::writer ( ).add ( key ).add ( PACKS_ENDING ).get ( ) ) );

}

bool graphics::packs_open ( const stock::list < uint8_t >& source, bool shown, image::picture& out ) {

	image::picture read;
	stock::text why;

	if ( !image::decoding_read ( source.data ( ), source.count ( ), nullptr, read, why ) || !( shown ? image::convert_for_file ( read, image::layout::RGBA8, out ) : image::convert ( read, image::layout::RGBA8, out ) ) )
		return false;

	out.mips = read.mips;
	out.whole = read.whole;
	out.group = read.group;

	if ( shown )
		return image::recode ( out, true );

	out.srgb = false;

	return true;

}

bool graphics::packs_levels ( const image::picture& plain, stock::list < image::picture >& out, float cut ) {

	out.clear ( );

	if ( plain.empty ( ) || plain.width > PACKS_SIDE_MOST || plain.height > PACKS_SIDE_MOST )
		return false;

	if ( plain.mips == image::mip_way::NONE ) {

		out.push ( plain );

		return !out [ 0 ].empty ( );

	}

	if ( !image::mip_chain ( plain, image::filter::BOX, out ) || out.empty ( ) )
		return false;

	if ( plain.mips == image::mip_way::SHARP )
		image::mip_sharpen ( out );

	if ( plain.srgb )
		image::mip_spread ( out );

	if ( cut > 0.0f )
		image::mip_cover ( out, cut );

	return true;

}

graphics::pack_blocks graphics::packs_blocks ( const gpu::features& can, models::material_packing how ) {

	if ( can.compression_bc )
		return pack_blocks::PAIRS;

	if ( can.compression_astc && ( how == models::material_packing::FINE || !can.compression_etc2 ) )
		return pack_blocks::SQUARES;

	return can.compression_etc2 ? pack_blocks::HALVES : pack_blocks::COUNT;

}

image::block_kind graphics::packs_kind ( const image::picture& plain, models::material_packing how, pack_blocks blocks ) {

	bool halves = blocks == pack_blocks::HALVES;

	if ( blocks == pack_blocks::SQUARES )
		return image::block_kind::SQUARES;

	if ( how == models::material_packing::FINE && !halves )
		return image::block_kind::FINE;

	for ( int32_t y = 0; y < plain.height; y++ )
		for ( int32_t x = 0; x < plain.width; x++ )
			if ( plain.row ( y ) [ x * 4 + 3 ] != 255 )
				return halves ? image::block_kind::HALVES_ALPHA : image::block_kind::COLOR_ALPHA;

	return halves ? image::block_kind::HALVES : image::block_kind::COLOR;

}

int64_t graphics::packs_bytes ( const pack_head& head ) {

	int64_t total = 0;

	for ( int32_t level = 0; level < head.levels; level++ )
		total += image::packing_bytes ( static_cast < image::block_kind > ( head.kind ), stock::max ( 1, head.width >> level ), stock::max ( 1, head.height >> level ) );

	return total;

}

bool graphics::packs_ready ( const stock::list < image::picture >& levels, image::block_kind kind, pack_care care, packed_picture& out ) {

	out.head = pack_head ( );
	out.head.kind = static_cast < int32_t > ( kind );
	out.head.care = static_cast < int32_t > ( care );
	out.head.srgb = levels [ 0 ].srgb ? 1 : 0;
	out.head.width = levels [ 0 ].width;
	out.head.height = levels [ 0 ].height;
	out.head.levels = levels.count ( );
	out.bytes.resize ( static_cast < int32_t > ( packs_bytes ( out.head ) ) );

	return !out.bytes.empty ( );

}

void graphics::packs_band ( const stock::list < image::picture >& levels, const pack_band& which, packed_picture& into ) {

	const image::effort efforts [ static_cast < int32_t > ( pack_care::COUNT ) ] = { image::effort::QUICK, image::effort::QUICK, image::effort::GOOD, image::effort::BEST };

	image::packing_rows ( levels [ which.level ], static_cast < image::block_kind > ( into.head.kind ), efforts [ into.head.care ], which.row, which.rows, into.bytes.data ( ) + which.at );

}

bool graphics::packs_save ( const stock::text& folder, const stock::text& key, const packed_picture& from ) {

	stock::list < uint8_t > file;

	if ( !os::file_is_folder ( folder ) ) {

		if ( !os::folder_ready ( folder ) )
			return false;

		os::file_replace ( stock::path_join ( folder, ".gitignore" ), "*\n", 2 );

	}

	file.add ( reinterpret_cast < const uint8_t* > ( &from.head ), PACKS_HEAD_BYTES );
	file.add ( from.bytes.data ( ), from.bytes.count ( ) );

	return os::file_replace ( packs_path ( folder, key ), file ) == os::file_error::NONE;

}

bool graphics::packs_load ( const stock::text& folder, const stock::text& key, packed_picture& out ) {

	stock::list < uint8_t > file;

	if ( content::mounting_load ( packs_path ( folder, key ), file ) != os::file_error::NONE || file.count ( ) < PACKS_HEAD_BYTES )
		return false;

	stock::bytes_copy ( &out.head, file.data ( ), PACKS_HEAD_BYTES );

	const pack_head& head = out.head;

	if ( head.mark != PACKS_MARK || head.version != PACKS_VERSION || head.kind < 0 || head.kind >= static_cast < int32_t > ( image::block_kind::COUNT ) || head.width < 1 || head.height < 1 || head.width > PACKS_SIDE_MOST || head.height > PACKS_SIDE_MOST )
		return false;

	if ( ( head.levels != 1 && head.levels != image::mip_count ( head.width, head.height ) ) || packs_bytes ( head ) != file.count ( ) - PACKS_HEAD_BYTES )
		return false;

	out.bytes.clear ( );
	out.bytes.add ( file.data ( ) + PACKS_HEAD_BYTES, file.count ( ) - PACKS_HEAD_BYTES );

	return true;

}

bool graphics::packs_start ( pack_crew& crew, const stock::text& folder, pack_care care, int32_t threads ) {

	os::thread_settings how;

	how.name = "lathe packing";
	how.priority = os::thread_priority::LOW;
	crew.folder = folder;
	crew.care = care;
	crew.stopping = false;

	for ( int32_t i = 0; care != pack_care::PLAIN && i < stock::min ( threads, PACKS_THREADS_MOST ); i++ )
		if ( crew.threads [ crew.count ].start ( packs_work, &crew, how ) )
			crew.count++;

	return crew.count > 0;

}

void graphics::packs_stop ( pack_crew& crew ) {

	crew.guard.take ( );
	crew.stopping = true;
	crew.work.wake_all ( );
	crew.guard.give ( );

	for ( int32_t i = 0; i < crew.count; i++ )
		crew.threads [ i ].join ( );

	for ( pack_job* job : crew.jobs )
		stock::destroy ( job );

	crew.jobs.clear ( );
	crew.ended = stock::lookup ( );
	crew.count = 0;
	crew.left = 0;

}

bool graphics::packs_find ( const pack_crew& crew, const stock::text& key, packed_picture& out ) {

	return crew.care != pack_care::PLAIN && packs_load ( crew.folder, key, out ) && ( crew.count == 0 || out.head.care == static_cast < int32_t > ( crew.care ) );

}

void graphics::packs_ask ( pack_crew& crew, const stock::text& key, const stock::list < uint8_t >& source, bool shown, models::material_packing how, pack_blocks blocks, float cut ) {

	os::lock_hold held ( crew.guard );

	if ( stock::lookup_find ( crew.ended, stock::hash_bytes ( key.get ( ), key.size ( ) ) ) >= 0 )
		return;

	for ( const pack_job* job : crew.jobs )
		if ( job->key == key )
			return;

	pack_job* made = stock::create < pack_job > ( stock::memory_tag::ASSETS );

	made->key = key;
	made->source.add ( source.data ( ), source.count ( ) );
	made->shown = shown;
	made->how = how;
	made->blocks = blocks;
	made->cut = cut;
	crew.jobs.push ( made );
	crew.left++;
	crew.work.wake_all ( );

}

graphics::pack_step graphics::packs_step ( pack_crew& crew, const stock::text& key ) {

	os::lock_hold held ( crew.guard );

	for ( const pack_job* job : crew.jobs )
		if ( job->key == key )
			return job->step;

	int32_t ended = stock::lookup_find ( crew.ended, stock::hash_bytes ( key.get ( ), key.size ( ) ) );

	return ended < 0 ? pack_step::FAILED : static_cast < pack_step > ( ended );

}

void graphics::packs_wait ( pack_crew& crew ) {

	os::lock_hold held ( crew.guard );

	while ( crew.left > 0 && crew.count > 0 )
		crew.rest.wait ( crew.guard );

}

graphics::pack_job* graphics::packs_take ( pack_crew& crew, pack_band& band ) {

	for ( pack_job* job : crew.jobs ) {

		if ( job->step == pack_step::ASKED ) {

			job->step = pack_step::OPENING;
			band.rows = 0;

			return job;

		}

		if ( job->step != pack_step::PACKING || job->level >= job->levels.count ( ) )
			continue;

		const image::picture& level = job->levels [ job->level ];
		int32_t rows = ( level.height + 3 ) / 4;

		band.level = job->level;
		band.row = job->row;
		band.rows = stock::min ( PACKS_BAND_ROWS, rows - job->row );
		band.at = job->at;
		job->row += band.rows;
		job->busy++;

		if ( job->row >= rows ) {

			job->at += image::packing_bytes ( static_cast < image::block_kind > ( job->made.head.kind ), level.width, level.height );
			job->level++;
			job->row = 0;

		}

		return job;

	}

	return nullptr;

}

void graphics::packs_leave ( pack_crew& crew, pack_job& job, pack_step step ) {

	stock::lookup_set ( crew.ended, stock::hash_bytes ( job.key.get ( ), job.key.size ( ) ), static_cast < int32_t > ( step ) );
	crew.jobs.remove ( crew.jobs.find ( &job ) );
	stock::destroy ( &job );
	crew.left--;
	crew.finished.add ( 1 );
	crew.rest.wake_all ( );

}

void graphics::packs_begin ( pack_crew& crew, pack_job& job ) {

	image::picture plain;
	bool fine = packs_open ( job.source, job.shown, plain ) && packs_levels ( plain, job.levels, job.cut ) && packs_ready ( job.levels, packs_kind ( plain, job.how, job.blocks ), crew.care, job.made );

	crew.guard.take ( );
	job.step = pack_step::PACKING;
	job.source.clear ( );

	if ( !fine )
		packs_leave ( crew, job, pack_step::FAILED );

	crew.work.wake_all ( );
	crew.guard.give ( );

}

void graphics::packs_end ( pack_crew& crew, pack_job& job ) {

	bool saved = packs_save ( crew.folder, job.key, job.made );

	crew.guard.take ( );
	packs_leave ( crew, job, saved ? pack_step::DONE : pack_step::FAILED );
	crew.guard.give ( );

}

void graphics::packs_work ( void* given ) {

	pack_crew& crew = *static_cast < pack_crew* > ( given );

	crew.guard.take ( );

	while ( !crew.stopping ) {

		pack_band band;
		pack_job* job = packs_take ( crew, band );

		if ( !job ) {

			crew.work.wait ( crew.guard );

			continue;

		}

		crew.guard.give ( );

		if ( band.rows == 0 )
			packs_begin ( crew, *job );
		else
			packs_band ( job->levels, band, job->made );

		crew.guard.take ( );

		if ( band.rows == 0 )
			continue;

		job->busy--;

		if ( job->busy > 0 || job->level < job->levels.count ( ) )
			continue;

		crew.guard.give ( );
		packs_end ( crew, *job );
		crew.guard.take ( );

	}

	crew.guard.give ( );

}