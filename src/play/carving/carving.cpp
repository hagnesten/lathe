#include "play/carving/carving.h"
#include "play/attaching/attaching.h"
#include "play/bodies/bodies.h"
#include "play/breaking/breaking.h"
#include "play/enclosing/enclosing.h"
#include "play/moving/moving.h"
#include "play/striking/striking.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "sim/voxels/seeking/seeking.h"
#include "sim/voxels/skinning/skinning.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/store/store.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/roots/roots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit play::carving_hold play::carving_now;

void play::carving_add ( world::schedule& plan, const world::type_registry* types ) {

	world::system_record made;

	made.name = stock::text ( CARVING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = carving_tick;
	made.module = -1;
	made.after.push ( stock::text ( BREAKING_SYSTEM ) );

	for ( int32_t i = 0; types && i < types->types.count ( ); i++ )
		made.writes.push ( i );

	world::schedule_add ( plan, made );

}

void play::carving_close ( ) {

	stock::spin_hold held ( carving_now.guard );

	if ( !carving_now.open )
		return;

	for ( carving_kit* one : carving_now.open->kits )
		stock::destroy ( one );

	stock::destroy ( carving_now.open );
	carving_now.open = nullptr;

}

void play::carving_forget ( const stock::text& full ) {

	stock::spin_hold held ( carving_now.guard );
	stock::list < carving_kit* >& kits = carving_get ( ).kits;

	for ( int32_t i = 0; i < kits.count ( ); i++ ) {

		if ( kits [ i ]->full != full )
			continue;

		stock::destroy ( kits [ i ] );
		kits [ i ] = kits.back ( );
		kits.pop ( );

		return;

	}

}

play::carving_shelf& play::carving_get ( ) {

	if ( !carving_now.open )
		carving_now.open = stock::create < carving_shelf > ( stock::memory_tag::ASSETS );

	return *carving_now.open;

}

const play::carving_kit* play::carving_kit_find ( const char* path ) {

	stock::spin_hold held ( carving_now.guard );
	stock::list < carving_kit* >& kits = carving_get ( ).kits;
	bool named = path && path [ 0 ];
	stock::text full = named ? animation::shelf_full ( path ) : stock::text ( );

	for ( const carving_kit* one : kits )
		if ( one->full == full )
			return one;

	carving_kit* made = stock::create < carving_kit > ( stock::memory_tag::ASSETS );
	stock::list < uint8_t > bytes;

	made->full = full;

	if ( !named )
		bytes.add ( reinterpret_cast < const uint8_t* > ( sim::matter_starter ), stock::length ( sim::matter_starter ) );
	else if ( content::mounting_load ( full, bytes ) != os::file_error::NONE )
		made->problem = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );

	if ( made->problem.empty ( ) )
		sim::matter_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), made->kit, made->problem );

	made->stamp = stock::hash_bytes ( bytes.data ( ), bytes.count ( ) );
	kits.push ( made );

	return made;

}

bool play::carving_look_up ( const world::world& in, world::entity one, carving_volume& out ) {

	if ( !world::cells_read ( in, one, in.types.voxels_3d, out.rule ) || !( out.rule.cell > 0.0f ) )
		return false;

	auto across = [ & ] ( float size ) {

		return static_cast < int32_t > ( stock::floor ( stock::clamp ( size / out.rule.cell + 0.5f, 1.0f, static_cast < float > ( CARVING_CELLS_MOST ) ) ) );

	};

	out.placed = enclosing_place ( in, one );
	out.wide = out.rule.cell * stock::abs ( out.placed.scale.x );
	out.cells = { across ( out.rule.size.x ), across ( out.rule.size.y ), across ( out.rule.size.z ) };

	return out.wide > 0.0f;

}

bool play::carving_shared ( const world::world& in, world::entity one ) {

	return ( in.types.net_entity >= 0 && world::world_has ( in, one, in.types.net_entity ) ) || ( in.types.net_part >= 0 && world::world_has ( in, one, in.types.net_part ) );

}

