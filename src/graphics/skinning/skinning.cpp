#include "graphics/skinning/skinning.h"
#include "graphics/mixing/mixing.h"
#include "graphics/shaders/shaders.h"
#include "graphics/solids/solids.h"
#include "graphics/wind/wind.h"
#include "stock/strings/writer/writer.h"
#include "gpu/frames/frames.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const graphics::skinning_mesh_source =
	"struct skinned_point {\n"
	"\tfloat3 position;\n"
	"\tfloat3 normal;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tangent;\n"
	"}\n"
	"\n"
	"struct skinned_bones {\n"
	"\tuint4 joints;\n"
	"\tfloat4 weights;\n"
	"}\n"
	"\n"
	"struct skinned_instance {\n"
	"\tfloat4 across;\n"
	"\tfloat4 up;\n"
	"\tfloat4 forward;\n"
	"\tfloat4 place;\n"
	"\tfloat4 color;\n"
	"\tfloat4 surface;\n"
	"\tfloat4 glow;\n"
	"\tfloat4 skin;\n"
	"\tfloat4 own;\n"
	"}\n"
	"\n"
	"[draw] uniform mesh_camera {\n"
	"\tfloat4x4 view_projection;\n"
	"\tfloat4 sun;\n"
	"\tfloat4 sun_color;\n"
	"\tfloat4 ambient;\n"
	"\tfloat4 eye;\n"
	"}\n"
	"\n"
	"[draw] buffer < float4 > skinned_joints;\n"
	"\n"
	"struct mesh_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat3 normal;\n"
	"\tfloat3 world;\n"
	"\tfloat4 color;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 finish;\n"
	"\tfloat4 tangent;\n"
	"\tfloat4 glow;\n"
	"\tfloat4 own;\n"
	"\tfloat4 fill;\n"
	"\tfloat4 top;\n"
	"\tfloat2 lit;\n"
	"\tfloat4 tint;\n"
	"\tfloat4 baked;\n"
	"}\n"
	"\n"
	"struct skinned_tint {\n"
	"\tfloat4 share;\n"
	"}\n"
	"\n"
	"vertex mesh_to_pixel skinned_vertex ( skinned_point point, skinned_bones bones, skinned_instance from, skinned_tint tint ) {\n"
	"\tmesh_to_pixel out;\n"
	"\tuint first = uint ( from.skin.x );\n"
	"\tuint a = ( first + bones.joints.x ) * 3u;\n"
	"\tuint b = ( first + bones.joints.y ) * 3u;\n"
	"\tuint c = ( first + bones.joints.z ) * 3u;\n"
	"\tuint d = ( first + bones.joints.w ) * 3u;\n"
	"\tfloat4 row0 = skinned_joints [ a ] * bones.weights.x + skinned_joints [ b ] * bones.weights.y + skinned_joints [ c ] * bones.weights.z + skinned_joints [ d ] * bones.weights.w;\n"
	"\tfloat4 row1 = skinned_joints [ a + 1u ] * bones.weights.x + skinned_joints [ b + 1u ] * bones.weights.y + skinned_joints [ c + 1u ] * bones.weights.z + skinned_joints [ d + 1u ] * bones.weights.w;\n"
	"\tfloat4 row2 = skinned_joints [ a + 2u ] * bones.weights.x + skinned_joints [ b + 2u ] * bones.weights.y + skinned_joints [ c + 2u ] * bones.weights.z + skinned_joints [ d + 2u ] * bones.weights.w;\n"
	"\tif ( bones.weights.x + bones.weights.y + bones.weights.z + bones.weights.w <= 0.0 ) {\n"
	"\t\trow0 = float4 ( 1, 0, 0, 0 );\n"
	"\t\trow1 = float4 ( 0, 1, 0, 0 );\n"
	"\t\trow2 = float4 ( 0, 0, 1, 0 );\n"
	"\t}\n"
	"\tfloat4 spot = float4 ( point.position, 1.0 );\n"
	"\tfloat3 bent = float3 ( dot ( row0, spot ), dot ( row1, spot ), dot ( row2, spot ) );\n"
	"\tfloat3 facing = float3 ( dot ( row0.xyz, point.normal ), dot ( row1.xyz, point.normal ), dot ( row2.xyz, point.normal ) );\n"
	"\tfloat3 leaning = float3 ( dot ( row0.xyz, point.tangent.xyz ), dot ( row1.xyz, point.tangent.xyz ), dot ( row2.xyz, point.tangent.xyz ) );\n"
	"\tfloat3 world = from.across.xyz * bent.x + from.up.xyz * bent.y + from.forward.xyz * bent.z + from.place.xyz;\n"
	"\tfloat4 turned = from.across * facing.x + from.up * facing.y + from.forward * facing.z;\n"
	"\tout.normal = turned.xyz;\n"
	"\tout.world = wind_moved ( world, bent, turned.xyz, from.up.xyz, float2 ( from.across.w, from.up.w ), float2 ( from.forward.w, from.place.w ) );\n"
	"\tout.position = mesh_camera.view_projection * float4 ( out.world, 1 );\n"
	"\tout.color = from.color;\n"
	"\tout.uv = point.uv;\n"
	"\tout.finish = from.surface;\n"
	"\tfloat4 along = from.across * leaning.x + from.up * leaning.y + from.forward * leaning.z;\n"
	"\tout.tangent = float4 ( along.xyz, dot ( cross ( from.across.xyz, from.up.xyz ), from.forward.xyz ) < 0 ? -point.tangent.w : point.tangent.w );\n"
	"\tout.glow = from.glow;\n"
	"\tout.own = from.own;\n"
	"\tout.fill = float4 ( 0, 0, 0, 0 );\n"
	"\tout.top = float4 ( 0, 0, 0, 0 );\n"
	"\tout.lit = from.skin.yz;\n"
	"\tout.tint = tint.share;\n"
	"\tout.baked = float4 ( 0.0 );\n"
	"\treturn out;\n"
	"}";

