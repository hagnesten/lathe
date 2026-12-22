#include "play/wiring/wiring.h"
#include "play/characters/characters.h"
#include "world/cells/cells.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void play::wiring_tick ( world::world& in ) {

	if ( in.types.rig_3d < 0 || in.types.skeleton_3d < 0 )
		return;

	stock::list < world::entity > rigged;
	animation::pose posed;
	float time = wiring_time ( in );

	characters_gather ( in, in.types.rig_3d, rigged );

	for ( world::entity one : rigged ) {

		const animation::shelf_model* model = characters_model ( in, one );

		if ( !model || model->failed || !world::world_has ( in, one, in.types.skeleton_3d ) )
			continue;

		if ( !world::world_has ( in, one, in.types.animator_3d ) )
			posed = model->rest;
		else if ( !characters_pose_read ( in, one, model->bones, posed ) )
			continue;

		if ( wiring_pose ( in, one, time, posed ) )
			characters_pose_write ( in, one, posed );

	}

}

bool play::wiring_pose ( const world::world& in, world::entity one, float time, animation::pose& posed ) {

	const animation::shelf_wiring* kept = wiring_of ( in, one );
	stock::list < animation::wiring_value > values;
	lathe::rig_3d rig;
	float controls [ WIRING_CONTROLS_MOST ];

	if ( !kept || kept->failed || !world::cells_read ( in, one, in.types.rig_3d, rig ) )
		return false;

	wiring_controls ( kept->made, rig, controls );
	animation::wiring_run ( kept->made, kept->model->bones, controls, time, stock::clamp ( rig.weight, 0.0f, 1.0f ), posed, values );

	return true;

}

const animation::shelf_wiring* play::wiring_of ( const world::world& in, world::entity one ) {

	const animation::shelf_model* model = characters_model ( in, one );
	lathe::rig_3d rig;

	if ( !model || model->failed || !world::cells_read ( in, one, in.types.rig_3d, rig ) )
		return nullptr;

	const char* path = world::cells_text ( in, rig.rig );

	return path [ 0 ] ? animation::shelf_wiring_find ( model, path ) : nullptr;

}

void play::wiring_controls ( const animation::wiring& of, const lathe::rig_3d& kept, float* out ) {

	for ( int32_t c = 0; c < of.controls.count ( ); c++ ) {

		const animation::wiring_control& one = of.controls [ c ];
		int32_t at = kept.find ( one.key );
		float value = at >= 0 && stock::is_finite ( kept.values [ at ] ) ? kept.values [ at ] : one.value;

		out [ c ] = stock::clamp ( value, one.least, one.most );

	}

}

float play::wiring_time ( const world::world& in ) {

	const uint8_t* cell = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = 0.0;
	int64_t number = 0;

	if ( !cell )
		return 0.0f;

	stock::bytes_copy ( &step, cell, 8 );
	stock::bytes_copy ( &number, cell + 8, 8 );

	return static_cast < float > ( step * static_cast < double > ( number ) );

}