bool play::carving_follows ( const world::world& in ) {

	lathe::network told;

	return in.types.network >= 0 && world::cells_resource ( in, in.types.network, told ) && told.role == lathe::NETWORK_CLIENT;

}

bool play::carving_open ( const world::world& in, world::entity one, carving_volume& out, bool first ) {

	if ( !carving_look_up ( in, one, out ) )
		return false;

	world::store_handle now = world::cells_handle ( out.rule.cells );
	world::store_handle start = world::cells_handle ( out.rule.start );
	int32_t size = world::store_size ( in.data, now );

	out.bytes.clear ( );
	out.kept = size > 0 && !first;

	if ( out.kept )
		out.bytes.add ( world::store_bytes ( in.data, now ), size );
	else if ( !sim::chunks_read ( world::store_bytes ( in.data, start ), world::store_size ( in.data, start ), out.bytes ) && !sim::carving_block ( out.bytes, out.cells, out.rule.kind < CHUNKS_STORED ? out.rule.kind : 0 ) )
		return false;

	return sim::carving_fit ( out.bytes, out.cells ) && sim::chunks_open ( out.bytes.data ( ), out.bytes.count ( ), out.grid );

}

uint64_t play::carving_mark ( const world::world& in, const carving_volume& of ) {

	world::store_handle now = world::cells_handle ( of.rule.cells );
	world::store_handle start = world::cells_handle ( of.rule.start );
	const uint8_t* bytes = world::store_bytes ( in.data, now );
	const uint8_t* first = world::store_bytes ( in.data, start );
	uint64_t mark = stock::hash_bytes ( &of.cells, sizeof ( of.cells ) );

	if ( bytes && world::store_size ( in.data, now ) >= static_cast < int32_t > ( sizeof ( sim::chunk_head ) ) )
		return stock::hash_bytes ( &reinterpret_cast < const sim::chunk_head* > ( bytes )->mark, sizeof ( mark ), mark );

	mark = stock::hash_bytes ( &of.rule.kind, sizeof ( of.rule.kind ), mark );

	return first ? stock::hash_bytes ( first, world::store_size ( in.data, start ), mark ) : mark;

}

uint64_t play::carving_hash ( const world::world& in, world::entity one ) {

	carving_volume what;
	bool moves = carving_moves ( in, one );

	if ( !carving_look_up ( in, one, what ) )
		return 0;

	uint64_t hash = stock::hash_bytes ( &moves, 1, carving_mark ( in, what ) );

	return stock::hash_bytes ( &what.wide, sizeof ( what.wide ), hash );

}

bool play::carving_find ( const world::world& in, world::entity one, carving_form& out ) {

	uint64_t key = carving_hash ( in, one );
	carving_volume what;

	if ( key == 0 )
		return false;

	{

		stock::spin_hold held ( carving_now.guard );

		for ( const carving_form& form : carving_get ( ).forms ) {

			if ( form.key != key )
				continue;

			out = form;

			return true;

		}

	}

	if ( !carving_open ( in, one, what ) )
		return false;

	out = carving_form ( );
	out.key = key;
	carving_make ( what, out );

	if ( carving_moves ( in, one ) )
		carving_boxes ( what, out.boxes );

	stock::spin_hold held ( carving_now.guard );
	stock::list < carving_form >& forms = carving_get ( ).forms;

	if ( forms.count ( ) >= CARVING_FORMS_MOST )
		forms.remove ( 0 );

	forms.push ( out );

	return true;

}

