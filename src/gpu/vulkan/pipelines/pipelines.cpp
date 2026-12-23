#include "gpu/vulkan/pipelines/pipelines.h"
#include "gpu/vulkan/objects/objects.h"
#include "gpu/vulkan/rays/rays.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

uint32_t gpu::vulkan_stage_bits ( uint32_t stages ) {

	uint32_t made = 0;

	if ( stages & GPU_STAGE_VERTEX )
		made |= VULKAN_SHADER_STAGE_VERTEX;

	if ( stages & GPU_STAGE_PIXEL )
		made |= VULKAN_SHADER_STAGE_PIXEL;

	if ( stages & GPU_STAGE_COMPUTE )
		made |= VULKAN_SHADER_STAGE_COMPUTE;

	return made;

}

uint32_t gpu::vulkan_descriptor ( bind_kind kind ) {

	switch ( kind ) {

		case bind_kind::UNIFORM_BUFFER: return VULKAN_DESCRIPTOR_UNIFORM_BUFFER;
		case bind_kind::STORAGE_BUFFER: return VULKAN_DESCRIPTOR_STORAGE_BUFFER;
		case bind_kind::SAMPLED_TEXTURE: return VULKAN_DESCRIPTOR_SAMPLED_IMAGE;
		case bind_kind::STORAGE_TEXTURE: return VULKAN_DESCRIPTOR_STORAGE_IMAGE;
		case bind_kind::RAY_SCENE: return VULKAN_DESCRIPTOR_RAY_STRUCTURE;
		default: return VULKAN_DESCRIPTOR_SAMPLER;

	}

}

uint32_t gpu::vulkan_vertex_format ( vertex_format kind ) {

	const uint32_t formats [ 15 ] = { VULKAN_FORMAT_R32_SFLOAT, VULKAN_FORMAT_R32G32_SFLOAT, VULKAN_FORMAT_R32G32B32_SFLOAT, VULKAN_FORMAT_R32G32B32A32_SFLOAT, VULKAN_FORMAT_R16G16_SFLOAT, VULKAN_FORMAT_R16G16B16A16_SFLOAT, VULKAN_FORMAT_R8G8B8A8_UNORM, VULKAN_FORMAT_R8G8B8A8_SNORM, VULKAN_FORMAT_R8G8B8A8_UINT, VULKAN_FORMAT_R32_UINT, VULKAN_FORMAT_R32G32_UINT, VULKAN_FORMAT_R32G32B32A32_UINT, VULKAN_FORMAT_R32_SINT, VULKAN_FORMAT_R16G16_UNORM, VULKAN_FORMAT_R16G16_SNORM };

	return formats [ static_cast < int32_t > ( kind ) ];

}

gpu::vulkan_descriptor_pool gpu::vulkan_pool_add ( vulkan_device_state& state ) {

	vulkan_calls& calls = state.opened->calls;
	vulkan_descriptor_pool_size sizes [ 6 ];
	vulkan_descriptor_pool_create_info info;
	vulkan_descriptor_pool made = nullptr;
	const uint32_t kinds [ 6 ] = { VULKAN_DESCRIPTOR_UNIFORM_BUFFER, VULKAN_DESCRIPTOR_STORAGE_BUFFER, VULKAN_DESCRIPTOR_SAMPLED_IMAGE, VULKAN_DESCRIPTOR_STORAGE_IMAGE, VULKAN_DESCRIPTOR_SAMPLER, VULKAN_DESCRIPTOR_RAY_STRUCTURE };
	const int32_t kind_count = state.opened->rays ? 6 : 5;

	for ( int32_t i = 0; i < kind_count; i++ ) {

		sizes [ i ].descriptor = kinds [ i ];
		sizes [ i ].count = VULKAN_POOL_SETS * 8;

	}

	info.flags = VULKAN_DESCRIPTOR_POOL_FREE_SETS;
	info.sets_most = VULKAN_POOL_SETS;
	info.size_count = static_cast < uint32_t > ( kind_count );
	info.sizes = sizes;

	if ( calls.create_descriptor_pool ( calls.device, &info, nullptr, &made ) != VULKAN_SUCCESS )
		return nullptr;

	state.pools.push ( made );

	return made;

}

