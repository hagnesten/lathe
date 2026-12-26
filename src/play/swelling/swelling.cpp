#include "play/swelling/swelling.h"
#include "play/enclosing/enclosing.h"
#include "stock/math/scalar/scalar.h"
#include "world/cells/cells.h"

bool play::swelling_height ( const void* given, double x, double z, float ago, float& out ) {

	const swell& of = *static_cast < const swell* > ( given );

	if ( of.half [ 0 ] > 0.0 && ( stock::abs ( x - of.place [ 0 ] ) > of.half [ 0 ] || stock::abs ( z - of.place [ 1 ] ) > of.half [ 1 ] ) )
		return false;

	out = lathe::water_at ( of.waves, x, z, of.seconds - static_cast < double > ( ago ) ).moved.y;

	return true;

}

bool play::swelling_read ( const world::world& in, world::entity one, double seconds, swell& out ) {

	lathe::water_3d water;

	if ( !world::cells_read ( in, one, in.types.water_3d, water ) )
		return false;

	stock::vector3d place = enclosing_place ( in, one ).position;
	bool ends = water.size.x > 0.0f && water.size.y > 0.0f;

	out.waves = lathe::water_make ( water );
	out.place [ 0 ] = place.x;
	out.place [ 1 ] = place.z;
	out.half [ 0 ] = ends ? static_cast < double > ( water.size.x ) * 0.5 : 0.0;
	out.half [ 1 ] = ends ? static_cast < double > ( water.size.y ) * 0.5 : 0.0;
	out.seconds = seconds;

	return true;

}