void play::carving_make ( const carving_volume& of, carving_form& out ) {

	sim::skin_mesh skin;
	physics::mesh ground;
	stock::text why;
	stock::vector3 middle = stock::vector3 { static_cast < float > ( of.cells.x ), static_cast < float > ( of.cells.y ), static_cast < float > ( of.cells.z ) } * ( 0.5f * of.wide );

	sim::skinning_build ( of.grid, of.wide, skin );

	if ( skin.kinds.empty ( ) )
		return;

	for ( stock::vector3& point : skin.points )
		point = point - middle;

	if ( physics::meshes_build ( skin.points.data ( ), skin.points.count ( ), skin.corners.data ( ), skin.kinds.count ( ), ground, why ) )
		out.ground = stock::shared < physics::mesh > ( stock::move ( ground ), stock::memory_tag::WORLD );

}

void play::carving_coarser ( stock::list < uint8_t >& bytes ) {

	stock::list < uint8_t > made;
	sim::chunk_grid from;
	sim::chunk_grid to;

	if ( !sim::chunks_open ( bytes.data ( ), bytes.count ( ), from ) )
		return;

	const int32_t sides [ 3 ] = { ( from.head->across + 1 ) / 2, ( from.head->up + 1 ) / 2, ( from.head->deep + 1 ) / 2 };

	sim::chunks_clear ( made, sides [ 0 ], sides [ 1 ], sides [ 2 ], sides [ 0 ] * sides [ 1 ] * sides [ 2 ] );
	sim::chunks_open ( made.data ( ), made.count ( ), to );

	for ( int32_t slot = 0; slot < sim::chunks_count ( from ); slot++ ) {

		int32_t x = slot % from.head->across * CHUNKS_SIDE;
		int32_t z = slot / from.head->across % from.head->deep * CHUNKS_SIDE;
		int32_t y = slot / from.head->across / from.head->deep * CHUNKS_SIDE;

		for ( int32_t row = 0; row < CHUNKS_ROWS; row++ )
			for ( uint32_t left = sim::chunks_row ( from, slot, row ), i = 0; left; left >>= 1, i++ )
				if ( left & 1u )
					sim::chunks_set ( to, ( x + static_cast < int32_t > ( i ) ) / 2, ( y + row / CHUNKS_SIDE ) / 2, ( z + row % CHUNKS_SIDE ) / 2, 1 );

	}

	bytes = stock::move ( made );

}

void play::carving_boxes ( const carving_volume& of, stock::list < physics::bounds >& out ) {

	stock::list < uint8_t > bytes = of.bytes;
	stock::list < sim::cover_box > boxes;
	sim::chunk_grid grid;
	int32_t step = 1;

	while ( sim::chunks_open ( bytes.data ( ), bytes.count ( ), grid ) ) {

		boxes.clear ( );

		for ( int32_t slot = 0; slot < sim::chunks_count ( grid ); slot++ )
			sim::covering_chunk ( grid, slot, boxes );

		if ( boxes.count ( ) <= CARVING_BOXES_MOST || step >= CARVING_CELLS_MOST )
			break;

		carving_coarser ( bytes );
		step *= 2;

	}

	stock::vector3 middle = stock::vector3 { static_cast < float > ( of.cells.x ), static_cast < float > ( of.cells.y ), static_cast < float > ( of.cells.z ) } * 0.5f;

	out.clear ( );

	for ( const sim::cover_box& box : boxes ) {

		physics::bounds made;

		made.least = stock::vector3 { static_cast < float > ( box.low.x * step ), static_cast < float > ( box.low.y * step ), static_cast < float > ( box.low.z * step ) };
		made.most = stock::vector3 { static_cast < float > ( stock::min ( ( box.high.x + 1 ) * step, of.cells.x ) ), static_cast < float > ( stock::min ( ( box.high.y + 1 ) * step, of.cells.y ) ), static_cast < float > ( stock::min ( ( box.high.z + 1 ) * step, of.cells.z ) ) };
		made.least = ( made.least - middle ) * of.wide;
		made.most = ( made.most - middle ) * of.wide;
		out.push ( made );

	}

}

