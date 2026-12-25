#include "graphics/stills/paths/paths.h"
#include "graphics/reflections/reflections.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

float graphics::paths_most ( stock::vector3 of ) {

	return stock::max ( of.x, stock::max ( of.y, of.z ) );

}

void graphics::paths_across ( stock::vector3 n, stock::vector3& x, stock::vector3& y ) {

	x = stock::normalize ( stock::cross ( n, stock::abs ( n.y ) < 0.9f ? stock::vector3 { 0.0f, 1.0f, 0.0f } : stock::vector3 { 1.0f, 0.0f, 0.0f } ) );
	y = stock::cross ( n, x );

}

stock::vector3 graphics::paths_fresnel ( const still_surface& surface, float along ) {

	stock::vector3 facing = stock::vector3 { 0.04f, 0.04f, 0.04f } * ( 1.0f - surface.metal ) + surface.color * surface.metal;
	float edge = 1.0f - stock::clamp ( along, 0.0f, 1.0f );

	return facing + ( stock::vector3 { 1.0f, 1.0f, 1.0f } - facing ) * ( edge * edge * edge * edge * edge );

}

stock::vector3 graphics::paths_shade ( const path_place& place, stock::vector3 toward ) {

	stock::vector3 half = stock::normalize ( toward + place.seen );
	float light = stock::dot ( place.normal, toward );
	float seen = stock::max ( stock::dot ( place.normal, place.seen ), 0.0001f );
	float up = stock::max ( stock::dot ( place.normal, half ), 0.0f );
	float spread = stock::max ( place.surface.rough * place.surface.rough, REFLECTIONS_LEAST_SPREAD );
	float square = spread * spread;
	float narrow = up * up * ( square - 1.0f ) + 1.0f;

	if ( light <= 0.0f )
		return { };

	float open = 0.5f / stock::max ( light * stock::sqrt ( seen * seen * ( 1.0f - square ) + square ) + seen * stock::sqrt ( light * light * ( 1.0f - square ) + square ), 0.00001f );
	stock::vector3 fresnel = paths_fresnel ( place.surface, stock::dot ( place.seen, half ) );
	stock::vector3 matte = ( stock::vector3 { 1.0f, 1.0f, 1.0f } - fresnel ) * place.surface.color * ( 1.0f - place.surface.metal );

	return ( matte + fresnel * place.again * ( square / ( narrow * narrow ) * open ) ) * light;

}

stock::vector3 graphics::paths_sky ( const mesh_light& light, stock::vector3 way, bool matte ) {

	if ( !light.sky )
		return stock::vector3 { light.ambient [ 0 ], light.ambient [ 1 ], light.ambient [ 2 ] } * ( matte ? 0.8f + 0.3f * way.y : stock::lerp ( 0.35f, 1.4f, stock::smoothstep ( -0.3f, 0.7f, way.y ) ) );

	const float* far = way.y >= 0.0f ? light.sky_top : light.sky_ground;
	stock::vector3 middle = { light.sky_horizon [ 0 ], light.sky_horizon [ 1 ], light.sky_horizon [ 2 ] };
	stock::vector3 seen = middle + ( stock::vector3 { far [ 0 ], far [ 1 ], far [ 2 ] } - middle ) * stock::sqrt ( stock::abs ( way.y ) );

	return matte ? seen * light.sky_light : seen;

}

stock::vector3 graphics::paths_sun_disc ( const mesh_light& light, stock::vector3 way ) {

	stock::vector3 toward = stock::normalize ( stock::vector3 { -light.sun [ 0 ], -light.sun [ 1 ], -light.sun [ 2 ] } );
	float facing = stock::dot ( way, toward );
	float edge = stock::cos ( stock::clamp ( light.sun_size, 0.0f, 20.0f ) * 0.5f * stock::pi_float / 180.0f );
	float disc = light.sun_size > 0.0f ? stock::smoothstep ( edge - ( 1.0f - edge ) * 0.15f, edge, facing ) * MESH_SUN_DISC_BRIGHT : 0.0f;

	return stock::vector3 { light.sun_color [ 0 ], light.sun_color [ 1 ], light.sun_color [ 2 ] } * ( disc + stock::pow ( stock::max ( facing, 0.0f ), 800.0f ) * 0.5f );

}