constinit const char* const graphics::skinning_shadow_source =
	"struct skinned_point {\n"
	"\tfloat3 position;\n"
	"\tfloat3 normal;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tangent;\n"
	"}\n"
	"\n"
	"struct skinned_bones {\n"
	"\tuint4 joints;\n"
	"\tfloat4 weights;\n"
	"}\n"
	"\n"
	"struct skinned_instance {\n"
	"\tfloat4 across;\n"
	"\tfloat4 up;\n"
	"\tfloat4 forward;\n"
	"\tfloat4 place;\n"
	"\tfloat4 color;\n"
	"\tfloat4 surface;\n"
	"\tfloat4 glow;\n"
	"\tfloat4 skin;\n"
	"\tfloat4 own;\n"
	"}\n"
	"\n"
	"[draw] uniform shadow_camera {\n"
	"\tfloat4x4 view_projection;\n"
	"\tfloat4 eye;\n"
	"\tfloat4 origin;\n"
	"}\n"
	"\n"
	"[draw] buffer < float4 > skinned_joints;\n"
	"\n"
	"struct shadow_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat depth;\n"
	"\tfloat3 world;\n"
	"\tfloat2 uv;\n"
	"\tfloat cut;\n"
	"\tfloat alpha;\n"
	"\tfloat over;\n"
	"\tfloat level;\n"
	"\tfloat3 normal;\n"
	"\tfloat4 color;\n"
	"\tfloat4 tint;\n"
	"\tfloat4 own;\n"
	"}\n"
	"\n"
	"struct skinned_tint {\n"
	"\tfloat4 share;\n"
	"}\n"
	"\n"
	"vertex shadow_to_pixel skinned_shadow_vertex ( skinned_point point, skinned_bones bones, skinned_instance from, skinned_tint tint ) {\n"
	"\tshadow_to_pixel out;\n"
	"\tuint first = uint ( from.skin.x );\n"
	"\tuint a = ( first + bones.joints.x ) * 3u;\n"
	"\tuint b = ( first + bones.joints.y ) * 3u;\n"
	"\tuint c = ( first + bones.joints.z ) * 3u;\n"
	"\tuint d = ( first + bones.joints.w ) * 3u;\n"
	"\tfloat4 row0 = skinned_joints [ a ] * bones.weights.x + skinned_joints [ b ] * bones.weights.y + skinned_joints [ c ] * bones.weights.z + skinned_joints [ d ] * bones.weights.w;\n"
	"\tfloat4 row1 = skinned_joints [ a + 1u ] * bones.weights.x + skinned_joints [ b + 1u ] * bones.weights.y + skinned_joints [ c + 1u ] * bones.weights.z + skinned_joints [ d + 1u ] * bones.weights.w;\n"
	"\tfloat4 row2 = skinned_joints [ a + 2u ] * bones.weights.x + skinned_joints [ b + 2u ] * bones.weights.y + skinned_joints [ c + 2u ] * bones.weights.z + skinned_joints [ d + 2u ] * bones.weights.w;\n"
	"\tif ( bones.weights.x + bones.weights.y + bones.weights.z + bones.weights.w <= 0.0 ) {\n"
	"\t\trow0 = float4 ( 1, 0, 0, 0 );\n"
	"\t\trow1 = float4 ( 0, 1, 0, 0 );\n"
	"\t\trow2 = float4 ( 0, 0, 1, 0 );\n"
	"\t}\n"
	"\tfloat4 spot = float4 ( point.position, 1.0 );\n"
	"\tfloat3 bent = float3 ( dot ( row0, spot ), dot ( row1, spot ), dot ( row2, spot ) );\n"
	"\tfloat3 facing = float3 ( dot ( row0.xyz, point.normal ), dot ( row1.xyz, point.normal ), dot ( row2.xyz, point.normal ) );\n"
	"\tfloat3 still = from.across.xyz * bent.x + from.up.xyz * bent.y + from.forward.xyz * bent.z + from.place.xyz;\n"
	"\tfloat3 turned = from.across.xyz * facing.x + from.up.xyz * facing.y + from.forward.xyz * facing.z;\n"
	"\tfloat3 world = wind_moved ( still, bent, turned, from.up.xyz, float2 ( from.across.w, from.up.w ), float2 ( from.forward.w, from.place.w ) );\n"
	"\tout.position = shadow_camera.view_projection * float4 ( world, 1 );\n"
	"\tout.depth = out.position.z / out.position.w;\n"
	"\tout.world = world;\n"
	"\tout.uv = point.uv;\n"
	"\tout.cut = from.surface.w;\n"
	"\tout.alpha = from.color.a * tint.share.a;\n"
	"\tout.over = 0;\n"
	"\tout.level = from.skin.z;\n"
	"\tout.normal = turned;\n"
	"\tout.color = from.color;\n"
	"\tout.tint = tint.share;\n"
	"\tout.own = from.own;\n"
	"\tif ( ( uint ( from.skin.y + 0.5 ) & uint ( shadow_camera.origin.w ) ) == 0u )\n"
	"\t\tout.position = float4 ( 0, 0, -1, 1 );\n"
	"\treturn out;\n"
	"}";

