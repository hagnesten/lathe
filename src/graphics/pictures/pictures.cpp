#include "graphics/pictures/pictures.h"
#include "graphics/boards/boards.h"
#include "graphics/sprites/sprites.h"
#include "graphics/glimpses/glimpses.h"
#include "gpu/frames/frames.h"
#include "image/decoding/decoding.h"
#include "ink/svg/svg.h"
#include "image/convert/convert.h"
#include "image/resize/resize.h"
#include "content/kinds/kinds.h"
#include "content/packs/mounting/mounting.h"
#include "films/files/reading/reading.h"
#include "jobs/loops/loops.h"
#include "os/threading/address_wait/address_wait.h"
#include "tools/profiler/marks/marks.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/paths/paths.h"

void graphics::pictures_owner_begin ( picture_cache& cache, const void* given, bool taking ) {

	int32_t at = -1;

	for ( int32_t i = 0; i < cache.owners.count ( ); i++ )
		if ( cache.owners [ i ].given == given )
			at = i;

	for ( int32_t i = 0; at < 0 && taking && i < cache.owners.count ( ); i++ ) {

		if ( cache.owners [ i ].used > cache.shown_before )
			continue;

		at = i;
		cache.owners [ i ] = picture_owner ( );
		cache.given_away++;

	}

	if ( at < 0 && taking ) {

		at = cache.owners.count ( );
		cache.owners.push ( picture_owner ( ) );

	}

	cache.owner = stock::max ( at, 0 );

	if ( !taking )
		return;

	cache.owners [ at ].given = given;
	cache.owners [ at ].used = ++cache.clock;

}

void graphics::pictures_owner_end ( picture_cache& cache ) {

	cache.owner = 0;

}

void graphics::pictures_owner_show ( picture_cache& cache, const stock::text& name ) {

	if ( cache.owner == 0 || pictures_owner_shows ( cache, name ) )
		return;

	cache.owners [ cache.owner ].names.push ( name );
	cache.given_away++;

}

bool graphics::pictures_owner_shows ( const picture_cache& cache, const stock::text& name ) {

	return cache.owner > 0 && cache.owners [ cache.owner ].names.has ( name );

}

stock::text graphics::pictures_owner_name ( const picture_cache& cache, const stock::text& name ) {

	return cache.owner == 0 ? name : stock::writer ( ).add ( name ).letter ( PICTURES_OWNER_MARK ).number ( cache.owner ).take ( );

}

stock::text graphics::pictures_owner_file ( const stock::text& name ) {

	for ( int32_t i = name.size ( ) - 1; i > 0; i-- )
		if ( name.get ( ) [ i ] == PICTURES_OWNER_MARK )
			return name.part ( 0, i );

	return name;

}

stock::text graphics::pictures_sized_key ( const stock::text& path, int32_t side ) {

	return side == PICTURES_SIDE ? path : stock::writer ( ).add ( path ).letter ( PICTURES_SIDE_MARK ).number ( side ).take ( );

}

stock::text graphics::pictures_sized_file ( const stock::text& key, int32_t& side ) {

	int64_t read = 0;

	side = PICTURES_SIDE;

	for ( int32_t i = key.size ( ) - 1; i > 0; i-- ) {

		if ( key.get ( ) [ i ] != PICTURES_SIDE_MARK )
			continue;

		for ( int32_t digit = i + 1; digit < key.size ( ) && read <= PICTURES_SIDE_MOST; digit++ )
			read = read * 10 + key.get ( ) [ digit ] - '0';

		side = static_cast < int32_t > ( stock::clamp ( read, static_cast < int64_t > ( 1 ), static_cast < int64_t > ( PICTURES_SIDE_MOST ) ) );

		return key.part ( 0, i );

	}

	return key;

}

int32_t graphics::pictures_find ( picture_cache& cache, gpu::device on, const stock::text& path, int32_t side ) {

	int32_t wanted = stock::clamp ( side, 1, PICTURES_SIDE_MOST );
	stock::text key = pictures_sized_key ( path, wanted );
	int32_t at = pictures_known ( cache, key );

	if ( at < 0 ) {

		at = pictures_room ( cache, on, key );

		if ( at < 0 )
			return -1;

		picture_slot& made = cache.slots [ at ];

		if ( cache.background )
			pictures_want ( cache, made );
		else
			made.failed = !pictures_load ( path, wanted, made.width, made.height, made.pixels, &made.problem, &made.uses ) || !pictures_share ( cache, on, made, made.width, made.height, stock::move ( made.pixels ) );

	}

	return cache.slots [ at ].loading || cache.slots [ at ].failed ? -1 : at;

}

