#include "play/graining/graining.h"
#include "play/bodies/bodies.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "world/events/events.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "world/store/store.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit play::graining_hold play::graining_now;

void play::graining_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, GRAINING_SYSTEM ) >= 0 )
		return;

	const int32_t reads [ 11 ] = { types->tick, types->physics_settings, types->pour_2d, types->parent, types->children, types->position, types->rotation, types->scale, types->position_2d, types->rotation_2d, types->scale_2d };
	world::system_record made;

	made.name = stock::text ( GRAINING_SYSTEM );
	made.when = world::phase::AFTER_TICK;
	made.run = graining_tick;
	made.module = -1;

	for ( int32_t type : reads )
		made.reads.push ( type );

	made.writes.push ( types->grains_2d );
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::graining_close ( ) {

	stock::spin_hold held ( graining_now.guard );

	if ( !graining_now.open )
		return;

	graining_now.open->pool.stop ( );

	for ( graining_kit* one : graining_now.open->kits )
		stock::destroy ( one );

	for ( graining_shown* one : graining_now.open->shown )
		stock::destroy ( one );

	stock::destroy ( graining_now.open );
	graining_now.open = nullptr;

}

void play::graining_forget ( const stock::text& full ) {

	stock::spin_hold held ( graining_now.guard );
	stock::list < graining_kit* >& kits = graining_get ( ).kits;

	for ( int32_t i = 0; i < kits.count ( ); i++ ) {

		if ( kits [ i ]->full != full )
			continue;

		stock::destroy ( kits [ i ] );
		kits [ i ] = kits.back ( );
		kits.pop ( );

		return;

	}

}

play::graining_shelf& play::graining_get ( ) {

	if ( !graining_now.open )
		graining_now.open = stock::create < graining_shelf > ( stock::memory_tag::ASSETS );

	return *graining_now.open;

}

const play::graining_kit* play::graining_kit_find ( const char* path ) {

	stock::spin_hold held ( graining_now.guard );
	stock::list < graining_kit* >& kits = graining_get ( ).kits;
	bool named = path && path [ 0 ];
	stock::text full = named ? animation::shelf_full ( path ) : stock::text ( );

	for ( const graining_kit* one : kits )
		if ( one->full == full )
			return one;

	graining_kit* made = stock::create < graining_kit > ( stock::memory_tag::ASSETS );
	stock::list < uint8_t > bytes;

	made->full = full;

	if ( !named )
		bytes.add ( reinterpret_cast < const uint8_t* > ( sim::kinds_starter ), stock::length ( sim::kinds_starter ) );
	else if ( content::mounting_load ( full, bytes ) != os::file_error::NONE )
		made->problem = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( full ).get ( ) );

	if ( made->problem.empty ( ) )
		sim::kinds_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), made->kit, made->problem );

	made->stamp = stock::hash_bytes ( bytes.data ( ), bytes.count ( ) );
	kits.push ( made );

	return made;

}

jobs::pool* play::graining_pool ( int32_t awake ) {

	if ( awake <= GRAINING_ALONE_MOST )
		return nullptr;

	if ( jobs::pool* here = jobs::pool_here ( ) )
		return here;

	stock::spin_hold held ( graining_now.guard );
	jobs::pool& pool = graining_get ( ).pool;

	return pool.running ( ) || pool.start ( ) ? &pool : nullptr;

}

bool play::graining_read ( const world::world& in, world::entity one, graining_map& out ) {

	const uint8_t* cell = in.types.grains_2d >= 0 ? world::world_read ( in, one, in.types.grains_2d ) : nullptr;
	world::store_handle handles [ 3 ];
	uint32_t sides [ 2 ] = { };

	if ( !cell )
		return false;

	stock::bytes_copy ( handles, cell, 24 );
	stock::bytes_copy ( sides, cell + 24, 8 );
	stock::bytes_copy ( &out.pixels, cell + 32, 4 );
	stock::bytes_copy ( &out.rate, cell + 36, 4 );
	out.kinds = world::store_text ( in.data, handles [ 0 ] );
	out.start = world::store_bytes ( in.data, handles [ 1 ] );
	out.start_size = world::store_size ( in.data, handles [ 1 ] );
	out.cells = world::store_bytes ( in.data, handles [ 2 ] );
	out.cells_size = world::store_size ( in.data, handles [ 2 ] );
	out.width = static_cast < int32_t > ( stock::clamp < uint32_t > ( sides [ 0 ], 1u, FALLING_SIDE_MOST ) );
	out.height = static_cast < int32_t > ( stock::clamp < uint32_t > ( sides [ 1 ], 1u, FALLING_SIDE_MOST ) );

	return out.pixels > 0.0f;

}