void* gpu::vulkan_shader_make ( void* native, const shader_desc& desc, const char* name ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_shader_module_create_info info;
	vulkan_shader_module module = nullptr;

	info.code_bytes = static_cast < size_t > ( desc.word_count * 4 );
	info.code = desc.words;

	if ( calls.create_shader_module ( calls.device, &info, nullptr, &module ) != VULKAN_SUCCESS )
		return nullptr;

	vulkan_shader_object* made = stock::construct < vulkan_shader_object > ( stock::allocate ( sizeof ( vulkan_shader_object ), stock::memory_tag::GPU ) );
	const char* entry = desc.entry ? desc.entry : "main";

	made->module = module;
	made->stage = desc.stage == shader_stage::VERTEX ? VULKAN_SHADER_STAGE_VERTEX : desc.stage == shader_stage::PIXEL ? VULKAN_SHADER_STAGE_PIXEL : VULKAN_SHADER_STAGE_COMPUTE;

	for ( int32_t i = 0; i < 63 && entry [ i ]; i++ )
		made->entry [ i ] = entry [ i ];

	vulkan_name ( state, VULKAN_OBJECT_SHADER_MODULE, module, name );

	return made;

}

void gpu::vulkan_shader_drop ( void* native, void* object ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_shader_object* dropped = static_cast < vulkan_shader_object* > ( object );

	if ( !dropped )
		return;

	state.opened->calls.destroy_shader_module ( state.opened->calls.device, dropped->module, nullptr );
	stock::destruct ( dropped );
	stock::release ( dropped );

}

void* gpu::vulkan_layout_make ( void* native, const bind_layout_desc& desc ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_set_layout_binding bindings [ GPU_BIND_ENTRIES_MOST ];
	vulkan_set_layout_create_info info;
	vulkan_binding_flags_create_info changing;
	uint32_t flags [ GPU_BIND_ENTRIES_MOST ] = { };
	vulkan_set_layout layout = nullptr;

	for ( int32_t i = 0; i < desc.count; i++ ) {

		bindings [ i ].binding = static_cast < uint32_t > ( desc.entries [ i ].slot );
		bindings [ i ].descriptor = vulkan_descriptor ( desc.entries [ i ].kind );
		bindings [ i ].count = static_cast < uint32_t > ( desc.entries [ i ].count );
		bindings [ i ].stages = vulkan_stage_bits ( desc.entries [ i ].stages );

		if ( bind_entry_table ( desc.entries [ i ] ) )
			flags [ i ] = VULKAN_BINDING_CHANGED_AFTER_BIND | VULKAN_BINDING_UNUSED_CHANGED_WHILE_PENDING | VULKAN_BINDING_PARTLY_BOUND;

	}

	info.binding_count = static_cast < uint32_t > ( desc.count );
	info.bindings = bindings;

	if ( vulkan_table_places ( desc ) > 0 ) {

		changing.binding_count = info.binding_count;
		changing.flags = flags;
		info.next = &changing;
		info.flags = VULKAN_LAYOUT_CHANGED_AFTER_BIND;

	}

	if ( calls.create_set_layout ( calls.device, &info, nullptr, &layout ) != VULKAN_SUCCESS )
		return nullptr;

	vulkan_layout_object* made = stock::construct < vulkan_layout_object > ( stock::allocate ( sizeof ( vulkan_layout_object ), stock::memory_tag::GPU ) );

	made->layout = layout;
	made->desc = desc;

	return made;

}

void gpu::vulkan_layout_drop ( void* native, void* object ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_layout_object* dropped = static_cast < vulkan_layout_object* > ( object );

	if ( !dropped )
		return;

	state.opened->calls.destroy_set_layout ( state.opened->calls.device, dropped->layout, nullptr );
	stock::destruct ( dropped );
	stock::release ( dropped );

}

int32_t gpu::vulkan_table_places ( const bind_layout_desc& desc ) {

	int32_t places = 0;

	for ( int32_t i = 0; i < desc.count; i++ )
		places += bind_entry_table ( desc.entries [ i ] ) ? desc.entries [ i ].count : 0;

	return places;

}