int32_t graphics::pictures_find_shown ( picture_cache& cache, gpu::device on, const stock::text& path, int32_t side ) {

	if ( path.starts ( PICTURES_FULL_KEY ) ) {

		int32_t whole = pictures_known ( cache, path );

		return whole < 0 || cache.slots [ whole ].loading || cache.slots [ whole ].failed ? -1 : whole;

	}

	int32_t at = pictures_find ( cache, on, path, side );

	if ( at >= 0 && !cache.sides.has ( side ) ) {

		if ( cache.sides.count ( ) >= PICTURES_SIDES_KEPT )
			cache.sides.remove ( 0 );

		cache.sides.push ( side );

	}

	for ( int32_t i = cache.sides.count ( ) - 1; at < 0 && i >= 0; i-- ) {

		int32_t other = pictures_known ( cache, pictures_sized_key ( path, cache.sides [ i ] ) );

		if ( other >= 0 && !cache.slots [ other ].loading && !cache.slots [ other ].failed )
			at = other;

	}

	return at;

}

int32_t graphics::pictures_full ( picture_cache& cache, gpu::device on, const stock::text& path, const stock::text& root ) {

	int32_t at = pictures_named ( cache, on, path, root );

	if ( at < 0 || cache.slots [ at ].failed )
		return -1;

	cache.slots [ at ].used = ++cache.clock;

	return at;

}

stock::text graphics::pictures_full_key ( const stock::text& path, const stock::text& root ) {

	return stock::text ( stock::writer ( ).add ( PICTURES_FULL_KEY ).add ( stock::path_join ( root, path ) ).get ( ) );

}

stock::text graphics::pictures_file ( const stock::text& full_key ) {

	int32_t front = stock::length ( PICTURES_FULL_KEY );

	return pictures_owner_file ( full_key.part ( front, full_key.size ( ) - front ) );

}

void graphics::pictures_speak ( picture_cache& cache, const content::spoken_files* files ) {

	cache.spoken = files;

	if ( !files || ( cache.spoken_last == files && cache.spoken_version == files->version ) )
		return;

	cache.spoken_last = files;
	cache.spoken_version = files->version;
	cache.given_away++;

}

