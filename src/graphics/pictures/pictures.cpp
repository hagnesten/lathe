#include "graphics/pictures/pictures.h"
#include "gpu/frames/frames.h"
#include "image/decoding/decoding.h"
#include "image/convert/convert.h"
#include "image/resize/resize.h"
#include "content/packs/mounting/mounting.h"
#include "jobs/loops/loops.h"
#include "tools/profiler/marks/marks.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/paths/paths.h"

int32_t graphics::pictures_find ( picture_cache& cache, gpu::device on, const stock::text& path ) {

	int32_t at = pictures_known ( cache, path );

	if ( at < 0 ) {

		at = pictures_room ( cache, on, path );

		if ( at < 0 )
			return -1;

		picture_slot& made = cache.slots [ at ];

		if ( cache.background )
			cache.wanted.push ( path );
		else
			made.failed = !pictures_load ( path, PICTURES_SIDE, made.width, made.height, made.pixels ) || !pictures_texture ( on, made );

		made.loading = cache.background;

	}

	return cache.slots [ at ].loading || cache.slots [ at ].failed ? -1 : at;

}

int32_t graphics::pictures_full ( picture_cache& cache, gpu::device on, const stock::text& path, const stock::text& root ) {

	int32_t at = pictures_named ( cache, on, path, root );

	if ( at < 0 || cache.slots [ at ].failed )
		return -1;

	cache.slots [ at ].used = ++cache.clock;

	return at;

}

int32_t graphics::pictures_named ( picture_cache& cache, gpu::device on, const stock::text& path, const stock::text& root ) {

	if ( cache.named_root != root ) {

		cache.named.clear ( );
		cache.named_root = root;

	}

	if ( const int32_t* found = cache.named.find ( path ) )
		return *found;

	cache.resolved++;

	bool rooted = path.find ( ":" ) >= 0 || path.starts ( "/" ) || root.empty ( );
	stock::text whole = rooted ? path : stock::path_join ( root, path );
	stock::text key = stock::text ( stock::writer ( ).add ( "full:" ).add ( whole ).get ( ) );
	int32_t at = pictures_known ( cache, key );

	if ( at < 0 ) {

		at = path.empty ( ) ? -1 : pictures_room ( cache, on, key );

		if ( at < 0 )
			return -1;

		picture_slot& made = cache.slots [ at ];

		made.failed = !pictures_load ( whole, PICTURES_FULL_SIDE, made.width, made.height, made.pixels ) || !pictures_texture ( on, made );

	}

	cache.named.set ( path, at );

	return at;
}

int32_t graphics::pictures_made ( picture_cache& cache, gpu::device on, const stock::text& key, int32_t side, picture_maker maker ) {

	stock::text named = stock::text ( stock::writer ( ).add ( key ).letter ( '@' ).number ( side ).get ( ) );

	int32_t at = pictures_known ( cache, named );

	if ( at >= 0 )
		return cache.slots [ at ].failed ? -1 : at;

	at = maker ? pictures_room ( cache, on, named ) : -1;

	if ( at < 0 )
		return -1;

	picture_slot& made = cache.slots [ at ];

	made.failed = side <= 0 || side > PICTURES_SIDE || !maker ( side, made.width, made.height, made.pixels ) || made.pixels.count ( ) != made.width * made.height * 4 || !pictures_texture ( on, made );

	return made.failed ? -1 : at;

}

int32_t graphics::pictures_live ( picture_cache& cache, gpu::device on, const stock::text& key, int32_t width, int32_t height, const uint8_t* rgba, uint64_t version ) {

	if ( width <= 0 || height <= 0 || width > PICTURES_FULL_SIDE || height > PICTURES_FULL_SIDE || !rgba )
		return -1;

	int32_t at = pictures_known ( cache, key );

	if ( at < 0 )
		at = pictures_room ( cache, on, key );

	if ( at < 0 )
		return -1;

	picture_slot& slot = cache.slots [ at ];

	if ( slot.texture.value && slot.version == version && !slot.failed )
		return at;

	stock::list < uint8_t > pixels;

	pixels.add ( rgba, width * height * 4 );
	slot.version = version;

	return pictures_fill ( on, slot, width, height, stock::move ( pixels ) ) ? at : -1;

}

