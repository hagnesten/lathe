#include "stock/math/transforms/transforms.h"
#include "stock/math/scalar/scalar.h"

stock::matrix4 stock::transform_matrix ( const transform& t ) {

	matrix3 turned = rotation_matrix ( t.rotation );
	matrix4 made;

	made.columns [ 0 ] = widen ( turned.columns [ 0 ] * t.scale.x, 0.0f );
	made.columns [ 1 ] = widen ( turned.columns [ 1 ] * t.scale.y, 0.0f );
	made.columns [ 2 ] = widen ( turned.columns [ 2 ] * t.scale.z, 0.0f );
	made.columns [ 3 ] = widen ( t.position, 1.0f );

	return made;

}

stock::transform stock::transform_combine ( const transform& parent, const transform& child ) {

	transform made;

	made.position = transform_point ( parent, child.position );
	made.rotation = normalize ( parent.rotation * child.rotation );
	made.scale = parent.scale * child.scale;

	return made;

}

stock::transform stock::transform_inverse ( const transform& t ) {

	transform made;
	vector3 shrink = { t.scale.x != 0.0f ? 1.0f / t.scale.x : 0.0f, t.scale.y != 0.0f ? 1.0f / t.scale.y : 0.0f, t.scale.z != 0.0f ? 1.0f / t.scale.z : 0.0f };

	made.rotation = conjugate ( normalize ( t.rotation ) );
	made.scale = shrink;
	made.position = rotate ( made.rotation, -t.position ) * shrink;

	return made;

}

stock::vector3 stock::transform_point ( const transform& t, vector3 point ) {

	return rotate ( t.rotation, point * t.scale ) + t.position;

}

stock::vector3 stock::transform_vector ( const transform& t, vector3 direction ) {

	return rotate ( t.rotation, direction * t.scale );

}

stock::vector3 stock::transform_direction ( const transform& t, vector3 direction ) {

	return rotate ( t.rotation, direction );

}

bool stock::transform_from_matrix ( const matrix4& m, transform& out ) {

	vector3 x = narrow ( m.columns [ 0 ] );
	vector3 y = narrow ( m.columns [ 1 ] );
	vector3 z = narrow ( m.columns [ 2 ] );
	vector3 size = { length ( x ), length ( y ), length ( z ) };

	if ( !( size.x > 0.0f ) || !( size.y > 0.0f ) || !( size.z > 0.0f ) )
		return false;

	matrix3 basis;

	if ( dot ( x, cross ( y, z ) ) < 0.0f )
		size.x = -size.x;

	basis.columns [ 0 ] = x / size.x;
	basis.columns [ 1 ] = y / size.y;
	basis.columns [ 2 ] = z / size.z;
	out.position = narrow ( m.columns [ 3 ] );
	out.rotation = from_matrix ( basis );
	out.scale = size;

	return true;

}

stock::transform stock::transform_lerp ( const transform& a, const transform& b, float amount ) {

	transform made;

	made.position = lerp ( a.position, b.position, amount );
	made.rotation = slerp ( a.rotation, b.rotation, amount );
	made.scale = lerp ( a.scale, b.scale, amount );

	return made;

}

bool stock::near ( const transform& a, const transform& b, float tolerance ) {

	return near ( a.position, b.position, tolerance ) && near ( a.rotation, b.rotation, tolerance ) && near ( a.scale, b.scale, tolerance );

}