#include "graphics/pictures/pictures.h"
#include "gpu/frames/frames.h"
#include "image/decoding/decoding.h"
#include "image/convert/convert.h"
#include "image/resize/resize.h"
#include "os/files/files/files.h"
#include "tools/profiler/marks/marks.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/paths/paths.h"

int32_t graphics::pictures_find ( picture_cache& cache, gpu::device on, const stock::text& path ) {

	cache.clock++;

	for ( int32_t at = 0; at < cache.slots.count ( ); at++ ) {

		if ( cache.slots [ at ].path == path ) {

			cache.slots [ at ].used = cache.clock;

			return cache.slots [ at ].failed ? -1 : at;

		}

	}

	if ( cache.slots.count ( ) >= PICTURES_MOST )
		return -1;

	picture_slot made;

	made.path = path;
	made.used = cache.clock;
	made.failed = !pictures_load ( path, PICTURES_SIDE, made.width, made.height, made.pixels );

	return pictures_slot ( cache, on, made );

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
	int32_t at = 0;

	while ( at < cache.slots.count ( ) && !( cache.slots [ at ].path == key ) )
		at++;

	if ( at == cache.slots.count ( ) ) {

		if ( path.empty ( ) || at >= PICTURES_MOST )
			return -1;

		picture_slot made;

		made.path = key;
		made.failed = !pictures_load ( whole, PICTURES_FULL_SIDE, made.width, made.height, made.pixels );
		pictures_slot ( cache, on, made );

	}

	cache.named.set ( path, at );

	return at;

}

int32_t graphics::pictures_made (picture_cache& cache, gpu::device on, const stock::text& key, int32_t side, picture_maker maker ) {

	stock::text named = stock::text ( stock::writer ( ).add ( key ).letter ( '@' ).number ( side ).get ( ) );

	cache.clock++;

	for ( int32_t at = 0; at < cache.slots.count ( ); at++ ) {

		if ( cache.slots [ at ].path == named ) {

			cache.slots [ at ].used = cache.clock;

			return cache.slots [ at ].failed ? -1 : at;

		}

	}

	if ( cache.slots.count ( ) >= PICTURES_MOST || !maker )
		return -1;

	picture_slot made;

	made.path = named;
	made.used = cache.clock;
	made.failed = side <= 0 || side > PICTURES_SIDE || !maker ( side, made.width, made.height, made.pixels ) || made.pixels.count ( ) != made.width * made.height * 4;

	return pictures_slot ( cache, on, made );

}

int32_t graphics::pictures_live ( picture_cache& cache, gpu::device on, const stock::text& key, int32_t width, int32_t height, const uint8_t* rgba, uint64_t version ) {

	if ( width <= 0 || height <= 0 || width > PICTURES_FULL_SIDE || height > PICTURES_FULL_SIDE || !rgba )
		return -1;

	int32_t bytes = width * height * 4;

	cache.clock++;

	for ( int32_t at = 0; at < cache.slots.count ( ); at++ ) {

		picture_slot& slot = cache.slots [ at ];

		if ( !( slot.path == key ) )
			continue;

		slot.used = cache.clock;

		if ( slot.version == version && !slot.failed )
			return at;

		if ( slot.width != width || slot.height != height || slot.failed ) {

			gpu::texture_destroy ( on, slot.texture );

			gpu::texture_desc desc;

			desc.pixels = gpu::format::RGBA8_UNORM;
			desc.width = width;
			desc.height = height;
			desc.name = "live picture";
			slot.texture = gpu::texture_make ( on, desc );
			slot.width = width;
			slot.height = height;
			slot.failed = slot.texture.value == 0;

		}

		slot.pixels.clear ( );
		slot.pixels.add ( rgba, bytes );
		slot.version = version;
		slot.waiting = !slot.failed;

		return slot.failed ? -1 : at;

	}

	if ( cache.slots.count ( ) >= PICTURES_MOST )
		return -1;

	picture_slot made;

	made.path = key;
	made.used = cache.clock;
	made.width = width;
	made.height = height;
	made.version = version;
	made.pixels.add ( rgba, bytes );

	return pictures_slot ( cache, on, made );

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

		int32_t width = 0;
		int32_t height = 0;
		stock::list < uint8_t > pixels;

		if ( !pictures_load ( key, full ? PICTURES_FULL_SIDE : PICTURES_SIDE, width, height, pixels ) )
			continue;

		if ( width != slot.width || height != slot.height || !slot.texture.value ) {

			if ( slot.texture.value )
				gpu::texture_destroy ( on, slot.texture );

			gpu::texture_desc desc;

			desc.pixels = gpu::format::RGBA8_UNORM;
			desc.width = width;
			desc.height = height;
			desc.name = "picture";
			slot.texture = gpu::texture_make ( on, desc );
			slot.width = width;
			slot.height = height;

		}

		slot.pixels = stock::move ( pixels );
		slot.failed = slot.texture.value == 0;
		slot.waiting = !slot.failed;
		slot.version++;
		done++;

	}

	return done;

}

int32_t graphics::pictures_slot ( picture_cache& cache, gpu::device on, picture_slot& made ) {

	if ( !made.failed ) {

		gpu::texture_desc desc;

		desc.pixels = gpu::format::RGBA8_UNORM;
		desc.width = made.width;
		desc.height = made.height;
		desc.name = "picture";
		made.texture = gpu::texture_make ( on, desc );
		made.failed = made.texture.value == 0;
		made.waiting = !made.failed;

	}

	cache.slots.push ( stock::move ( made ) );

	return cache.slots.back ( ).failed ? -1 : cache.slots.count ( ) - 1;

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

	if ( !os::file_exists ( path ) )
		image::decoding_split ( path, file, part );
	else
		file = path;

	if ( os::file_size ( file, size ) != os::file_error::NONE || size <= 0 || size > PICTURES_FILE_MOST || os::file_load ( file, bytes ) != os::file_error::NONE )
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

	for ( picture_slot& slot : cache.slots )
		if ( slot.texture.value )
			gpu::texture_destroy ( on, slot.texture );

	cache = picture_cache ( );

}