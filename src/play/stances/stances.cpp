#include "play/stances/stances.h"
#include "play/characters/characters.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"

const animation::shelf_stances* play::stances_of ( const world::world& in, world::entity one ) {

	const animation::shelf_model* model = characters_model ( in, one );
	lathe::stances_3d kept;

	if ( !model || model->failed || in.types.stances_3d < 0 || !world::cells_read ( in, one, in.types.stances_3d, kept ) )
		return nullptr;

	const char* path = world::cells_text ( in, kept.stances );

	return path [ 0 ] ? animation::shelf_stances_find ( model, path ) : nullptr;

}

float play::stances_value ( const lathe::stances_3d& kept, uint32_t key ) {

	int32_t at = kept.find ( key );

	return at >= 0 && stock::is_finite ( kept.values [ at ] ) ? stock::clamp ( kept.values [ at ], 0.0f, 1.0f ) : 0.0f;

}

bool play::stances_pose ( const world::world& in, world::entity one, animation::pose& posed ) {

	const animation::shelf_stances* found = stances_of ( in, one );
	lathe::stances_3d kept;

	if ( !found || found->failed || !world::cells_read ( in, one, in.types.stances_3d, kept ) )
		return false;

	float weight = stock::is_finite ( kept.weight ) ? stock::clamp ( kept.weight, 0.0f, 1.0f ) : 0.0f;

	for ( const animation::stance& stance : found->made.stances )
		animation::stances_lay ( stance, found->model->bones, stances_value ( kept, stance.key ) * weight, posed );

	return true;

}