int32_t graphics::pictures_reload ( picture_cache& cache, gpu::device on, const stock::text& path ) {

	stock::text wanted = stock::path_normalize ( path );
	int32_t done = 0;

	if ( wanted.empty ( ) )
		return 0;

	for ( picture_slot& slot : cache.slots ) {

		bool full = slot.path.starts ( "full:" );
		stock::text key = full ? slot.path.part ( 5, slot.path.size ( ) - 5 ) : slot.path;
		stock::text file;
		stock::text part;

		image::decoding_split ( key, file, part );

		if ( !( stock::path_normalize ( key ) == wanted ) && !( stock::path_normalize ( file ) == wanted ) )
			continue;

		if ( cache.background && !full ) {

			if ( !cache.wanted.has ( slot.path ) )
				cache.wanted.push ( slot.path );

			slot.loading = true;
			done++;

			continue;

		}

		int32_t width = 0;
		int32_t height = 0;
		stock::list < uint8_t > pixels;

		if ( !pictures_load ( key, full ? PICTURES_FULL_SIDE : PICTURES_SIDE, width, height, pixels ) )
			continue;

		pictures_fill ( on, slot, width, height, stock::move ( pixels ) );
		slot.version++;
		done++;

	}

	return done;

}

int32_t graphics::pictures_known ( picture_cache& cache, const stock::text& key ) {

	const int32_t* at = cache.places.find ( key );

	cache.clock++;

	if ( !at )
		return -1;

	cache.slots [ *at ].used = cache.clock;

	return *at;

}

int32_t graphics::pictures_room ( picture_cache& cache, gpu::device on, const stock::text& key ) {

	int32_t at = -1;

	if ( cache.slots.count ( ) < PICTURES_MOST ) {

		at = cache.slots.count ( );
		cache.slots.push ( picture_slot ( ) );

	} else {

		for ( int32_t i = 0; i < cache.slots.count ( ); i++ )
			if ( !cache.slots [ i ].loading && cache.slots [ i ].used <= cache.shown_before && ( at < 0 || cache.slots [ i ].used < cache.slots [ at ].used ) )
				at = i;

		if ( at < 0 )
			return -1;

		if ( cache.slots [ at ].texture.value )
			gpu::texture_destroy ( on, cache.slots [ at ].texture );

		cache.places.remove ( cache.slots [ at ].path );
		cache.named.clear ( );
		cache.given_away++;
		cache.slots [ at ] = picture_slot ( );

	}

	cache.slots [ at ].path = key;
	cache.slots [ at ].used = cache.clock;
	cache.places.set ( key, at );

	return at;

}

bool graphics::pictures_texture ( gpu::device on, picture_slot& slot ) {

	gpu::texture_desc desc;

	if ( slot.texture.value )
		gpu::texture_destroy ( on, slot.texture );

	desc.pixels = gpu::format::RGBA8_UNORM;
	desc.width = slot.width;
	desc.height = slot.height;
	desc.name = "picture";
	slot.texture = gpu::texture_make ( on, desc );
	slot.waiting = slot.texture.value != 0;

	return slot.waiting;

}

bool graphics::pictures_fill ( gpu::device on, picture_slot& slot, int32_t width, int32_t height, stock::list < uint8_t >&& pixels ) {

	bool fits = slot.texture.value && slot.width == width && slot.height == height;

	slot.width = width;
	slot.height = height;
	slot.pixels = stock::move ( pixels );
	slot.waiting = true;
	slot.failed = !fits && !pictures_texture ( on, slot );

	return !slot.failed;

}

void graphics::pictures_batch ( picture_cache& cache, gpu::device on ) {

	if ( cache.loader && cache.loader->finished.load ( ) != 0 )
		pictures_batch_take ( cache, on );

	if ( cache.loader || cache.wanted.empty ( ) )
		return;

	int32_t count = stock::min ( cache.wanted.count ( ), PICTURES_BATCH );
	os::thread_settings how;

	cache.loader = stock::create < picture_loader > ( stock::memory_tag::ASSETS );
	cache.loader->batch.resize ( count );

	for ( picture_load& load : cache.loader->batch ) {

		load.path = cache.wanted.back ( );
		cache.wanted.pop ( );

	}

	how.name = "lathe pictures";

	if ( !cache.loader->worker.start ( pictures_batch_run, cache.loader, how ) )
		pictures_batch_run ( cache.loader );

}

