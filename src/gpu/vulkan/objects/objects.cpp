#include "gpu/vulkan/objects/objects.h"
#include "gpu/vulkan/memory/memory.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

constinit const uint32_t gpu::vulkan_formats [ static_cast < int32_t > ( gpu::format::COUNT ) ] = {

	VULKAN_FORMAT_UNDEFINED,
	VULKAN_FORMAT_R8_UNORM,
	VULKAN_FORMAT_R8_SNORM,
	VULKAN_FORMAT_R8_UINT,
	VULKAN_FORMAT_R8_SINT,
	VULKAN_FORMAT_R8G8_UNORM,
	VULKAN_FORMAT_R8G8_SNORM,
	VULKAN_FORMAT_R8G8_UINT,
	VULKAN_FORMAT_R8G8_SINT,
	VULKAN_FORMAT_R8G8B8A8_UNORM,
	VULKAN_FORMAT_R8G8B8A8_SNORM,
	VULKAN_FORMAT_R8G8B8A8_UINT,
	VULKAN_FORMAT_R8G8B8A8_SINT,
	VULKAN_FORMAT_R8G8B8A8_SRGB,
	VULKAN_FORMAT_B8G8R8A8_UNORM,
	VULKAN_FORMAT_B8G8R8A8_SRGB,
	VULKAN_FORMAT_A2B10G10R10_UNORM,
	VULKAN_FORMAT_A2B10G10R10_UINT,
	VULKAN_FORMAT_R16_UNORM,
	VULKAN_FORMAT_R16_SNORM,
	VULKAN_FORMAT_R16_UINT,
	VULKAN_FORMAT_R16_SINT,
	VULKAN_FORMAT_R16_SFLOAT,
	VULKAN_FORMAT_R16G16_UNORM,
	VULKAN_FORMAT_R16G16_SNORM,
	VULKAN_FORMAT_R16G16_UINT,
	VULKAN_FORMAT_R16G16_SINT,
	VULKAN_FORMAT_R16G16_SFLOAT,
	VULKAN_FORMAT_R16G16B16A16_UNORM,
	VULKAN_FORMAT_R16G16B16A16_SNORM,
	VULKAN_FORMAT_R16G16B16A16_UINT,
	VULKAN_FORMAT_R16G16B16A16_SINT,
	VULKAN_FORMAT_R16G16B16A16_SFLOAT,
	VULKAN_FORMAT_R32_UINT,
	VULKAN_FORMAT_R32_SINT,
	VULKAN_FORMAT_R32_SFLOAT,
	VULKAN_FORMAT_R32G32_UINT,
	VULKAN_FORMAT_R32G32_SINT,
	VULKAN_FORMAT_R32G32_SFLOAT,
	VULKAN_FORMAT_R32G32B32_UINT,
	VULKAN_FORMAT_R32G32B32_SINT,
	VULKAN_FORMAT_R32G32B32_SFLOAT,
	VULKAN_FORMAT_R32G32B32A32_UINT,
	VULKAN_FORMAT_R32G32B32A32_SINT,
	VULKAN_FORMAT_R32G32B32A32_SFLOAT,
	VULKAN_FORMAT_B10G11R11_UFLOAT,
	VULKAN_FORMAT_E5B9G9R9_UFLOAT,
	VULKAN_FORMAT_D16_UNORM,
	VULKAN_FORMAT_D32_SFLOAT,
	VULKAN_FORMAT_D24_UNORM_S8_UINT,
	VULKAN_FORMAT_D32_SFLOAT_S8_UINT,
	VULKAN_FORMAT_BC1_RGBA_UNORM,
	VULKAN_FORMAT_BC1_RGBA_SRGB,
	VULKAN_FORMAT_BC2_UNORM,
	VULKAN_FORMAT_BC2_SRGB,
	VULKAN_FORMAT_BC3_UNORM,
	VULKAN_FORMAT_BC3_SRGB,
	VULKAN_FORMAT_BC4_UNORM,
	VULKAN_FORMAT_BC4_SNORM,
	VULKAN_FORMAT_BC5_UNORM,
	VULKAN_FORMAT_BC5_SNORM,
	VULKAN_FORMAT_BC6H_UFLOAT,
	VULKAN_FORMAT_BC6H_SFLOAT,
	VULKAN_FORMAT_BC7_UNORM,
	VULKAN_FORMAT_BC7_SRGB,
	VULKAN_FORMAT_ETC2_RGB_UNORM,
	VULKAN_FORMAT_ETC2_RGB_SRGB,
	VULKAN_FORMAT_ETC2_RGBA_UNORM,
	VULKAN_FORMAT_ETC2_RGBA_SRGB,
	VULKAN_FORMAT_ASTC_4X4_UNORM,
	VULKAN_FORMAT_ASTC_4X4_SRGB,
	VULKAN_FORMAT_ASTC_6X6_UNORM,
	VULKAN_FORMAT_ASTC_6X6_SRGB,
	VULKAN_FORMAT_ASTC_8X8_UNORM,
	VULKAN_FORMAT_ASTC_8X8_SRGB

};

