#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shadows/shadows.h"
#include "gpu/frames/frames.h"
#include "gpu/formats/formats.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"

void graphics::materials_values ( const models::material& look, material_values& out ) {

	float glow [ 4 ] = { };

	gpu::format_srgb_light ( look.color, out.color );
	gpu::format_srgb_light ( look.glow, glow );
	out.surface [ 0 ] = look.metal;
	out.surface [ 1 ] = look.rough;
	out.surface [ 2 ] = look.pictures [ 1 ].empty ( ) ? 0.0f : look.bump_scale;
	out.surface [ 3 ] = look.cutout;

	for ( int32_t i = 0; i < 3; i++ )
		out.glow [ i ] = glow [ i ] * look.glow_strength;

	out.glow [ 3 ] = look.shade_strength;

	for ( int32_t i = 0; i < 2; i++ ) {

		out.tiling [ i ] = look.tiling [ i ];
		out.tiling [ 2 + i ] = look.offset [ i ];

	}

}

int32_t graphics::materials_file ( mesh_drawer& drawer, stock::name path ) {

	if ( path.empty ( ) )
		return -1;

	for ( int32_t i = 0; i < drawer.looks.count ( ); i++ )
		if ( drawer.looks [ i ].path == path )
			return i;

	if ( drawer.looks.count ( ) >= MATERIALS_MOST )
		return -1;

	material_slot made;

	made.path = path;
	materials_fill ( drawer, made );
	drawer.looks.push ( stock::move ( made ) );
	drawer.loads++;

	return drawer.looks.count ( ) - 1;

}

void graphics::materials_fill ( const mesh_drawer& drawer, material_slot& made ) {

	made.files.clear ( );
	made.problem = stock::text ( );
	made.failed = !models::material_load ( drawer.content_root, stock::text ( made.path.get ( ) ), made.look, made.files, made.problem );
	made.sent = false;

	for ( int32_t p = 0; p < MATERIAL_PICTURES; p++ )
		made.pictures [ p ] = made.failed ? stock::name ( ) : stock::name ( made.look.pictures [ p ] );

}

void graphics::materials_show ( mesh_drawer& drawer, stock::name path, const models::material& look ) {

	int32_t at = materials_file ( drawer, path );

	if ( at < 0 || drawer.looks [ at ].failed )
		return;

	material_slot& one = drawer.looks [ at ];
	material_values before;
	material_values after;

	materials_values ( one.look, before );
	materials_values ( look, after );
	one.sent = one.sent && stock::bytes_equal ( &before, &after, MATERIALS_VALUE_BYTES );
	one.look = look;

	for ( int32_t p = 0; p < MATERIAL_PICTURES; p++ )
		one.pictures [ p ] = stock::name ( look.pictures [ p ] );

}

const graphics::material_slot* graphics::materials_find ( const mesh_drawer& drawer, stock::name path ) {

	if ( path.empty ( ) )
		return nullptr;

	for ( const material_slot& one : drawer.looks )
		if ( one.path == path )
			return one.failed || !one.sent ? nullptr : &one;

	return nullptr;

}

bool graphics::materials_shows ( int32_t picture ) {

	return picture == 0 || picture == 3;

}

void graphics::materials_gather ( mesh_drawer& drawer ) {

	for ( const material_slot& one : drawer.looks )
		for ( int32_t p = 0; p < MATERIAL_PICTURES; p++ )
			meshes_picture_file ( drawer, one.pictures [ p ], materials_shows ( p ) );

}

bool graphics::materials_upload ( mesh_drawer& drawer, gpu::commands list ) {

	bool fine = true;

	for ( material_slot& one : drawer.looks ) {

		if ( one.failed || one.sent )
			continue;

		material_values values;

		materials_values ( one.look, values );
		one.sent = materials_send ( drawer, list, values, one.values );
		fine = fine && one.sent;

	}

	return fine;

}

bool graphics::materials_send ( mesh_drawer& drawer, gpu::commands list, const material_values& from, gpu::buffer& into ) {

	if ( !into.value ) {

		gpu::buffer_desc desc;

		desc.size = MATERIALS_VALUE_BYTES;
		desc.uses = GPU_BUFFER_UNIFORM | GPU_BUFFER_COPY_TARGET;
		desc.name = "material values";
		into = gpu::buffer_make ( drawer.on, desc );

	}

	return into.value && gpu::upload_to_buffer ( list, into, 0, &from, MATERIALS_VALUE_BYTES );

}

int32_t graphics::materials_reload ( mesh_drawer& drawer, const stock::text& path ) {

	int32_t done = 0;

	for ( material_slot& one : drawer.looks ) {

		if ( one.files.find ( path ) < 0 )
			continue;

		materials_fill ( drawer, one );
		done++;

	}

	return done;

}

void graphics::materials_end ( mesh_drawer& drawer ) {

	for ( const material_slot& one : drawer.looks )
		gpu::buffer_destroy ( drawer.on, one.values );

	gpu::buffer_destroy ( drawer.on, drawer.plain_values );

}

int32_t graphics::materials_blend ( const mesh_drawer& drawer, const mesh_item& item ) {

	const material_slot* look = materials_find ( drawer, item.material );

	return look ? static_cast < int32_t > ( look->look.blend ) : item.blend;

}

int32_t graphics::materials_sides ( const mesh_drawer& drawer, const mesh_item& item ) {

	const material_slot* look = materials_find ( drawer, item.material );
	stock::vector3 across = { item.model [ 0 ], item.model [ 1 ], item.model [ 2 ] };
	stock::vector3 up = { item.model [ 4 ], item.model [ 5 ], item.model [ 6 ] };
	stock::vector3 forward = { item.model [ 8 ], item.model [ 9 ], item.model [ 10 ] };
	bool closed = !item.file.empty ( ) || ( item.shape != solid::PLANE && item.shape != solid::CARD );
	bool mirrored = stock::dot ( stock::cross ( across, up ), forward ) < 0.0f;

	return static_cast < int32_t > ( look && closed && !mirrored ? look->look.sides : models::material_sides::BOTH );

}

gpu::bind_set graphics::materials_set ( mesh_drawer& drawer, const material_slot& from, bool casters_only ) {

	const gpu::texture plain [ MESH_MATERIAL_PICTURES ] = { drawer.white, drawer.flat, drawer.white, drawer.white, drawer.white };
	gpu::texture pictures [ MESH_MATERIAL_PICTURES ];

	for ( int32_t p = 0; p < MESH_MATERIAL_PICTURES; p++ ) {

		pictures [ p ] = meshes_picture_found ( drawer, from.pictures [ p ], materials_shows ( p ) );

		if ( !pictures [ p ].value )
			pictures [ p ] = plain [ p ];

	}

	return casters_only ? shadows_material ( drawer, pictures [ 0 ], from.values ) : meshes_material_set ( drawer, pictures, from.values );

}

bool graphics::materials_sets ( mesh_drawer& drawer, const solid_batch& of, bool casters_only, stock::list < gpu::bind_set >& out ) {

	out.clear ( );

	for ( int32_t m = 0; m < stock::max ( of.materials.count ( ), 1 ); m++ ) {

		const material_slot* look = m > 0 ? materials_find ( drawer, of.materials [ m ] ) : nullptr;

		if ( look && look->look.blend != models::material_blend::SOLID ) {

			out.push ( gpu::bind_set ( ) );

			continue;

		}

		out.push ( look ? materials_set ( drawer, *look, casters_only ) : meshes_plain_set ( drawer, casters_only ) );

		if ( !out.back ( ).value )
			return false;

	}

	return true;

}