bool play::carving_moves ( const world::world& in, world::entity one ) {

	const uint8_t* rigid = attaching_rigid ( in, one, false );
	uint32_t kind = lathe::BODY_STATIC;

	if ( rigid )
		stock::bytes_copy ( &kind, rigid, 4 );

	return kind == lathe::BODY_DYNAMIC;

}

bool play::carving_shapes ( const world::world& in, world::entity one, physics::space& into, stock::list < physics::shape >& out ) {

	lathe::collider_3d collider;
	carving_form form;
	physics::shape made;

	if ( !world::cells_read ( in, one, in.types.collider_3d, collider ) || !carving_find ( in, one, form ) )
		return false;

	made.friction = collider.friction;
	made.restitution = collider.bounce;
	made.layer = collider.layer;
	made.sensor = collider.sensor;

	if ( form.boxes.empty ( ) && form.ground.get ( ) ) {

		physics::space_keep_mesh ( into, form.ground, made );
		out.push ( made );

	}

	for ( const physics::bounds& box : form.boxes ) {

		made.kind = physics::shape_kind::BOX;
		made.half = ( box.most - box.least ) * 0.5f;
		made.offset.position = ( box.most + box.least ) * 0.5f;
		out.push ( made );

	}

	return !out.empty ( );

}

stock::vector3 play::carving_into ( const carving_volume& of, stock::vector3d point ) {

	stock::vector3 local = stock::rotate ( stock::conjugate ( of.placed.rotation ), stock::relative ( point, of.placed.position ) );

	return local * ( 1.0f / of.wide ) + stock::vector3 { static_cast < float > ( of.cells.x ), static_cast < float > ( of.cells.y ), static_cast < float > ( of.cells.z ) } * 0.5f;

}

stock::vector3d play::carving_out ( const carving_volume& of, stock::vector3 cells ) {

	stock::vector3 local = ( cells - stock::vector3 { static_cast < float > ( of.cells.x ), static_cast < float > ( of.cells.y ), static_cast < float > ( of.cells.z ) } * 0.5f ) * of.wide;

	return of.placed.position + stock::precise ( stock::rotate ( of.placed.rotation, local ) );

}

bool play::carving_shape_of ( const carving_volume& of, const carving_edit& edit, const uint32_t* strengths, sim::carve_shape& out ) {

	stock::vector3 at = carving_into ( of, edit.at );
	stock::vector3 to = carving_into ( of, edit.to );
	uint32_t power = edit.power > 0.0f ? sim::matter_power ( edit.power ) : CARVING_ALL;
	float radius = edit.radius / of.wide;

	if ( edit.struck ) {

		stock::vector3 way = stock::normalize ( to - at );
		sim::seek_hit hit;

		if ( !sim::seeking_ray ( of.grid, at - way * 2.0f, way, 4.0f, hit ) || strengths [ hit.kind ] == 0 || power < strengths [ hit.kind ] )
			return false;

		at = { static_cast < float > ( hit.cell.x ) + 0.5f, static_cast < float > ( hit.cell.y ) + 0.5f, static_cast < float > ( hit.cell.z ) + 0.5f };
		radius = stock::max ( stock::cbrt ( static_cast < float > ( power ) / static_cast < float > ( strengths [ hit.kind ] ) * CARVING_SHOT_SHARE ), 0.6f );

	}

	if ( edit.shape == lathe::CARVE_BOX ) {

		stock::quaternion turn = stock::normalize ( stock::conjugate ( of.placed.rotation ) * edit.turn );
		const stock::vector3 axes [ 3 ] = { stock::rotate ( turn, stock::vector3 { 1.0f, 0.0f, 0.0f } ), stock::rotate ( turn, stock::vector3 { 0.0f, 1.0f, 0.0f } ), stock::rotate ( turn, stock::vector3 { 0.0f, 0.0f, 1.0f } ) };

		out = sim::carving_box ( at, axes, edit.half * ( 1.0f / of.wide ), power );

	} else {

		out = edit.shape == lathe::CARVE_CAPSULE ? sim::carving_capsule ( at, to, radius, power ) : sim::carving_ball ( at, radius, power );

	}

	return true;

}

