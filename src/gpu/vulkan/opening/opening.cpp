#include "gpu/vulkan/opening/opening.h"
#include "gpu/vulkan/keeping/keeping.h"
#include "gpu/vulkan/surfaces/surfaces.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "stock/essentials/basics/basics.h"
#include "os/process/environment/environment.h"

void gpu::vulkan_chain_link ( vulkan_feature_chain& chain, bool rays ) {

	chain.base.type = VULKAN_STRUCTURE_PHYSICAL_DEVICE_FEATURES_2;
	chain.base.next = &chain.eleven;
	chain.eleven.type = VULKAN_STRUCTURE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
	chain.eleven.next = &chain.twelve;
	chain.twelve.type = VULKAN_STRUCTURE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
	chain.twelve.next = &chain.thirteen;
	chain.thirteen.type = VULKAN_STRUCTURE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
	chain.thirteen.next = rays ? &chain.rays : nullptr;
	chain.rays.next = &chain.queries;
	chain.queries.next = nullptr;

}

bool gpu::vulkan_extension_listed ( const stock::list < vulkan_extension_properties >& found, const char* name ) {

	for ( const vulkan_extension_properties& each : found )
		if ( stock::equal ( each.name, name ) )
			return true;

	return false;

}

bool gpu::vulkan_instance_open ( const char* application, bool overlays_off, vulkan_calls& calls, vulkan_instance_wishes& got, stock::text& reason ) {

	if ( overlays_off )
		os::environment_set ( VULKAN_NO_LAYERS_SETTING, VULKAN_NO_LAYERS_VALUE );

	if ( !vulkan_load_library ( reason ) )
		return false;

	uint32_t version = 0;

	vulkan_library_now.instance_version ( &version );

	if ( version < VULKAN_VERSION ( 1, 3, 0 ) ) {

		stock::writer line;

		line.add ( "the Vulkan loader is version " ).natural ( VULKAN_VERSION_MAJOR ( version ) ).letter ( '.' ).natural ( VULKAN_VERSION_MINOR ( version ) ).add ( "; 1.3 is needed" );
		reason = line.take ( );

		return false;

	}

	uint32_t count = 0;
	stock::list < vulkan_extension_properties > found;

	vulkan_library_now.instance_extensions ( nullptr, &count, nullptr );
	found.resize ( static_cast < int32_t > ( count ) );
	vulkan_library_now.instance_extensions ( nullptr, &count, found.data ( ) );
	found.cut ( static_cast < int32_t > ( count ) );

	const char* names [ 4 ] = { };
	uint32_t named = 0;

	got = vulkan_instance_wishes ( );
	got.surface = vulkan_extension_listed ( found, "VK_KHR_surface" );
	got.win32_surface = got.surface && vulkan_extension_listed ( found, "VK_KHR_win32_surface" );
	got.names = vulkan_extension_listed ( found, "VK_EXT_debug_utils" );
	got.color_spaces = got.surface && vulkan_extension_listed ( found, "VK_EXT_swapchain_colorspace" );

	if ( got.surface )
		names [ named++ ] = "VK_KHR_surface";

	if ( got.win32_surface )
		names [ named++ ] = "VK_KHR_win32_surface";

	if ( got.names )
		names [ named++ ] = "VK_EXT_debug_utils";

	if ( got.color_spaces )
		names [ named++ ] = "VK_EXT_swapchain_colorspace";

	vulkan_application_info program;
	vulkan_instance_create_info info;

	program.application_name = application;
	program.engine_name = "Lathe";
	program.api_version = VULKAN_VERSION ( 1, 3, 0 );
	info.application = &program;
	info.extension_count = named;
	info.extensions = names;

	int32_t result = vulkan_library_now.create_instance ( &info, nullptr, &calls.instance );

	if ( result != VULKAN_SUCCESS ) {

		stock::writer line;

		calls.instance = nullptr;
		line.add ( result == VULKAN_ERROR_INCOMPATIBLE_DRIVER ? "no Vulkan driver accepts version 1.3" : "the Vulkan instance could not be created" ).add ( " (" ).add ( vulkan_result_name ( result ) ).letter ( ')' );
		reason = line.take ( );

		return false;

	}

	stock::text missing;

	if ( !vulkan_load_instance ( calls, missing ) ) {

		stock::writer line;

		line.add ( "the Vulkan instance has no " ).add ( missing );
		reason = line.take ( );

		if ( calls.destroy_instance )
			calls.destroy_instance ( calls.instance, nullptr );

		calls.instance = nullptr;

		return false;

	}

	return true;

}