void graphics::pictures_batch_run ( void* given ) {

	picture_loader& loader = *static_cast < picture_loader* > ( given );
	jobs::pool on;

	on.start ( );
	jobs::parallel_for ( on, loader.batch.count ( ), 1, [ & ] ( const jobs::piece& part ) {

		picture_load& load = loader.batch [ static_cast < int32_t > ( part.index ) ];

		load.fine = pictures_load ( load.path, PICTURES_SIDE, load.width, load.height, load.pixels );

	} );
	on.stop ( );
	loader.finished.store ( 1 );

}

void graphics::pictures_batch_take ( picture_cache& cache, gpu::device on ) {

	for ( int32_t i = 0; i < PICTURES_TAKEN_A_FRAME && !cache.loader->batch.empty ( ); i++ ) {

		picture_load load = stock::move ( cache.loader->batch.back ( ) );
		const int32_t* at = cache.places.find ( load.path );

		cache.loader->batch.pop ( );

		if ( !at )
			continue;

		picture_slot& slot = cache.slots [ *at ];

		slot.loading = cache.wanted.has ( load.path );
		slot.failed = !slot.texture.value;

		if ( load.fine )
			pictures_fill ( on, slot, load.width, load.height, stock::move ( load.pixels ) );

	}

	if ( !cache.loader->batch.empty ( ) )
		return;

	cache.loader->worker.join ( );
	stock::destroy ( cache.loader );
	cache.loader = nullptr;

}

bool graphics::pictures_load ( const stock::text& path, int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba ) {

	tools::mark_scope loading ( tools::marks_text ( path ), tools::mark_group::LOAD );
	stock::list < uint8_t > bytes;
	int64_t size = 0;
	image::picture read;
	image::picture plain;
	stock::text file;
	stock::text part;
	stock::text why;

	if ( !content::mounting_exists ( path ) )
		image::decoding_split ( path, file, part );
	else
		file = path;

	if ( content::mounting_size ( file, size ) != os::file_error::NONE || size <= 0 || size > PICTURES_FILE_MOST || content::mounting_load ( file, bytes ) != os::file_error::NONE )
		return false;

	if ( !image::decoding_read ( bytes.data ( ), bytes.count ( ), part.get ( ), read, why ) || read.empty ( ) || !image::convert_for_file ( read, image::layout::RGBA8, plain ) )
		return false;

	width = plain.width;
	height = plain.height;

	if ( width > side || height > side ) {

		float scale = static_cast < float > ( side ) / static_cast < float > ( stock::max ( width, height ) );
		image::picture smaller;

		width = stock::max ( 1, static_cast < int32_t > ( static_cast < float > ( width ) * scale + 0.5f ) );
		height = stock::max ( 1, static_cast < int32_t > ( static_cast < float > ( height ) * scale + 0.5f ) );

		if ( !image::resize ( plain, width, height, image::filter::BOX, smaller ) )
			return false;

		plain = stock::move ( smaller );

	}

	rgba.clear ( );
	rgba.add ( plain.pixels, static_cast < int32_t > ( plain.bytes ( ) ) );

	return true;

}

bool graphics::pictures_upload ( picture_cache& cache, gpu::device on, gpu::commands list ) {

	bool fine = true;

	cache.shown_before = cache.shown;
	cache.shown = cache.clock;
	pictures_batch ( cache, on );

	for ( picture_slot& slot : cache.slots ) {

		if ( !slot.waiting )
			continue;

		int64_t bytes = static_cast < int64_t > ( slot.width ) * slot.height * 4;
		gpu::upload_slice room = gpu::upload ( on, bytes );

		if ( !room.write ) {

			slot.failed = true;
			slot.waiting = false;
			fine = false;

			continue;

		}

		stock::bytes_copy ( room.write, slot.pixels.data ( ), bytes );

		gpu::texture_copy region;

		region.buffer_offset = room.offset;
		region.row_pixels = slot.width;
		region.rows = slot.height;
		region.width = slot.width;
		region.height = slot.height;
		fine = gpu::copy_to_texture ( list, room.from, slot.texture, region ) && fine;
		slot.waiting = false;
		slot.pixels.clear ( );

	}

	return fine;

}

void graphics::pictures_stop ( picture_cache& cache, gpu::device on ) {

	if ( cache.loader ) {

		cache.loader->worker.join ( );
		stock::destroy ( cache.loader );

	}

	for ( picture_slot& slot : cache.slots )
		if ( slot.texture.value )
			gpu::texture_destroy ( on, slot.texture );

	cache = picture_cache ( );

}