uint32_t gpu::vulkan_format ( format which ) {

	int32_t at = static_cast < int32_t > ( which );

	return at >= 0 && at < static_cast < int32_t > ( format::COUNT ) ? vulkan_formats [ at ] : VULKAN_FORMAT_UNDEFINED;

}

uint32_t gpu::vulkan_aspects ( format which ) {

	const format_facts& facts = format_about ( which );

	if ( !facts.depth )
		return VULKAN_ASPECT_COLOR;

	return VULKAN_ASPECT_DEPTH | ( facts.stencil ? VULKAN_ASPECT_STENCIL : 0u );

}

uint32_t gpu::vulkan_part_aspect ( texture_part part ) {

	return part == texture_part::DEPTH ? VULKAN_ASPECT_DEPTH : part == texture_part::STENCIL ? VULKAN_ASPECT_STENCIL : VULKAN_ASPECT_COLOR;

}

void gpu::vulkan_name ( vulkan_device_state& state, uint32_t kind, const void* object, const char* name ) {

	vulkan_calls& calls = state.opened->calls;

	if ( !calls.set_object_name || !name || !name [ 0 ] )
		return;

	vulkan_object_name_info info;

	info.object_type = kind;
	info.object = reinterpret_cast < uint64_t > ( object );
	info.name = name;
	calls.set_object_name ( calls.device, &info );

}

bool gpu::vulkan_format_usable ( void* native, format which, uint32_t uses ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_format_properties properties;
	uint32_t wanted = 0;

	calls.format_properties ( calls.physical, vulkan_format ( which ), &properties );

	if ( uses & GPU_TEXTURE_SAMPLED )
		wanted |= VULKAN_FORMAT_FEATURE_SAMPLED;

	if ( uses & GPU_TEXTURE_STORAGE )
		wanted |= VULKAN_FORMAT_FEATURE_STORAGE;

	if ( uses & GPU_TEXTURE_COLOR_TARGET )
		wanted |= VULKAN_FORMAT_FEATURE_COLOR_TARGET;

	if ( uses & GPU_TEXTURE_DEPTH_TARGET )
		wanted |= VULKAN_FORMAT_FEATURE_DEPTH_TARGET;

	if ( uses & GPU_TEXTURE_COPY_SOURCE )
		wanted |= VULKAN_FORMAT_FEATURE_TRANSFER_SOURCE;

	if ( uses & GPU_TEXTURE_COPY_TARGET )
		wanted |= VULKAN_FORMAT_FEATURE_TRANSFER_TARGET;

	return ( properties.optimal_tiling & wanted ) == wanted && properties.optimal_tiling != 0;

}

void gpu::vulkan_memory_used ( void* native, memory_totals& into ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );

	for ( int32_t i = 0; i < static_cast < int32_t > ( memory_kind::COUNT ); i++ ) {

		into.bytes [ i ] = state.used [ i ];
		into.reserved [ i ] = 0;

	}

	for ( const vulkan_block* block : state.blocks )
		into.reserved [ static_cast < int32_t > ( block->kind ) ] += static_cast < int64_t > ( block->size );

	into.blocks = state.blocks.count ( );
	into.elsewhere = state.elsewhere;
	into.refused = state.refused;

}