gpu::vulkan_descriptor_pool gpu::vulkan_table_pool ( vulkan_device_state& state, int32_t places ) {

	vulkan_descriptor_pool_size sizes [ 6 ];
	vulkan_descriptor_pool_create_info info;
	vulkan_descriptor_pool made = nullptr;
	const uint32_t kinds [ 6 ] = { VULKAN_DESCRIPTOR_SAMPLED_IMAGE, VULKAN_DESCRIPTOR_UNIFORM_BUFFER, VULKAN_DESCRIPTOR_STORAGE_BUFFER, VULKAN_DESCRIPTOR_STORAGE_IMAGE, VULKAN_DESCRIPTOR_SAMPLER, VULKAN_DESCRIPTOR_RAY_STRUCTURE };
	const int32_t kind_count = state.opened->rays ? 6 : 5;

	for ( int32_t i = 0; i < kind_count; i++ ) {

		sizes [ i ].descriptor = kinds [ i ];
		sizes [ i ].count = GPU_BIND_ENTRIES_MOST + ( i == 0 ? static_cast < uint32_t > ( places ) : 0u );

	}

	info.flags = VULKAN_DESCRIPTOR_POOL_CHANGED_AFTER_BIND;
	info.sets_most = 1;
	info.size_count = static_cast < uint32_t > ( kind_count );
	info.sizes = sizes;

	return state.opened->calls.create_descriptor_pool ( state.opened->calls.device, &info, nullptr, &made ) == VULKAN_SUCCESS ? made : nullptr;

}

void* gpu::vulkan_set_make ( void* native, void* layout_object, const bind_native* items, int32_t count ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_layout_object& shape = *static_cast < vulkan_layout_object* > ( layout_object );
	vulkan_descriptor_set set = nullptr;
	vulkan_descriptor_pool pool = nullptr;
	vulkan_descriptor_set_allocate_info info;

	info.set_count = 1;
	info.layouts = &shape.layout;

	int32_t places = vulkan_table_places ( shape.desc );

	for ( int32_t i = state.pools.count ( ) - 1; i >= 0 && !set && places == 0; i-- ) {

		info.pool = state.pools [ i ];

		if ( calls.allocate_sets ( calls.device, &info, &set ) == VULKAN_SUCCESS )
			pool = state.pools [ i ];
		else
			set = nullptr;

	}

	if ( !set ) {

		info.pool = places > 0 ? vulkan_table_pool ( state, places ) : vulkan_pool_add ( state );

		if ( !info.pool || calls.allocate_sets ( calls.device, &info, &set ) != VULKAN_SUCCESS ) {

			if ( places > 0 )
				calls.destroy_descriptor_pool ( calls.device, info.pool, nullptr );

			return nullptr;

		}

		pool = info.pool;

	}

	vulkan_write_descriptor_set writes [ GPU_BIND_ENTRIES_MOST ];
	vulkan_descriptor_buffer_info buffers [ GPU_BIND_ENTRIES_MOST ];
	vulkan_descriptor_image_info images [ GPU_BIND_ENTRIES_MOST ];
	vulkan_ray_write scenes [ GPU_BIND_ENTRIES_MOST ];
	stock::list < vulkan_set_picture > pictures;

	for ( int32_t i = 0; i < count; i++ ) {

		const bind_native& item = items [ i ];

		writes [ i ].set = set;
		writes [ i ].binding = static_cast < uint32_t > ( item.slot );
		writes [ i ].count = 1;
		writes [ i ].descriptor = vulkan_descriptor ( item.kind );

		if ( item.kind == bind_kind::UNIFORM_BUFFER || item.kind == bind_kind::STORAGE_BUFFER ) {

			buffers [ i ].buffer = static_cast < vulkan_buffer_object* > ( item.buffer_object )->handle;
			buffers [ i ].offset = static_cast < uint64_t > ( item.offset );
			buffers [ i ].range = static_cast < uint64_t > ( item.size );
			writes [ i ].buffers = &buffers [ i ];

		} else if ( item.kind == bind_kind::RAY_SCENE ) {

			scenes [ i ].count = 1;
			scenes [ i ].structures = &static_cast < const vulkan_rays_object* > ( item.rays_object )->structure;
			writes [ i ].next = &scenes [ i ];

		} else {

			images [ i ].sampler = item.sampler_object ? static_cast < vulkan_sampler_object* > ( item.sampler_object )->handle : nullptr;
			images [ i ].view = item.view_object ? static_cast < vulkan_view_object* > ( item.view_object )->handle : nullptr;
			images [ i ].layout = item.kind == bind_kind::STORAGE_TEXTURE ? VULKAN_LAYOUT_GENERAL : VULKAN_LAYOUT_SHADER_READ;
			writes [ i ].images = &images [ i ];

			if ( item.texture_object && static_cast < vulkan_texture_object* > ( item.texture_object )->stored )
				pictures.push ( { static_cast < vulkan_texture_object* > ( item.texture_object ), item.kind == bind_kind::STORAGE_TEXTURE } );

		}

	}

	if ( count > 0 )
		calls.update_sets ( calls.device, static_cast < uint32_t > ( count ), writes, 0, nullptr );

	vulkan_set_object* made = stock::construct < vulkan_set_object > ( stock::allocate ( sizeof ( vulkan_set_object ), stock::memory_tag::GPU ) );

	made->set = set;
	made->pool = pool;
	made->pictures = stock::move ( pictures );
	made->own_pool = places > 0;

	return made;

}

