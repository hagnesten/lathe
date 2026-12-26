#include "gpu/reference/device/device.h"
#include "gpu/reference/commands/commands.h"
#include "gpu/blocks/blocks.h"
#include "gpu/formats/formats.h"
#include "os/threading/thread_storage/thread_storage.h"
#include "stock/memory/allocator/allocator.h"

void gpu::reference_adapter_fill ( adapter& into ) {

	into.index = 0;
	into.name = stock::text ( "Lathe processor reference" );
	into.kind = adapter_kind::PROCESSOR;
	into.api_major = 1;
	into.api_minor = 3;
	into.usable = true;

}

bool gpu::reference_adapters ( stock::list < adapter >& into ) {

	adapter made;

	reference_adapter_fill ( made );
	into.push ( made );

	return true;

}

void* gpu::reference_open ( const device_options& options, adapter& chosen, limits& limit, features& feature, stock::text& reason ) {

	if ( options.adapter > 0 ) {

		reason = stock::text ( "the reference backend has one adapter, number 0" );

		return nullptr;

	}

	reference_adapter_fill ( chosen );
	limit = limits ( );
	limit.texture_2d_most = 16384;
	limit.texture_3d_most = 2048;
	limit.texture_cube_most = 16384;
	limit.texture_layers_most = 2048;
	limit.uniform_range_most = 65536;
	limit.storage_range_most = 1ll << 30;
	limit.draw_data_most = GPU_DRAW_DATA_MOST;
	limit.bind_sets_most = GPU_BIND_SETS_MOST;
	limit.color_targets_most = GPU_COLOR_TARGETS_MOST;
	limit.vertex_attributes_most = GPU_VERTEX_ATTRIBUTES_MOST;
	limit.vertex_buffers_most = GPU_VERTEX_STREAMS_MOST;
	limit.vertex_stride_most = 2048;

	for ( int32_t a = 0; a < 3; a++ ) {

		limit.compute_groups_most [ a ] = 65535;
		limit.compute_group_size_most [ a ] = a == 2 ? 64 : 1024;

	}

	limit.compute_group_threads_most = 1024;
	limit.compute_shared_bytes_most = 32768;
	limit.viewport_most [ 0 ] = 16384;
	limit.viewport_most [ 1 ] = 16384;
	limit.anisotropy_most = REFERENCE_SLANT_MOST;
	limit.color_sample_counts = 15;
	limit.depth_sample_counts = 15;
	limit.uniform_offset_alignment = 16;
	limit.storage_offset_alignment = 16;
	limit.copy_offset_alignment = 4;
	limit.copy_row_alignment = 1;
	limit.timestamp_nanoseconds = 1.0;
	feature = features ( );
	feature.anisotropy = true;
	feature.cube_arrays = true;
	feature.compression_bc = true;
	feature.independent_blend = true;
	feature.indirect_first_instance = true;
	feature.wireframe = true;
	feature.names = true;
	feature.timestamps = true;
	feature.bindless = true;
	feature.ray_tracing = true;

	return stock::construct < reference_device > ( stock::allocate ( sizeof ( reference_device ), stock::memory_tag::GPU ) );

}

void gpu::reference_close ( void* native ) {

	reference_device* device = static_cast < reference_device* > ( native );

	for ( int32_t slot = 0; slot < GPU_FRAMES_IN_FLIGHT; slot++ )
		reference_slot_reset ( native, slot );

	for ( void* each : device->spare ) {

		reference_list* list = static_cast < reference_list* > ( each );

		stock::destruct ( list );
		stock::release ( list );

	}

	device->rows.stop ( );
	stock::destruct ( device );
	stock::release ( device );

}

jobs::pool* gpu::reference_rows ( reference_device& device ) {

	if ( device.rows.running ( ) )
		return &device.rows;

	if ( device.plain || !device.rows.start ( REFERENCE_ROWS_AT_ONCE ) )
		return nullptr;

	os::thread_block_now ( ).worker = device.rows.workers [ 0 ].before;

	return &device.rows;

}

void gpu::reference_wait_idle ( void* native ) {

	( void ) native;

}

bool gpu::reference_device_lost ( void* native ) {

	( void ) native;

	return false;

}

bool gpu::reference_format_usable ( void* native, format which, uint32_t uses ) {

	( void ) native;

	const format_facts& facts = format_about ( which );

	if ( which == format::UNDEFINED || ( facts.packing == format_packing::BLOCKS && ( blocks_kind ( which ) == image::block_kind::COUNT || ( uses & ~( GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET | GPU_TEXTURE_COPY_SOURCE ) ) != 0 ) ) )
		return false;

	if ( ( uses & GPU_TEXTURE_DEPTH_TARGET ) && !facts.depth )
		return false;

	if ( ( uses & ( GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_STORAGE ) ) && facts.depth )
		return false;

	if ( ( uses & GPU_TEXTURE_COLOR_TARGET ) && ( facts.packing == format_packing::RGB9E5 || which == format::RGB32_FLOAT || which == format::RGB32_UINT || which == format::RGB32_SINT ) )
		return false;

	return true;

}

void gpu::reference_memory_used ( void* native, memory_totals& into ) {

	into = static_cast < reference_device* > ( native )->used;

}

uint64_t gpu::reference_completed ( void* native ) {

	return static_cast < reference_device* > ( native )->submitted;

}

bool gpu::reference_wait_for ( void* native, uint64_t value, int64_t timeout ) {

	( void ) timeout;

	return value <= static_cast < reference_device* > ( native )->submitted;

}

uint64_t gpu::reference_signal ( void* native ) {

	return ++static_cast < reference_device* > ( native )->submitted;

}

void* gpu::reference_surface_make ( void* native, const surface_desc& desc, surface_images& images, stock::text& reason ) {

	( void ) native;
	( void ) desc;
	( void ) images;

	reason = stock::text ( "the reference backend draws into textures only, never into windows" );

	return nullptr;

}

void gpu::reference_surface_drop ( void* native, void* object ) {

	( void ) native;
	( void ) object;

}

int32_t gpu::reference_surface_acquire ( void* native, void* object, surface_images& images, bool& remade ) {

	( void ) native;
	( void ) object;
	( void ) images;

	remade = false;

	return -1;

}

void gpu::reference_surfaces_present ( void* native, void* const* objects, const int32_t* indices, int32_t count ) {

	( void ) native;
	( void ) objects;
	( void ) indices;
	( void ) count;

}

bool gpu::reference_surface_metadata ( void* native, void* object, const hdr_metadata& given ) {

	( void ) native;
	( void ) object;
	( void ) given;

	return false;

}

bool gpu::reference_pipelines_copy ( void* native, stock::list < uint8_t >& out ) {

	( void ) native;
	out.clear ( );

	return false;

}

int32_t gpu::reference_pipelines_found ( void* native ) {

	( void ) native;

	return 0;

}