void* gpu::vulkan_buffer_make ( void* native, const buffer_desc& desc, const char* name, uint8_t*& mapped ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_buffer_create_info info;
	vulkan_buffer handle = nullptr;

	info.size = static_cast < uint64_t > ( desc.size );
	info.usage = VULKAN_BUFFER_USAGE_TRANSFER_SOURCE | VULKAN_BUFFER_USAGE_TRANSFER_TARGET;

	if ( desc.uses & GPU_BUFFER_VERTEX )
		info.usage |= VULKAN_BUFFER_USAGE_VERTEX;

	if ( desc.uses & GPU_BUFFER_INDEX )
		info.usage |= VULKAN_BUFFER_USAGE_INDEX;

	if ( desc.uses & GPU_BUFFER_UNIFORM )
		info.usage |= VULKAN_BUFFER_USAGE_UNIFORM;

	if ( desc.uses & GPU_BUFFER_STORAGE )
		info.usage |= VULKAN_BUFFER_USAGE_STORAGE;

	if ( desc.uses & GPU_BUFFER_INDIRECT )
		info.usage |= VULKAN_BUFFER_USAGE_INDIRECT;

	if ( ( desc.uses & GPU_BUFFER_RAYS ) && state.opened->rays )
		info.usage |= VULKAN_BUFFER_USAGE_ADDRESS | VULKAN_BUFFER_USAGE_RAY_INPUT;

	if ( desc.uses & GPU_BUFFER_RAY_STORAGE )
		info.usage |= VULKAN_BUFFER_USAGE_ADDRESS | VULKAN_BUFFER_USAGE_RAY_STORAGE;

	if ( calls.create_buffer ( calls.device, &info, nullptr, &handle ) != VULKAN_SUCCESS )
		return nullptr;

	vulkan_memory_requirements needs;
	vulkan_allocation memory;

	calls.buffer_requirements ( calls.device, handle, &needs );

	if ( !vulkan_memory_take ( state, needs, desc.memory, false, memory ) || calls.bind_buffer ( calls.device, handle, memory.block->memory, memory.offset ) != VULKAN_SUCCESS ) {

		vulkan_memory_give ( state, memory );
		calls.destroy_buffer ( calls.device, handle, nullptr );

		return nullptr;

	}

	vulkan_buffer_object* made = stock::construct < vulkan_buffer_object > ( stock::allocate ( sizeof ( vulkan_buffer_object ), stock::memory_tag::GPU ) );

	made->handle = handle;
	made->memory = memory;
	made->size = info.size;
	made->coherent = vulkan_memory_coherent ( state, memory );
	mapped = memory.block->mapped ? memory.block->mapped + memory.offset : nullptr;
	vulkan_name ( state, VULKAN_OBJECT_BUFFER, handle, name );

	return made;

}

void gpu::vulkan_buffer_drop ( void* native, void* object ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_buffer_object* dropped = static_cast < vulkan_buffer_object* > ( object );

	if ( !dropped )
		return;

	calls.destroy_buffer ( calls.device, dropped->handle, nullptr );
	vulkan_memory_give ( state, dropped->memory );
	stock::destruct ( dropped );
	stock::release ( dropped );

}

void gpu::vulkan_buffer_invalidate ( void* native, void* object, int64_t offset, int64_t size ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_buffer_object* buffer = static_cast < vulkan_buffer_object* > ( object );

	if ( !buffer || buffer->coherent || size <= 0 )
		return;

	uint64_t atom = state.opened->properties.limits.non_coherent_atom_size;
	uint64_t start = buffer->memory.offset + static_cast < uint64_t > ( offset );
	uint64_t end = start + static_cast < uint64_t > ( size );
	vulkan_mapped_memory_range range;

	if ( atom == 0 )
		atom = 1;

	start = start / atom * atom;
	end = stock::min ( ( end + atom - 1 ) / atom * atom, buffer->memory.block->size );
	range.memory = buffer->memory.block->memory;
	range.offset = start;
	range.size = end - start;
	calls.invalidate_ranges ( calls.device, 1, &range );

}