bool graphics::path_nearest::operator ( ) ( int32_t triangle ) {

	const stock::ray_triangle& one = scene.triangles [ triangle ];
	stock::ray_hit tried = hit;

	if ( !stock::rays_touch ( scene.points, one, from, way, tried ) )
		return false;

	float open = looks_open ( scene, one, tried );

	if ( open >= 1.0f || stock::random_unit ( random ) < open ) {

		hit = tried;
		hit.triangle = triangle;

	}

	return false;

}

bool graphics::path_blocked::operator ( ) ( int32_t triangle ) {

	const stock::ray_triangle& one = scene.triangles [ triangle ];
	const still_surface& surface = scene.surfaces [ one.surface ];
	stock::ray_hit tried = hit;

	if ( !surface.casts || ( surface.layers & casters ) == 0 || !stock::rays_touch ( scene.points, one, from, way, tried ) )
		return false;

	float open = looks_open ( scene, one, tried ) * ( 1.0f - surface.glass );

	if ( open >= 1.0f || stock::random_unit ( random ) < open )
		hit.triangle = triangle;

	return hit.triangle >= 0;

}

bool graphics::paths_open ( const still_scene& scene, const path_place& place, const path_light& light, stock::random_state& random ) {

	stock::ray_hit hit;
	path_blocked blocked { scene, place.at, light.toward, light.casters, hit, random };

	if ( light.casters == 0 )
		return true;

	hit.away = light.away;
	stock::rays_walk ( scene.tree, blocked.from, blocked.way, hit.away, blocked );

	return hit.triangle < 0;

}

float graphics::paths_lamp_fade ( const mesh_lamp& lamp, stock::vector3 toward, float away ) {

	float reach = away / stock::max ( lamp.range, 0.0001f );
	float window = stock::max ( 1.0f - reach * reach * reach * reach, 0.0f );
	float fade = window * window;

	if ( lamp.kind == MESH_LAMP_PANEL )
		return fade;

	fade = lamp.real ? fade / stock::max ( away * away, 0.0001f ) : fade / ( 1.0f + 8.0f * reach * reach );

	if ( lamp.kind == MESH_LAMP_SPOT )
		fade *= stock::smoothstep ( lamp.outer, stock::max ( lamp.inner, lamp.outer + 0.0001f ), -stock::dot ( toward, { lamp.toward [ 0 ], lamp.toward [ 1 ], lamp.toward [ 2 ] } ) );

	return fade;

}