bool play::graining_cell_of ( const graining_map& map, const world::placed_transform& placed, double wx, double wy, double& x, double& y ) {

	double turn = static_cast < double > ( drawing_turn ( placed.rotation ) );
	double c = stock::cos ( turn );
	double s = stock::sin ( turn );
	double dx = wx - placed.position.x;
	double dy = wy - placed.position.y;

	if ( placed.scale.x == 0.0f || placed.scale.y == 0.0f )
		return false;

	x = ( dx * c + dy * s ) * map.pixels / placed.scale.x;
	y = ( dy * c - dx * s ) * map.pixels / placed.scale.y;

	return true;

}

void play::graining_place_of ( const graining_map& map, const world::placed_transform& placed, double x, double y, double& wx, double& wy ) {

	double turn = static_cast < double > ( drawing_turn ( placed.rotation ) );
	double c = stock::cos ( turn );
	double s = stock::sin ( turn );
	double lx = x / map.pixels * placed.scale.x;
	double ly = y / map.pixels * placed.scale.y;

	wx = placed.position.x + lx * c - ly * s;
	wy = placed.position.y + lx * s + ly * c;

}

void play::graining_start_read ( const graining_map& map, stock::list < uint8_t >& kinds ) {

	uint16_t sides [ 2 ] = { };
	int64_t at = 0;

	kinds.fill ( map.width * map.height, KINDS_AIR );

	if ( !map.start || map.start_size < GRAINING_START_HEAD )
		return;

	stock::bytes_copy ( sides, map.start, GRAINING_START_HEAD );

	int64_t cells = static_cast < int64_t > ( sides [ 0 ] ) * sides [ 1 ];

	for ( int32_t i = GRAINING_START_HEAD; i + GRAINING_RUN <= map.start_size; i += GRAINING_RUN ) {

		uint16_t count = 0;

		stock::bytes_copy ( &count, map.start + i + 1, 2 );

		int64_t end = stock::min < int64_t > ( at + count, cells );

		for ( ; at < end; at++ ) {

			int32_t x = static_cast < int32_t > ( at % sides [ 0 ] );
			int32_t y = static_cast < int32_t > ( at / sides [ 0 ] );

			if ( x < map.width && y < map.height )
				kinds [ y * map.width + x ] = map.start [ i ];

		}

	}

}

bool play::graining_start_write ( world::world& in, world::entity one, const stock::list < uint8_t >& kinds ) {

	graining_map map;
	stock::list < uint8_t > bytes;
	world::store_handle handle;

	if ( !graining_read ( in, one, map ) || kinds.count ( ) != map.width * map.height )
		return false;

	const uint16_t sides [ 2 ] = { static_cast < uint16_t > ( map.width ), static_cast < uint16_t > ( map.height ) };

	bytes.add ( reinterpret_cast < const uint8_t* > ( sides ), GRAINING_START_HEAD );

	for ( int32_t at = 0; at < kinds.count ( ); ) {

		int32_t end = at + 1;

		while ( end < kinds.count ( ) && end - at < GRAINING_RUN_MOST && kinds [ end ] == kinds [ at ] )
			end++;

		uint16_t count = static_cast < uint16_t > ( end - at );

		bytes.push ( kinds [ at ] );
		bytes.add ( reinterpret_cast < const uint8_t* > ( &count ), 2 );
		at = end;

	}

	uint8_t* cell = world::world_write ( in, one, in.types.grains_2d );

	stock::bytes_copy ( &handle, cell + 8, 8 );

	bool kept = world::store_put ( in.data, handle, bytes.data ( ), bytes.count ( ) );

	stock::bytes_copy ( cell + 8, &handle, 8 );

	return kept;

}