void* gpu::vulkan_texture_make ( void* native, const texture_desc& desc, const char* name ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_image_create_info info;
	vulkan_image image = nullptr;

	info.image_type = desc.kind == texture_kind::VOLUME ? VULKAN_IMAGE_TYPE_3D : VULKAN_IMAGE_TYPE_2D;
	info.format = vulkan_format ( desc.pixels );
	info.extent.width = static_cast < uint32_t > ( desc.width );
	info.extent.height = static_cast < uint32_t > ( desc.height );
	info.extent.depth = static_cast < uint32_t > ( desc.depth );
	info.mips = static_cast < uint32_t > ( desc.mips );
	info.layers = static_cast < uint32_t > ( desc.layers );
	info.samples = static_cast < uint32_t > ( desc.samples );
	info.usage = VULKAN_IMAGE_USAGE_TRANSFER_SOURCE | VULKAN_IMAGE_USAGE_TRANSFER_TARGET;
	info.flags = format_srgb_pair ( desc.pixels ) != desc.pixels ? VULKAN_IMAGE_CREATE_MUTABLE_FORMAT : 0u;

	if ( desc.kind == texture_kind::CUBE || desc.kind == texture_kind::CUBE_ARRAY )
		info.flags |= VULKAN_IMAGE_CREATE_CUBE_COMPATIBLE;

	if ( desc.uses & GPU_TEXTURE_SAMPLED )
		info.usage |= VULKAN_IMAGE_USAGE_SAMPLED;

	if ( desc.uses & GPU_TEXTURE_STORAGE )
		info.usage |= VULKAN_IMAGE_USAGE_STORAGE;

	if ( desc.uses & GPU_TEXTURE_COLOR_TARGET )
		info.usage |= VULKAN_IMAGE_USAGE_COLOR_TARGET;

	if ( desc.uses & GPU_TEXTURE_DEPTH_TARGET )
		info.usage |= VULKAN_IMAGE_USAGE_DEPTH_TARGET;

	if ( calls.create_image ( calls.device, &info, nullptr, &image ) != VULKAN_SUCCESS )
		return nullptr;

	vulkan_memory_requirements needs;
	vulkan_allocation memory;

	calls.image_requirements ( calls.device, image, &needs );

	if ( !vulkan_memory_take ( state, needs, memory_kind::GPU, true, memory ) || calls.bind_image ( calls.device, image, memory.block->memory, memory.offset ) != VULKAN_SUCCESS ) {

		vulkan_memory_give ( state, memory );
		calls.destroy_image ( calls.device, image, nullptr );

		return nullptr;

	}

	vulkan_texture_object* made = stock::construct < vulkan_texture_object > ( stock::allocate ( sizeof ( vulkan_texture_object ), stock::memory_tag::GPU ) );

	made->image = image;
	made->memory = memory;
	made->format = info.format;
	made->aspects = vulkan_aspects ( desc.pixels );
	made->mips = desc.mips;
	made->layers = desc.layers;
	made->sampled = ( desc.uses & GPU_TEXTURE_SAMPLED ) != 0;
	made->stored = ( desc.uses & GPU_TEXTURE_STORAGE ) != 0;

	if ( made->sampled )
		state.unsettled.push ( made );

	vulkan_name ( state, VULKAN_OBJECT_IMAGE, image, name );

	return made;

}

void gpu::vulkan_texture_drop ( void* native, void* object ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_texture_object* dropped = static_cast < vulkan_texture_object* > ( object );

	if ( !dropped )
		return;

	int32_t waiting = state.unsettled.find ( dropped );

	if ( waiting >= 0 )
		state.unsettled.remove_fast ( waiting );

	if ( dropped->owned ) {

		calls.destroy_image ( calls.device, dropped->image, nullptr );
		vulkan_memory_give ( state, dropped->memory );

	}

	stock::destruct ( dropped );
	stock::release ( dropped );

}

void* gpu::vulkan_view_make ( void* native, void* texture_object, const texture_desc& texture, const view_desc& desc ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_texture_object* of = static_cast < vulkan_texture_object* > ( texture_object );
	vulkan_image_view_create_info info;
	vulkan_image_view handle = nullptr;

	info.image = of->image;
	info.format = vulkan_format ( desc.pixels );
	info.range.aspects = format_is_depth ( texture.pixels ) ? vulkan_part_aspect ( desc.part == texture_part::COLOR ? texture_part::DEPTH : desc.part ) : VULKAN_ASPECT_COLOR;
	info.range.first_mip = static_cast < uint32_t > ( desc.first_mip );
	info.range.mips = static_cast < uint32_t > ( desc.mips );
	info.range.first_layer = static_cast < uint32_t > ( desc.first_layer );
	info.range.layers = static_cast < uint32_t > ( desc.layers );

	switch ( desc.kind ) {

		case texture_kind::FLAT: info.view_type = VULKAN_IMAGE_VIEW_2D; break;
		case texture_kind::FLAT_ARRAY: info.view_type = VULKAN_IMAGE_VIEW_2D_ARRAY; break;
		case texture_kind::VOLUME: info.view_type = VULKAN_IMAGE_VIEW_3D; break;
		case texture_kind::CUBE: info.view_type = VULKAN_IMAGE_VIEW_CUBE; break;
		case texture_kind::CUBE_ARRAY: info.view_type = VULKAN_IMAGE_VIEW_CUBE_ARRAY; break;

	}

	if ( calls.create_image_view ( calls.device, &info, nullptr, &handle ) != VULKAN_SUCCESS )
		return nullptr;

	vulkan_view_object* made = stock::construct < vulkan_view_object > ( stock::allocate ( sizeof ( vulkan_view_object ), stock::memory_tag::GPU ) );

	made->handle = handle;

	return made;

}