bool graphics::paths_lamp_point ( const mesh_lamp& lamp, stock::vector3 at, stock::random_state& random, path_light& out ) {

	stock::vector3 middle = { lamp.position [ 0 ], lamp.position [ 1 ], lamp.position [ 2 ] };
	stock::vector3 across = { lamp.across [ 0 ], lamp.across [ 1 ], lamp.across [ 2 ] };
	stock::vector3 faces = { lamp.toward [ 0 ], lamp.toward [ 1 ], lamp.toward [ 2 ] };
	stock::vector3 up = stock::cross ( across, faces );
	stock::vector3 to_middle = middle - at;
	stock::vector3 spot = middle;
	float middle_away = stock::length ( to_middle );
	float turn = stock::random_unit ( random ) * 2.0f * stock::pi_float;
	float part = stock::random_unit ( random );
	float area = 0.0f;

	if ( middle_away <= 0.0001f || middle_away >= lamp.range )
		return false;

	if ( lamp.kind != MESH_LAMP_PANEL ) {

		stock::vector3 x;
		stock::vector3 y;

		paths_across ( to_middle / middle_away, x, y );
		spot = middle + ( x * stock::cos ( turn ) + y * stock::sin ( turn ) ) * ( stock::sqrt ( part ) * lamp.wide );

	} else if ( lamp.form == MESH_LAMP_FLAT ) {

		area = 4.0f * lamp.half_wide * lamp.half_high;
		spot = middle + across * ( ( part * 2.0f - 1.0f ) * lamp.half_wide ) + up * ( ( turn / stock::pi_float - 1.0f ) * lamp.half_high );

	} else if ( lamp.form == MESH_LAMP_DISC ) {

		area = stock::pi_float * lamp.half_wide * lamp.half_high;
		spot = middle + ( across * ( stock::cos ( turn ) * lamp.half_wide ) + up * ( stock::sin ( turn ) * lamp.half_high ) ) * stock::sqrt ( part );

	} else if ( lamp.form == MESH_LAMP_TUBE ) {

		area = 4.0f * stock::pi_float * lamp.half_wide * lamp.half_high;
		faces = up * stock::sin ( turn ) + faces * stock::cos ( turn );
		spot = middle + across * ( ( part * 2.0f - 1.0f ) * lamp.half_wide ) + faces * lamp.half_high;

	} else {

		float level = part * 2.0f - 1.0f;

		area = 4.0f * stock::pi_float * lamp.half_wide * lamp.half_wide;
		faces = across * level + ( up * stock::sin ( turn ) + faces * stock::cos ( turn ) ) * stock::sqrt ( stock::max ( 1.0f - level * level, 0.0f ) );
		spot = middle + faces * lamp.half_wide;

	}

	stock::vector3 way = spot - at;
	float away = stock::length ( way );
	float strength = paths_lamp_fade ( lamp, to_middle / middle_away, middle_away );

	if ( away <= 0.0001f )
		return false;

	out.toward = way / away;
	out.away = away - PATHS_NUDGE;
	out.casters = lamp.shadows ? lamp.casters : 0;

	if ( lamp.kind == MESH_LAMP_PANEL )
		strength *= stock::max ( -stock::dot ( out.toward, faces ), 0.0f ) * area / ( away * away * stock::pi_float );

	out.color = stock::vector3 { lamp.color [ 0 ], lamp.color [ 1 ], lamp.color [ 2 ] } * strength;

	return strength > 0.0f;

}