bool graphics::skinning_begin ( skin_state& state, gpu::device on, gpu::shader pixel, const gpu::bind_layout* layouts, gpu::format color, gpu::format depth ) {

	state = skin_state ( );
	state.on = on;
	state.rows.name = "skinned joints";
	state.rows.uses = GPU_BUFFER_STORAGE;
	state.rows.alignment = SKINNING_ROW_FLOATS * 4;
	state.shapes.name = "morphed points";
	state.shapes.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_SOURCE;
	state.shapes.alignment = SKINNING_POINT_BYTES;

	shade::result code;

	stock::text source = stock::writer ( ).add ( wind_values_source ).add ( wind_source ).add ( skinning_mesh_source ).take ( );

	if ( !shaders_compile ( source.get ( ), "skinned_vertex", code, state.problem ) )
		return false;

	const shade::reflection* stages [ 1 ] = { &code.reflect };
	gpu::bind_layout made [ 4 ];

	state.vertex = shaders_make ( on, code );

	if ( !shaders_layouts ( on, stages, 1, made ) || !state.vertex.value ) {

		state.problem = stock::text ( "the skinned mesh shader or its layout could not be made" );

		return false;

	}

	for ( int32_t i = 0; i < 3; i++ )
		gpu::bind_layout_destroy ( on, made [ i ] );

	state.layout = made [ 3 ];
	state.binding = shaders_binding ( code.reflect, "skinned_joints" );

	gpu::pipeline_desc desc;

	desc.vertex = state.vertex;
	desc.pixel = pixel;
	desc.layout_count = 4;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = layouts [ i ];

	desc.layouts [ 3 ] = state.layout;
	desc.draw_data_size = SKINNING_MESH_DRAW_DATA;
	skinning_streams ( desc );
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = color;
	desc.color_count = 1;
	desc.depth = depth;
	desc.depth_test = true;
	desc.depth_write = true;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;
	desc.name = "skinned meshes";
	state.mesh.desc = desc;
	desc.depth_write = false;

	for ( int32_t i = 0; i < 2; i++ ) {

		desc.culling = i == 0 ? gpu::cull::BACK : gpu::cull::NONE;
		desc.blends [ 0 ] = gpu::blend_alpha ( );
		desc.name = "skinned glass";
		state.glass [ i ].desc = desc;
		desc.blends [ 0 ] = gpu::blend_shine ( );
		desc.name = "skinned shine";
		state.shine [ i ].desc = desc;
		state.mixed [ i ].desc = desc;
		mixing_desc ( state.mixed [ i ].desc );

	}

	return true;

}

