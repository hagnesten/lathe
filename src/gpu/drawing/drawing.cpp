#include "gpu/drawing/drawing.h"
#include "gpu/building/building.h"
#include "gpu/device/device.h"
#include "gpu/frames/frames.h"

bool gpu::pass_begin ( commands list, const pass_desc& desc ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );

	if ( !found || found->in_pass || desc.color_count < 0 || desc.color_count > GPU_COLOR_TARGETS_MOST || desc.left < 0 || desc.top < 0 || desc.width < 1 || desc.height < 1 )
		return false;

	pass_native native;

	native.left = desc.left;
	native.top = desc.top;
	native.width = desc.width;
	native.height = desc.height;
	native.color_count = desc.color_count;

	auto fill = [ & ] ( const pass_target& from, target_native& into, bool depth ) {

		view_record* target = record->views.find ( from.target.value );
		texture_record* texture = target ? record->textures.find ( target->desc.of.value ) : nullptr;

		if ( !texture || format_is_depth ( texture->desc.pixels ) != depth )
			return false;

		if ( ( texture->desc.uses & ( depth ? GPU_TEXTURE_DEPTH_TARGET : GPU_TEXTURE_COLOR_TARGET ) ) == 0 )
			return false;

		if ( texture_mip_size ( texture->desc.width, target->desc.first_mip ) < desc.left + desc.width || texture_mip_size ( texture->desc.height, target->desc.first_mip ) < desc.top + desc.height )
			return false;

		into.view_object = target->native;
		into.texture_object = texture->native;
		into.texture = &texture->desc;
		into.view = &target->desc;
		into.load = from.load;
		into.store = from.store;
		into.clear = from.clear;

		view_record* resolve = record->views.find ( from.resolve.value );
		texture_record* resolved = resolve ? record->textures.find ( resolve->desc.of.value ) : nullptr;

		if ( resolved ) {

			into.resolve_view = resolve->native;
			into.resolve_texture = resolved->native;

		}

		return true;

	};

	for ( int32_t i = 0; i < desc.color_count; i++ )
		if ( !fill ( desc.colors [ i ], native.colors [ i ], false ) )
			return false;

	if ( desc.depth.target.value != 0 ) {

		if ( !fill ( desc.depth, native.depth, true ) )
			return false;

		native.has_depth = true;

	}

	if ( desc.color_count == 0 && !native.has_depth )
		return false;

	if ( record->timing.wanted && found->timing_depth == 0 ) {

		timing_begin ( list, desc.name && desc.name [ 0 ] ? desc.name : "pass" );
		found->pass_timed = true;

	}

	record->calls->pass_begin ( record->native, found->native, native );
	found->in_pass = true;
	found->kept = commands_kept ( );

	return true;

}

void gpu::pass_end ( commands list ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );

	if ( !found || !found->in_pass )
		return;

	record->calls->pass_end ( record->native, found->native );
	found->in_pass = false;

	if ( found->pass_timed ) {

		found->pass_timed = false;
		timing_end ( list );

	}

}

bool gpu::pipeline_set ( commands list, pipeline which ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	pipeline_record* chosen = record ? record->pipelines.find ( which.value ) : nullptr;

	if ( !found || !chosen || chosen->compute == found->in_pass )
		return false;

	if ( found->in_pass && found->kept.piped && found->bound.value == which.value )
		return true;

	building_take ( *record, *chosen );

	if ( !chosen->native )
		return false;

	record->calls->pipeline_set ( record->native, found->native, chosen->native );
	found->bound = which;
	found->kept.piped = true;

	for ( bind_set& one : found->kept.sets )
		one = bind_set ( );

	return true;

}

bool gpu::bind_set_use ( commands list, int32_t index, bind_set which ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	pipeline_record* bound = found ? record->pipelines.find ( found->bound.value ) : nullptr;
	bind_set_record* set = record ? record->sets.find ( which.value ) : nullptr;

	if ( !bound || !set || index < 0 || index >= bound->desc.layout_count || bound->desc.layouts [ index ].value != set->layout.value )
		return false;

	for ( buffer one : set->mapped )
		if ( buffer_record* data = record->buffers.find ( one.value ) )
			data->read_frame = record->frame;

	if ( found->in_pass && found->kept.sets [ index ].value == which.value )
		return true;

	found->kept.sets [ index ] = which;
	record->calls->set_use ( record->native, found->native, bound->native, index, set->native );

	return true;

}

bool gpu::draw_data ( commands list, const void* data, int32_t size ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	pipeline_record* bound = found ? record->pipelines.find ( found->bound.value ) : nullptr;

	if ( !bound || !data || size <= 0 || size > bound->desc.draw_data_size || size % 4 != 0 )
		return false;

	record->calls->draw_data ( record->native, found->native, bound->native, data, size );

	return true;

}

