#include "graphics/stills/scenes/scenes.h"
#include "models/loading/loading.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void graphics::scenes_begin ( still_scene& scene, const mesh_light& light, const float* view_projection ) {

	scene.points.clear ( );
	scene.normals.clear ( );
	scene.uvs.clear ( );
	scene.tangents.clear ( );
	scene.tints.clear ( );
	scene.triangles.clear ( );
	scene.surfaces.clear ( );
	scene.problems.clear ( );
	scene.light = light;
	stock::bytes_copy ( &scene.lens, view_projection, sizeof ( scene.lens ) );

	if ( scene.solids.points.empty ( ) )
		solids_build ( scene.solids );

}

void graphics::scenes_vertex ( still_scene& scene, const stock::matrix4& place, const stock::matrix3& facing, const still_vertex& from ) {

	stock::vector3 along = stock::transform_vector ( place, stock::narrow ( from.tangent ) );

	scene.points.push ( stock::transform_point ( place, from.position ) );
	scene.normals.push ( stock::normalize ( facing * from.normal ) );
	scene.uvs.push ( from.uv );
	scene.tangents.push ( stock::widen ( along, from.tangent.w ) );
	scene.tints.push ( from.tint );

}

void graphics::scenes_solid ( still_scene& scene, solid shape, const stock::matrix4& place, const still_surface& surface ) {

	const solid_range& range = scene.solids.ranges [ 0 ] [ static_cast < int32_t > ( shape ) ];
	stock::matrix3 facing;

	if ( !stock::normal_matrix ( place, facing ) )
		return;

	for ( int32_t i = 0; i < range.index_count; i++ ) {

		const solid_point& from = scene.solids.points [ static_cast < int32_t > ( scene.solids.indices [ range.first_index + i ] ) ];
		still_vertex vertex;

		stock::bytes_copy ( &vertex.position, from.position, 12 );
		stock::bytes_copy ( &vertex.normal, from.normal, 12 );
		stock::bytes_copy ( &vertex.uv, from.uv, 8 );
		stock::bytes_copy ( &vertex.tangent, from.tangent, 16 );
		scenes_vertex ( scene, place, facing, vertex );

		if ( i % 3 == 2 )
			scene.triangles.push ( { { scene.points.count ( ) - 3, scene.points.count ( ) - 2, scene.points.count ( ) - 1 }, scene.surfaces.count ( ) } );

	}

	scene.surfaces.push ( surface );

}

const graphics::still_model& graphics::scenes_model ( still_scene& scene, stock::name path ) {

	stock::text why;

	for ( const still_model& one : scene.models )
		if ( one.path == path )
			return one;

	still_model& made = scene.models.push ( still_model ( ) );

	made.path = path;
	made.failed = !models::model_load ( looks_path ( scene, stock::text ( path.get ( ) ) ), made.data, why );
	looks_say ( scene, why );

	return made;

}

void graphics::scenes_pose ( const models::model& data, const mesh_item& item, stock::list < stock::matrix4 >& deltas ) {

	const models::model_clip* clip = nullptr;
	float time = item.clip_time;

	if ( item.pose.count ( ) == data.nodes.count ( ) ) {

		models::model_deltas ( data.nodes, item.pose, deltas );

		return;

	}

	for ( int32_t i = 0; item.animated && !clip && i < data.clips.count ( ); i++ )
		if ( item.clip.empty ( ) || item.clip == data.clips [ i ].name )
			clip = &data.clips [ i ];

	if ( clip && clip->length > 0.0f )
		time = item.loop ? stock::wrap ( time, 0.0f, clip->length ) : stock::clamp ( time, 0.0f, clip->length );

	models::model_pose ( data.nodes, clip, time, deltas );

}

int32_t graphics::scenes_image ( still_scene& scene, const still_model& model, int32_t image ) {

	if ( image < 0 || image >= model.data.images.count ( ) )
		return -1;

	const models::model_image& from = model.data.images [ image ];
	stock::name named ( stock::writer ( ).add ( model.path.get ( ) ).add ( " picture " ).number ( image ).take ( ) );

	for ( int32_t i = 0; i < scene.pictures.count ( ); i++ )
		if ( scene.pictures [ i ].path == named )
			return i;

	return looks_picture ( scene, named, from.bytes.data ( ), from.bytes.count ( ) );

}

bool graphics::scenes_part_look ( still_scene& scene, const still_model& model, const models::model_part& part, const mesh_item& item, still_surface& surface ) {

	if ( !item.material.empty ( ) ) {

		surface.metal = 1.0f;
		surface.rough = 1.0f;

		return looks_wear ( scene, item.material, surface );

	}

	surface.color = surface.color * stock::vector3 { part.color [ 0 ], part.color [ 1 ], part.color [ 2 ] };
	surface.glow = { part.glow [ 0 ], part.glow [ 1 ], part.glow [ 2 ] };
	surface.metal = part.metal;
	surface.rough = part.rough;
	surface.open *= part.color [ 3 ];
	surface.cutout = part.cutout;
	surface.bump_scale = part.bump_scale;
	surface.pictures [ STILL_PICTURE_COLOR ] = scenes_image ( scene, model, part.image );
	surface.pictures [ STILL_PICTURE_BUMPS ] = scenes_image ( scene, model, part.bumps );
	surface.pictures [ STILL_PICTURE_FINISH ] = scenes_image ( scene, model, part.finish );
	surface.pictures [ STILL_PICTURE_GLOW ] = scenes_image ( scene, model, part.glow_image );

	return true;

}