bool graphics::skinning_shadows_begin ( skin_state& state, gpu::shader pixel, const gpu::bind_layout* layouts ) {

	shade::result code;

	stock::text source = stock::writer ( ).add ( wind_values_source ).add ( wind_source ).add ( skinning_shadow_source ).take ( );

	if ( !state.layout.value || !shaders_compile ( source.get ( ), "skinned_shadow_vertex", code, state.problem ) )
		return false;

	state.shadow_vertex = shaders_make ( state.on, code );

	if ( !state.shadow_vertex.value ) {

		state.problem = stock::text ( "the skinned shadow shader could not be made" );

		return false;

	}

	gpu::pipeline_desc desc;

	desc.vertex = state.shadow_vertex;
	desc.pixel = pixel;
	desc.layout_count = 4;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = layouts [ i ];

	desc.layouts [ 3 ] = state.layout;
	desc.draw_data_size = SKINNING_SHADOW_DRAW_DATA;
	skinning_streams ( desc );
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = gpu::format::R32_FLOAT;
	desc.color_count = 1;
	desc.depth = gpu::format::D32_FLOAT;
	desc.depth_test = true;
	desc.depth_write = true;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;
	desc.name = "skinned shadows";
	state.shadow_desc = desc;
	state.shadow = gpu::pipeline_make ( state.on, desc );

	if ( !state.shadow.value ) {

		state.problem = stock::text ( "the skinned shadow pipeline could not be made" );

		return false;

	}

	return true;

}

void graphics::skinning_end ( skin_state& state ) {

	if ( !gpu::device_valid ( state.on ) ) {

		state = skin_state ( );

		return;

	}

	for ( const skin_set& one : state.sets )
		gpu::bind_set_destroy ( state.on, one.set );

	sampling_drop ( state.on, state.mesh );

	for ( int32_t i = 0; i < 2; i++ ) {

		sampling_drop ( state.on, state.glass [ i ] );
		sampling_drop ( state.on, state.shine [ i ] );
		sampling_drop ( state.on, state.mixed [ i ] );

	}

	gpu::pipeline_destroy ( state.on, state.shadow );
	gpu::shader_destroy ( state.on, state.vertex );
	gpu::shader_destroy ( state.on, state.shadow_vertex );
	gpu::bind_layout_destroy ( state.on, state.layout );
	instances_drop ( state.on, state.rows );
	instances_drop ( state.on, state.shapes );
	state = skin_state ( );

}

void graphics::skinning_streams ( gpu::pipeline_desc& desc ) {

	desc.streams [ 0 ].stride = SKINNING_POINT_BYTES;
	desc.streams [ 1 ].stride = SKINNING_BONES_BYTES;
	desc.streams [ 2 ].stride = SKINNING_INSTANCE_BYTES;
	desc.streams [ 2 ].per_instance = true;
	desc.stream_count = 3;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT3, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT3, 12 };
	desc.attributes [ 2 ] = gpu::vertex_attribute { 2, 0, gpu::vertex_format::FLOAT2, 24 };
	desc.attributes [ 3 ] = gpu::vertex_attribute { 3, 0, gpu::vertex_format::FLOAT4, 32 };
	desc.attributes [ 4 ] = gpu::vertex_attribute { 4, 1, gpu::vertex_format::UINT4, 0 };
	desc.attributes [ 5 ] = gpu::vertex_attribute { 5, 1, gpu::vertex_format::FLOAT4, 16 };

	for ( int32_t i = 0; i < 9; i++ )
		desc.attributes [ 6 + i ] = gpu::vertex_attribute { 6 + i, 2, gpu::vertex_format::FLOAT4, i * 16 };

	desc.attributes [ 15 ] = gpu::vertex_attribute { 15, 0, gpu::vertex_format::HALF4, SOLIDS_POINT_TINT };
	desc.attribute_count = 16;

}