bool play::graining_begin ( const graining_map& map, const sim::falling_rules& rules, stock::list < uint8_t >& bytes ) {

	stock::list < uint8_t > kinds;
	int64_t size = sim::falling_bytes ( map.width, map.height );

	graining_start_read ( map, kinds );
	bytes.resize ( static_cast < int32_t > ( size ) );
	sim::falling_clear ( bytes.data ( ), map.width, map.height );

	return sim::falling_fill ( bytes.data ( ), size, rules, kinds );

}

int32_t play::graining_paint ( world::world& in, world::entity one, double x, double y, float radius, uint32_t kind, bool over ) {

	graining_map map;

	if ( !graining_read ( in, one, map ) )
		return 0;

	sim::falling_rules rules = sim::falling_compile ( graining_kit_find ( map.kinds )->kit, map.pixels, 0.0f, 1.0f );
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > kinds;
	sim::falling_field field;

	if ( !graining_begin ( map, rules, bytes ) )
		return 0;

	int32_t painted = sim::falling_paint ( bytes.data ( ), bytes.count ( ), rules, static_cast < float > ( x ), static_cast < float > ( y ), radius, kind, over );

	if ( painted == 0 )
		return 0;

	sim::falling_open ( bytes.data ( ), bytes.count ( ), field );
	kinds.resize ( map.width * map.height );

	for ( int32_t i = 0; i < kinds.count ( ); i++ )
		kinds [ i ] = static_cast < uint8_t > ( field.cells [ i ] & FALLING_KIND );

	return graining_start_write ( in, one, kinds ) ? painted : 0;

}

void play::graining_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = world::resource_read ( in, in.types.tick );
	double step = BODIES_STEP;
	stock::list < world::entity > found;
	physics::space_settings settings;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	world::query_add ( all, in.types.grains_2d, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			found.push ( chunk.ids [ r ] );

	bodies_settings ( in, true, settings );

	for ( world::entity one : found )
		graining_run ( in, one, static_cast < float > ( step ), -settings.gravity.y );

}

void play::graining_run ( world::world& in, world::entity one, float step, float gravity ) {

	graining_map map;

	if ( !graining_read ( in, one, map ) )
		return;

	const graining_kit& kit = *graining_kit_find ( map.kinds );

	if ( !kit.problem.empty ( ) )
		return;

	uint8_t* cell = world::world_write ( in, one, in.types.grains_2d );
	sim::falling_rules rules = sim::falling_compile ( kit.kit, map.pixels, gravity, stock::max ( map.rate, 1.0f ) );
	world::store_handle handle;
	float waited = 0.0f;

	stock::bytes_copy ( &handle, cell + 16, 8 );
	stock::bytes_copy ( &waited, cell + 40, 4 );

	if ( map.cells_size != sim::falling_bytes ( map.width, map.height ) ) {

		stock::list < uint8_t > bytes;

		if ( !graining_begin ( map, rules, bytes ) || !world::store_put ( in.data, handle, bytes.data ( ), bytes.count ( ) ) )
			return;

		stock::bytes_copy ( cell + 16, &handle, 8 );

	}

	uint8_t* bytes = world::store_bytes ( in.data, handle );
	int64_t size = world::store_size ( in.data, handle );
	sim::falling_field field;

	graining_pours ( in, one, map, kit, rules, bytes, size );

	if ( !sim::falling_open ( bytes, size, field ) )
		return;

	jobs::pool* pool = graining_pool ( sim::falling_awake ( field ) );

	waited = stock::min ( waited + step * stock::max ( map.rate, 0.0f ), static_cast < float > ( GRAINING_STEPS_MOST ) );

	for ( ; waited >= 1.0f; waited -= 1.0f )
		sim::falling_step ( bytes, size, rules, pool );

	stock::bytes_copy ( cell + 40, &waited, 4 );

}