void play::carving_edits ( const world::world& in, const shared_space& of, stock::list < carving_edit >& out ) {

	int32_t count = 0;
	const uint8_t* events = in.types.carve_3d >= 0 ? world::events_read ( in, in.types.carve_3d, count ) : nullptr;
	stock::list < strike > strikes;

	auto take = [ & ] ( const auto& told ) {

		carving_edit made;

		made.into = world::cells_link ( in, told.into );
		made.shape = told.shape;
		made.at = stock::precise ( stock::vector3 { told.at.x, told.at.y, told.at.z } );
		made.to = stock::precise ( stock::vector3 { told.to.x, told.to.y, told.to.z } );
		made.turn = stock::normalize ( stock::quaternion { told.turn.x, told.turn.y, told.turn.z, told.turn.w } );
		made.half = { told.half.x, told.half.y, told.half.z };
		made.radius = told.radius;

		return made;

	};

	out.clear ( );

	for ( int32_t e = 0; events && e < count; e++ ) {

		lathe::carve_3d told;

		stock::bytes_copy ( &told, events + e * static_cast < int32_t > ( sizeof ( told ) ), sizeof ( told ) );
		out.push ( take ( told ) );
		out.back ( ).power = told.power;

	}

	striking_read ( in, of, strikes );

	for ( const strike& one : strikes ) {

		carving_edit made;

		if ( !world::world_has ( in, one.who, in.types.voxels_3d ) )
			continue;

		made.into = one.who;
		made.struck = true;
		made.power = stock::length ( one.impulse );
		made.at = physics::frames_whole ( one.point, one.block );
		made.to = made.at + stock::precise ( one.impulse );
		out.push ( made );

	}

	events = in.types.fill_3d >= 0 ? world::events_read ( in, in.types.fill_3d, count ) : nullptr;

	for ( int32_t e = 0; events && e < count; e++ ) {

		lathe::fill_3d told;

		stock::bytes_copy ( &told, events + e * static_cast < int32_t > ( sizeof ( told ) ), sizeof ( told ) );
		out.push ( take ( told ) );
		out.back ( ).fills = true;
		out.back ( ).kind = told.kind;

	}

}

void play::carving_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	stock::list < world::entity > all;
	stock::list < carving_edit > edits;

	if ( in.types.voxels_3d < 0 )
		return;

	moving_gather ( in, in.types.voxels_3d, all );

	if ( carving_follows ( in ) )
		for ( int32_t i = all.count ( ) - 1; i >= 0; i-- )
			if ( carving_shared ( in, all [ i ] ) )
				all.remove ( i );

	if ( all.empty ( ) )
		return;

	stock::sort_stable ( all, [ ] ( world::entity a, world::entity b ) {

		return bodies_key ( a ) < bodies_key ( b );

	} );

	shared_space& of = sharing_of ( in, false );
	os::write_hold hold ( of.guard );

	carving_edits ( in, of, edits );

	for ( int32_t i = 0; i < all.count ( ) && !edits.empty ( ); i++ )
		carving_change ( in, all [ i ], edits, &of );

	carving_clear ( in, all );

}