void graphics::skinning_boxes ( const models::model& data, const stock::list < int32_t >& firsts, int32_t joints, stock::list < skin_box >& out ) {

	out.clear ( );

	for ( int32_t j = 0; j < joints; j++ )
		out.push ( skin_box ( ) );

	for ( const models::model_bind& one : data.binds ) {

		if ( one.skin < 0 || one.skin >= firsts.count ( ) )
			continue;

		int32_t most = 0;

		for ( int32_t a = 1; a < MODEL_INFLUENCES; a++ )
			if ( one.weights [ a ] > one.weights [ most ] )
				most = a;

		int32_t joint = firsts [ one.skin ] + stock::max ( one.joints [ most ], 0 );

		if ( joint >= joints )
			continue;

		skin_box& box = out [ joint ];

		for ( int32_t a = 0; a < 3; a++ ) {

			box.low [ a ] = box.any ? stock::min ( box.low [ a ], one.position [ a ] ) : one.position [ a ];
			box.high [ a ] = box.any ? stock::max ( box.high [ a ], one.position [ a ] ) : one.position [ a ];

		}

		box.any = true;

	}

}

void graphics::skinning_box_take ( skin_box& box, const float* at ) {

	for ( int32_t a = 0; a < 3; a++ ) {

		box.low [ a ] = box.any ? stock::min ( box.low [ a ], at [ a ] ) : at [ a ];
		box.high [ a ] = box.any ? stock::max ( box.high [ a ], at [ a ] ) : at [ a ];

	}

	box.any = true;

}

void graphics::skinning_reaches ( const models::model& data, const stock::list < int32_t >& firsts, int32_t joints, stock::list < skin_box >& out ) {

	out.clear ( );
	out.resize ( joints );

	for ( const models::model_bind& one : data.binds ) {

		float whole = 0.0f;

		if ( one.skin < 0 || one.skin >= firsts.count ( ) )
			continue;

		for ( int32_t a = 0; a < MODEL_INFLUENCES; a++ ) {

			int32_t joint = firsts [ one.skin ] + stock::max ( one.joints [ a ], 0 );

			whole += one.weights [ a ];

			if ( one.weights [ a ] != 0.0f && ( joint >= joints || one.weights [ a ] < 0.0f ) )
				whole = -1000.0f;
			else if ( one.weights [ a ] > 0.0f )
				skinning_box_take ( out [ joint ], one.position );

		}

		if ( stock::abs ( whole - 1.0f ) > SKINNING_WHOLE ) {

			out.clear ( );

			return;

		}

	}

}

bool graphics::skinning_ball ( const stock::list < skin_box >& reaches, const stock::list < stock::matrix4 >& joints, const float* model, float* middle, float& radius ) {

	stock::matrix4 whole;
	skin_box around;
	float wide = 0.0f;
	float away = 0.0f;

	stock::bytes_copy ( &whole, model, 64 );

	for ( int32_t j = 0; j < reaches.count ( ); j++ ) {

		if ( !reaches [ j ].any )
			continue;

		if ( j >= joints.count ( ) )
			return false;

		stock::matrix4 moved = whole * joints [ j ];

		for ( int32_t c = 0; c < 8; c++ ) {

			stock::vector4 at = moved * stock::vector4 { c & 1 ? reaches [ j ].high [ 0 ] : reaches [ j ].low [ 0 ], c & 2 ? reaches [ j ].high [ 1 ] : reaches [ j ].low [ 1 ], c & 4 ? reaches [ j ].high [ 2 ] : reaches [ j ].low [ 2 ], 1.0f };

			skinning_box_take ( around, &at.x );

		}

	}

	for ( int32_t a = 0; a < 3; a++ ) {

		middle [ a ] = ( around.low [ a ] + around.high [ a ] ) * 0.5f;
		wide += ( around.high [ a ] - around.low [ a ] ) * ( around.high [ a ] - around.low [ a ] );
		away += ( middle [ a ] - model [ 12 + a ] ) * ( middle [ a ] - model [ 12 + a ] );

	}

	radius = stock::sqrt ( wide ) * 0.5f;
	radius += ( radius + stock::sqrt ( away ) ) * SKINNING_WHOLE;

	return around.any;

}