bool gpu::vertices_set ( commands list, int32_t stream, buffer from, int64_t offset ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	buffer_record* data = record ? record->buffers.find ( from.value ) : nullptr;

	if ( !found || !data || stream < 0 || stream >= GPU_VERTEX_STREAMS_MOST || offset < 0 || offset >= data->desc.size || ( data->desc.uses & GPU_BUFFER_VERTEX ) == 0 )
		return false;

	data->read_frame = record->frame;

	if ( found->in_pass && found->kept.streams [ stream ].value == from.value && found->kept.stream_offsets [ stream ] == offset )
		return true;

	found->kept.streams [ stream ] = from;
	found->kept.stream_offsets [ stream ] = offset;
	record->calls->vertices_set ( record->native, found->native, stream, data->native, offset );

	return true;

}

bool gpu::indices_set ( commands list, buffer from, int64_t offset, bool wide ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	buffer_record* data = record ? record->buffers.find ( from.value ) : nullptr;

	if ( !found || !data || offset < 0 || offset >= data->desc.size || offset % ( wide ? 4 : 2 ) != 0 || ( data->desc.uses & GPU_BUFFER_INDEX ) == 0 )
		return false;

	data->read_frame = record->frame;

	if ( found->in_pass && found->kept.indices.value == from.value && found->kept.indices_offset == offset && found->kept.wide == wide )
		return true;

	found->kept.indices = from;
	found->kept.indices_offset = offset;
	found->kept.wide = wide;
	record->calls->indices_set ( record->native, found->native, data->native, offset, wide );

	return true;

}

void gpu::viewport_set ( commands list, float x, float y, float width, float height, float near, float far ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );

	if ( found && width > 0.0f && height > 0.0f )
		record->calls->viewport_set ( record->native, found->native, x, y, width, height, near, far );

}

void gpu::scissor_set ( commands list, int32_t x, int32_t y, int32_t width, int32_t height ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );

	if ( found && x >= 0 && y >= 0 && width >= 0 && height >= 0 )
		record->calls->scissor_set ( record->native, found->native, x, y, width, height );

}

bool gpu::draw ( commands list, int32_t vertices, int32_t instances, int32_t first_vertex, int32_t first_instance ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );

	if ( !found || !found->in_pass || found->bound.value == 0 || vertices < 0 || instances < 0 || first_vertex < 0 || first_instance < 0 )
		return false;

	record->calls->draw ( record->native, found->native, vertices, instances, first_vertex, first_instance );
	timing_draw ( *record, *found, vertices, instances );

	return true;

}

bool gpu::draw_indexed ( commands list, int32_t indices, int32_t instances, int32_t first_index, int32_t vertex_offset, int32_t first_instance ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );

	if ( !found || !found->in_pass || found->bound.value == 0 || indices < 0 || instances < 0 || first_index < 0 || first_instance < 0 )
		return false;

	record->calls->draw_indexed ( record->native, found->native, indices, instances, first_index, vertex_offset, first_instance );
	timing_draw ( *record, *found, indices, instances );

	return true;

}

bool gpu::draw_indirect ( commands list, buffer from, int64_t offset, int32_t count, int32_t stride, bool indexed ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	buffer_record* data = record ? record->buffers.find ( from.value ) : nullptr;
	int32_t each = indexed ? 20 : 16;

	if ( !found || !found->in_pass || !data || found->bound.value == 0 || count < 0 || offset < 0 || offset % 4 != 0 || ( data->desc.uses & GPU_BUFFER_INDIRECT ) == 0 )
		return false;

	if ( stride == 0 )
		stride = each;

	if ( stride < each || stride % 4 != 0 || ( count > 0 && offset + static_cast < int64_t > ( count - 1 ) * stride + each > data->desc.size ) )
		return false;

	data->read_frame = record->frame;
	record->calls->draw_indirect ( record->native, found->native, data->native, offset, count, stride, indexed );

	record->timing.draws += count;

	return true;

}

bool gpu::dispatch ( commands list, int32_t x, int32_t y, int32_t z ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	pipeline_record* bound = found ? record->pipelines.find ( found->bound.value ) : nullptr;

	if ( !bound || !bound->compute || found->in_pass || x < 0 || y < 0 || z < 0 )
		return false;

	record->calls->dispatch ( record->native, found->native, x, y, z );

	return true;

}

bool gpu::dispatch_indirect ( commands list, buffer from, int64_t offset ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	pipeline_record* bound = found ? record->pipelines.find ( found->bound.value ) : nullptr;
	buffer_record* data = record ? record->buffers.find ( from.value ) : nullptr;

	if ( !bound || !bound->compute || found->in_pass || !data || offset < 0 || offset % 4 != 0 || offset + 12 > data->desc.size || ( data->desc.uses & GPU_BUFFER_INDIRECT ) == 0 )
		return false;

	data->read_frame = record->frame;
	record->calls->dispatch_indirect ( record->native, found->native, data->native, offset );

	return true;

}

void gpu::label_begin ( commands list, const char* name ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );

	if ( found && name )
		record->calls->label_begin ( record->native, found->native, name );

}

void gpu::label_end ( commands list ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );

	if ( found )
		record->calls->label_end ( record->native, found->native );

}