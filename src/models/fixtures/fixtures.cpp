#include "models/fixtures/fixtures.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"

bool models::fixture_place ( const model& made, int32_t node, stock::vector3 ahead, stock::vector3 up, stock::transform& out ) {

	if ( node < 0 || node >= made.nodes.count ( ) )
		return false;

	const stock::matrix4& world = made.nodes [ node ].rest_world;
	stock::vector3 facing = stock::transform_vector ( world, ahead );
	stock::vector3 over = stock::transform_vector ( world, up );

	out = stock::transform ( );
	out.position = { world.columns [ 3 ].x, world.columns [ 3 ].y, world.columns [ 3 ].z };
	out.rotation = stock::look_rotation ( facing, over );

	return stock::is_finite ( out.position.x ) && stock::is_finite ( out.position.y ) && stock::is_finite ( out.position.z ) && stock::is_finite ( out.rotation.x + out.rotation.y + out.rotation.z + out.rotation.w );

}

void models::fixture_lamp_reach ( model_lamp& lamp, float power, float range ) {

	float reach = FIXTURE_REACH * stock::sqrt ( stock::max ( power, 0.0f ) );

	lamp.range = stock::clamp ( range > 0.0f ? stock::min ( range, reach ) : reach, FIXTURE_RANGE_LEAST, FIXTURE_RANGE_MOST );
	lamp.strength = power * FIXTURE_REACH * FIXTURE_REACH / ( lamp.range * lamp.range * fixture_fade ( 1.0f / FIXTURE_REACH ) );

}

float models::fixture_lamp_power ( const model_lamp& lamp ) {

	return lamp.strength * lamp.range * lamp.range * fixture_fade ( 1.0f / FIXTURE_REACH ) / ( FIXTURE_REACH * FIXTURE_REACH );

}

float models::fixture_fade ( float part ) {

	float window = 1.0f - part * part * part * part;

	return window * window / ( 1.0f + 8.0f * part * part );

}

void models::fixture_lamp_settle ( model_lamp& lamp ) {

	float most = stock::max ( stock::max ( lamp.color [ 0 ], lamp.color [ 1 ] ), lamp.color [ 2 ] );

	for ( float& part : lamp.color )
		part = most > 1.0f ? stock::max ( part, 0.0f ) / most : stock::max ( part, 0.0f );

	lamp.strength = stock::clamp ( most > 1.0f ? lamp.strength * most : lamp.strength, 0.0f, FIXTURE_STRENGTH_MOST );
	lamp.range = stock::clamp ( lamp.range, FIXTURE_RANGE_LEAST, FIXTURE_RANGE_MOST );
	lamp.cone = stock::clamp ( lamp.cone, 1.0f, 179.0f );
	lamp.inner = stock::clamp ( lamp.inner, 0.0f, lamp.cone );

}

void models::fixture_camera_settle ( model_camera& camera ) {

	camera.field = stock::clamp ( camera.field, FIXTURE_FIELD_LEAST, FIXTURE_FIELD_MOST );
	camera.near = stock::clamp ( camera.near, 0.001f, FIXTURE_FAR_MOST * 0.5f );
	camera.far = stock::clamp ( camera.far, camera.near * 2.0f, FIXTURE_FAR_MOST );

}

void models::fixture_scale ( model& made, float scale ) {

	for ( model_camera& camera : made.cameras ) {

		camera.near *= scale;
		camera.far *= scale;
		fixture_camera_settle ( camera );

	}

	for ( model_lamp& lamp : made.lamps ) {

		lamp.range *= scale;
		fixture_lamp_settle ( lamp );

	}

}

float models::fixture_real ( double value, float fallback ) {

	return stock::is_finite ( value ) && value > -3.0e38 && value < 3.0e38 ? static_cast < float > ( value ) : fallback;

}