stock::vector3 graphics::paths_direct ( const still_scene& scene, const path_place& place, stock::random_state& random ) {

	const mesh_light& light = scene.light;
	stock::vector3 sum;
	float total = 0.0f;
	int32_t chosen = -1;

	if ( ( place.surface.layers & light.sun_layers ) != 0 ) {

		path_light sun;
		stock::vector3 x;
		stock::vector3 y;
		stock::vector3 toward = stock::normalize ( stock::vector3 { -light.sun [ 0 ], -light.sun [ 1 ], -light.sun [ 2 ] } );
		float turn = stock::random_unit ( random ) * 2.0f * stock::pi_float;

		paths_across ( toward, x, y );
		sun.toward = stock::normalize ( toward + ( x * stock::cos ( turn ) + y * stock::sin ( turn ) ) * ( stock::sqrt ( stock::random_unit ( random ) ) * light.sun_wide ) );
		sun.color = { light.sun_color [ 0 ], light.sun_color [ 1 ], light.sun_color [ 2 ] };
		sun.casters = light.sun_shadows ? light.sun_casters : 0;

		stock::vector3 lit = paths_shade ( place, sun.toward ) * sun.color;

		if ( paths_most ( lit ) > 0.0f && paths_open ( scene, place, sun, random ) )
			sum = lit;

	}

	for ( int32_t i = 0; i < light.lamps.count ( ); i++ ) {

		const mesh_lamp& lamp = light.lamps [ i ];
		stock::vector3 way = stock::vector3 { lamp.position [ 0 ], lamp.position [ 1 ], lamp.position [ 2 ] } - place.at;
		float away = stock::max ( stock::length ( way ), 0.0001f );
		float share = ( place.surface.layers & lamp.layers ) != 0 ? paths_most ( { lamp.color [ 0 ], lamp.color [ 1 ], lamp.color [ 2 ] } ) * paths_lamp_fade ( lamp, way / away, away ) : 0.0f;

		total += share;

		if ( share > 0.0f && stock::random_unit ( random ) * total <= share )
			chosen = i;

	}

	if ( chosen < 0 )
		return sum;

	const mesh_lamp& lamp = light.lamps [ chosen ];
	stock::vector3 way = stock::vector3 { lamp.position [ 0 ], lamp.position [ 1 ], lamp.position [ 2 ] } - place.at;
	float away = stock::max ( stock::length ( way ), 0.0001f );
	float share = paths_most ( { lamp.color [ 0 ], lamp.color [ 1 ], lamp.color [ 2 ] } ) * paths_lamp_fade ( lamp, way / away, away );
	path_light one;

	if ( !paths_lamp_point ( lamp, place.at, random, one ) )
		return sum;

	stock::vector3 lit = paths_shade ( place, one.toward ) * one.color;

	return paths_most ( lit ) > 0.0f && paths_open ( scene, place, one, random ) ? sum + lit * ( total / share ) : sum;

}

stock::vector3 graphics::paths_bumped ( const still_scene& scene, const stock::ray_triangle& one, const stock::ray_hit& hit, stock::vector2 uv, stock::vector3 smooth ) {

	const still_surface& surface = scene.surfaces [ one.surface ];
	stock::vector4 read = looks_sample ( scene, surface, STILL_PICTURE_BUMPS, uv );
	stock::vector4 along = scene.tangents [ one.corners [ 0 ] ] * ( 1.0f - hit.u - hit.v ) + scene.tangents [ one.corners [ 1 ] ] * hit.u + scene.tangents [ one.corners [ 2 ] ] * hit.v;
	stock::vector3 across = stock::narrow ( along ) - smooth * stock::dot ( smooth, stock::narrow ( along ) );

	if ( surface.pictures [ STILL_PICTURE_BUMPS ] < 0 || stock::dot ( across, across ) < 0.000001f )
		return smooth;

	across = stock::normalize ( across );

	stock::vector3 up = stock::cross ( smooth, across ) * ( along.w < 0.0f ? -1.0f : 1.0f );

	return stock::normalize ( across * ( ( read.x * 2.0f - 1.0f ) * surface.bump_scale ) + up * ( ( read.y * 2.0f - 1.0f ) * surface.bump_scale ) + smooth * ( read.z * 2.0f - 1.0f ) );

}

bool graphics::paths_through ( const path_place& place, stock::random_state& random, path_step& out ) {

	stock::vector3 x;
	stock::vector3 y;

	paths_across ( place.normal, x, y );

	stock::vector3 seen = { stock::dot ( place.seen, x ), stock::dot ( place.seen, y ), stock::max ( stock::dot ( place.seen, place.normal ), 0.0001f ) };
	stock::vector3 facing = paths_half ( seen, place.surface.rough, random );
	stock::vector3 half = x * facing.x + y * facing.y + place.normal * facing.z;
	float along = stock::dot ( place.seen, half );
	float ratio = place.inside ? place.surface.bend : 1.0f / stock::max ( place.surface.bend, 1.0f );
	float left = 1.0f - ratio * ratio * ( 1.0f - along * along );
	float deep = stock::sqrt ( stock::max ( left, 0.0f ) );
	float edge = 1.0f - ( place.inside ? deep : along );
	float mirrored = left <= 0.0f ? 1.0f : 0.04f + 0.96f * edge * edge * edge * edge * edge;

	out.mirrored = true;
	out.share = { 1.0f, 1.0f, 1.0f };

	if ( stock::random_unit ( random ) < mirrored ) {

		out.way = stock::normalize ( half * ( 2.0f * along ) - place.seen );

		return stock::dot ( out.way, place.faces ) > 0.0f;

	}

	out.way = stock::normalize ( half * ( ratio * along - deep ) - place.seen * ratio );
	out.share = place.inside ? out.share : place.surface.color;

	return stock::dot ( out.way, place.faces ) < 0.0f;

}