void gpu::vulkan_candidate_read ( vulkan_calls& calls, vulkan_physical_device physical, int32_t index, vulkan_candidate& into ) {

	into.physical = physical;
	calls.physical_properties ( physical, &into.properties );
	calls.physical_memory ( physical, &into.memory );

	uint32_t family_count = 0;
	stock::list < vulkan_queue_family_properties > families;

	calls.queue_families ( physical, &family_count, nullptr );
	families.resize ( static_cast < int32_t > ( family_count ) );
	calls.queue_families ( physical, &family_count, families.data ( ) );
	families.cut ( static_cast < int32_t > ( family_count ) );

	bool family_found = false;

	for ( int32_t i = 0; i < families.count ( ) && !family_found; i++ ) {

		uint32_t wanted = VULKAN_QUEUE_GRAPHICS | VULKAN_QUEUE_COMPUTE;

		if ( ( families [ i ].flags & wanted ) == wanted && families [ i ].count > 0 ) {

			into.family = static_cast < uint32_t > ( i );
			into.timestamp_bits = families [ i ].timestamp_bits;
			family_found = true;

		}

	}

	uint32_t extension_count = 0;
	stock::list < vulkan_extension_properties > extensions;

	calls.device_extensions ( physical, nullptr, &extension_count, nullptr );
	extensions.resize ( static_cast < int32_t > ( extension_count ) );
	calls.device_extensions ( physical, nullptr, &extension_count, extensions.data ( ) );
	extensions.cut ( static_cast < int32_t > ( extension_count ) );
	into.swapchain = vulkan_extension_listed ( extensions, "VK_KHR_swapchain" );
	into.hdr_metadata = vulkan_extension_listed ( extensions, "VK_EXT_hdr_metadata" );
	into.rays = vulkan_extension_listed ( extensions, "VK_KHR_acceleration_structure" ) && vulkan_extension_listed ( extensions, "VK_KHR_ray_query" ) && vulkan_extension_listed ( extensions, "VK_KHR_deferred_host_operations" );
	vulkan_chain_link ( into.chain, into.rays );
	calls.physical_features ( physical, &into.chain.base );
	into.rays = into.rays && into.chain.rays.structures != 0 && into.chain.queries.queries != 0 && into.chain.twelve.buffer_device_address != 0;

	adapter& facts = into.facts;

	facts.index = index;
	facts.name = stock::text ( into.properties.name );
	facts.kind = into.properties.device_type <= VULKAN_DEVICE_TYPE_PROCESSOR ? static_cast < adapter_kind > ( into.properties.device_type ) : adapter_kind::OTHER;
	facts.vendor = into.properties.vendor;
	facts.id = into.properties.device;
	facts.api_major = static_cast < int32_t > ( VULKAN_VERSION_MAJOR ( into.properties.api_version ) );
	facts.api_minor = static_cast < int32_t > ( VULKAN_VERSION_MINOR ( into.properties.api_version ) );
	facts.api_patch = static_cast < int32_t > ( VULKAN_VERSION_PATCH ( into.properties.api_version ) );
	facts.driver_version = into.properties.driver_version;
	facts.memory_bytes = 0;
	facts.shared_bytes = 0;

	for ( uint32_t i = 0; i < into.memory.heap_count && i < VULKAN_MEMORY_HEAP_MOST; i++ ) {

		if ( into.memory.heaps [ i ].flags & VULKAN_HEAP_DEVICE_LOCAL )
			facts.memory_bytes += static_cast < int64_t > ( into.memory.heaps [ i ].size );
		else
			facts.shared_bytes += static_cast < int64_t > ( into.memory.heaps [ i ].size );

	}

	stock::writer lacks;
	int32_t lacking = 0;
	auto lack = [ & ] ( bool has, const char* what ) {

		if ( has )
			return;

		lacks.add ( lacking > 0 ? ", " : "" ).add ( what );
		lacking++;

	};

	lack ( family_found, "a queue for drawing and compute" );
	lack ( into.chain.thirteen.dynamic_rendering != 0, "dynamic rendering" );
	lack ( into.chain.thirteen.synchronization_2 != 0, "synchronization2" );
	lack ( into.chain.thirteen.shader_demote_to_helper_invocation != 0, "demotion to helper invocations" );
	lack ( into.chain.twelve.descriptor_indexing != 0, "descriptor indexing" );
	lack ( into.chain.twelve.scalar_block_layout != 0, "scalar block layout" );
	lack ( into.chain.twelve.timeline_semaphore != 0, "timeline semaphores" );

	stock::writer why;

	if ( into.properties.api_version < VULKAN_VERSION ( 1, 3, 0 ) )
		why.add ( "supports Vulkan " ).number ( facts.api_major ).letter ( '.' ).number ( facts.api_minor ).add ( " only; 1.3 is needed" );
	else if ( lacking > 0 )
		why.add ( "lacks " ).add ( lacks.get ( ), lacks.size ( ) );

	facts.usable = why.empty ( );
	facts.unusable = why.take ( );

}