void play::graining_pours ( const world::world& in, world::entity one, const graining_map& map, const graining_kit& kit, const sim::falling_rules& rules, uint8_t* bytes, int64_t size ) {

	int32_t count = 0;
	const uint8_t* events = world::events_read ( in, in.types.pour_2d, count );
	world::placed_transform placed = drawing_place ( in, one );

	for ( int32_t e = 0; e < count; e++ ) {

		lathe::pour_2d pour;
		world::entity into;
		double x = 0.0;
		double y = 0.0;

		stock::bytes_copy ( &pour, events + e * sizeof ( lathe::pour_2d ), sizeof ( lathe::pour_2d ) );
		stock::bytes_copy ( &into, &pour.into, 8 );

		if ( into != one || !graining_cell_of ( map, placed, pour.at.x, pour.at.y, x, y ) )
			continue;

		for ( int32_t k = 0; k < kit.kit.kinds.count ( ); k++ )
			if ( lathe::event_key ( kit.kit.kinds [ k ].name.get ( ) ) == pour.kind )
				sim::falling_paint ( bytes, size, rules, static_cast < float > ( x ), static_cast < float > ( y ), pour.radius * map.pixels, static_cast < uint32_t > ( k ), pour.over );

	}

}

play::graining_shown& play::graining_shown_of ( world::entity one ) {

	stock::spin_hold held ( graining_now.guard );
	stock::list < graining_shown* >& shown = graining_get ( ).shown;

	for ( graining_shown* kept : shown )
		if ( kept->one == one )
			return *kept;

	graining_shown* made = stock::create < graining_shown > ( stock::memory_tag::ASSETS );

	made->one = one;
	made->path = stock::text ( stock::writer ( ).add ( "grains:" ).number ( one.index ).letter ( '.' ).number ( one.generation ).get ( ) );
	shown.push ( made );

	return *made;

}

bool play::graining_picture ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, code::module_picture& out ) {

	graining_map map;
	sim::falling_field field;
	stock::list < uint8_t > begun;

	if ( !graining_read ( in, one, map ) )
		return false;

	const graining_kit& kit = *graining_kit_find ( map.kinds );

	if ( !kit.problem.empty ( ) )
		return false;

	graining_shown& shown = graining_shown_of ( one );
	bool running = map.cells_size == sim::falling_bytes ( map.width, map.height ) && sim::falling_open ( const_cast < uint8_t* > ( map.cells ), map.cells_size, field );
	uint64_t held = running ? field.history : stock::hash_bytes ( map.start, map.start_size );
	uint64_t version = stock::hash_fold ( stock::hash_fold ( kit.stamp, held ), static_cast < uint64_t > ( map.width ) << 32 | static_cast < uint32_t > ( map.height ) );

	if ( shown.version != version || shown.rgba.empty ( ) ) {

		sim::falling_rules rules = sim::falling_compile ( kit.kit, map.pixels, 0.0f, 1.0f );

		if ( !running && ( !graining_begin ( map, rules, begun ) || !sim::falling_open ( begun.data ( ), begun.count ( ), field ) ) )
			return false;

		sim::falling_colors ( field, rules, shown.rgba );
		shown.version = version;

	}

	double wx = 0.0;
	double wy = 0.0;

	graining_place_of ( map, placed, map.width * 0.5, map.height * 0.5, wx, wy );
	out.path = shown.path.get ( );
	out.pixels = shown.rgba.data ( );
	out.width = map.width;
	out.height = map.height;
	out.version = version;
	out.center [ 0 ] = frame.left + frame.width * 0.5f + static_cast < float > ( ( wx - frame.x ) * frame.scale );
	out.center [ 1 ] = frame.top + frame.height * 0.5f - static_cast < float > ( ( wy - frame.y ) * frame.scale );
	out.size [ 0 ] = static_cast < float > ( map.width ) / map.pixels * stock::abs ( placed.scale.x ) * frame.scale;
	out.size [ 1 ] = static_cast < float > ( map.height ) / map.pixels * stock::abs ( placed.scale.y ) * frame.scale;
	out.angle = -drawing_turn ( placed.rotation );
	out.flip_x = placed.scale.x < 0.0f;
	out.flip_y = placed.scale.y < 0.0f;

	return true;

}