void graphics::scenes_file ( still_scene& scene, const mesh_item& item, const still_surface& surface ) {

	const still_model& model = scenes_model ( scene, item.file );
	const models::model& data = model.data;
	stock::list < stock::matrix4 > deltas;
	stock::list < stock::matrix4 > joints;
	stock::matrix4 place;
	int32_t joints_of = -1;

	if ( model.failed )
		return;

	stock::bytes_copy ( &place, item.model, sizeof ( place ) );
	scenes_pose ( data, item, deltas );

	for ( const models::model_part& part : data.parts ) {

		still_surface look = surface;
		stock::matrix4 whole = place;
		stock::matrix3 facing;
		bool skinned = part.skin >= 0 && part.skin < data.skins.count ( ) && data.binds.count ( ) == data.vertices.count ( );

		if ( !meshes_part_drawn ( item, part ) || !scenes_part_look ( scene, model, part, item, look ) )
			continue;

		if ( skinned && joints_of != part.skin ) {

			models::model_skin_matrices ( data.skins [ part.skin ], data.nodes, deltas, joints );
			joints_of = part.skin;

		} else if ( !skinned && part.node >= 0 && part.node < deltas.count ( ) ) {

			whole = place * deltas [ part.node ];

		}

		if ( !stock::normal_matrix ( whole, facing ) )
			continue;

		for ( int32_t i = 0; i < part.index_count; i++ ) {

			int32_t at = static_cast < int32_t > ( data.indices [ part.first_index + i ] );
			models::model_vertex from = data.vertices [ at ];
			still_vertex vertex;

			if ( skinned )
				models::model_skin_vertex ( data.binds [ at ], joints, from );

			stock::bytes_copy ( &vertex.position, from.position, 12 );
			stock::bytes_copy ( &vertex.normal, from.normal, 12 );
			stock::bytes_copy ( &vertex.uv, from.uv, 8 );
			stock::bytes_copy ( &vertex.tangent, from.tangent, 16 );
			vertex.tint = models::model_tint_color ( from );
			scenes_vertex ( scene, whole, facing, vertex );

			if ( i % 3 == 2 )
				scene.triangles.push ( { { scene.points.count ( ) - 3, scene.points.count ( ) - 2, scene.points.count ( ) - 1 }, scene.surfaces.count ( ) } );

		}

		scene.surfaces.push ( look );

	}

}

void graphics::scenes_item ( still_scene& scene, const mesh_item& item ) {

	stock::matrix4 place;
	still_surface surface;

	if ( item.blend == MESH_BLEND_ADD || item.sheet.get ( ) || item.ribbon_count > 0 || item.liquid || !item.depths.empty ( ) )
		return;

	stock::bytes_copy ( &place, item.model, sizeof ( place ) );
	surface.color = { item.color [ 0 ], item.color [ 1 ], item.color [ 2 ] };
	surface.glow = { item.glow [ 0 ], item.glow [ 1 ], item.glow [ 2 ] };
	surface.metal = item.metal;
	surface.rough = item.rough;
	surface.open = item.color [ 3 ];
	surface.cutout = item.cutout;
	surface.layers = item.layers;
	surface.casts = item.casts;
	surface.blends = item.blend == MESH_BLEND_ALPHA;

	if ( !item.file.empty ( ) ) {

		scenes_file ( scene, item, surface );

		return;

	}

	if ( !item.picture.empty ( ) )
		surface.pictures [ STILL_PICTURE_COLOR ] = looks_picture_file ( scene, stock::text ( item.picture.get ( ) ) );

	if ( !item.bumps.empty ( ) )
		surface.pictures [ STILL_PICTURE_BUMPS ] = looks_picture_file ( scene, stock::text ( item.bumps.get ( ) ) );

	if ( item.material.empty ( ) || looks_wear ( scene, item.material, surface ) )
		scenes_solid ( scene, item.shape, place, surface );

}

void graphics::scenes_batch ( still_scene& scene, const solid_batch& batch ) {

	for ( int32_t b = 0; b < batch.used; b++ ) {

		const solid_block& block = batch.blocks [ b ];

		for ( int32_t i = 0; i < block.spots.count ( ); i++ ) {

			const solid_spot& spot = block.spots [ i ];
			const solid_look& look = block.looks [ i ];
			stock::name material = spot.material > 0 ? batch.materials [ spot.material ] : stock::name ( );
			stock::matrix3 turn;
			still_surface surface;

			stock::bytes_copy ( &turn, look.turn, sizeof ( turn ) );
			surface.color = { look.color [ 0 ], look.color [ 1 ], look.color [ 2 ] };
			surface.metal = look.metal;
			surface.rough = look.rough;
			surface.open = look.color [ 3 ];
			surface.layers = look.layers;

			stock::vector3 place = {
				static_cast < float > ( spot.place [ 0 ] - scene.light.origin [ 0 ] ),
				static_cast < float > ( spot.place [ 1 ] - scene.light.origin [ 1 ] ),
				static_cast < float > ( spot.place [ 2 ] - scene.light.origin [ 2 ] )
			};

			if ( material.empty ( ) || looks_wear ( scene, material, surface ) )
				scenes_solid ( scene, spot.shape, stock::translation ( place ) * stock::widen ( turn ), surface );

		}

	}

}

bool graphics::scenes_end ( still_scene& scene ) {

	stock::rays_build ( scene.points, scene.triangles, scene.tree );

	return stock::invert ( scene.lens, scene.lens );

}