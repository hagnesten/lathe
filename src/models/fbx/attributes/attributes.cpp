#include "models/fbx/attributes/attributes.h"
#include "models/fixtures/fixtures.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void models::fbx_attributes ( const fbx_file& file, model& out ) {

	bool watts = fbx_in_watts ( file );

	for ( int32_t o = 0; o < file.objects.count ( ); o++ ) {

		if ( file.objects [ o ].kind != fbx_class::LIGHT && file.objects [ o ].kind != fbx_class::CAMERA )
			continue;

		for ( int32_t up = file.objects [ o ].first_up; up >= 0; up = file.links [ up ].next_up ) {

			int32_t holder = file.links [ up ].parent;
			int32_t node = holder >= 0 && file.objects [ holder ].kind == fbx_class::MODEL ? file.objects [ holder ].node : -1;

			if ( node < 0 || file.hidden [ node ] || out.lamps.count ( ) + out.cameras.count ( ) >= MODEL_FIXTURES_MOST )
				continue;

			if ( file.objects [ o ].kind == fbx_class::LIGHT ) {

				model_lamp lamp;

				lamp.node = node;
				fbx_light ( file, o, watts, lamp );
				fbx_aim ( file, out, node, lamp.ahead, lamp.up );
				out.lamps.push ( lamp );

			} else if ( fbx_object_whole ( file, o, "CameraProjectionType", 0 ) == 0 ) {

				model_camera camera;

				camera.node = node;
				fbx_camera ( file, o, camera );
				fbx_aim ( file, out, node, camera.ahead, camera.up );
				out.cameras.push ( camera );

			}

		}

	}

}

void models::fbx_aim ( const fbx_file& file, const model& out, int32_t node, stock::vector3& ahead, stock::vector3& up ) {

	int32_t target = fbx_down_named ( file, file.models [ node ], fbx_class::MODEL, "LookAtProperty" );
	int32_t aimed = target >= 0 ? file.objects [ target ].node : -1;

	if ( aimed < 0 )
		return;

	const stock::matrix4& own = out.nodes [ node ].rest_world;
	const stock::matrix4& back = out.nodes [ node ].rest_inverse;
	const stock::vector4& to = out.nodes [ aimed ].rest_world.columns [ 3 ];
	stock::vector3 way = stock::vector3 { to.x, to.y, to.z } - stock::vector3 { own.columns [ 3 ].x, own.columns [ 3 ].y, own.columns [ 3 ].z };

	if ( !( stock::length ( way ) > 0.0f ) || stock::dot ( stock::normalize ( way ), stock::normalize ( stock::transform_vector ( own, ahead ) ) ) > FBX_AIM_SAME )
		return;

	stock::vector3 across = stock::cross ( way, { 0.0f, 1.0f, 0.0f } );

	if ( !( stock::length ( across ) > stock::length ( way ) * 0.001f ) )
		across = stock::cross ( way, { 0.0f, 0.0f, -1.0f } );

	ahead = stock::normalize ( stock::transform_vector ( back, way ) );
	up = stock::normalize ( stock::transform_vector ( back, stock::cross ( across, way ) ) );

}

void models::fbx_light ( const fbx_file& file, int32_t object, bool watts, model_lamp& made ) {

	int64_t kind = fbx_object_whole ( file, object, "LightType", 0 );
	float unit = stock::length ( stock::transform_vector ( file.turn, { 1.0f, 0.0f, 0.0f } ) );
	double color [ 3 ] = { 1.0, 1.0, 1.0 };
	double strength = stock::max ( fbx_object_real ( file, object, "Intensity", FBX_STRENGTH_FULL ) / FBX_STRENGTH_FULL, 0.0 );
	double cone = fbx_object_real ( file, object, "OuterAngle", fbx_object_real ( file, object, "Cone angle", 45.0 ) );
	double inner = fbx_object_real ( file, object, "InnerAngle", fbx_object_real ( file, object, "HotSpot", 0.0 ) );
	bool ends = fbx_object_whole ( file, object, "EnableFarAttenuation", 0 ) != 0;
	float range = ends ? fixture_real ( fbx_object_real ( file, object, "FarAttenuationEnd", 0.0 ), 0.0f ) * unit : 0.0f;

	fbx_object_vector ( file, object, "Color", color, false );
	made.kind = kind == 1 ? lamp_kind::SUN : kind == 2 ? lamp_kind::SPOT : lamp_kind::POINT;
	made.ahead = fbx_axis ( file, { 0.0f, -1.0f, 0.0f } );
	made.up = fbx_axis ( file, { 0.0f, 0.0f, -1.0f } );
	made.cone = fixture_real ( cone, 45.0f );
	made.inner = fixture_real ( inner, 0.0f );
	made.strength = fbx_object_whole ( file, object, "CastLight", 1 ) != 0 ? fixture_real ( strength, 1.0f ) : 0.0f;

	for ( int32_t i = 0; i < 3; i++ )
		made.color [ i ] = fixture_real ( color [ i ], 1.0f );

	if ( watts )
		made.strength /= stock::pi_float;

	if ( made.kind != lamp_kind::SUN && watts )
		fixture_lamp_reach ( made, made.strength / ( 4.0f * stock::pi_float ), range );
	else if ( made.kind != lamp_kind::SUN && fbx_object_whole ( file, object, "DecayType", 0 ) >= 2 )
		fixture_lamp_reach ( made, made.strength * unit * unit, range );
	else if ( range > 0.0f )
		made.range = range;

	fixture_lamp_settle ( made );

}