stock::vector3 graphics::paths_half ( stock::vector3 seen, float rough, stock::random_state& random ) {

	float spread = stock::max ( rough * rough, REFLECTIONS_LEAST_SPREAD );
	stock::vector3 bent = stock::normalize ( stock::vector3 { seen.x * spread, seen.y * spread, seen.z } );
	float rise = ( 1.0f - stock::random_unit ( random ) ) * ( 1.0f + bent.z ) - bent.z;
	float out = stock::sqrt ( stock::max ( 1.0f - rise * rise, 0.0f ) );
	float turn = stock::random_unit ( random ) * 2.0f * stock::pi_float;

	return stock::normalize ( stock::vector3 { ( out * stock::cos ( turn ) + bent.x ) * spread, ( out * stock::sin ( turn ) + bent.y ) * spread, stock::max ( rise + bent.z, 0.000001f ) } );

}

bool graphics::paths_turn ( const path_place& place, stock::random_state& random, path_step& out ) {

	stock::vector3 x;
	stock::vector3 y;
	const still_surface& surface = place.surface;

	paths_across ( place.normal, x, y );
	out.mirrored = stock::random_unit ( random ) < place.mirrors;

	if ( out.mirrored ) {

		stock::vector3 seen = { stock::dot ( place.seen, x ), stock::dot ( place.seen, y ), stock::max ( stock::dot ( place.seen, place.normal ), 0.0001f ) };
		stock::vector3 half = paths_half ( seen, surface.rough, random );
		float along = stock::dot ( seen, half );
		stock::vector3 light = half * ( 2.0f * along ) - seen;
		float square = stock::max ( surface.rough * surface.rough, REFLECTIONS_LEAST_SPREAD );

		square *= square;

		if ( light.z <= 0.0f )
			return false;

		float hidden = ( stock::sqrt ( 1.0f + square * ( 1.0f / ( seen.z * seen.z ) - 1.0f ) ) - 1.0f ) * 0.5f;
		float blocked = ( stock::sqrt ( 1.0f + square * ( 1.0f / ( light.z * light.z ) - 1.0f ) ) - 1.0f ) * 0.5f;

		out.way = stock::normalize ( x * light.x + y * light.y + place.normal * light.z );
		out.share = paths_fresnel ( surface, along ) * place.again * ( ( 1.0f + hidden ) / ( 1.0f + hidden + blocked ) / place.mirrors );

	} else {

		float turn = stock::random_unit ( random ) * 2.0f * stock::pi_float;
		float part = stock::random_unit ( random );
		float wide = stock::sqrt ( part );

		out.way = stock::normalize ( x * ( stock::cos ( turn ) * wide ) + y * ( stock::sin ( turn ) * wide ) + place.normal * stock::sqrt ( 1.0f - part ) );

		stock::vector3 fresnel = paths_fresnel ( surface, stock::dot ( place.seen, stock::normalize ( place.seen + out.way ) ) );

		out.share = ( stock::vector3 { 1.0f, 1.0f, 1.0f } - fresnel ) * surface.color * ( ( 1.0f - surface.metal ) / ( 1.0f - place.mirrors ) );

	}

	return stock::dot ( out.way, place.faces ) > 0.0f;

}