int32_t graphics::pictures_named ( picture_cache& cache, gpu::device on, const stock::text& given, const stock::text& root ) {

	stock::text path = given;

	if ( pictures_owner_shows ( cache, given ) )
		path = pictures_owner_name ( cache, given );
	else if ( cache.spoken )
		path = content::speaking_place ( *cache.spoken, given );

	if ( cache.named_root != root ) {

		cache.named.clear ( );
		cache.named_root = root;

	}

	if ( const int32_t* found = cache.named.find ( path ) )
		return *found;

	cache.resolved++;

	stock::text key = pictures_full_key ( path, root );
	stock::text whole = pictures_file ( key );
	int32_t at = pictures_known ( cache, key );

	if ( at < 0 ) {

		picture_load taken;
		content::held_state held = path.empty ( ) ? content::held_state::ABSENT : pictures_take ( cache, whole, taken );

		if ( held == content::held_state::WAITING )
			return -1;

		at = path.empty ( ) ? -1 : pictures_room ( cache, on, key );

		if ( at < 0 )
			return -1;

		picture_slot& made = cache.slots [ at ];

		if ( !taken.fine )
			taken.fine = pictures_load ( whole, PICTURES_FULL_SIDE, taken.width, taken.height, taken.pixels, &taken.why );

		made.width = taken.width;
		made.height = taken.height;
		made.pixels = stock::move ( taken.pixels );
		made.held = held == content::held_state::READY;
		made.problem = stock::move ( taken.why );
		made.failed = !taken.fine || !pictures_texture ( cache, on, made );
		pictures_ink ( made );
		pictures_settle ( cache, on, made );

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

	made.failed = side <= 0 || side > PICTURES_SIDE || !maker ( side, made.width, made.height, made.pixels ) || made.pixels.count ( ) != made.width * made.height * 4 || !pictures_texture ( cache, on, made );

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

	return pictures_fill ( cache, on, slot, width, height, stock::move ( pixels ) ) ? at : -1;

}

int32_t graphics::pictures_live_pieces ( picture_cache& cache, gpu::device on, const stock::text& key, int32_t width, int32_t height, stock::list < live_piece >&& pieces ) {

	if ( width <= 0 || height <= 0 || width > PICTURES_FULL_SIDE || height > PICTURES_FULL_SIDE )
		return -1;

	int32_t at = pictures_known ( cache, key );

	if ( at < 0 )
		at = pictures_room ( cache, on, key );

	if ( at < 0 )
		return -1;

	picture_slot& slot = cache.slots [ at ];
	bool fits = slot.texture.value && slot.width == width && slot.height == height;

	slot.width = width;
	slot.height = height;
	slot.live = true;
	slot.hulls = hull_shelf ( );

	if ( slot.spot.page >= 0 )
		cache.layout++;

	pages_give_back ( cache.shared, slot.spot );
	slot.failed = !fits && !pictures_texture ( cache, on, slot );
	slot.waiting = false;
	slot.pieces = stock::move ( pieces );

	return slot.failed ? -1 : at;

}

int32_t graphics::pictures_reload ( picture_cache& cache, gpu::device on, const stock::text& path ) {

	stock::text wanted = stock::path_normalize ( path );
	int32_t done = 0;

	if ( wanted.empty ( ) )
		return 0;

	for ( picture_slot& slot : cache.slots ) {

		bool full = slot.path.starts ( PICTURES_FULL_KEY );
		int32_t side = PICTURES_FULL_SIDE;
		stock::text key = full ? pictures_file ( slot.path ) : pictures_sized_file ( slot.path, side );
		stock::text file;
		stock::text part;

		image::decoding_split ( key, file, part );

		if ( !( stock::path_normalize ( key ) == wanted ) && !( stock::path_normalize ( file ) == wanted ) && !slot.uses.has ( wanted ) && !pictures_uses ( file, part, wanted ) )
			continue;

		if ( cache.background && !full ) {

			pictures_want ( cache, slot );
			done++;

			continue;

		}

		int32_t width = 0;
		int32_t height = 0;
		stock::list < uint8_t > pixels;

		if ( !pictures_load ( key, side, width, height, pixels, nullptr, &slot.uses ) )
			continue;

		if ( full ) {

			pictures_fill ( cache, on, slot, width, height, stock::move ( pixels ) );
			pictures_ink ( slot );
			pictures_settle ( cache, on, slot );

		} else {

			pictures_share ( cache, on, slot, width, height, stock::move ( pixels ) );

		}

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

content::held_state graphics::pictures_take ( picture_cache& cache, const stock::text& whole, picture_load& out ) {

	void* data = nullptr;
	content::held_state held = content::holding_take ( whole, data, cache.patient );

	if ( data ) {

		picture_load* taken = static_cast < picture_load* > ( data );

		out = stock::move ( *taken );
		stock::destroy ( taken );

	}

	return held;

}

void graphics::pictures_follow ( picture_cache& cache, gpu::device on ) {

	int64_t changes = content::holding_changes ( );

	for ( int32_t i = 0; changes != cache.held_seen && i < cache.slots.count ( ); i++ ) {

		picture_slot& slot = cache.slots [ i ];

		if ( !slot.path.starts ( PICTURES_FULL_KEY ) )
			continue;

		stock::text whole = pictures_file ( slot.path );
		content::held_state held = content::holding_state ( whole );

		if ( held == content::held_state::READY && !slot.failed )
			content::holding_settle ( whole );

		slot.spare = held == content::held_state::ABSENT && ( slot.held || slot.spare );
		slot.held = held != content::held_state::ABSENT;

	}

	if ( changes != cache.held_seen )
		cache.given_away++;

	cache.held_seen = changes;

	for ( int32_t i = 0; i < cache.slots.count ( ); i++ )
		if ( cache.slots [ i ].spare && cache.slots [ i ].used <= cache.shown_before )
			pictures_free ( cache, on, i );

}

void graphics::pictures_free ( picture_cache& cache, gpu::device on, int32_t at ) {

	if ( cache.slots [ at ].cell >= 0 )
		cache.cells.push ( cache.slots [ at ].cell );
	else if ( cache.slots [ at ].texture.value )
		gpu::texture_destroy ( on, cache.slots [ at ].texture );

	pages_give_back ( cache.shared, cache.slots [ at ].spot );
	cache.places.remove ( cache.slots [ at ].path );
	cache.named.clear ( );
	cache.given_away++;
	cache.slots [ at ] = picture_slot ( );

}

int32_t graphics::pictures_room ( picture_cache& cache, gpu::device on, const stock::text& key ) {

	int32_t at = -1;

	for ( int32_t i = 0; at < 0 && i < cache.slots.count ( ); i++ )
		if ( cache.slots [ i ].path.empty ( ) )
			at = i;

	if ( at >= 0 ) {

		cache.slots [ at ] = picture_slot ( );

	} else if ( cache.slots.count ( ) < PICTURES_MOST ) {

		at = cache.slots.count ( );
		cache.slots.push ( picture_slot ( ) );

	} else {

		for ( int32_t i = 0; i < cache.slots.count ( ); i++ )
			if ( !cache.slots [ i ].loading && cache.slots [ i ].used <= cache.shown_before && ( at < 0 || cache.slots [ i ].used < cache.slots [ at ].used ) )
				at = i;

		if ( at < 0 )
			return -1;

		pictures_free ( cache, on, at );

	}

	cache.slots [ at ].path = key;
	cache.slots [ at ].used = cache.clock;
	cache.places.set ( key, at );

	return at;

}

bool graphics::pictures_texture ( picture_cache& cache, gpu::device on, picture_slot& slot ) {

	gpu::texture_desc desc;

	if ( slot.texture.value )
		gpu::texture_destroy ( on, slot.texture );

	desc.pixels = gpu::format::RGBA8_UNORM;
	desc.width = slot.width;
	desc.height = slot.height;
	desc.name = "picture";
	slot.texture = gpu::texture_make ( on, desc );
	cache.textures++;
	slot.waiting = slot.texture.value != 0;

	return slot.waiting;

}

bool graphics::pictures_fill ( picture_cache& cache, gpu::device on, picture_slot& slot, int32_t width, int32_t height, stock::list < uint8_t >&& pixels ) {

	bool fits = slot.texture.value && slot.width == width && slot.height == height;

	if ( slot.spot.page >= 0 )
		cache.layout++;

	pages_give_back ( cache.shared, slot.spot );
	slot.width = width;
	slot.height = height;
	slot.pixels = stock::move ( pixels );
	slot.waiting = true;
	slot.failed = !fits && !pictures_texture ( cache, on, slot );

	return !slot.failed;

}

bool graphics::pictures_cell ( picture_cache& cache, gpu::device on, picture_slot& slot ) {

	const int32_t cells = PICTURES_PAGE_CELLS * PICTURES_PAGE_CELLS;

	if ( slot.cell >= 0 )
		return true;

	if ( slot.texture.value )
		gpu::texture_destroy ( on, slot.texture );

	slot.texture = gpu::texture ( );

	if ( cache.cells.empty ( ) ) {

		gpu::texture_desc desc;

		desc.pixels = gpu::format::RGBA8_UNORM;
		desc.width = PICTURES_PAGE_CELLS * PICTURES_CELL;
		desc.height = PICTURES_PAGE_CELLS * PICTURES_CELL;
		desc.name = "thumbnails";

		gpu::texture page = gpu::texture_make ( on, desc );

		if ( !page.value )
			return false;

		for ( int32_t i = cells - 1; i >= 0; i-- )
			cache.cells.push ( cache.pages.count ( ) * cells + i );

		cache.pages.push ( page );
		cache.textures++;

	}

	slot.cell = cache.cells.back ( );
	slot.texture = cache.pages [ slot.cell / cells ];
	cache.cells.pop ( );

	return true;

}

bool graphics::pictures_share ( picture_cache& cache, gpu::device on, picture_slot& slot, int32_t width, int32_t height, stock::list < uint8_t >&& pixels ) {

	bool alone = width > PICTURES_SIDE || height > PICTURES_SIDE;

	if ( alone && slot.cell >= 0 ) {

		cache.cells.push ( slot.cell );
		slot.cell = -1;
		slot.texture = gpu::texture ( );

	}

	bool fits = alone && slot.texture.value && slot.width == width && slot.height == height;

	slot.width = width;
	slot.height = height;
	slot.failed = alone ? !fits && !pictures_texture ( cache, on, slot ) : !pictures_cell ( cache, on, slot );
	slot.waiting = !slot.failed;
	slot.pixels = stock::move ( pixels );

	return !slot.failed;

}

void graphics::pictures_spot ( const picture_slot& slot, float* source ) {

	source [ 0 ] = slot.cell >= 0 ? static_cast < float > ( slot.cell % PICTURES_PAGE_CELLS * PICTURES_CELL + 1 ) : 0.0f;
	source [ 1 ] = slot.cell >= 0 ? static_cast < float > ( slot.cell / PICTURES_PAGE_CELLS % PICTURES_PAGE_CELLS * PICTURES_CELL + 1 ) : 0.0f;
	source [ 2 ] = static_cast < float > ( slot.width );
	source [ 3 ] = static_cast < float > ( slot.height );

}

void graphics::pictures_ink ( picture_slot& slot ) {

	slot.inked = inking_fits ( slot.path );
	slot.plain_width = slot.width;
	slot.plain_height = slot.height;
	slot.drawn = stock::max ( slot.width, slot.height );

}

void graphics::pictures_settle ( picture_cache& cache, gpu::device on, picture_slot& slot ) {

	pages_give_back ( cache.shared, slot.spot );
	cache.layout++;
	slot.hulls = hull_shelf ( );

	if ( !slot.failed && !slot.live )
		hulls_mark ( slot.hulls, slot.pixels.data ( ), slot.width, slot.height );

	if ( cache.shares && !slot.failed && !slot.live )
		pages_take ( cache.shared, on, slot.width, slot.height, slot.spot );

}

bool graphics::pictures_paged ( const picture_cache& cache, const picture_slot& slot ) {

	return cache.shares && slot.spot.page >= 0;

}

void graphics::pictures_sharing ( picture_cache& cache, bool shares ) {

	if ( cache.shares != shares )
		cache.layout++;

	cache.shares = shares;

}

void graphics::pictures_cutting ( picture_cache& cache, bool cuts ) {

	if ( cache.cuts != cuts )
		cache.layout++;

	cache.cuts = cuts;

}

graphics::sprite_hull graphics::pictures_hull ( picture_slot& slot, const float* window, bool flip_x, bool flip_y ) {

	sprite one;
	uint16_t low [ 2 ] = { };
	uint16_t high [ 2 ] = { };

	if ( slot.hulls.seen.empty ( ) )
		return one.hull;

	stock::bytes_copy ( one.source, window, sizeof ( one.source ) );
	one.flip_x = flip_x;
	one.flip_y = flip_y;
	sprite_ends ( one, 1, 1, true, low, high );

	return hulls_find ( slot.hulls, low, high );

}

gpu::texture graphics::pictures_window ( const picture_cache& cache, const picture_slot& slot, const float* window, bool shared, float* source ) {

	bool paged = shared && pictures_paged ( cache, slot );

	source [ 0 ] = window [ 0 ] * static_cast < float > ( slot.width ) + ( paged ? static_cast < float > ( slot.spot.x + PAGES_EDGE ) : 0.0f );
	source [ 1 ] = window [ 1 ] * static_cast < float > ( slot.height ) + ( paged ? static_cast < float > ( slot.spot.y + PAGES_EDGE ) : 0.0f );
	source [ 2 ] = window [ 2 ] * static_cast < float > ( slot.width );
	source [ 3 ] = window [ 3 ] * static_cast < float > ( slot.height );

	return paged ? cache.shared.pages [ slot.spot.page ] : slot.texture;

}

bool graphics::pictures_upload_shared ( picture_cache& cache, gpu::device on, gpu::commands list, const picture_slot& slot ) {

	int32_t wide = slot.width + PAGES_EDGE * 2;
	int32_t high = slot.height + PAGES_EDGE * 2;
	gpu::upload_slice room = gpu::upload ( on, static_cast < int64_t > ( wide ) * high * 4 );
	gpu::texture_copy region;

	if ( !room.write )
		return false;

	pages_write ( slot.pixels.data ( ), slot.width, slot.height, room.write );
	region.x = slot.spot.x;
	region.y = slot.spot.y;
	region.buffer_offset = room.offset;
	region.row_pixels = wide;
	region.rows = high;
	region.width = wide;
	region.height = high;

	return gpu::copy_to_texture ( list, room.from, cache.shared.pages [ slot.spot.page ], region );

}

int64_t graphics::pictures_bytes ( const picture_slot& slot ) {

	int64_t edge = slot.cell >= 0 ? 2 : 0;

	return ( slot.width + edge ) * ( slot.height + edge ) * 4;

}

void graphics::pictures_write ( const picture_slot& slot, uint8_t* into ) {

	const int64_t row = static_cast < int64_t > ( slot.width ) * 4;

	if ( slot.cell < 0 ) {

		stock::bytes_copy ( into, slot.pixels.data ( ), row * slot.height );

		return;

	}

	for ( int32_t y = -1; y <= slot.height; y++ ) {

		const uint8_t* from = slot.pixels.data ( ) + stock::clamp ( y, 0, slot.height - 1 ) * row;

		stock::bytes_copy ( into, from, 4 );
		stock::bytes_copy ( into + 4, from, row );
		stock::bytes_copy ( into + 4 + row, from + row - 4, 4 );
		into += row + 8;

	}

}

void graphics::pictures_batch ( picture_cache& cache, gpu::device on ) {

	if ( cache.loader && cache.loader->busy && cache.loader->finished.load ( ) != 0 )
		pictures_batch_take ( cache, on );

	if ( ( cache.loader && cache.loader->busy ) || ( cache.wanted.empty ( ) && cache.spares.empty ( ) ) )
		return;

	if ( !cache.loader ) {

		os::thread_settings how;

		how.name = "lathe pictures";
		cache.loader = stock::create < picture_loader > ( stock::memory_tag::ASSETS );
		cache.loader->alone = !cache.loader->worker.start ( pictures_batch_run, cache.loader, how );

	}

	pictures_batch_start ( cache );

}

void graphics::pictures_batch_start ( picture_cache& cache ) {

	picture_loader& loader = *cache.loader;
	stock::list < stock::text > now;

	pictures_batch_pick ( cache.wanted, now );
	loader.batch.resize ( now.count ( ) );
	loader.spares = stock::move ( cache.spares );

	for ( int32_t i = 0; i < now.count ( ); i++ ) {

		picture_load& load = loader.batch [ i ];

		load.path = now [ i ];

		if ( const int32_t* at = cache.places.find ( load.path ) )
			cache.slots [ *at ].again = false;

		if ( loader.spares.empty ( ) )
			continue;

		load.pixels = stock::move ( loader.spares.back ( ) );
		loader.spares.pop ( );

	}

	loader.busy = true;
	loader.finished.store ( 0 );

	if ( loader.alone ) {

		jobs::pool on;

		on.start ( 1 );
		pictures_batch_load ( loader, on );
		on.stop ( );

		return;

	}

	loader.turn.add ( 1 );
	os::address_wake_one ( loader.turn );

}

void graphics::pictures_batch_pick ( stock::list < stock::text >& wanted, stock::list < stock::text >& now ) {

	stock::list < stock::text > left;
	bool drawn = true;
	int32_t side = 0;

	for ( const stock::text& one : wanted )
		drawn = drawn && glimpses_takes ( pictures_sized_file ( one, side ) );

	for ( int32_t i = wanted.count ( ) - 1; i >= 0; i-- ) {

		bool fits = drawn ? now.count ( ) < PICTURES_DRAWN_BATCH : now.count ( ) < PICTURES_BATCH && !glimpses_takes ( pictures_sized_file ( wanted [ i ], side ) );

		( fits ? now : left ).push ( wanted [ i ] );

	}

	wanted.clear ( );

	for ( int32_t i = left.count ( ) - 1; i >= 0; i-- )
		wanted.push ( left [ i ] );

}

void graphics::pictures_batch_run ( void* given ) {

	picture_loader& loader = *static_cast < picture_loader* > ( given );
	uint32_t seen = 0;
	jobs::pool on;

	on.start ( pictures_workers ( jobs::pool_default_size ( ) ) );

	while ( loader.stopping.load ( ) == 0 ) {

		if ( loader.turn.load ( ) == seen ) {

			os::address_wait ( loader.turn, seen );

			continue;

		}

		seen = loader.turn.load ( );
		pictures_batch_load ( loader, on );

	}

	on.stop ( );

}

void graphics::pictures_batch_load ( picture_loader& loader, jobs::pool& on ) {

	loader.spares = stock::list < stock::list < uint8_t > > ( );

	jobs::parallel_for ( on, loader.batch.count ( ), 1, [ & ] ( const jobs::piece& part ) {

		picture_load& load = loader.batch [ static_cast < int32_t > ( part.index ) ];

		int32_t side = 0;
		stock::text file = pictures_sized_file ( load.path, side );

		load.fine = pictures_load ( file, side, load.width, load.height, load.pixels, &load.why, &load.uses );

	} );

	loader.finished.store ( 1 );

}

int32_t graphics::pictures_workers ( int32_t cores ) {

	return stock::max ( 1, cores - PICTURES_CORES_LEFT );

}

void graphics::pictures_want ( picture_cache& cache, picture_slot& slot ) {

	if ( !slot.again )
		cache.wanted.push ( slot.path );

	slot.again = true;
	slot.loading = true;

}

void graphics::pictures_batch_take ( picture_cache& cache, gpu::device on ) {

	stock::list < picture_load >& batch = cache.loader->batch;
	int64_t bytes = 0;

	for ( int32_t i = 0; i < PICTURES_TAKEN_A_FRAME && !batch.empty ( ); i++ ) {

		int64_t more = batch.back ( ).fine ? ( batch.back ( ).width + 2ll ) * ( batch.back ( ).height + 2 ) * 4 : 0;

		if ( i > 0 && bytes + more > PICTURES_BYTES_A_FRAME )
			break;

		picture_load load = stock::move ( batch.back ( ) );
		const int32_t* at = cache.places.find ( load.path );

		bytes += more;
		batch.pop ( );

		if ( !at ) {

			cache.spares.push ( stock::move ( load.pixels ) );

			continue;

		}

		picture_slot& slot = cache.slots [ *at ];

		slot.loading = slot.again;
		slot.failed = !slot.texture.value;
		slot.problem = stock::move ( load.why );
		slot.uses = stock::move ( load.uses );

		if ( load.fine )
			pictures_share ( cache, on, slot, load.width, load.height, stock::move ( load.pixels ) );
		else
			cache.spares.push ( stock::move ( load.pixels ) );

	}

	cache.loader->busy = !batch.empty ( );

}

bool graphics::pictures_load ( const stock::text& path, int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba, stock::text* problem, stock::list < stock::text >* uses ) {

	tools::mark_scope loading ( tools::marks_text ( path ), tools::mark_group::LOAD );
	stock::list < uint8_t > bytes;
	stock::list < image::decoding_file > beside;
	image::picture read;
	image::picture plain;
	stock::text file;
	stock::text part;
	stock::text kept;
	stock::text& why = problem ? *problem : kept;
	stock::list < stock::text > named;

	if ( uses )
		uses->clear ( );

	if ( !content::mounting_exists ( path ) )
		image::decoding_split ( path, file, part );
	else
		file = path;

	why = stock::text ( );

	if ( content::kinds_of ( file ) == content::asset_kind::FILM ) {

		if ( !films::reader_poster ( file, width, height, rgba ) || !plain.create ( width, height, image::layout::RGBA8 ) || plain.bytes ( ) != rgba.count ( ) ) {

			why = stock::writer ( ).add ( path ).add ( " is not a film Lathe reads" ).take ( );

			return false;

		}

		stock::bytes_copy ( plain.pixels, rgba.data ( ), plain.bytes ( ) );

		return pictures_fit ( plain, side, width, height, rgba );

	}

	if ( part.empty ( ) && side >= PICTURES_FULL_SIDE && boards_take ( file, width, height, rgba ) )
		return true;

	if ( side <= PICTURES_SIDE_MOST && part.empty ( ) && glimpses_takes ( file ) )
		return glimpses_make ( file, side, plain, why, uses ? *uses : named ) && pictures_fit ( plain, side, width, height, rgba );

	bool drawing = part.empty ( ) && side < PICTURES_FULL_SIDE && inking_fits ( file );

	if ( !content::mounting_fits ( file, DECODING_FILE_MOST, "a picture", why ) )
		return false;

	if ( content::mounting_load ( file, bytes, &why ) != os::file_error::NONE || !pictures_beside ( file, part, beside, why ) ) {

		if ( why.empty ( ) )
			why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	if ( !( drawing ? ink::svg_picture ( bytes.data ( ), bytes.count ( ), side, read, why ) : image::decoding_read ( bytes.data ( ), bytes.count ( ), part.get ( ), read, why, &beside ) ) || read.empty ( ) || !image::convert_for_file ( read, image::layout::RGBA8, plain ) ) {

		if ( why.empty ( ) )
			why = stock::writer ( ).add ( path ).add ( " is not a picture Lathe reads" ).take ( );

		return false;

	}

	return pictures_fit ( plain, side, width, height, rgba );

}

bool graphics::pictures_beside ( const stock::text& file, const stock::text& part, stock::list < image::decoding_file >& out, stock::text& why ) {

	stock::list < stock::text > wanted;

	out.clear ( );

	for ( image::decoding_wanted ( file, part, out, wanted ); !wanted.empty ( ); image::decoding_wanted ( file, part, out, wanted ) ) {

		for ( const stock::text& one : wanted ) {

			image::decoding_file made;

			made.path = one;

			bool fine = content::mounting_fits ( one, DECODING_FILE_MOST, "a picture's sheet", why ) && content::mounting_load ( one, made.bytes, &why ) == os::file_error::NONE;

			out.push ( stock::move ( made ) );

			if ( !fine && why.empty ( ) )
				why = stock::writer ( ).add ( "cannot read " ).add ( one ).take ( );

			if ( !fine )
				return false;

		}

	}

	return true;

}

bool graphics::pictures_uses ( const stock::text& file, const stock::text& part, const stock::text& wanted ) {

	stock::list < image::decoding_file > held;
	stock::text side = image::decoding_side ( file, part );
	stock::text why;

	if ( side.empty ( ) || side == wanted )
		return !side.empty ( );

	pictures_beside ( file, part, held, why );

	return image::decoding_held ( held, wanted ) != nullptr;

}

bool graphics::pictures_fit ( image::picture& plain, int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba ) {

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
	cache.uploads = 0;
	cache.uploaded = 0;
	pictures_batch ( cache, on );
	pictures_follow ( cache, on );

	for ( picture_slot& slot : cache.slots ) {

		for ( const live_piece& one : slot.pieces )
			fine = pieces_upload ( on, list, slot.texture, slot.width, slot.height, 1, one ) && fine;

		slot.pieces.clear ( );

		if ( !slot.waiting )
			continue;

		int64_t bytes = pictures_bytes ( slot );
		gpu::upload_slice room = gpu::upload ( on, bytes );

		if ( !room.write ) {

			slot.failed = true;
			slot.waiting = false;
			fine = false;

			continue;

		}

		pictures_write ( slot, room.write );

		gpu::texture_copy region;

		int32_t edge = slot.cell >= 0 ? 2 : 0;

		if ( edge > 0 ) {

			region.x = slot.cell % PICTURES_PAGE_CELLS * PICTURES_CELL;
			region.y = slot.cell / PICTURES_PAGE_CELLS % PICTURES_PAGE_CELLS * PICTURES_CELL;

		}

		region.buffer_offset = room.offset;
		region.row_pixels = slot.width + edge;
		region.rows = slot.height + edge;
		region.width = slot.width + edge;
		region.height = slot.height + edge;
		fine = gpu::copy_to_texture ( list, room.from, slot.texture, region ) && fine;

		if ( slot.spot.page >= 0 && !pictures_upload_shared ( cache, on, list, slot ) ) {

			pages_give_back ( cache.shared, slot.spot );
			cache.layout++;
			fine = false;

		}

		slot.waiting = false;
		cache.uploads++;
		cache.uploaded += bytes;

		stock::list < uint8_t > spent = stock::move ( slot.pixels );

		if ( cache.background && slot.cell >= 0 )
			cache.spares.push ( stock::move ( spent ) );

	}

	return fine;

}

void graphics::pictures_stop ( picture_cache& cache, gpu::device on ) {

	if ( cache.loader ) {

		cache.loader->stopping.store ( 1 );
		cache.loader->turn.add ( 1 );
		os::address_wake_one ( cache.loader->turn );
		cache.loader->worker.join ( );
		stock::destroy ( cache.loader );

	}

	inking_stop ( cache );

	for ( picture_slot& slot : cache.slots )
		if ( slot.cell < 0 && slot.texture.value )
			gpu::texture_destroy ( on, slot.texture );

	for ( gpu::texture page : cache.pages )
		gpu::texture_destroy ( on, page );

	pages_stop ( cache.shared, on );
	cache = picture_cache ( );

}