bool gpu::vulkan_candidates ( vulkan_calls& calls, stock::list < vulkan_candidate >& into, stock::text& reason ) {

	uint32_t count = 0;
	int32_t result = calls.physical_devices ( calls.instance, &count, nullptr );

	if ( result != VULKAN_SUCCESS && result != VULKAN_INCOMPLETE ) {

		stock::writer line;

		line.add ( "the Vulkan devices could not be listed (" ).add ( vulkan_result_name ( result ) ).letter ( ')' );
		reason = line.take ( );

		return false;

	}

	stock::list < vulkan_physical_device > found;

	found.resize ( static_cast < int32_t > ( count ) );
	calls.physical_devices ( calls.instance, &count, found.data ( ) );
	found.cut ( static_cast < int32_t > ( count ) );
	into.clear ( );
	into.resize ( found.count ( ) );

	for ( int32_t i = 0; i < found.count ( ); i++ )
		vulkan_candidate_read ( calls, found [ i ], i, into [ i ] );

	return true;

}

int32_t gpu::vulkan_kind_rank ( adapter_kind kind ) {

	switch ( kind ) {

		case adapter_kind::DISCRETE: return 0;
		case adapter_kind::INTEGRATED: return 1;
		case adapter_kind::VIRTUAL: return 2;
		case adapter_kind::OTHER: return 3;
		default: return 4;

	}

}

int32_t gpu::vulkan_candidate_pick ( const stock::list < vulkan_candidate >& found, const device_options& options, stock::text& reason ) {

	stock::writer line;

	if ( found.empty ( ) ) {

		reason = stock::text ( "no Vulkan device was found" );

		return -1;

	}

	int32_t asked = -1;

	if ( options.adapter >= 0 ) {

		if ( options.adapter >= found.count ( ) ) {

			line.add ( "adapter " ).number ( options.adapter ).add ( " was asked for but there are only " ).number ( found.count ( ) );
			reason = line.take ( );

			return -1;

		}

		asked = options.adapter;

	} else if ( options.adapter_named && options.adapter_named [ 0 ] ) {

		for ( int32_t i = 0; i < found.count ( ) && asked < 0; i++ )
			if ( found [ i ].facts.name.find ( options.adapter_named ) >= 0 )
				asked = i;

		if ( asked < 0 ) {

			line.add ( "no adapter has \"" ).add ( options.adapter_named ).add ( "\" in its name" );
			reason = line.take ( );

			return -1;

		}

	}

	if ( asked >= 0 ) {

		if ( found [ asked ].facts.usable )
			return asked;

		line.add ( found [ asked ].facts.name ).letter ( ' ' ).add ( found [ asked ].facts.unusable );
		reason = line.take ( );

		return -1;

	}

	int32_t best = -1;

	for ( int32_t i = 0; i < found.count ( ); i++ ) {

		const adapter& each = found [ i ].facts;

		if ( !each.usable )
			continue;

		if ( best < 0 ) {

			best = i;

			continue;

		}

		const adapter& held = found [ best ].facts;
		int32_t rank = vulkan_kind_rank ( each.kind );
		int32_t held_rank = vulkan_kind_rank ( held.kind );

		if ( rank < held_rank || ( rank == held_rank && each.memory_bytes > held.memory_bytes ) )
			best = i;

	}

	if ( best >= 0 )
		return best;

	line.add ( "no Vulkan device can be used: " );

	for ( int32_t i = 0; i < found.count ( ); i++ )
		line.add ( i > 0 ? "; " : "" ).add ( found [ i ].facts.name ).letter ( ' ' ).add ( found [ i ].facts.unusable );

	reason = line.take ( );

	return -1;

}