void graphics::skinning_file_fill ( skin_state& state, skin_file& made, const models::model& data ) {

	made.skinned = !data.binds.empty ( ) && !data.skins.empty ( );
	made.morphs = data.morphs;
	made.stretches.clear ( );
	made.firsts.clear ( );
	made.joint_count = 0;

	for ( const models::model_morph& morph : made.morphs ) {

		float most = 0.0f;

		for ( int32_t v = 0; v + 2 < morph.positions.count ( ); v += 3 )
			most = stock::max ( most, morph.positions [ v ] * morph.positions [ v ] + morph.positions [ v + 1 ] * morph.positions [ v + 1 ] + morph.positions [ v + 2 ] * morph.positions [ v + 2 ] );

		made.stretches.push ( stock::sqrt ( most ) );

	}

	if ( !made.skinned )
		return;

	for ( const models::model_skin& skin : data.skins ) {

		made.firsts.push ( made.joint_count );
		made.joint_count += skin.joints.count ( );

	}

	skinning_boxes ( data, made.firsts, made.joint_count, made.boxes );
	skinning_reaches ( data, made.firsts, made.joint_count, made.reaches );

	gpu::buffer_desc bound;
	gpu::buffer_desc bones;

	bound.size = static_cast < int64_t > ( data.vertices.count ( ) ) * SKINNING_POINT_BYTES;
	bound.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET;
	bound.name = "bound points";
	bones.size = static_cast < int64_t > ( data.vertices.count ( ) ) * SKINNING_BONES_BYTES;
	bones.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET;
	bones.name = "point bones";
	made.bound = gpu::buffer_make ( state.on, bound );
	made.bones = gpu::buffer_make ( state.on, bones );
	made.skinned = made.bound.value && made.bones.value;

}

bool graphics::skinning_file_upload ( skin_state& state, skin_file& file, gpu::commands list, const models::model& data, const stock::list < float >& points ) {

	file.rest.clear ( );
	file.bind.clear ( );

	if ( !file.morphs.empty ( ) )
		file.rest = points;

	if ( !file.skinned )
		return true;

	stock::list < float > bound;
	stock::list < uint8_t > bones;
	int32_t count = data.vertices.count ( );

	bound = points;
	bones.fill ( count * SKINNING_BONES_BYTES, 0 );

	for ( int32_t v = 0; v < count && v < data.binds.count ( ); v++ ) {

		const models::model_bind& one = data.binds [ v ];
		float* at = bound.data ( ) + static_cast < int64_t > ( v ) * SKINNING_POINT_FLOATS;

		if ( one.skin < 0 || one.skin >= file.firsts.count ( ) )
			continue;

		uint32_t joints [ 4 ] = { };

		for ( int32_t a = 0; a < 3; a++ ) {

			at [ a ] = one.position [ a ];
			at [ 3 + a ] = one.normal [ a ];

		}

		for ( int32_t a = 0; a < 4; a++ ) {

			at [ 8 + a ] = one.tangent [ a ];
			joints [ a ] = static_cast < uint32_t > ( stock::max ( one.joints [ a ], 0 ) + file.firsts [ one.skin ] );

		}

		stock::bytes_copy ( bones.data ( ) + static_cast < int64_t > ( v ) * SKINNING_BONES_BYTES, joints, 16 );
		stock::bytes_copy ( bones.data ( ) + static_cast < int64_t > ( v ) * SKINNING_BONES_BYTES + 16, one.weights, 16 );

	}

	if ( !file.morphs.empty ( ) )
		file.bind = bound;

	return gpu::upload_to_buffer ( list, file.bound, 0, bound.data ( ), static_cast < int64_t > ( bound.count ( ) ) * 4 ) && gpu::upload_to_buffer ( list, file.bones, 0, bones.data ( ), bones.count ( ) );

}

void graphics::skinning_file_drop ( skin_state& state, skin_file& file ) {

	if ( file.bound.value )
		gpu::buffer_destroy ( state.on, file.bound );

	if ( file.bones.value )
		gpu::buffer_destroy ( state.on, file.bones );

	file = skin_file ( );

}

void graphics::skinning_frame ( skin_state& state ) {

	uint64_t frame = gpu::frame_number ( state.on );

	if ( frame == state.frame )
		return;

	state.frame = frame;
	state.posed.clear ( );
	state.shaped.clear ( );

}