void models::fbx_camera ( const fbx_file& file, int32_t object, model_camera& made ) {

	float unit = stock::length ( stock::transform_vector ( file.turn, { 1.0f, 0.0f, 0.0f } ) );
	int64_t mode = fbx_object_whole ( file, object, "ApertureMode", 0 );
	double film_width = fbx_object_real ( file, object, "FilmWidth", FBX_FILM_WIDTH );
	double film_height = fbx_object_real ( file, object, "FilmHeight", FBX_FILM_HEIGHT );
	double focal = fbx_object_real ( file, object, "FocalLength", 0.0 );
	double wide = fbx_object_real ( file, object, "AspectWidth", fbx_object_real ( file, object, "AspectW", 0.0 ) );
	double high = fbx_object_real ( file, object, "AspectHeight", fbx_object_real ( file, object, "AspectH", 0.0 ) );
	double across = 0.0;
	double upward = 0.0;

	if ( mode == 3 && focal > 0.0 ) {

		across = film_width * FBX_INCH * 0.5 / focal;
		upward = film_height * FBX_INCH * 0.5 / focal;

	} else if ( mode == 0 ) {

		across = stock::tan ( stock::radians ( stock::clamp ( fbx_object_real ( file, object, "FieldOfViewX", 0.0 ), 0.0, 170.0 ) * 0.5 ) );
		upward = stock::tan ( stock::radians ( stock::clamp ( fbx_object_real ( file, object, "FieldOfViewY", 0.0 ), 0.0, 170.0 ) * 0.5 ) );

	} else {

		double one = stock::tan ( stock::radians ( stock::clamp ( fbx_object_real ( file, object, "FieldOfView", 0.0 ), 0.0, 170.0 ) * 0.5 ) );

		across = mode == 2 ? 0.0 : one;
		upward = mode == 2 ? one : film_width > 0.0 ? one * film_height / film_width : 0.0;

	}

	if ( mode == 2 && film_width > 0.0 && film_height > 0.0 )
		across = upward * film_width / film_height;

	double aside = film_width > 0.0 ? fbx_object_real ( file, object, "FilmOffsetX", 0.0 ) / film_width * across : 0.0;
	double above = film_height > 0.0 ? fbx_object_real ( file, object, "FilmOffsetY", 0.0 ) / film_height * upward : 0.0;

	if ( fbx_object_whole ( file, object, "GateFit", 0 ) == FBX_GATE_HORIZONTAL && across > 0.0 && wide > 0.0 && high > 0.0 )
		upward = across * high / wide;

	if ( upward > 0.0 && stock::is_finite ( upward ) )
		made.field = fixture_real ( 2.0 * stock::atan2 ( upward, 1.0 ) / stock::radians_per_degree, made.field );

	double wideness = wide > 0.0 && high > 0.0 ? upward * wide / high : across;

	made.shift [ 0 ] = wideness > 0.0 ? stock::clamp ( fixture_real ( aside / wideness, 0.0f ), -FBX_SHIFT_MOST, FBX_SHIFT_MOST ) : 0.0f;
	made.shift [ 1 ] = upward > 0.0 ? stock::clamp ( fixture_real ( above / upward, 0.0f ), -FBX_SHIFT_MOST, FBX_SHIFT_MOST ) : 0.0f;
	made.ahead = fbx_axis ( file, { 1.0f, 0.0f, 0.0f } );
	made.up = fbx_axis ( file, { 0.0f, 1.0f, 0.0f } );
	made.near = fixture_real ( fbx_object_real ( file, object, "NearPlane", made.near / unit ), 0.0f ) * unit;
	made.far = fixture_real ( fbx_object_real ( file, object, "FarPlane", made.far / unit ), 0.0f ) * unit;
	fixture_camera_settle ( made );

}

bool models::fbx_in_watts ( const fbx_file& file ) {

	const fbx_document& from = file.document;
	int32_t properties = fbx_child ( from, fbx_child ( from, fbx_child ( from, 0, "FBXHeaderExtension" ), "SceneInfo" ), "Properties70" );

	return fbx_text_of ( from, fbx_property_in ( from, properties, "Original|ApplicationName" ), 4 ).starts ( "Blender" );

}

stock::vector3 models::fbx_axis ( const fbx_file& file, stock::vector3 axis ) {

	return stock::normalize ( stock::transform_vector ( file.turn, axis ) );

}