void gpu::vulkan_features_wanted ( vulkan_feature_chain& chain, bool rays ) {

	vulkan_physical_device_features& base = chain.base.features;

	base.robust_buffer_access = 0;
	base.sparse_binding = 0;
	base.sparse_residency_buffer = 0;
	base.sparse_residency_image_2d = 0;
	base.sparse_residency_image_3d = 0;
	base.sparse_residency_2_samples = 0;
	base.sparse_residency_4_samples = 0;
	base.sparse_residency_8_samples = 0;
	base.sparse_residency_16_samples = 0;
	base.sparse_residency_aliased = 0;
	chain.eleven.protected_memory = 0;
	chain.twelve.buffer_device_address_capture_replay = 0;
	chain.twelve.buffer_device_address_multi_device = 0;
	chain.thirteen.robust_image_access = 0;
	chain.rays.capture_replay = 0;
	chain.rays.indirect_build = 0;
	chain.rays.host_commands = 0;
	vulkan_chain_link ( chain, rays );

}

void gpu::vulkan_limits_fill ( const vulkan_candidate& from, limits& into ) {

	const vulkan_physical_device_limits& most = from.properties.limits;

	into.texture_2d_most = static_cast < int32_t > ( most.image_dimension_2d );
	into.texture_3d_most = static_cast < int32_t > ( most.image_dimension_3d );
	into.texture_cube_most = static_cast < int32_t > ( most.image_dimension_cube );
	into.texture_layers_most = static_cast < int32_t > ( most.image_array_layers );
	into.uniform_range_most = most.uniform_buffer_range;
	into.storage_range_most = most.storage_buffer_range;
	into.draw_data_most = static_cast < int32_t > ( stock::min ( most.push_constants_size, static_cast < uint32_t > ( GPU_DRAW_DATA_MOST ) ) );
	into.bind_sets_most = static_cast < int32_t > ( stock::min ( most.bound_descriptor_sets, static_cast < uint32_t > ( GPU_BIND_SETS_MOST ) ) );
	into.color_targets_most = static_cast < int32_t > ( stock::min ( most.color_attachments, static_cast < uint32_t > ( GPU_COLOR_TARGETS_MOST ) ) );
	into.vertex_attributes_most = static_cast < int32_t > ( most.vertex_input_attributes );
	into.vertex_buffers_most = static_cast < int32_t > ( most.vertex_input_bindings );
	into.vertex_stride_most = static_cast < int32_t > ( most.vertex_input_binding_stride );

	for ( int32_t i = 0; i < 3; i++ ) {

		into.compute_groups_most [ i ] = static_cast < int32_t > ( stock::min ( most.compute_group_count [ i ], static_cast < uint32_t > ( LATHE_INT32_MOST ) ) );
		into.compute_group_size_most [ i ] = static_cast < int32_t > ( most.compute_group_size [ i ] );

	}

	into.compute_group_threads_most = static_cast < int32_t > ( most.compute_group_invocations );
	into.compute_shared_bytes_most = static_cast < int32_t > ( most.compute_shared_memory_size );
	into.viewport_most [ 0 ] = static_cast < int32_t > ( most.viewport_dimensions [ 0 ] );
	into.viewport_most [ 1 ] = static_cast < int32_t > ( most.viewport_dimensions [ 1 ] );
	into.anisotropy_most = most.sampler_anisotropy;
	into.color_sample_counts = most.framebuffer_color_sample_counts;
	into.depth_sample_counts = most.framebuffer_depth_sample_counts;
	into.uniform_offset_alignment = static_cast < int64_t > ( most.uniform_buffer_offset_alignment );
	into.storage_offset_alignment = static_cast < int64_t > ( most.storage_buffer_offset_alignment );
	into.copy_offset_alignment = static_cast < int64_t > ( most.optimal_buffer_copy_offset_alignment );
	into.copy_row_alignment = static_cast < int64_t > ( most.optimal_buffer_copy_row_pitch_alignment );
	into.timestamp_nanoseconds = most.timestamp_period;

}