int32_t graphics::skinning_rows ( skin_state& state, int32_t slot, uint64_t key, const skin_file& file, const stock::list < models::model_skin >& skins, const stock::list < models::model_node >& nodes, const stock::list < stock::matrix4 >& deltas ) {

	skinning_frame ( state );

	for ( const skin_spot& spot : state.posed )
		if ( spot.slot == slot && spot.key == key && spot.buffer == state.rows.buffer.value )
			return spot.first;

	if ( file.joint_count <= 0 )
		return -1;

	stock::list < stock::matrix4 > joints;

	skinning_joints ( skins, nodes, deltas, joints );

	uint32_t before = state.rows.buffer.value;
	int64_t offset = 0;
	uint8_t* into = instances_take ( state.on, state.rows, static_cast < int64_t > ( joints.count ( ) ) * SKINNING_ROW_FLOATS * 4, offset );

	if ( !into )
		return -1;

	if ( state.rows.buffer.value != before )
		state.posed.clear ( );

	float row [ SKINNING_ROW_FLOATS ] = { };

	for ( int32_t j = 0; j < joints.count ( ); j++ ) {

		skinning_row_write ( joints [ j ], row );
		stock::bytes_copy ( into + static_cast < int64_t > ( j ) * SKINNING_ROW_FLOATS * 4, row, SKINNING_ROW_FLOATS * 4 );

	}

	skin_spot made;

	made.slot = slot;
	made.key = key;
	made.buffer = state.rows.buffer.value;
	made.offset = offset;
	made.first = static_cast < int32_t > ( offset / ( SKINNING_ROW_FLOATS * 4 ) );
	state.posed.push ( made );
	state.posed_count++;

	return made.first;

}

void graphics::skinning_joints ( const stock::list < models::model_skin >& skins, const stock::list < models::model_node >& nodes, const stock::list < stock::matrix4 >& deltas, stock::list < stock::matrix4 >& out ) {

	stock::list < stock::matrix4 > one;

	out.clear ( );

	for ( const models::model_skin& skin : skins ) {

		models::model_skin_matrices ( skin, nodes, deltas, one );
		out.add ( one.data ( ), one.count ( ) );

	}

}

void graphics::skinning_row_write ( const stock::matrix4& joint, float* out ) {

	for ( int32_t r = 0; r < 3; r++ ) {

		stock::vector4 row = stock::matrix_row ( joint, r );

		out [ r * 4 ] = row.x;
		out [ r * 4 + 1 ] = row.y;
		out [ r * 4 + 2 ] = row.z;
		out [ r * 4 + 3 ] = row.w;

	}

}

gpu::bind_set graphics::skinning_set ( skin_state& state ) {

	uint32_t buffer = state.rows.buffer.value;
	int64_t size = state.rows.capacity;

	if ( !buffer )
		return gpu::bind_set ( );

	for ( const skin_set& one : state.sets )
		if ( one.buffer == buffer && one.size == size )
			return one.set;

	if ( state.sets.count ( ) >= SKINNING_SETS_MOST ) {

		for ( const skin_set& one : state.sets )
			gpu::bind_set_destroy ( state.on, one.set );

		state.sets.clear ( );

	}

	gpu::bind_item item;
	skin_set made;

	item.slot = state.binding;
	item.data = state.rows.buffer;
	item.offset = 0;
	item.size = size;
	made.buffer = buffer;
	made.size = size;
	made.set = gpu::bind_set_make ( state.on, state.layout, &item, 1 );

	if ( made.set.value )
		state.sets.push ( made );

	return made.set;

}

bool graphics::skinning_weighted ( const skin_file& file, const stock::list < float >& weights, const stock::list < int32_t >& firsts ) {

	for ( const models::model_morph& morph : file.morphs ) {

		if ( morph.node < 0 || morph.node >= firsts.count ( ) || firsts [ morph.node ] < 0 )
			continue;

		int32_t at = firsts [ morph.node ] + morph.target;

		if ( at < weights.count ( ) && weights [ at ] != 0.0f )
			return true;

	}

	return false;

}

float graphics::skinning_stretch ( const skin_file& file, const stock::list < float >& weights, const stock::list < int32_t >& firsts ) {

	float reach = 0.0f;

	for ( int32_t m = 0; m < file.morphs.count ( ); m++ ) {

		const models::model_morph& morph = file.morphs [ m ];
		int32_t at = morph.node < 0 || morph.node >= firsts.count ( ) || firsts [ morph.node ] < 0 ? -1 : firsts [ morph.node ] + morph.target;

		if ( at >= 0 && at < weights.count ( ) )
			reach += stock::abs ( weights [ at ] ) * file.stretches [ m ];

	}

	return reach;

}

