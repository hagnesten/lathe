#include "gpu/rays/rays.h"
#include "gpu/device/device.h"
#include "gpu/frames/frames.h"
#include "stock/memory/bytes/bytes.h"

bool gpu::ray_mesh_native_of ( device_record& record, const ray_mesh_desc& desc, ray_mesh_native& out ) {

	buffer_record* points = record.buffers.find ( desc.points.value );
	buffer_record* indices = record.buffers.find ( desc.indices.value );
	int64_t index_bytes = desc.wide ? 4 : 2;

	if ( !points || !indices || ( points->desc.uses & indices->desc.uses & GPU_BUFFER_RAYS ) == 0 )
		return false;

	if ( desc.point_bytes < 12 || desc.point_bytes % 4 != 0 || desc.point_count < 3 || desc.index_count < 3 || desc.index_count % 3 != 0 )
		return false;

	if ( desc.points_offset < 0 || desc.points_offset % 4 != 0 || desc.points_offset + static_cast < int64_t > ( desc.point_count - 1 ) * desc.point_bytes + 12 > points->desc.size )
		return false;

	if ( desc.indices_offset < 0 || desc.indices_offset % index_bytes != 0 || desc.indices_offset + desc.index_count * index_bytes > indices->desc.size )
		return false;

	out.points = points->native;
	out.points_offset = desc.points_offset;
	out.point_bytes = desc.point_bytes;
	out.point_count = desc.point_count;
	out.indices = indices->native;
	out.indices_offset = desc.indices_offset;
	out.index_count = desc.index_count;
	out.wide = desc.wide;

	return true;

}

gpu::buffer gpu::ray_scratch_make ( device on, int64_t bytes ) {

	buffer_desc desc;

	desc.size = bytes;
	desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_RAYS;
	desc.name = "room for building rays";

	return buffer_make ( on, desc );

}

gpu::ray_mesh gpu::ray_mesh_make ( device on, const ray_mesh_desc& desc ) {

	device_record* record = device_find ( on );
	ray_mesh_native from;
	ray_mesh_record kept;
	ray_mesh made;

	if ( !record || !record->feature.ray_tracing || !ray_mesh_native_of ( *record, desc, from ) )
		return made;

	kept.native = record->calls->ray_mesh_make ( record->native, from, desc.name, kept.scratch_bytes );

	if ( !kept.native )
		return made;

	kept.desc = desc;
	kept.desc.name = nullptr;
	made.value = record->ray_meshes.add ( kept );

	return made;

}

void gpu::ray_mesh_destroy ( device on, ray_mesh which ) {

	device_record* record = device_find ( on );
	ray_mesh_record* found = record ? record->ray_meshes.find ( which.value ) : nullptr;

	if ( !found )
		return;

	record->graves.push ( grave { grave_kind::RAYS, found->native, record->frame } );
	record->ray_meshes.remove ( which.value );

}

bool gpu::ray_mesh_built ( device on, ray_mesh which ) {

	device_record* record = device_find ( on );
	ray_mesh_record* found = record ? record->ray_meshes.find ( which.value ) : nullptr;

	return found && found->built;

}

bool gpu::ray_mesh_build ( commands list, ray_mesh which ) {

	device_record* record = device_only ( );
	commands_record* into = commands_find ( list );
	ray_mesh_record* found = record ? record->ray_meshes.find ( which.value ) : nullptr;
	ray_mesh_native from;

	if ( !into || into->in_pass || !found || !ray_mesh_native_of ( *record, found->desc, from ) )
		return false;

	device on { devices_now.generation };
	buffer scratch = ray_scratch_make ( on, found->scratch_bytes );
	buffer_record* room = record->buffers.find ( scratch.value );

	if ( !room )
		return false;

	record->calls->ray_mesh_build ( record->native, into->native, found->native, from, room->native );
	buffer_destroy ( on, scratch );
	found->built = true;

	return true;

}

gpu::ray_scene gpu::ray_scene_make ( device on, int32_t most, const char* name ) {

	device_record* record = device_find ( on );
	ray_scene_record kept;
	ray_scene made;
	int64_t scratch_bytes = 0;

	if ( !record || !record->feature.ray_tracing || most < 1 || most > GPU_RAY_ITEMS_MOST )
		return made;

	kept.native = record->calls->ray_scene_make ( record->native, most, name, scratch_bytes );

	if ( !kept.native )
		return made;

	kept.most = most;
	kept.scratch = ray_scratch_make ( on, scratch_bytes );
	made.value = record->ray_scenes.add ( kept );

	return made;

}

void gpu::ray_scene_destroy ( device on, ray_scene which ) {

	device_record* record = device_find ( on );
	ray_scene_record* found = record ? record->ray_scenes.find ( which.value ) : nullptr;

	if ( !found )
		return;

	buffer_destroy ( on, found->scratch );
	record->graves.push ( grave { grave_kind::RAYS, found->native, record->frame } );
	record->ray_scenes.remove ( which.value );

}

bool gpu::ray_scene_build ( commands list, ray_scene which, const ray_item* items, int32_t count ) {

	device_record* record = device_only ( );
	commands_record* into = commands_find ( list );
	ray_scene_record* found = record ? record->ray_scenes.find ( which.value ) : nullptr;

	if ( !into || into->in_pass || !found || count < 0 || count > found->most || ( count > 0 && !items ) )
		return false;

	device on { devices_now.generation };
	upload_slice slice = upload ( on, ( count + 1 ) * GPU_RAY_ITEM_BYTES, 16 );
	buffer_record* from = record->buffers.find ( slice.from.value );
	buffer_record* room = record->buffers.find ( found->scratch.value );

	if ( !slice.write || !room )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		const ray_mesh_record* mesh = record->ray_meshes.find ( items [ i ].mesh.value );
		ray_item_native made;

		if ( !mesh || !mesh->built )
			return false;

		stock::bytes_copy ( made.place, items [ i ].place, sizeof ( made.place ) );
		made.mesh = mesh->native;
		record->calls->ray_item_write ( made, slice.write + i * GPU_RAY_ITEM_BYTES );

	}

	from->read_frame = record->frame;
	record->calls->ray_scene_build ( record->native, into->native, found->native, from->native, slice.offset, count, room->native );

	return true;

}