void gpu::vulkan_features_fill ( const vulkan_candidate& from, const vulkan_instance_wishes& instance_has, features& into ) {

	const vulkan_physical_device_features& base = from.chain.base.features;
	const vulkan_features_11& eleven = from.chain.eleven;
	const vulkan_features_12& twelve = from.chain.twelve;

	into = features ( );
	into.compression_bc = base.texture_compression_bc != 0;
	into.compression_astc = base.texture_compression_astc != 0;
	into.compression_etc2 = base.texture_compression_etc2 != 0;
	into.anisotropy = base.sampler_anisotropy != 0;
	into.cube_arrays = base.image_cube_array != 0;
	into.independent_blend = base.independent_blend != 0;
	into.dual_source_blend = base.dual_source_blend != 0;
	into.multi_draw_indirect = base.multi_draw_indirect != 0;
	into.indirect_first_instance = base.draw_indirect_first_instance != 0;
	into.indirect_count = twelve.draw_indirect_count != 0;
	into.wireframe = base.fill_mode_non_solid != 0;
	into.depth_clamp = base.depth_clamp != 0;
	into.sample_shading = base.sample_rate_shading != 0;
	into.shader_int64 = base.shader_int64 != 0;
	into.shader_int16 = base.shader_int16 != 0 && eleven.storage_buffer_16_bit_access != 0;
	into.shader_int8 = twelve.shader_int8 != 0 && twelve.storage_buffer_8_bit_access != 0;
	into.shader_float64 = base.shader_float64 != 0;
	into.shader_float16 = twelve.shader_float16 != 0;
	into.storage_without_format = base.shader_storage_image_read_without_format != 0 && base.shader_storage_image_write_without_format != 0;
	into.bindless = twelve.runtime_descriptor_array != 0 && twelve.binding_partially_bound != 0 && twelve.binding_variable_descriptor_count != 0 && twelve.shader_sampled_image_array_non_uniform_indexing != 0 && twelve.binding_sampled_image_update_after_bind != 0 && twelve.binding_storage_buffer_update_after_bind != 0;
	into.buffer_addresses = twelve.buffer_device_address != 0;
	into.timestamps = from.properties.limits.timestamp_compute_and_graphics != 0 && from.timestamp_bits > 0;
	into.surfaces = vulkan_surfaces_copied ( ) || ( instance_has.surface && instance_has.win32_surface && from.swapchain );
	into.hdr = into.surfaces && !vulkan_surfaces_copied ( ) && instance_has.color_spaces && from.hdr_metadata;
	into.names = instance_has.names;
	into.ray_tracing = from.rays;

}

bool gpu::vulkan_adapters ( bool overlays_off, stock::list < adapter >& into, stock::text& reason ) {

	vulkan_calls calls;
	vulkan_instance_wishes got;
	stock::list < vulkan_candidate > found;

	into.clear ( );

	if ( !vulkan_instance_open ( "Lathe", overlays_off, calls, got, reason ) )
		return false;

	bool listed = vulkan_candidates ( calls, found, reason );

	for ( const vulkan_candidate& each : found )
		into.push ( each.facts );

	calls.destroy_instance ( calls.instance, nullptr );

	return listed;

}