bool graphics::skinning_points ( skin_state& state, int32_t slot, uint64_t key, const skin_file& file, const stock::list < float >& weights, const stock::list < int32_t >& firsts, bool bound, gpu::buffer& buffer, int64_t& offset ) {

	const stock::list < float >& source = bound ? file.bind : file.rest;

	skinning_frame ( state );

	if ( source.empty ( ) )
		return false;

	for ( const skin_spot& spot : state.shaped ) {

		if ( spot.slot == slot && spot.key == key && spot.bound == bound && spot.buffer == state.shapes.buffer.value ) {

			buffer = state.shapes.buffer;
			offset = spot.offset;

			return true;

		}

	}

	uint32_t before = state.shapes.buffer.value;
	int64_t at = 0;
	uint8_t* into = instances_take ( state.on, state.shapes, static_cast < int64_t > ( source.count ( ) ) * 4, at );

	if ( !into )
		return false;

	if ( state.shapes.buffer.value != before )
		state.shaped.clear ( );

	float* points = reinterpret_cast < float* > ( into );

	stock::bytes_copy ( points, source.data ( ), static_cast < int64_t > ( source.count ( ) ) * 4 );

	for ( const models::model_morph& morph : file.morphs ) {

		if ( morph.bound != bound || morph.node < 0 || morph.node >= firsts.count ( ) || firsts [ morph.node ] < 0 )
			continue;

		int32_t index = firsts [ morph.node ] + morph.target;

		if ( index < weights.count ( ) && weights [ index ] != 0.0f && ( morph.first_vertex + morph.count ) * SKINNING_POINT_FLOATS <= source.count ( ) )
			skinning_morph ( morph, weights [ index ], bound, points );

	}

	skinning_normals ( file.morphs, weights, firsts, bound, points );

	skin_spot made;

	made.slot = slot;
	made.key = key;
	made.bound = bound;
	made.buffer = state.shapes.buffer.value;
	made.offset = at;
	state.shaped.push ( made );
	state.shaped_count++;
	buffer = state.shapes.buffer;
	offset = at;

	return true;

}

void graphics::skinning_morph ( const models::model_morph& morph, float weight, bool bound, float* points ) {

	for ( int32_t v = 0; v < morph.count; v++ ) {

		float* at = points + static_cast < int64_t > ( models::model_morph_vertex ( morph, v ) ) * SKINNING_POINT_FLOATS;

		for ( int32_t a = 0; a < 3; a++ ) {

			at [ a ] += morph.positions [ v * 3 + a ] * weight;

			if ( !morph.normals.empty ( ) )
				at [ 3 + a ] += morph.normals [ v * 3 + a ] * weight;

		}

	}

}

void graphics::skinning_normals ( const stock::list < models::model_morph >& morphs, const stock::list < float >& weights, const stock::list < int32_t >& firsts, bool bound, float* points ) {

	for ( const models::model_morph& morph : morphs ) {

		if ( morph.bound != bound || morph.normals.empty ( ) || morph.node < 0 || morph.node >= firsts.count ( ) || firsts [ morph.node ] < 0 )
			continue;

		int32_t index = firsts [ morph.node ] + morph.target;

		if ( index >= weights.count ( ) || weights [ index ] == 0.0f )
			continue;

		for ( int32_t v = 0; v < morph.count; v++ ) {

			float* at = points + static_cast < int64_t > ( models::model_morph_vertex ( morph, v ) ) * SKINNING_POINT_FLOATS + 3;
			float length = stock::sqrt ( at [ 0 ] * at [ 0 ] + at [ 1 ] * at [ 1 ] + at [ 2 ] * at [ 2 ] );

			if ( length < SKINNING_FLAT )
				continue;

			at [ 0 ] /= length;
			at [ 1 ] /= length;
			at [ 2 ] /= length;

		}

	}

}

void graphics::skinning_instance ( const float* model, const float* color, const float* surface, const float* glow, const float* own, const float* lit, int32_t first, uint8_t* out ) {

	float skin [ 4 ] = { static_cast < float > ( first ), lit [ 0 ], lit [ 1 ], 0.0f };

	stock::bytes_copy ( out, model, 64 );
	stock::bytes_copy ( out + 64, color, 16 );
	stock::bytes_copy ( out + 80, surface, 16 );
	stock::bytes_copy ( out + 96, glow, 16 );
	stock::bytes_copy ( out + 112, skin, 16 );
	stock::bytes_copy ( out + 128, own, 16 );

}

uint64_t graphics::skinning_hash ( uint64_t hash, const void* bytes, int64_t size ) {

	const uint8_t* at = static_cast < const uint8_t* > ( bytes );

	for ( int64_t i = 0; i < size; i++ ) {

		hash ^= at [ i ];
		hash *= 1099511628211ull;

	}

	return hash;

}