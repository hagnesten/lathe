#include "play/striding/striding.h"
#include "play/characters/characters.h"
#include "play/enclosing/enclosing.h"
#include "play/pacing/pacing.h"
#include "play/sharing/sharing.h"
#include "animation/skeletal/machines/machines.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void play::striding_tick ( world::world& in, float step, world::entity only, posed_sight* sight ) {

	stock::list < world::entity > walkers;

	if ( in.types.legs_3d < 0 || in.types.skeleton_3d < 0 )
		return;

	if ( !only.valid ( ) )
		characters_gather ( in, in.types.legs_3d, walkers );
	else if ( world::world_has ( in, only, in.types.legs_3d ) )
		walkers.push ( only );

	if ( walkers.empty ( ) )
		return;

	shared_reading around ( in, false );
	stock::list < int32_t > feet;
	stock::list < int32_t > landed;
	animation::stride_plan plan;
	animation::stride_state state;
	animation::stride_reading reading;
	stock::list < animation::stride_ground > grounds;
	animation::pose posed;

	for ( world::entity one : walkers ) {

		const animation::shelf_model* model = characters_model ( in, one );
		lathe::legs_3d kept;

		if ( !model || model->failed || !pacing_poses ( in, one, only ) || !world::cells_read ( in, one, in.types.legs_3d, kept ) || !characters_pose_read ( in, one, model->bones, posed, sight ) )
			continue;

		striding_named ( world::cells_text ( in, kept.feet ), *model, feet );

		if ( !animation::striding_plan ( model->bones, feet, kept.groups, plan ) )
			continue;

		world::placed_transform placed = enclosing_seen ( in, enclosing_of ( in, one ), one, sight ? &sight->moved : nullptr );
		animation::stride_body body = { .origin = placed.position, .rotation = placed.rotation, .scale = placed.scale };
		animation::stride_rule rule = striding_rule ( kept );
		bool known = striding_state_read ( in, kept, state ) && state.legs.count ( ) == plan.limbs.count ( );
		float passed = pacing_step ( in, one, step );

		if ( only.valid ( ) && !known )
			continue;

		animation::striding_read ( plan, rule, body, state, passed, reading );

		if ( only.valid ( ) )
			animation::striding_carry ( reading, state );
		else if ( step > 0.0f || !known ) {

			physics::query_filter filter;

			filter.layers = kept.layers;
			filter.skip = sharing_find ( around.of, one );
			filter.frame = enclosing_find ( around.of, enclosing_of ( in, one ) );
			grounds.clear ( );

			for ( int32_t l = 0; l < plan.limbs.count ( ); l++ ) {

				animation::stride_ground found = striding_ground ( around.of.space, filter, kept, plan, body, reading.up, animation::striding_aim ( reading, state, l ) );

				grounds.push ( found.hit ? found : striding_ground ( around.of.space, filter, kept, plan, body, reading.up, reading.homes [ l ] ) );

			}

			animation::striding_step ( plan, rule, body, reading, grounds, passed, state, landed );
			striding_state_write ( in, one, state );

			stock::list < animation::animator_heard > heard;

			for ( int32_t leg : landed )
				heard.push ( { .clip = animation::machines_key ( model->bones.joints [ plan.limbs [ leg ].end ].name.get ( ) ), .key = animation::machines_key ( STRIDING_LANDED ), .time = 0.0f } );

			characters_heard ( in, one, heard );

		}

		if ( animation::striding_lay ( model->bones, plan, rule, body, reading, state, posed ) )
			characters_pose_write ( in, one, posed, sight );

	}

}

void play::striding_named ( const char* names, const animation::shelf_model& model, stock::list < int32_t >& out ) {

	int32_t left = model.body.parts [ animation::anatomy_part ( 0, ANATOMY_FOOT ) ];
	int32_t right = model.body.parts [ animation::anatomy_part ( 1, ANATOMY_FOOT ) ];

	out.clear ( );

	if ( !names || !names [ 0 ] ) {

		if ( left < 0 || right < 0 ) {

			animation::striding_feet ( model.bones, out );

			return;

		}

		out.push ( left );
		out.push ( right );

		return;

	}

	for ( const char* at = names; *at; ) {

		while ( *at == ' ' || *at == ',' )
			at++;

		const char* end = at;

		while ( *end && *end != ',' )
			end++;

		int32_t size = static_cast < int32_t > ( end - at );

		while ( size > 0 && at [ size - 1 ] == ' ' )
			size--;

		if ( size > 0 )
			out.push ( animation::skeletons_find ( model.bones, stock::text ( at, size ).get ( ) ) );

		at = end;

	}

}

animation::stride_rule play::striding_rule ( const lathe::legs_3d& kept ) {

	return {

		.groups = kept.groups,
		.stride = kept.stride,
		.lift = kept.lift,
		.time = kept.time,
		.ride = kept.ride,
		.tilt = kept.tilt,
		.settle = kept.settle,
		.weight = kept.weight,
		.pole = { kept.pole.x, kept.pole.y, kept.pole.z }

	};

}

animation::stride_ground play::striding_ground ( const physics::space& space, const physics::query_filter& filter, const lathe::legs_3d& kept, const animation::stride_plan& plan, const animation::stride_body& body, stock::vector3 up, stock::vector3d at ) {

	animation::stride_ground made = { .hit = false, .point = at, .up = up };
	physics::query_hit hit;
	float size = plan.length * stock::abs ( body.scale.y );
	stock::vector3 middle = { static_cast < float > ( at.x ), static_cast < float > ( at.y ), static_cast < float > ( at.z ) };
	stock::vector3 start = middle + up * ( kept.above > 0.0f ? kept.above : size * 0.75f );
	stock::vector3 end = middle - up * ( kept.reach > 0.0f ? kept.reach : size * 0.75f );

	if ( !physics::queries_ray ( space, start, end, filter, hit ) || !hit.hit )
		return made;

	made.hit = true;
	made.point = { static_cast < double > ( hit.point.x ), static_cast < double > ( hit.point.y ), static_cast < double > ( hit.point.z ) };
	made.up = hit.normal;

	return made;

}

bool play::striding_state_read ( const world::world& in, const lathe::legs_3d& kept, animation::stride_state& out ) {

	world::store_handle handle = world::cells_handle ( kept.state );
	int32_t size = world::store_size ( in.data, handle );
	const int32_t lean = static_cast < int32_t > ( sizeof ( animation::stride_lean ) );
	const int32_t leg = static_cast < int32_t > ( sizeof ( animation::stride_leg ) );

	out = animation::stride_state ( );

	if ( size < lean + leg )
		return false;

	const uint8_t* bytes = world::store_bytes ( in.data, handle );

	stock::bytes_copy ( &out.lean, bytes, lean );
	out.legs.resize ( ( size - lean ) / leg );
	stock::bytes_copy ( out.legs.data ( ), bytes + lean, out.legs.count ( ) * leg );

	return true;

}

void play::striding_state_write ( world::world& in, world::entity one, const animation::stride_state& state ) {

	const int32_t lean = static_cast < int32_t > ( sizeof ( animation::stride_lean ) );
	const int32_t legs = state.legs.count ( ) * static_cast < int32_t > ( sizeof ( animation::stride_leg ) );
	stock::list < uint8_t > bytes;

	bytes.resize ( lean + legs );
	stock::bytes_copy ( bytes.data ( ), &state.lean, lean );
	stock::bytes_copy ( bytes.data ( ) + lean, state.legs.data ( ), legs );
	characters_buffer_set ( in, one, in.types.legs_3d, TYPES_LEGS_3D_STATE, bytes );

}