void gpu::vulkan_table_put ( void* native, void* set_object, int32_t slot, int32_t at, void* view_object ) {

	vulkan_calls& calls = static_cast < vulkan_device_state* > ( native )->opened->calls;
	vulkan_descriptor_image_info image;
	vulkan_write_descriptor_set write;

	if ( !view_object )
		return;

	image.view = static_cast < vulkan_view_object* > ( view_object )->handle;
	image.layout = VULKAN_LAYOUT_SHADER_READ;
	write.set = static_cast < vulkan_set_object* > ( set_object )->set;
	write.binding = static_cast < uint32_t > ( slot );
	write.first_element = static_cast < uint32_t > ( at );
	write.count = 1;
	write.descriptor = VULKAN_DESCRIPTOR_SAMPLED_IMAGE;
	write.images = &image;
	calls.update_sets ( calls.device, 1, &write, 0, nullptr );

}

void gpu::vulkan_set_drop ( void* native, void* object ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_set_object* dropped = static_cast < vulkan_set_object* > ( object );

	if ( !dropped )
		return;

	if ( dropped->own_pool )
		state.opened->calls.destroy_descriptor_pool ( state.opened->calls.device, dropped->pool, nullptr );
	else
		state.opened->calls.free_sets ( state.opened->calls.device, dropped->pool, 1, &dropped->set );

	stock::destruct ( dropped );
	stock::release ( dropped );

}

