#include "gpu/vulkan/rays/rays.h"
#include "gpu/vulkan/objects/objects.h"
#include "gpu/vulkan/submit/submit.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

uint64_t gpu::vulkan_buffer_address ( vulkan_device_state& state, const void* buffer_object ) {

	vulkan_buffer_address_info info;

	info.buffer = static_cast < const vulkan_buffer_object* > ( buffer_object )->handle;

	return state.opened->calls.buffer_address ( state.opened->calls.device, &info );

}

gpu::vulkan_ray_geometry gpu::vulkan_ray_mesh_geometry ( vulkan_device_state& state, const ray_mesh_native& from ) {

	vulkan_ray_geometry made;

	made.shape.triangles.points = vulkan_buffer_address ( state, from.points ) + static_cast < uint64_t > ( from.points_offset );
	made.shape.triangles.point_bytes = static_cast < uint64_t > ( from.point_bytes );
	made.shape.triangles.last_point = static_cast < uint32_t > ( from.point_count - 1 );
	made.shape.triangles.index_type = from.wide ? VULKAN_INDEX_UINT32 : VULKAN_INDEX_UINT16;
	made.shape.triangles.indices = vulkan_buffer_address ( state, from.indices ) + static_cast < uint64_t > ( from.indices_offset );

	return made;

}

void* gpu::vulkan_rays_make ( vulkan_device_state& state, vulkan_ray_build_info& info, uint32_t count, const char* name, int64_t& scratch_bytes ) {

	vulkan_calls& calls = state.opened->calls;
	vulkan_ray_build_sizes sizes;
	vulkan_ray_create_info create;
	vulkan_ray_address_info where;
	vulkan_rays_object made;
	buffer_desc room;
	uint8_t* mapped = nullptr;

	calls.ray_sizes ( calls.device, VULKAN_RAY_BUILD_ON_DEVICE, &info, &count, &sizes );
	room.size = static_cast < int64_t > ( sizes.structure );
	room.uses = GPU_BUFFER_RAY_STORAGE;
	made.storage = static_cast < vulkan_buffer_object* > ( vulkan_buffer_make ( &state, room, name, mapped ) );

	if ( !made.storage )
		return nullptr;

	create.buffer = made.storage->handle;
	create.size = sizes.structure;
	create.level = info.level;

	if ( calls.create_rays ( calls.device, &create, nullptr, &made.structure ) != VULKAN_SUCCESS ) {

		vulkan_buffer_drop ( &state, made.storage );

		return nullptr;

	}

	where.structure = made.structure;
	made.address = calls.ray_address ( calls.device, &where );
	scratch_bytes = static_cast < int64_t > ( sizes.build_scratch ) + VULKAN_RAY_SCRATCH_ALIGNMENT;

	vulkan_rays_object* kept = stock::construct < vulkan_rays_object > ( stock::allocate ( sizeof ( vulkan_rays_object ), stock::memory_tag::GPU ) );

	*kept = made;

	return kept;

}

void gpu::vulkan_rays_build ( vulkan_device_state& state, vulkan_command_buffer list, vulkan_ray_build_info& info, uint32_t count, void* object, void* scratch ) {

	const uint64_t both = VULKAN_ACCESS_RAY_READ | VULKAN_ACCESS_RAY_WRITE;
	const uint64_t step = VULKAN_RAY_SCRATCH_ALIGNMENT;
	const vulkan_rays_object& into = *static_cast < vulkan_rays_object* > ( object );
	vulkan_ray_build_range range;
	const vulkan_ray_build_range* ranges = &range;

	range.count = count;
	info.into = into.structure;
	info.scratch = ( vulkan_buffer_address ( state, scratch ) + step - 1 ) / step * step;
	vulkan_memory_fence ( state, list, VULKAN_STAGE_ALL_COMMANDS, VULKAN_ACCESS_MEMORY_WRITE, VULKAN_STAGE_RAY_BUILD, both | VULKAN_ACCESS_SHADER_READ );
	state.opened->calls.command_build_rays ( list, 1, &info, &ranges );
	vulkan_memory_fence ( state, list, VULKAN_STAGE_RAY_BUILD, VULKAN_ACCESS_RAY_WRITE, VULKAN_STAGE_RAY_BUILD | VULKAN_STAGE_ALL_GRAPHICS | VULKAN_STAGE_COMPUTE_SHADER, both );

}