void gpu::vulkan_view_drop ( void* native, void* object ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_view_object* dropped = static_cast < vulkan_view_object* > ( object );

	if ( !dropped )
		return;

	calls.destroy_image_view ( calls.device, dropped->handle, nullptr );
	stock::destruct ( dropped );
	stock::release ( dropped );

}

void* gpu::vulkan_sampler_make ( void* native, const sampler_desc& desc, const char* name ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_sampler_create_info info;
	vulkan_sampler handle = nullptr;
	const uint32_t addresses [ 6 ] = { VULKAN_ADDRESS_REPEAT, VULKAN_ADDRESS_MIRROR, VULKAN_ADDRESS_CLAMP, VULKAN_ADDRESS_BORDER, VULKAN_ADDRESS_BORDER, VULKAN_ADDRESS_BORDER };
	const uint32_t borders [ 6 ] = { VULKAN_BORDER_FLOAT_CLEAR, VULKAN_BORDER_FLOAT_CLEAR, VULKAN_BORDER_FLOAT_CLEAR, VULKAN_BORDER_FLOAT_CLEAR, VULKAN_BORDER_FLOAT_BLACK, VULKAN_BORDER_FLOAT_WHITE };

	info.filter_larger = desc.larger == filter::LINEAR ? VULKAN_FILTER_LINEAR : VULKAN_FILTER_NEAREST;
	info.filter_smaller = desc.smaller == filter::LINEAR ? VULKAN_FILTER_LINEAR : VULKAN_FILTER_NEAREST;
	info.mip_mode = desc.between_mips == filter::LINEAR ? VULKAN_MIP_LINEAR : VULKAN_MIP_NEAREST;
	info.address_u = addresses [ static_cast < int32_t > ( desc.u ) ];
	info.address_v = addresses [ static_cast < int32_t > ( desc.v ) ];
	info.address_w = addresses [ static_cast < int32_t > ( desc.w ) ];
	info.border = borders [ static_cast < int32_t > ( desc.u ) ];
	info.lod_bias = desc.lod_bias;
	info.anisotropy_on = desc.anisotropy > 1.0f ? 1u : 0u;
	info.anisotropy_most = stock::min ( desc.anisotropy, state.opened->properties.limits.sampler_anisotropy );
	info.compare_on = desc.comparing ? 1u : 0u;
	info.compare = static_cast < uint32_t > ( desc.compare_with );
	info.lod_least = desc.lod_least;
	info.lod_most = desc.lod_most;

	if ( calls.create_sampler ( calls.device, &info, nullptr, &handle ) != VULKAN_SUCCESS )
		return nullptr;

	vulkan_sampler_object* made = stock::construct < vulkan_sampler_object > ( stock::allocate ( sizeof ( vulkan_sampler_object ), stock::memory_tag::GPU ) );

	made->handle = handle;
	vulkan_name ( state, VULKAN_OBJECT_SAMPLER, handle, name );

	return made;

}

void gpu::vulkan_sampler_drop ( void* native, void* object ) {

	vulkan_device_state& state = *static_cast < vulkan_device_state* > ( native );
	vulkan_calls& calls = state.opened->calls;
	vulkan_sampler_object* dropped = static_cast < vulkan_sampler_object* > ( object );

	if ( !dropped )
		return;

	calls.destroy_sampler ( calls.device, dropped->handle, nullptr );
	stock::destruct ( dropped );
	stock::release ( dropped );

}