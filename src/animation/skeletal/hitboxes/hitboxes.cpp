#include "animation/skeletal/hitboxes/hitboxes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"

void animation::hitboxes_bones ( const shelf_model& model, stock::list < bone_capsule >& out ) {

	out.clear ( );

	for ( const shelf_bone& sized : model.sizes ) {

		bone_capsule made;

		if ( hitboxes_bone ( model, sized, made ) )
			out.push ( made );

	}

}

bool animation::hitboxes_bone ( const shelf_model& model, const shelf_bone& sized, bone_capsule& out ) {

	if ( sized.points <= 0 || sized.joint < 0 || sized.joint >= model.bones.joints.count ( ) )
		return false;

	out = bone_capsule ( );
	out.joint = sized.joint;
	out.child = sized.child;

	stock::vector3 reach = sized.child >= 0 ? model.bones.joints [ sized.child ].rest.position : stock::vector3 { 0.0f, 0.0f, 0.0f };
	float length = stock::length ( reach );

	if ( length >= HITBOXES_LEAST_LENGTH ) {

		out.a = { 0.0f, 0.0f, 0.0f };
		out.b = reach;

	} else {

		out.a = ( sized.low + sized.high ) * 0.5f;
		out.b = out.a;

	}

	float widest = 0.0f;

	for ( int32_t corner = 0; corner < 8; corner++ ) {

		stock::vector3 spot = { corner & 1 ? sized.high.x : sized.low.x, corner & 2 ? sized.high.y : sized.low.y, corner & 4 ? sized.high.z : sized.low.z };

		widest = stock::max ( widest, stock::length ( spot - hitboxes_closest ( out.a, out.b, spot ) ) );

	}

	out.radius = stock::max ( widest, HITBOXES_LEAST_RADIUS );

	return true;

}

void animation::hitboxes_place ( const shelf_model& model, const stock::list < bone_capsule >& bones, const pose& posed, const stock::transform& body, stock::list < hit_capsule >& out ) {

	stock::list < stock::transform > places;
	float grown = stock::max ( stock::abs ( body.scale.x ), stock::max ( stock::abs ( body.scale.y ), stock::abs ( body.scale.z ) ) );

	out.clear ( );
	skeletons_places ( model.bones, posed, places );

	if ( places.empty ( ) )
		return;

	for ( const bone_capsule& bone : bones ) {

		stock::transform placed = stock::transform_combine ( body, places [ bone.joint ] );
		hit_capsule made;

		made.joint = bone.joint;
		made.a = stock::transform_point ( placed, bone.a );
		made.b = stock::transform_point ( placed, bone.b );
		made.radius = bone.radius * grown;
		out.push ( made );

	}

}

bool animation::hitboxes_ray ( const stock::list < hit_capsule >& capsules, stock::vector3 from, stock::vector3 toward, float reach, hit_found& out ) {

	float size = stock::length ( toward );
	bool found = false;

	out = hit_found ( );

	if ( size < HITBOXES_SHORTEST )
		return false;

	stock::vector3 along = toward / size;

	for ( const hit_capsule& one : capsules ) {

		float distance = 0.0f;

		if ( !hitboxes_capsule_ray ( one, from, along, reach, distance ) || ( found && distance >= out.distance ) )
			continue;

		found = true;
		out.joint = one.joint;
		out.distance = distance;
		out.point = from + along * distance;

		stock::vector3 away = out.point - hitboxes_closest ( one.a, one.b, out.point );

		out.normal = stock::length_squared ( away ) > HITBOXES_SHORTEST ? stock::normalize ( away ) : -along;

	}

	return found;

}

bool animation::hitboxes_capsule_ray ( const hit_capsule& one, stock::vector3 from, stock::vector3 toward, float reach, float& distance ) {

	stock::vector3 spine = one.b - one.a;
	stock::vector3 start = from - one.a;
	float long_way = stock::dot ( spine, spine );
	bool found = false;
	float best = reach;
	float sphere = 0.0f;

	if ( long_way > HITBOXES_SHORTEST ) {

		float slope = stock::dot ( toward, spine );
		float offset = stock::dot ( start, spine );
		float flat = long_way - slope * slope;
		float side = long_way * stock::dot ( start, toward ) - offset * slope;
		float far = long_way * ( stock::dot ( start, start ) - one.radius * one.radius ) - offset * offset;

		if ( flat > HITBOXES_SHORTEST ) {

			float opening = side * side - flat * far;

			if ( opening >= 0.0f ) {

				float when = ( -side - stock::sqrt ( opening ) ) / flat;
				float along = offset + when * slope;

				if ( when >= 0.0f && when <= best && along >= 0.0f && along <= long_way ) {

					best = when;
					found = true;

				}

			}

		}

	}

	if ( hitboxes_sphere_ray ( one.a, one.radius, from, toward, sphere ) && sphere <= best ) {

		best = sphere;
		found = true;

	}

	if ( hitboxes_sphere_ray ( one.b, one.radius, from, toward, sphere ) && sphere <= best ) {

		best = sphere;
		found = true;

	}

	distance = best;

	return found;

}

bool animation::hitboxes_sphere_ray ( stock::vector3 center, float radius, stock::vector3 from, stock::vector3 toward, float& distance ) {

	stock::vector3 apart = from - center;
	float along = stock::dot ( apart, toward );
	float outside = stock::dot ( apart, apart ) - radius * radius;

	if ( outside > 0.0f && along > 0.0f )
		return false;

	float opening = along * along - outside;

	if ( opening < 0.0f )
		return false;

	distance = stock::max ( -along - stock::sqrt ( opening ), 0.0f );

	return true;

}

int32_t animation::hitboxes_nearest ( const stock::list < hit_capsule >& capsules, stock::vector3 point ) {

	int32_t nearest = -1;
	float best = 0.0f;

	for ( int32_t i = 0; i < capsules.count ( ); i++ ) {

		float gap = stock::length ( point - hitboxes_closest ( capsules [ i ].a, capsules [ i ].b, point ) ) - capsules [ i ].radius;

		if ( nearest < 0 || gap < best ) {

			best = gap;
			nearest = i;

		}

	}

	return nearest;

}

stock::vector3 animation::hitboxes_closest ( stock::vector3 a, stock::vector3 b, stock::vector3 point ) {

	stock::vector3 spine = b - a;
	float long_way = stock::dot ( spine, spine );

	if ( long_way <= HITBOXES_SHORTEST )
		return a;

	float share = stock::clamp ( stock::dot ( point - a, spine ) / long_way, 0.0f, 1.0f );

	return a + spine * share;

}