void* gpu::vulkan_pipeline_make ( void* native, const pipeline_desc& desc, void* const* shaders, void* const* layouts, const char* name ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	bool compute = shaders [ 2 ] != nullptr;
	vulkan_set_layout sets [ 4 ] = { };
	vulkan_push_constant_range push;
	vulkan_pipeline_layout_create_info layout_info;
	vulkan_pipeline_layout layout = nullptr;

	for ( int32_t i = 0; i < desc.layout_count; i++ )
		sets [ i ] = static_cast < vulkan_layout_object* > ( layouts [ i ] )->layout;

	push.stages = compute ? VULKAN_SHADER_STAGE_COMPUTE : VULKAN_SHADER_STAGE_VERTEX | VULKAN_SHADER_STAGE_PIXEL;
	push.size = static_cast < uint32_t > ( desc.draw_data_size );
	layout_info.set_layout_count = static_cast < uint32_t > ( desc.layout_count );
	layout_info.set_layouts = sets;
	layout_info.push_range_count = desc.draw_data_size > 0 ? 1u : 0u;
	layout_info.push_ranges = &push;

	if ( calls.create_pipeline_layout ( calls.device, &layout_info, nullptr, &layout ) != VULKAN_SUCCESS )
		return nullptr;

	vulkan_pipeline pipeline = nullptr;
	vulkan_pipeline_feedback told;
	vulkan_pipeline_feedback_create_info feedback;
	int32_t result = VULKAN_SUCCESS;

	feedback.whole = &told;

	if ( compute ) {

		vulkan_shader_object& stage = *static_cast < vulkan_shader_object* > ( shaders [ 2 ] );
		vulkan_compute_pipeline_create_info info;

		info.next = &feedback;
		info.stage.stage = VULKAN_SHADER_STAGE_COMPUTE;
		info.stage.module = stage.module;
		info.stage.entry = stage.entry;
		info.layout = layout;
		result = calls.create_compute_pipelines ( calls.device, state.opened->kept, 1, &info, nullptr, &pipeline );

	} else {

		vulkan_shader_stage_create_info stages [ 2 ];
		uint32_t stage_count = 0;

		for ( int32_t i = 0; i < 2; i++ ) {

			if ( !shaders [ i ] )
				continue;

			vulkan_shader_object& stage = *static_cast < vulkan_shader_object* > ( shaders [ i ] );

			stages [ stage_count ].stage = stage.stage;
			stages [ stage_count ].module = stage.module;
			stages [ stage_count ].entry = stage.entry;
			stage_count++;

		}

		vulkan_vertex_binding bindings [ GPU_VERTEX_STREAMS_MOST ];
		vulkan_vertex_attribute attributes [ GPU_VERTEX_ATTRIBUTES_MOST ];
		vulkan_vertex_input_state vertex;
		vulkan_input_assembly_state assembly;
		vulkan_viewport_state viewport;
		vulkan_rasterization_state raster;
		vulkan_multisample_state samples;
		vulkan_depth_stencil_state depth;
		vulkan_blend_attachment blends [ 8 ];
		vulkan_blend_state blend;
		vulkan_dynamic_state dynamic;
		vulkan_pipeline_rendering_create_info rendering;
		uint32_t colors [ 8 ] = { };
		const uint32_t dynamics [ 4 ] = { VULKAN_DYNAMIC_VIEWPORT, VULKAN_DYNAMIC_SCISSOR, VULKAN_DYNAMIC_BLEND_CONSTANTS, VULKAN_DYNAMIC_STENCIL_REFERENCE };
		const uint32_t topologies [ 5 ] = { VULKAN_TOPOLOGY_TRIANGLES, VULKAN_TOPOLOGY_TRIANGLE_STRIP, VULKAN_TOPOLOGY_LINES, VULKAN_TOPOLOGY_LINE_STRIP, VULKAN_TOPOLOGY_POINTS };
		const uint32_t culls [ 3 ] = { VULKAN_CULL_NONE, VULKAN_CULL_FRONT, VULKAN_CULL_BACK };
		const uint32_t factors [ 12 ] = { VULKAN_BLEND_ZERO, VULKAN_BLEND_ONE, VULKAN_BLEND_SOURCE_COLOR, VULKAN_BLEND_ONE_MINUS_SOURCE_COLOR, VULKAN_BLEND_TARGET_COLOR, VULKAN_BLEND_ONE_MINUS_TARGET_COLOR, VULKAN_BLEND_SOURCE_ALPHA, VULKAN_BLEND_ONE_MINUS_SOURCE_ALPHA, VULKAN_BLEND_TARGET_ALPHA, VULKAN_BLEND_ONE_MINUS_TARGET_ALPHA, VULKAN_BLEND_CONSTANT_COLOR, VULKAN_BLEND_ONE_MINUS_CONSTANT_COLOR };
		const uint32_t operations [ 5 ] = { VULKAN_BLEND_OP_ADD, VULKAN_BLEND_OP_SUBTRACT, VULKAN_BLEND_OP_REVERSE_SUBTRACT, VULKAN_BLEND_OP_MIN, VULKAN_BLEND_OP_MAX };

		for ( int32_t i = 0; i < desc.stream_count; i++ ) {

			bindings [ i ].binding = static_cast < uint32_t > ( i );
			bindings [ i ].stride = static_cast < uint32_t > ( desc.streams [ i ].stride );
			bindings [ i ].rate = desc.streams [ i ].per_instance ? VULKAN_INPUT_RATE_INSTANCE : VULKAN_INPUT_RATE_VERTEX;

		}

		for ( int32_t i = 0; i < desc.attribute_count; i++ ) {

			attributes [ i ].location = static_cast < uint32_t > ( desc.attributes [ i ].location );
			attributes [ i ].binding = static_cast < uint32_t > ( desc.attributes [ i ].stream );
			attributes [ i ].format = vulkan_vertex_format ( desc.attributes [ i ].kind );
			attributes [ i ].offset = static_cast < uint32_t > ( desc.attributes [ i ].offset );

		}

		vertex.binding_count = static_cast < uint32_t > ( desc.stream_count );
		vertex.bindings = bindings;
		vertex.attribute_count = static_cast < uint32_t > ( desc.attribute_count );
		vertex.attributes = attributes;
		assembly.topology = topologies [ static_cast < int32_t > ( desc.shape ) ];
		viewport.viewport_count = 1;
		viewport.scissor_count = 1;
		raster.cull = culls [ static_cast < int32_t > ( desc.culling ) ];
		raster.front = VULKAN_FRONT_COUNTER_CLOCKWISE;
		raster.polygon_mode = desc.wireframe ? VULKAN_POLYGON_LINE : VULKAN_POLYGON_FILL;
		samples.samples = static_cast < uint32_t > ( desc.samples );
		depth.depth_test = desc.depth_test ? 1u : 0u;
		depth.depth_write = desc.depth_write ? 1u : 0u;
		depth.depth_compare = static_cast < uint32_t > ( desc.depth_compare );

		for ( int32_t i = 0; i < desc.color_count; i++ ) {

			const blend_desc& wanted = desc.blends [ i ];

			blends [ i ].blend = wanted.on ? 1u : 0u;
			blends [ i ].color_source = factors [ static_cast < int32_t > ( wanted.color_from ) ];
			blends [ i ].color_target = factors [ static_cast < int32_t > ( wanted.color_to ) ];
			blends [ i ].color_op = operations [ static_cast < int32_t > ( wanted.color_op ) ];
			blends [ i ].alpha_source = factors [ static_cast < int32_t > ( wanted.alpha_from ) ];
			blends [ i ].alpha_target = factors [ static_cast < int32_t > ( wanted.alpha_to ) ];
			blends [ i ].alpha_op = operations [ static_cast < int32_t > ( wanted.alpha_op ) ];
			blends [ i ].write_mask = wanted.writes & VULKAN_COLOR_WRITE_ALL;
			colors [ i ] = vulkan_format ( desc.colors [ i ] );

		}

		blend.attachment_count = static_cast < uint32_t > ( desc.color_count );
		blend.attachments = blends;
		dynamic.state_count = 4;
		dynamic.states = dynamics;
		rendering.color_count = static_cast < uint32_t > ( desc.color_count );
		rendering.color_formats = colors;
		rendering.depth_format = vulkan_format ( desc.depth );
		rendering.stencil_format = format_about ( desc.depth ).stencil ? rendering.depth_format : VULKAN_FORMAT_UNDEFINED;

		vulkan_graphics_pipeline_create_info info;

		feedback.next = &rendering;
		info.next = &feedback;
		info.stage_count = stage_count;
		info.stages = stages;
		info.vertex_input = &vertex;
		info.input_assembly = &assembly;
		info.viewport = &viewport;
		info.rasterization = &raster;
		info.multisample = &samples;
		info.depth_stencil = &depth;
		info.blend = &blend;
		info.dynamic = &dynamic;
		info.layout = layout;
		result = calls.create_graphics_pipelines ( calls.device, state.opened->kept, 1, &info, nullptr, &pipeline );

	}

	if ( result != VULKAN_SUCCESS ) {

		calls.destroy_pipeline_layout ( calls.device, layout, nullptr );

		return nullptr;

	}

	if ( told.flags & VULKAN_PIPELINE_FEEDBACK_VALID && told.flags & VULKAN_PIPELINE_FEEDBACK_FOUND )
		state.opened->found.add ( 1 );

	vulkan_pipeline_object* made = stock::construct < vulkan_pipeline_object > ( stock::allocate ( sizeof ( vulkan_pipeline_object ), stock::memory_tag::GPU ) );

	made->pipeline = pipeline;
	made->layout = layout;
	made->point = compute ? VULKAN_BIND_POINT_COMPUTE : VULKAN_BIND_POINT_GRAPHICS;
	made->push_stages = push.stages;
	vulkan_name ( state, VULKAN_OBJECT_PIPELINE, pipeline, name );

	return made;

}

void gpu::vulkan_pipeline_drop ( void* native, void* object ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_pipeline_object* dropped = static_cast < vulkan_pipeline_object* > ( object );

	if ( !dropped )
		return;

	state.opened->calls.destroy_pipeline ( state.opened->calls.device, dropped->pipeline, nullptr );
	state.opened->calls.destroy_pipeline_layout ( state.opened->calls.device, dropped->layout, nullptr );
	stock::destruct ( dropped );
	stock::release ( dropped );

}

void gpu::vulkan_pools_close ( vulkan_device_state& state ) {

	for ( vulkan_descriptor_pool pool : state.pools )
		state.opened->calls.destroy_descriptor_pool ( state.opened->calls.device, pool, nullptr );

	state.pools.clear ( );

}