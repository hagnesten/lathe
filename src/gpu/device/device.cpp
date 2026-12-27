#include "gpu/device/device.h"
#include "gpu/building/building.h"
#include "gpu/vulkan/opening/opening.h"
#include "gpu/vulkan/table/table.h"
#include "gpu/reference/table/table.h"
#include "gpu/reference/device/device.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/check/check.h"

constinit gpu::device_registry gpu::devices_now;

bool gpu::adapters_list ( backend_kind backend, bool overlays_off, stock::list < adapter >& into, stock::text& reason ) {

	into.clear ( );

	if ( backend == backend_kind::VULKAN )
		return vulkan_adapters ( overlays_off, into, reason );

	if ( backend == backend_kind::REFERENCE )
		return reference_adapters ( into );

	reason = stock::text ( "there is no such backend" );

	return false;

}

gpu::device gpu::device_open ( const device_options& options, stock::text& reason ) {

	device made;

	if ( devices_now.open ) {

		reason = stock::text ( "a device is already open; Lathe uses one per process" );

		return made;

	}

	const backend_calls* calls = backend_table ( options.backend );

	if ( !calls ) {

		reason = stock::text ( "there is no such backend" );

		return made;

	}

	device_record* record = stock::construct < device_record > ( stock::allocate ( sizeof ( device_record ), stock::memory_tag::GPU ) );

	record->backend = options.backend;
	record->calls = calls;
	record->native = calls->open ( options, record->chosen, record->limit, record->feature, reason );

	if ( !record->native ) {

		stock::destruct ( record );
		stock::release ( record );

		return made;

	}

	devices_now.generation = devices_now.generation + 1 == 0 ? 1 : devices_now.generation + 1;
	devices_now.open = record;
	made.value = devices_now.generation;
	reason = stock::text ( );

	return made;

}

void gpu::device_close ( device which ) {

	device_record* record = device_find ( which );

	if ( !record )
		return;

	const backend_calls* calls = record->calls;

	building_stop ( *record );
	calls->wait_idle ( record->native );
	graves_settle ( *record, true );
	record->pipelines.each ( [ & ] ( uint32_t, pipeline_record& each ) { calls->pipeline_drop ( record->native, each.native ); } );
	record->sets.each ( [ & ] ( uint32_t, bind_set_record& each ) { calls->set_drop ( record->native, each.native ); } );
	record->layouts.each ( [ & ] ( uint32_t, bind_layout_record& each ) { calls->layout_drop ( record->native, each.native ); } );
	record->shaders.each ( [ & ] ( uint32_t, shader_record& each ) { calls->shader_drop ( record->native, each.native ); } );
	record->surfaces.each ( [ & ] ( uint32_t, surface_record& each ) {

		for ( int32_t i = 0; i < each.facts.count; i++ ) {

			texture_record* image = record->textures.find ( each.images [ i ].value );

			if ( image )
				image->borrowed = true;

		}

	} );
	record->ray_scenes.each ( [ & ] ( uint32_t, ray_scene_record& each ) { calls->rays_drop ( record->native, each.native ); } );
	record->ray_meshes.each ( [ & ] ( uint32_t, ray_mesh_record& each ) { calls->rays_drop ( record->native, each.native ); } );
	record->views.each ( [ & ] ( uint32_t, view_record& each ) { calls->view_drop ( record->native, each.native ); } );
	record->textures.each ( [ & ] ( uint32_t, texture_record& each ) { calls->texture_drop ( record->native, each.native ); } );
	record->buffers.each ( [ & ] ( uint32_t, buffer_record& each ) { calls->buffer_drop ( record->native, each.native ); } );
	record->samplers.each ( [ & ] ( uint32_t, sampler_record& each ) { calls->sampler_drop ( record->native, each.native ); } );
	record->surfaces.each ( [ & ] ( uint32_t, surface_record& each ) { calls->surface_drop ( record->native, each.native ); } );
	calls->close ( record->native );
	devices_now.open = nullptr;
	stock::destruct ( record );
	stock::release ( record );

}

bool gpu::device_valid ( device which ) {

	return device_find ( which ) != nullptr;

}

bool gpu::device_lost ( device which ) {

	device_record* record = device_find ( which );

	return record && record->calls->device_lost ( record->native );

}