void* gpu::vulkan_ray_mesh_make ( void* native, const ray_mesh_native& from, const char* name, int64_t& scratch_bytes ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_ray_geometry shape = vulkan_ray_mesh_geometry ( state, from );
	vulkan_ray_build_info info;

	info.flags = VULKAN_RAY_BUILD_FOR_TRACING;
	info.geometry_count = 1;
	info.geometries = &shape;

	return vulkan_rays_make ( state, info, static_cast < uint32_t > ( from.index_count / 3 ), name, scratch_bytes );

}

void* gpu::vulkan_ray_scene_make ( void* native, int32_t most, const char* name, int64_t& scratch_bytes ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_ray_geometry shape;
	vulkan_ray_build_info info;

	shape.kind = VULKAN_RAY_ITEMS;
	shape.shape.items = vulkan_ray_items ( );
	info.level = VULKAN_RAY_TOP;
	info.flags = VULKAN_RAY_BUILD_FOR_TRACING;
	info.geometry_count = 1;
	info.geometries = &shape;

	return vulkan_rays_make ( state, info, static_cast < uint32_t > ( most ), name, scratch_bytes );

}

void gpu::vulkan_rays_drop ( void* native, void* object ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_rays_object* dropped = static_cast < vulkan_rays_object* > ( object );

	state.opened->calls.destroy_rays ( state.opened->calls.device, dropped->structure, nullptr );
	vulkan_buffer_drop ( native, dropped->storage );
	stock::destruct ( dropped );
	stock::release ( dropped );

}

void gpu::vulkan_ray_mesh_build ( void* native, void* list, void* object, const ray_mesh_native& from, void* scratch ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_ray_geometry shape = vulkan_ray_mesh_geometry ( state, from );
	vulkan_ray_build_info info;

	info.flags = VULKAN_RAY_BUILD_FOR_TRACING;
	info.geometry_count = 1;
	info.geometries = &shape;
	vulkan_rays_build ( state, static_cast < vulkan_command_buffer > ( list ), info, static_cast < uint32_t > ( from.index_count / 3 ), object, scratch );

}

void gpu::vulkan_ray_item_write ( const ray_item_native& item, uint8_t* into ) {

	vulkan_ray_item made;

	stock::bytes_copy ( made.place, item.place, sizeof ( made.place ) );
	made.number_and_mask = 0xFF000000u;
	made.table_and_flags = VULKAN_RAY_ITEM_BOTH_SIDES << 24;
	made.mesh = static_cast < const vulkan_rays_object* > ( item.mesh )->address;
	stock::bytes_copy ( into, &made, sizeof ( made ) );

}

void gpu::vulkan_ray_scene_build ( void* native, void* list, void* object, void* items, int64_t offset, int32_t count, void* scratch ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_ray_geometry shape;
	vulkan_ray_build_info info;

	shape.kind = VULKAN_RAY_ITEMS;
	shape.shape.items = vulkan_ray_items ( );
	shape.shape.items.items = vulkan_buffer_address ( state, items ) + static_cast < uint64_t > ( offset );
	info.level = VULKAN_RAY_TOP;
	info.flags = VULKAN_RAY_BUILD_FOR_TRACING;
	info.geometry_count = 1;
	info.geometries = &shape;
	vulkan_rays_build ( state, static_cast < vulkan_command_buffer > ( list ), info, static_cast < uint32_t > ( count ), object, scratch );

}