bool graphics::paths_meet ( const still_scene& scene, const stock::vector2* strengths, stock::vector3 from, stock::vector3 way, stock::random_state& random, path_place& out ) {

	stock::ray_hit hit;
	path_nearest nearest { scene, from, way, hit, random };

	stock::rays_walk ( scene.tree, from, way, hit.away, nearest );

	if ( hit.triangle < 0 )
		return false;

	const stock::ray_triangle& one = scene.triangles [ hit.triangle ];
	stock::vector3 corner = scene.points [ one.corners [ 0 ] ];
	stock::vector3 at = from + way * hit.away;
	stock::vector2 uv = looks_uv ( scene, one, hit );

	out.surface = scene.surfaces [ one.surface ];
	looks_read ( scene, uv, looks_tint ( scene, one, hit ), out.surface );
	out.surface.metal = stock::clamp ( out.surface.metal, 0.0f, 1.0f );
	out.surface.rough = stock::clamp ( out.surface.rough, PATHS_LEAST_ROUGH, 1.0f );
	out.seen = -way;
	out.faces = stock::normalize ( stock::cross ( scene.points [ one.corners [ 1 ] ] - corner, scene.points [ one.corners [ 2 ] ] - corner ) );
	out.normal = stock::normalize ( scene.normals [ one.corners [ 0 ] ] * ( 1.0f - hit.u - hit.v ) + scene.normals [ one.corners [ 1 ] ] * hit.u + scene.normals [ one.corners [ 2 ] ] * hit.v );

	if ( stock::dot ( out.faces, out.normal ) < 0.0f )
		out.faces = -out.faces;

	out.inside = stock::dot ( out.faces, way ) > 0.0f;

	if ( out.inside ) {

		out.faces = -out.faces;
		out.normal = -out.normal;

	}

	out.normal = paths_bumped ( scene, one, hit, uv, out.normal );

	stock::vector3 nudge = out.faces * ( PATHS_NUDGE * ( 1.0f + stock::max ( stock::abs ( at.x ), stock::max ( stock::abs ( at.y ), stock::abs ( at.z ) ) ) ) );

	out.at = at + nudge;
	out.behind = at - nudge;

	float across = stock::clamp ( stock::dot ( out.normal, out.seen ), 0.0f, 1.0f ) * ( PATHS_ACROSS - 1 );
	float down = out.surface.rough * ( PATHS_ACROSS - 1 );
	int32_t x = stock::min ( static_cast < int32_t > ( across ), PATHS_ACROSS - 2 );
	int32_t y = stock::min ( static_cast < int32_t > ( down ), PATHS_ACROSS - 2 );
	const stock::vector2* row = strengths + y * PATHS_ACROSS + x;
	stock::vector2 above = row [ 0 ] + ( row [ 1 ] - row [ 0 ] ) * ( across - static_cast < float > ( x ) );
	stock::vector2 below = row [ PATHS_ACROSS ] + ( row [ PATHS_ACROSS + 1 ] - row [ PATHS_ACROSS ] ) * ( across - static_cast < float > ( x ) );
	stock::vector2 strength = above + ( below - above ) * ( down - static_cast < float > ( y ) );
	stock::vector3 facing = paths_fresnel ( out.surface, 1.0f );

	out.again = stock::vector3 { 1.0f, 1.0f, 1.0f } + facing * ( 1.0f / stock::max ( strength.x + strength.y, 0.0001f ) - 1.0f );

	float mirrored = paths_most ( ( facing * strength.x + stock::vector3 { strength.y, strength.y, strength.y } ) * out.again );
	float matte = paths_most ( out.surface.color ) * ( 1.0f - out.surface.metal );

	out.mirrors = matte > 0.0f ? stock::clamp ( mirrored / ( mirrored + matte ), 0.1f, 0.9f ) : 1.0f;

	return true;

}