gpu::vulkan_state* gpu::vulkan_open ( const device_options& options, adapter& chosen, limits& limit, features& feature, stock::text& reason ) {

	vulkan_calls calls;
	vulkan_instance_wishes got;
	stock::list < vulkan_candidate > found;

	if ( !vulkan_instance_open ( options.application ? options.application : "Lathe", options.overlays_off, calls, got, reason ) )
		return nullptr;

	int32_t picked = vulkan_candidates ( calls, found, reason ) ? vulkan_candidate_pick ( found, options, reason ) : -1;

	if ( picked < 0 ) {

		calls.destroy_instance ( calls.instance, nullptr );

		return nullptr;

	}

	vulkan_candidate& pick = found [ picked ];
	vulkan_feature_chain chain = pick.chain;
	bool swapchain = got.surface && pick.swapchain;
	bool hdr_metadata = swapchain && got.color_spaces && pick.hdr_metadata;
	const char* extensions [ 5 ] = { };
	uint32_t extension_count = 0;
	float priority = 1;
	vulkan_queue_create_info queue;
	vulkan_device_create_info info;

	vulkan_features_wanted ( chain, pick.rays );

	if ( swapchain )
		extensions [ extension_count++ ] = "VK_KHR_swapchain";

	if ( hdr_metadata )
		extensions [ extension_count++ ] = "VK_EXT_hdr_metadata";

	if ( pick.rays ) {

		extensions [ extension_count++ ] = "VK_KHR_deferred_host_operations";
		extensions [ extension_count++ ] = "VK_KHR_acceleration_structure";
		extensions [ extension_count++ ] = "VK_KHR_ray_query";

	}

	queue.family = pick.family;
	queue.count = 1;
	queue.priorities = &priority;
	info.next = &chain.base;
	info.queue_count = 1;
	info.queues = &queue;
	info.extension_count = extension_count;
	info.extensions = extensions;
	calls.physical = pick.physical;

	int32_t result = calls.create_device ( pick.physical, &info, nullptr, &calls.device );

	if ( result != VULKAN_SUCCESS ) {

		stock::writer line;

		line.add ( "the Vulkan device on " ).add ( pick.facts.name ).add ( " could not be created (" ).add ( vulkan_result_name ( result ) ).letter ( ')' );
		reason = line.take ( );
		calls.destroy_instance ( calls.instance, nullptr );

		return nullptr;

	}

	stock::text missing;

	if ( !vulkan_load_device ( calls, swapchain, hdr_metadata, pick.rays, missing ) ) {

		stock::writer line;

		line.add ( "the Vulkan device has no " ).add ( missing );
		reason = line.take ( );

		if ( calls.destroy_device )
			calls.destroy_device ( calls.device, nullptr );

		calls.destroy_instance ( calls.instance, nullptr );

		return nullptr;

	}

	vulkan_state* state = stock::construct < vulkan_state > ( stock::allocate ( sizeof ( vulkan_state ), stock::memory_tag::GPU ) );

	state->calls = calls;
	state->instance_has = got;
	state->family = pick.family;
	state->timestamp_bits = pick.timestamp_bits;
	state->host_query_reset = chain.twelve.host_query_reset != 0;
	state->properties = pick.properties;
	state->memory = pick.memory;
	state->swapchain = swapchain;
	state->hdr_metadata = hdr_metadata;
	state->rays = pick.rays;
	calls.get_queue ( calls.device, pick.family, 0, &state->queue );
	vulkan_kept_open ( *state, options.kept );
	pick.swapchain = swapchain;
	pick.hdr_metadata = hdr_metadata;
	chosen = pick.facts;
	vulkan_limits_fill ( pick, limit );
	vulkan_features_fill ( pick, got, feature );
	feature.names = got.names && calls.set_object_name != nullptr;

	return state;

}

void gpu::vulkan_close ( vulkan_state* state ) {

	if ( !state )
		return;

	vulkan_calls& calls = state->calls;

	calls.device_wait ( calls.device );
	calls.destroy_pipeline_cache ( calls.device, state->kept, nullptr );
	calls.destroy_device ( calls.device, nullptr );
	calls.destroy_instance ( calls.instance, nullptr );
	stock::destruct ( state );
	stock::release ( state );

}