void play::carving_change ( world::world& in, world::entity one, const stock::list < carving_edit >& edits, const shared_space* of ) {

	carving_volume what;
	sim::carve_tally gone;
	lathe::carved_3d told;
	uint32_t strengths [ CHUNKS_STORED ] = { };
	bool changed = false;
	bool opened = false;

	if ( !carving_look_up ( in, one, what ) )
		return;

	const carving_kit& kit = *carving_kit_find ( world::cells_text ( in, what.rule.kinds ) );
	world::entity within = enclosing_of ( in, one );

	sim::matter_strengths ( kit.kit, strengths );

	for ( carving_edit edit : edits ) {

		sim::carve_shape shape;
		sim::chunk_place low;
		sim::chunk_place high;

		if ( edit.into.valid ( ) && edit.into != one )
			continue;

		if ( !edit.struck ) {

			edit.at = enclosing_point_back ( in, within, edit.at );
			edit.to = enclosing_point_back ( in, within, edit.to );

		}

		if ( !opened && !carving_open ( in, one, what ) )
			return;

		opened = true;

		if ( !carving_shape_of ( what, edit, strengths, shape ) )
			continue;

		sim::carving_reach ( shape, low, high );

		if ( high.x < 0 || high.y < 0 || high.z < 0 || low.x >= what.cells.x || low.y >= what.cells.y || low.z >= what.cells.z )
			continue;

		sim::carving_grow ( what.bytes, shape );
		sim::chunks_open ( what.bytes.data ( ), what.bytes.count ( ), what.grid );

		if ( edit.fills ) {

			sim::carve_tally filled;

			sim::carving_fill ( what.grid, shape, edit.kind, what.cells, filled );
			changed = changed || filled.count > 0;

			continue;

		}

		int32_t before = gone.count;

		sim::carving_cut ( what.grid, shape, strengths, gone );
		changed = changed || gone.count > before;

	}

	if ( !changed )
		return;

	int32_t counts [ CHUNKS_STORED ] = { };
	bool moves = carving_moves ( in, one );

	if ( gone.count > 0 )
		told.loose = carving_part ( in, one, what, kit.kit, of, gone );

	if ( what.grid.head->solid == 0 && ( moves || what.rule.since > 0 ) )
		world::hierarchy_destroy_tree ( in, one );
	else
		carving_keep ( in, one, what );

	if ( moves && what.grid.head->solid > 0 ) {

		lathe::rigid_body_3d rigid;

		sim::chunks_tally ( what.grid, counts );
		world::cells_read ( in, one, in.types.rigid_body_3d, rigid );
		rigid.mass = stock::max ( carving_weight ( what, kit.kit, counts ), CARVING_LIGHTEST );
		rigid.asleep = false;
		rigid.sleep_time = 0.0f;
		world::cells_write ( in, one, in.types.rigid_body_3d, rigid );

	}

	if ( gone.count == 0 && told.loose == 0 )
		return;

	float share = 1.0f / static_cast < float > ( stock::max ( gone.count, 1 ) );
	stock::vector3 middle = stock::vector3 { static_cast < float > ( gone.sum [ 0 ] ), static_cast < float > ( gone.sum [ 1 ] ), static_cast < float > ( gone.sum [ 2 ] ) } * share + stock::vector3 { 0.5f, 0.5f, 0.5f };
	stock::vector3 point = stock::rough ( enclosing_point ( in, within, carving_out ( what, middle ) ) );

	told.from = world::cells_entity ( one );
	told.middle = { point.x, point.y, point.z };
	told.cells = gone.count;
	told.weight = carving_weight ( what, kit.kit, gone.gone );
	world::events_post ( in, in.types.carved_3d, &told, sizeof ( told ) );

}

uint32_t play::carving_sides ( const carving_volume& of ) {

	uint32_t beside = of.cells.x >= of.cells.z ? PARTING_LEFT | PARTING_RIGHT : PARTING_BACK | PARTING_FRONT;

	switch ( of.rule.hold ) {

		case lathe::BREAK_BOTTOM:
			return PARTING_BOTTOM;

		case lathe::BREAK_TOP:
			return PARTING_TOP;

		case lathe::BREAK_SIDES:
			return beside;

		case lathe::BREAK_ROUND:
			return PARTING_BOTTOM | PARTING_TOP | beside;

		default:
			return 0;

	}

}

