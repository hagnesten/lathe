#include "graphics/stills/looks/looks.h"
#include "content/packs/mounting/mounting.h"
#include "graphics/materials/materials.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "image/transfer/transfer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text graphics::looks_path ( const still_scene& scene, const stock::text& path ) {

	return stock::path_is_absolute ( path ) || scene.root.empty ( ) ? path : stock::path_join ( scene.root, path );

}

void graphics::looks_say ( still_scene& scene, const stock::text& problem ) {

	if ( !problem.empty ( ) )
		scene.problems.push ( problem );

}

int32_t graphics::looks_picture ( still_scene& scene, stock::name path, const uint8_t* bytes, int64_t size ) {

	still_picture& made = scene.pictures.push ( still_picture ( ) );
	image::picture read;
	stock::text why;

	made.path = path;

	if ( size == 0 )
		return scene.pictures.count ( ) - 1;

	bool fine = image::decoding_read ( bytes, size, nullptr, read, why );

	if ( fine && image::layout_sample ( read.form ) == image::sample::BITS8 )
		fine = image::convert ( read, image::layout::RGBA8, made.plain );
	else
		fine = fine && image::convert ( read, image::layout::RGBA32F, made.plain ) && image::recode ( made.plain, false );

	made.plain.whole = read.whole;

	if ( !fine )
		looks_say ( scene, stock::writer ( ).add ( path.get ( ) ).add ( " is not a picture Lathe reads" ).take ( ) );

	return scene.pictures.count ( ) - 1;

}

int32_t graphics::looks_picture_file ( still_scene& scene, const stock::text& path ) {

	stock::name named ( path );
	stock::list < uint8_t > bytes;
	stock::text why;

	if ( path.empty ( ) )
		return -1;

	for ( int32_t i = 0; i < scene.pictures.count ( ); i++ )
		if ( scene.pictures [ i ].path == named )
			return i;

	content::mounting_fetch ( looks_path ( scene, path ), "a picture", DECODING_FILE_MOST, bytes, why, path.get ( ) );
	looks_say ( scene, why );

	return looks_picture ( scene, named, bytes.data ( ), bytes.count ( ) );

}

const graphics::still_material& graphics::looks_material ( still_scene& scene, stock::name path ) {

	stock::list < stock::text > files;
	stock::text why;

	for ( const still_material& one : scene.materials )
		if ( one.path == path )
			return one;

	still_material& made = scene.materials.push ( still_material ( ) );

	made.path = path;
	made.failed = !models::material_load ( scene.root, stock::text ( path.get ( ) ), made.look, files, why );
	looks_say ( scene, why );

	return made;

}

bool graphics::looks_wear ( still_scene& scene, stock::name path, still_surface& surface ) {

	const still_material& worn = looks_material ( scene, path );
	const models::material& look = worn.look;
	material_values values;

	if ( worn.failed )
		return true;

	if ( look.blend == models::material_blend::ADD )
		return false;

	materials_values ( look, values );
	surface.color = surface.color * stock::vector3 { values.color [ 0 ], values.color [ 1 ], values.color [ 2 ] };
	surface.glow = surface.glow + stock::vector3 { values.glow [ 0 ], values.glow [ 1 ], values.glow [ 2 ] };
	surface.open *= values.color [ 3 ];
	surface.metal *= look.metal;
	surface.rough *= look.rough;
	surface.cutout = look.cutout;
	surface.bump_scale = look.bump_scale;
	surface.glass = look.glass;
	surface.bend = look.bend;
	surface.tiling = { look.tiling [ 0 ], look.tiling [ 1 ] };
	surface.offset = { look.offset [ 0 ], look.offset [ 1 ] };
	surface.clamps = look.edges == models::material_edges::CLAMP;
	surface.blends = look.blend == models::material_blend::SEE_THROUGH;

	for ( int32_t i = 0; i < STILL_PICTURES; i++ )
		surface.pictures [ i ] = looks_picture_file ( scene, look.pictures [ i ] );

	return true;

}

stock::vector4 graphics::looks_texel ( const image::picture& from, int32_t x, int32_t y, bool clamps, bool light ) {

	float color [ 4 ];

	x = clamps ? stock::clamp ( x, 0, from.width - 1 ) : ( x % from.width + from.width ) % from.width;
	y = clamps ? stock::clamp ( y, 0, from.height - 1 ) : ( y % from.height + from.height ) % from.height;

	if ( from.form == image::layout::RGBA8 && light ) {

		const uint8_t* at = from.row ( y ) + x * 4;

		return { image::transfer_now.linear [ at [ 0 ] ], image::transfer_now.linear [ at [ 1 ] ], image::transfer_now.linear [ at [ 2 ] ], static_cast < float > ( at [ 3 ] ) / 255.0f };

	}

	from.read ( x, y, color );

	return { color [ 0 ], color [ 1 ], color [ 2 ], color [ 3 ] };

}

