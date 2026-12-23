#include "play/photometry/photometry.h"
#include "graphics/grading/grading.h"
#include "stock/math/scalar/scalar.h"

float play::photometry_shown ( const lathe::photo_3d& photo ) {

	float aperture = stock::clamp ( photo.aperture, 0.5f, 64.0f );
	float shutter = stock::clamp ( photo.shutter, 0.01f, 100000.0f );
	float iso = stock::clamp ( photo.iso, 1.0f, 1000000.0f );

	return iso / ( 100.0f * PHOTOMETRY_FULL * aperture * aperture * shutter );

}

float play::photometry_strength ( const lathe::light_3d& light, const graphics::mesh_lamp& lamp, float shown ) {

	if ( light.unit == lathe::LIGHT_3D_PLAIN )
		return light.intensity;

	if ( light.kind == lathe::LIGHT_3D_AREA ) {

		float high = lamp.form == MESH_LAMP_BALL ? lamp.half_wide : lamp.half_high;
		bool curved = lamp.form == MESH_LAMP_DISC || lamp.form == MESH_LAMP_BALL;
		float seen = stock::max ( lamp.half_wide * high * ( curved ? stock::pi_float : 4.0f ), PHOTOMETRY_AREA_LEAST );
		float surface = seen * ( lamp.form == MESH_LAMP_BALL ? 4.0f : lamp.form == MESH_LAMP_TUBE ? stock::pi_float : 1.0f );

		if ( light.unit == lathe::LIGHT_3D_NITS )
			return light.intensity * shown;

		return light.intensity * shown / ( light.unit == lathe::LIGHT_3D_LUMENS ? surface * stock::pi_float : seen );

	}

	float strength = light.intensity * shown / stock::pi_float;

	if ( light.unit == lathe::LIGHT_3D_LUMENS && light.kind == lathe::LIGHT_3D_POINT )
		return strength / ( 4.0f * stock::pi_float );

	if ( light.unit == lathe::LIGHT_3D_LUMENS && light.kind == lathe::LIGHT_3D_SPOT )
		return strength / ( stock::pi_float * ( 2.0f - lamp.outer - lamp.inner ) );

	return strength;

}

stock::vector3 play::photometry_tint ( float kelvin ) {

	if ( !( kelvin > 0.0f ) )
		return { 1.0f, 1.0f, 1.0f };

	stock::vector3 seen = graphics::grading_white ( kelvin, 0.0f );

	return { stock::max ( 3.2404542f * seen.x - 1.5371385f * seen.y - 0.4985314f * seen.z, 0.0f ), stock::max ( -0.9692660f * seen.x + 1.8760108f * seen.y + 0.0415560f * seen.z, 0.0f ), stock::max ( 0.0556434f * seen.x - 0.2040259f * seen.y + 1.0572252f * seen.z, 0.0f ) };

}

void play::photometry_light ( const lathe::light_3d& light, const graphics::mesh_lamp& lamp, float shown, float* out ) {

	stock::vector3 tint = photometry_tint ( light.kelvin );
	float strength = photometry_strength ( light, lamp, shown );

	out [ 0 ] = light.color.x * tint.x * strength;
	out [ 1 ] = light.color.y * tint.y * strength;
	out [ 2 ] = light.color.z * tint.z * strength;

}