float play::carving_weight ( const carving_volume& of, const sim::matter_kit& kit, const int32_t* counts ) {

	double weight = 0.0;
	double wide = static_cast < double > ( of.wide );

	for ( int32_t kind = 1; kind < static_cast < int32_t > ( CHUNKS_STORED ); kind++ )
		weight += static_cast < double > ( counts [ kind ] ) * static_cast < double > ( kind < kit.kinds.count ( ) ? kit.kinds [ kind ].weight : 1000.0f );

	return static_cast < float > ( weight * wide * wide * wide );

}

int32_t play::carving_part ( world::world& in, world::entity one, carving_volume& of, const sim::matter_kit& kit, const shared_space* space, sim::carve_tally& gone ) {

	sim::part_work work;
	int32_t largest = 0;
	int32_t made = 0;
	bool moves = carving_moves ( in, one );

	sim::parting_find ( of.grid, moves ? 0 : carving_sides ( of ), of.cells, work );

	for ( int32_t i = 1; i < work.pieces.count ( ); i++ )
		if ( work.pieces [ i ].count > work.pieces [ largest ].count )
			largest = i;

	for ( int32_t i = 0; i < work.pieces.count ( ); i++ ) {

		const sim::part_piece& piece = work.pieces [ i ];
		stock::list < uint8_t > bytes;
		sim::chunk_place corner;

		if ( piece.held || ( moves && i == largest ) || !sim::parting_take ( of.grid, work, piece, bytes, corner ) )
			continue;

		if ( piece.count >= of.rule.keep && of.rule.most > 0 ) {

			carving_spawn ( in, one, of, kit, piece, bytes, space );
			made++;

			continue;

		}

		sim::chunk_grid dust;
		int32_t counts [ CHUNKS_STORED ] = { };

		sim::chunks_open ( bytes.data ( ), bytes.count ( ), dust );
		sim::chunks_tally ( dust, counts );

		for ( int32_t kind = 1; kind < static_cast < int32_t > ( CHUNKS_STORED ); kind++ )
			gone.gone [ kind ] += counts [ kind ];

		gone.count += piece.count;
		gone.sum [ 0 ] += static_cast < int64_t > ( piece.low.x + piece.high.x ) * piece.count / 2;
		gone.sum [ 1 ] += static_cast < int64_t > ( piece.low.y + piece.high.y ) * piece.count / 2;
		gone.sum [ 2 ] += static_cast < int64_t > ( piece.low.z + piece.high.z ) * piece.count / 2;

	}

	return made;

}