stock::vector3 graphics::paths_follow ( const path_rows& of, stock::vector3 from, stock::vector3 way, stock::random_state& random ) {

	const still_scene& scene = *of.scene;
	stock::vector3 share = { 1.0f, 1.0f, 1.0f };
	stock::vector3 sum;
	path_step step;

	for ( int32_t bounce = 0; bounce <= of.how->bounces; bounce++ ) {

		path_place place;

		if ( !paths_meet ( scene, of.strengths, from, way, random, place ) ) {

			if ( bounce > 0 || of.matte )
				return sum + share * paths_sky ( scene.light, way, !step.mirrored );

			return scene.light.sky ? paths_sky ( scene.light, way, false ) + paths_sun_disc ( scene.light, way ) : scene.clear;

		}

		sum = sum + share * place.surface.glow;

		bool passes = place.surface.glass > 0.0f && stock::random_unit ( random ) < place.surface.glass;

		if ( !passes )
			sum = sum + share * paths_direct ( scene, place, random );

		if ( !( passes ? paths_through ( place, random, step ) : paths_turn ( place, random, step ) ) )
			return sum;

		share = share * step.share;

		if ( bounce >= PATHS_SURE_BOUNCES ) {

			float stays = stock::min ( paths_most ( share ), 0.95f );

			if ( stock::random_unit ( random ) >= stays )
				return sum;

			share = share / stays;

		}

		from = stock::dot ( step.way, place.faces ) > 0.0f ? place.at : place.behind;
		way = step.way;

	}

	return sum;

}

void graphics::path_rows::operator ( ) ( const jobs::piece& part ) const {

	const float wide = static_cast < float > ( how->width );
	const float high = static_cast < float > ( how->height );

	if ( how->stopping && how->stopping->load ( ) != 0 )
		return;

	for ( int64_t at = part.begin; at < part.end; at++ ) {

		int32_t x = static_cast < int32_t > ( at % how->width );
		int32_t y = static_cast < int32_t > ( at / how->width );
		stock::random_state random = stock::random_seeded ( how->seed, static_cast < uint64_t > ( at ) );
		stock::vector3 sum;

		for ( int32_t i = 0; i < how->samples; i++ ) {

			float across = ( static_cast < float > ( x ) + stock::random_unit ( random ) ) / wide * 2.0f - 1.0f;
			float up = 1.0f - ( static_cast < float > ( y ) + stock::random_unit ( random ) ) / high * 2.0f;
			stock::vector3 near = stock::project_point ( scene->lens, { across, up, 1.0f } );
			stock::vector3 far = stock::project_point ( scene->lens, { across, up, 0.5f } );

			sum = sum + paths_follow ( *this, near, stock::normalize ( far - near ), random );

		}

		const float color [ 4 ] = { sum.x / static_cast < float > ( how->samples ), sum.y / static_cast < float > ( how->samples ), sum.z / static_cast < float > ( how->samples ), 1.0f };

		into->write ( x, y, color );

	}

}

void graphics::paths_strengths ( stock::vector2* out ) {

	for ( int32_t i = 0; i < PATHS_ACROSS * PATHS_ACROSS; i++ )
		out [ i ] = reflections_strength ( static_cast < float > ( i % PATHS_ACROSS ) / ( PATHS_ACROSS - 1 ), static_cast < float > ( i / PATHS_ACROSS ) / ( PATHS_ACROSS - 1 ) );

}

bool graphics::paths_draw ( const still_scene& scene, const path_settings& how, jobs::pool& on, image::picture& out ) {

	stock::vector2 strengths [ PATHS_ACROSS * PATHS_ACROSS ];
	path_rows rows;

	if ( !out.create ( how.width, how.height, image::layout::RGBA32F ) )
		return false;

	out.srgb = false;

	paths_strengths ( strengths );
	rows.scene = &scene;
	rows.how = &how;
	rows.strengths = strengths;
	rows.into = &out;
	jobs::parallel_for ( on, static_cast < int64_t > ( how.width ) * how.height, how.width, rows );

	return true;

}