stock::vector4 graphics::looks_sample ( const still_scene& scene, const still_surface& surface, int32_t which, stock::vector2 uv ) {

	int32_t picture = surface.pictures [ which ];
	bool light = which == STILL_PICTURE_COLOR || which == STILL_PICTURE_GLOW;

	if ( picture < 0 || scene.pictures [ picture ].plain.empty ( ) )
		return which == STILL_PICTURE_BUMPS ? stock::vector4 { 0.5f, 0.5f, 1.0f, 1.0f } : stock::vector4 { 1.0f, 1.0f, 1.0f, 1.0f };

	const image::picture& from = scene.pictures [ picture ].plain;
	int32_t first = surface.pictures [ STILL_PICTURE_COLOR ];

	if ( first >= 0 && scene.pictures [ first ].plain.whole )
		return looks_texel ( from, static_cast < int32_t > ( stock::floor ( uv.x * static_cast < float > ( from.width ) ) ), static_cast < int32_t > ( stock::floor ( uv.y * static_cast < float > ( from.height ) ) ), surface.clamps, light );

	float x = uv.x * static_cast < float > ( from.width ) - 0.5f;
	float y = uv.y * static_cast < float > ( from.height ) - 0.5f;
	int32_t left = static_cast < int32_t > ( stock::floor ( x ) );
	int32_t top = static_cast < int32_t > ( stock::floor ( y ) );
	float across = x - static_cast < float > ( left );
	float down = y - static_cast < float > ( top );
	stock::vector4 above = looks_texel ( from, left, top, surface.clamps, light ) * ( 1.0f - across ) + looks_texel ( from, left + 1, top, surface.clamps, light ) * across;
	stock::vector4 below = looks_texel ( from, left, top + 1, surface.clamps, light ) * ( 1.0f - across ) + looks_texel ( from, left + 1, top + 1, surface.clamps, light ) * across;

	return above * ( 1.0f - down ) + below * down;

}

stock::vector2 graphics::looks_uv ( const still_scene& scene, const stock::ray_triangle& one, const stock::ray_hit& hit ) {

	const still_surface& surface = scene.surfaces [ one.surface ];
	stock::vector2 uv = scene.uvs [ one.corners [ 0 ] ] * ( 1.0f - hit.u - hit.v ) + scene.uvs [ one.corners [ 1 ] ] * hit.u + scene.uvs [ one.corners [ 2 ] ] * hit.v;

	return uv * surface.tiling + surface.offset;

}

float graphics::looks_open ( const still_scene& scene, const stock::ray_triangle& one, const stock::ray_hit& hit ) {

	const still_surface& surface = scene.surfaces [ one.surface ];

	if ( surface.cutout <= 0.0f && !surface.blends )
		return 1.0f;

	float open = surface.open * looks_sample ( scene, surface, STILL_PICTURE_COLOR, looks_uv ( scene, one, hit ) ).w * looks_tint ( scene, one, hit ).w;

	if ( surface.cutout > 0.0f && open < surface.cutout )
		return 0.0f;

	return surface.blends ? open : 1.0f;

}

stock::vector4 graphics::looks_tint ( const still_scene& scene, const stock::ray_triangle& one, const stock::ray_hit& hit ) {

	return scene.tints [ one.corners [ 0 ] ] * ( 1.0f - hit.u - hit.v ) + scene.tints [ one.corners [ 1 ] ] * hit.u + scene.tints [ one.corners [ 2 ] ] * hit.v;

}

void graphics::looks_read ( const still_scene& scene, stock::vector2 uv, stock::vector4 tint, still_surface& surface ) {

	stock::vector4 color = looks_sample ( scene, surface, STILL_PICTURE_COLOR, uv ) * tint;
	stock::vector4 finish = looks_sample ( scene, surface, STILL_PICTURE_FINISH, uv );
	stock::vector4 glow = looks_sample ( scene, surface, STILL_PICTURE_GLOW, uv );

	surface.color = surface.color * stock::vector3 { color.x, color.y, color.z };
	surface.glow = surface.glow * stock::vector3 { glow.x, glow.y, glow.z };
	surface.metal *= finish.z;
	surface.rough *= finish.y;

}