world::entity play::carving_spawn ( world::world& in, world::entity from, const carving_volume& of, const sim::matter_kit& kit, const sim::part_piece& piece, const stock::list < uint8_t >& bytes, const shared_space* space ) {

	const int32_t types [ 6 ] = { in.types.position, in.types.rotation, in.types.scale, in.types.rigid_body_3d, in.types.collider_3d, in.types.voxels_3d };
	carving_volume part = of;
	lathe::rigid_body_3d rigid;
	lathe::collider_3d collider;
	world::store_handle cells;
	int32_t counts [ CHUNKS_STORED ] = { };
	int32_t body = space ? sharing_find ( *space, from ) : SPACE_NONE;

	world::cells_read ( in, from, in.types.rigid_body_3d, rigid );
	world::cells_read ( in, from, in.types.collider_3d, collider );

	stock::vector3 center = stock::vector3 { static_cast < float > ( piece.low.x + piece.high.x + 1 ), static_cast < float > ( piece.low.y + piece.high.y + 1 ), static_cast < float > ( piece.low.z + piece.high.z + 1 ) } * 0.5f;
	stock::vector3d place = carving_out ( of, center );
	stock::vector3 arm = stock::relative ( place, of.placed.position );
	stock::vector3 spin = { rigid.angular_velocity.x, rigid.angular_velocity.y, rigid.angular_velocity.z };

	if ( body != SPACE_NONE )
		arm = arm - stock::rotate ( of.placed.rotation, space->space.bodies [ body ].local_center );

	stock::vector3 speed = stock::vector3 { rigid.velocity.x, rigid.velocity.y, rigid.velocity.z } + stock::cross ( spin, arm );

	part.bytes = bytes;
	sim::chunks_open ( part.bytes.data ( ), part.bytes.count ( ), part.grid );
	sim::chunks_tally ( part.grid, counts );
	rigid.kind = lathe::BODY_DYNAMIC;
	rigid.mass = stock::max ( carving_weight ( of, kit, counts ), CARVING_LIGHTEST );
	rigid.velocity = { speed.x, speed.y, speed.z };
	rigid.asleep = false;
	rigid.sleep_time = 0.0f;
	part.rule.size = { static_cast < float > ( piece.high.x - piece.low.x + 1 ) * of.rule.cell, static_cast < float > ( piece.high.y - piece.low.y + 1 ) * of.rule.cell, static_cast < float > ( piece.high.z - piece.low.z + 1 ) * of.rule.cell };
	part.rule.start = lathe::buffer < uint8_t > ( );
	part.rule.cells = lathe::buffer < uint8_t > ( );
	part.rule.hold = lathe::BREAK_LOOSE;
	part.rule.since = breaking_now ( in );
	part.rule.from = of.rule.since > 0 ? of.rule.from : world::cells_entity ( from );
	part.rule.kinds = breaking_text ( in, part.rule.kinds );
	collider.surface = breaking_text ( in, collider.surface );
	collider.model = breaking_text ( in, collider.model );
	collider.part = false;

	if ( world::store_put ( in.data, cells, bytes.data ( ), bytes.count ( ) ) )
		world::cells_hold ( part.rule.cells, cells );

	world::entity made = world::world_create_with ( in, types, 6 );

	enclosing_put ( in, made, enclosing_of ( in, from ), place, of.placed.rotation, of.placed.scale );
	world::cells_put ( in, made, in.types.rigid_body_3d, rigid );
	world::cells_put ( in, made, in.types.collider_3d, collider );
	world::cells_put ( in, made, in.types.voxels_3d, part.rule );

	if ( carving_shared ( in, from ) ) {

		lathe::net_entity tag;

		world::cells_read ( in, from, in.types.net_entity, tag );
		tag.owner = -1;
		world::cells_put ( in, made, in.types.net_entity, tag );

	}

	return made;

}

bool play::carving_keep ( world::world& in, world::entity one, const carving_volume& of ) {

	lathe::voxels_3d rule;

	if ( !world::cells_read ( in, one, in.types.voxels_3d, rule ) )
		return false;

	world::store_handle cells = world::cells_handle ( rule.cells );

	if ( !world::store_put ( in.data, cells, of.bytes.data ( ), of.bytes.count ( ) ) )
		return false;

	world::cells_hold ( rule.cells, cells );

	return world::cells_write ( in, one, in.types.voxels_3d, rule );

}

void play::carving_clear ( world::world& in, const stock::list < world::entity >& all ) {

	stock::list < world::entity > loose;
	stock::list < lathe::voxels_3d > rules;
	stock::list < int32_t > order;

	for ( world::entity one : all ) {

		lathe::voxels_3d rule;

		if ( !world::entities_alive ( in.entities, one ) || !world::cells_read ( in, one, in.types.voxels_3d, rule ) || rule.since == 0 )
			continue;

		order.push ( loose.count ( ) );
		loose.push ( one );
		rules.push ( rule );

	}

	stock::sort_stable ( order, [ & ] ( int32_t a, int32_t b ) {

		return rules [ a ].since > rules [ b ].since;

	} );

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		const lathe::voxels_3d& rule = rules [ order [ i ] ];
		int32_t newer = 0;

		for ( int32_t k = 0; k < i; k++ )
			newer += rules [ order [ k ] ].from.index == rule.from.index && rules [ order [ k ] ].from.generation == rule.from.generation ? 1 : 0;

		if ( newer >= rule.most )
			world::hierarchy_destroy_tree ( in, loose [ order [ i ] ] );

	}

}