gpu::device_record* gpu::device_find ( device which ) {

	return devices_now.open && which.value != 0 && which.value == devices_now.generation ? devices_now.open : nullptr;

}

const gpu::adapter& gpu::device_adapter ( device which ) {

	device_record* record = device_find ( which );

	LATHE_CHECK ( record );

	return record->chosen;

}

const gpu::limits& gpu::device_limits ( device which ) {

	device_record* record = device_find ( which );

	LATHE_CHECK ( record );

	return record->limit;

}

const gpu::features& gpu::device_features ( device which ) {

	device_record* record = device_find ( which );

	LATHE_CHECK ( record );

	return record->feature;

}

const char* gpu::backend_name ( backend_kind backend ) {

	const char* names [ static_cast < int32_t > ( backend_kind::COUNT ) ] = { "vulkan", "reference" };

	return names [ static_cast < int32_t > ( backend ) ];

}

const char* gpu::adapter_kind_name ( adapter_kind kind ) {

	const char* names [ static_cast < int32_t > ( adapter_kind::COUNT ) ] = { "other", "integrated", "discrete", "virtual", "processor" };

	return names [ static_cast < int32_t > ( kind ) ];

}

const gpu::backend_calls* gpu::backend_table ( backend_kind backend ) {

	if ( backend == backend_kind::VULKAN )
		return &vulkan_table;

	return backend == backend_kind::REFERENCE ? &reference_table : nullptr;

}

gpu::device_registry gpu::device_aside ( ) {

	device_registry kept = devices_now;

	devices_now.open = nullptr;

	return kept;

}

void gpu::device_back ( const device_registry& kept ) {

	devices_now = kept;

}

gpu::device_record* gpu::device_only ( ) {

	return devices_now.open;

}

gpu::device gpu::device_now ( ) {

	device made;

	if ( devices_now.open )
		made.value = devices_now.generation;

	return made;

}

int32_t gpu::frame_slot ( uint64_t frame ) {

	return static_cast < int32_t > ( frame % GPU_FRAMES_IN_FLIGHT );

}

uint64_t gpu::frame_completed ( device_record& record ) {

	uint64_t done = record.calls->completed ( record.native );
	uint64_t frame = 0;

	for ( int32_t i = 0; i < GPU_FRAMES_IN_FLIGHT; i++ )
		if ( record.ended_values [ i ] <= done && record.ended_frames [ i ] > frame )
			frame = record.ended_frames [ i ];

	return frame;

}

void gpu::graves_settle ( device_record& record, bool everything ) {

	uint64_t done = everything ? ~0ull : frame_completed ( record );
	int32_t kept = 0;

	if ( everything && record.building )
		building_settle ( *record.building, nullptr );

	bool used = building_waiting ( record.building ) > 0;

	for ( int32_t i = 0; i < record.graves.count ( ); i++ ) {

		grave& each = record.graves [ i ];

		if ( each.frame > done || ( used && ( each.kind == grave_kind::SHADER || each.kind == grave_kind::LAYOUT ) ) ) {

			record.graves [ kept++ ] = each;

			continue;

		}

		switch ( each.kind ) {

			case grave_kind::BUFFER: record.calls->buffer_drop ( record.native, each.object ); break;
			case grave_kind::TEXTURE: record.calls->texture_drop ( record.native, each.object ); break;
			case grave_kind::VIEW: record.calls->view_drop ( record.native, each.object ); break;
			case grave_kind::SAMPLER: record.calls->sampler_drop ( record.native, each.object ); break;
			case grave_kind::SHADER: record.calls->shader_drop ( record.native, each.object ); break;
			case grave_kind::LAYOUT: record.calls->layout_drop ( record.native, each.object ); break;
			case grave_kind::SET: record.calls->set_drop ( record.native, each.object ); break;
			case grave_kind::PIPELINE: record.calls->pipeline_drop ( record.native, each.object ); break;
			case grave_kind::SURFACE: record.calls->surface_drop ( record.native, each.object ); break;
			case grave_kind::RAYS: record.calls->rays_drop ( record.native, each.object ); break;

		}

	}

	record.graves.cut ( kept );

}