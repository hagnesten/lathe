#include "play/camerawork/parting/parting.h"
#include "play/camerawork/shots/shots.h"
#include "world/links/transforms/transforms.h"
#include "world/queries/queries.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void play::parting_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, PARTING_SYSTEM ) >= 0 )
		return;

	const int32_t reads [ 9 ] = { types->tick, types->position, types->rotation, types->scale, types->position_2d, types->rotation_2d, types->scale_2d, types->parent, types->children };
	const int32_t writes [ 3 ] = { types->parting, types->camera_2d, types->camera_3d };
	world::system_record made;

	made.name = stock::text ( PARTING_SYSTEM );
	made.when = world::phase::AFTER_TICK;
	made.run = parting_tick;
	made.module = -1;

	for ( int32_t type : reads )
		made.reads.push ( type );

	for ( int32_t type : writes )
		made.writes.push ( type );

	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::parting_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	float step = shots_step_of ( in );
	world::query_walk walk;
	world::query_chunk chunk;

	while ( step > 0.0f && world::query_each ( in, in.types.parting, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			parting_one ( in, chunk.ids [ r ], step );

}

float play::parting_wanted ( const lathe::parting& one, double away ) {

	float room = one.far - one.near;

	if ( room <= 0.0f )
		return away > one.near ? 0.5f : 0.0f;

	return stock::saturate ( ( static_cast < float > ( away ) - one.near ) / room ) * 0.5f;

}

void play::parting_views ( float line, bool stacked, lathe::vector4& first, lathe::vector4& other ) {

	float kept = 1.0f - line;

	if ( stacked ) {

		first = { 0.0f, 0.0f, 1.0f, kept };
		other = { 0.0f, kept, 1.0f, line };

	} else {

		first = { 0.0f, 0.0f, kept, 1.0f };
		other = { kept, 0.0f, line, 1.0f };

	}

}

bool play::parting_view ( world::world& in, world::entity camera, const lathe::vector4& view ) {

	bool flat = world::world_has ( in, camera, in.types.camera_2d );
	uint8_t* cell = flat ? world::world_write ( in, camera, in.types.camera_2d ) : world::world_write ( in, camera, in.types.camera_3d );

	if ( !cell )
		return false;

	int64_t offset = flat ? __builtin_offsetof ( lathe::camera_2d, view ) : __builtin_offsetof ( lathe::camera_3d, view );

	stock::bytes_copy ( cell + offset, &view, sizeof ( view ) );

	return true;

}

void play::parting_one ( world::world& in, world::entity one, float step ) {

	lathe::parting part;
	world::entity first;
	world::entity second;
	world::entity other;

	stock::bytes_copy ( &part, world::world_read ( in, one, in.types.parting ), sizeof ( part ) );
	stock::bytes_copy ( &first, &part.first, 8 );
	stock::bytes_copy ( &second, &part.second, 8 );
	stock::bytes_copy ( &other, &part.other, 8 );

	float wanted = 0.0f;

	if ( world::transforms_placed ( in, first ) && world::transforms_placed ( in, second ) ) {

		stock::vector3d a = world::transforms_world ( in, first ).position;
		stock::vector3d b = world::transforms_world ( in, second ).position;
		double x = b.x - a.x;
		double y = b.y - a.y;
		double z = b.z - a.z;

		wanted = parting_wanted ( part, stock::sqrt ( x * x + y * y + z * z ) );

	}

	float share = part.held && part.settle > 0.0f ? 1.0f - stock::exp ( -PARTING_CATCH * step / part.settle ) : 1.0f;

	part.line += ( wanted - part.line ) * share;
	part.held = 1;

	if ( stock::abs ( wanted - part.line ) < PARTING_CLOSE )
		part.line = wanted;

	lathe::vector4 near;
	lathe::vector4 away;

	parting_views ( part.line, part.stacked, near, away );
	parting_view ( in, one, near );
	parting_view ( in, other, away );
	stock::bytes_copy ( world::world_write ( in, one, in.types.parting ), &part, sizeof ( part ) );

}