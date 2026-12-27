#include "gpu/pipelines/pipelines.h"
#include "gpu/building/building.h"
#include "gpu/device/device.h"
#include "stock/memory/allocator/allocator.h"

gpu::shader gpu::shader_make ( device on, const shader_desc& desc ) {

	device_record* record = device_find ( on );
	shader made;

	if ( !record || !desc.words || desc.word_count < 5 || desc.words [ 0 ] != 0x07230203u )
		return made;

	shader_record kept;

	kept.desc = desc;
	kept.name = stock::text ( desc.name ? desc.name : "" );
	kept.entry = stock::text ( desc.entry ? desc.entry : "main" );
	kept.desc.name = nullptr;
	kept.desc.words = nullptr;
	kept.desc.entry = nullptr;
	kept.native = record->calls->shader_make ( record->native, desc, kept.name.get ( ) );

	if ( !kept.native )
		return made;

	made.value = record->shaders.add ( kept );

	return made;

}

void gpu::shader_destroy ( device on, shader which ) {

	device_record* record = device_find ( on );
	shader_record* found = record ? record->shaders.find ( which.value ) : nullptr;

	if ( !found )
		return;

	record->graves.push ( grave { grave_kind::SHADER, found->native, record->frame } );
	record->shaders.remove ( which.value );

}

gpu::bind_layout gpu::bind_layout_make ( device on, const bind_layout_desc& desc ) {

	device_record* record = device_find ( on );
	bind_layout made;

	if ( !record || desc.count < 0 || desc.count > GPU_BIND_ENTRIES_MOST )
		return made;

	for ( int32_t i = 0; i < desc.count; i++ ) {

		if ( desc.entries [ i ].count < 1 || desc.entries [ i ].count > GPU_TABLE_MOST || desc.entries [ i ].stages == 0 )
			return made;

		if ( bind_entry_table ( desc.entries [ i ] ) && ( desc.entries [ i ].kind != bind_kind::SAMPLED_TEXTURE || !record->feature.bindless ) )
			return made;

		for ( int32_t j = 0; j < i; j++ )
			if ( desc.entries [ j ].slot == desc.entries [ i ].slot )
				return made;

	}

	bind_layout_record kept;

	kept.desc = desc;
	kept.native = record->calls->layout_make ( record->native, desc );

	if ( !kept.native )
		return made;

	made.value = record->layouts.add ( kept );

	return made;

}

void gpu::bind_layout_destroy ( device on, bind_layout which ) {

	device_record* record = device_find ( on );
	bind_layout_record* found = record ? record->layouts.find ( which.value ) : nullptr;

	if ( !found )
		return;

	record->graves.push ( grave { grave_kind::LAYOUT, found->native, record->frame } );
	record->layouts.remove ( which.value );

}

bool gpu::bind_entry_table ( const bind_entry& entry ) {

	return entry.count > 1;

}

gpu::bind_set gpu::bind_set_make ( device on, bind_layout layout, const bind_item* items, int32_t count ) {

	device_record* record = device_find ( on );
	bind_layout_record* shape = record ? record->layouts.find ( layout.value ) : nullptr;
	bind_set made;

	if ( !shape || count < 0 || ( count > 0 && !items ) )
		return made;

	int32_t needed_count = 0;

	for ( int32_t e = 0; e < shape->desc.count; e++ )
		needed_count += bind_entry_table ( shape->desc.entries [ e ] ) ? 0 : 1;

	if ( count != needed_count )
		return made;

	stock::list < bind_native > natives;

	for ( int32_t i = 0; i < count; i++ ) {

		const bind_item& item = items [ i ];
		const bind_entry* entry = nullptr;

		for ( int32_t e = 0; e < shape->desc.count; e++ )
			if ( shape->desc.entries [ e ].slot == item.slot )
				entry = &shape->desc.entries [ e ];

		if ( !entry || bind_entry_table ( *entry ) )
			return made;

		bind_native native;

		native.slot = item.slot;
		native.kind = entry->kind;

		if ( entry->kind == bind_kind::UNIFORM_BUFFER || entry->kind == bind_kind::STORAGE_BUFFER ) {

			buffer_record* data = record->buffers.find ( item.data.value );
			uint32_t needed = entry->kind == bind_kind::UNIFORM_BUFFER ? GPU_BUFFER_UNIFORM : GPU_BUFFER_STORAGE;

			if ( !data || ( data->desc.uses & needed ) == 0 || item.offset < 0 || item.offset >= data->desc.size )
				return made;

			native.buffer_object = data->native;
			native.offset = item.offset;
			native.size = item.size > 0 ? item.size : data->desc.size - item.offset;

			if ( native.offset + native.size > data->desc.size )
				return made;

		} else if ( entry->kind == bind_kind::SAMPLER ) {

			sampler_record* filter = record->samplers.find ( item.filter.value );

			if ( !filter )
				return made;

			native.sampler_object = filter->native;

		} else if ( entry->kind == bind_kind::RAY_SCENE ) {

			ray_scene_record* scene = record->ray_scenes.find ( item.rays.value );

			if ( !scene )
				return made;

			native.rays_object = scene->native;

		} else {

			view_record* picture = record->views.find ( item.picture.value );
			texture_record* source = picture ? record->textures.find ( picture->desc.of.value ) : nullptr;
			uint32_t needed = entry->kind == bind_kind::SAMPLED_TEXTURE ? GPU_TEXTURE_SAMPLED : GPU_TEXTURE_STORAGE;

			if ( !picture || !source || ( source->desc.uses & needed ) == 0 )
				return made;

			native.view_object = picture->native;
			native.texture_object = source->native;

		}

		natives.push ( native );

	}

	bind_set_record kept;

	kept.layout = layout;
	kept.native = record->calls->set_make ( record->native, shape->native, natives.data ( ), natives.count ( ) );

	if ( !kept.native )
		return made;

	for ( int32_t i = 0; i < count; i++ ) {

		const buffer_record* data = record->buffers.find ( items [ i ].data.value );

		kept.items.push ( items [ i ] );

		if ( data && data->desc.memory == memory_kind::UPLOAD )
			kept.mapped.push ( items [ i ].data );

	}

	made.value = record->sets.add ( kept );

	return made;

}

bool gpu::bind_table_put ( device on, bind_set which, int32_t slot, int32_t at, view picture ) {

	device_record* record = device_find ( on );
	bind_set_record* set = record ? record->sets.find ( which.value ) : nullptr;
	bind_layout_record* shape = set ? record->layouts.find ( set->layout.value ) : nullptr;
	view_record* seen = record ? record->views.find ( picture.value ) : nullptr;
	texture_record* source = seen ? record->textures.find ( seen->desc.of.value ) : nullptr;

	if ( !shape || ( picture.value != 0 && ( !source || ( source->desc.uses & GPU_TEXTURE_SAMPLED ) == 0 ) ) )
		return false;

	for ( int32_t e = 0; e < shape->desc.count; e++ ) {

		const bind_entry& entry = shape->desc.entries [ e ];

		if ( entry.slot != slot || !bind_entry_table ( entry ) || at < 0 || at >= entry.count )
			continue;

		record->calls->table_put ( record->native, set->native, slot, at, seen ? seen->native : nullptr );

		return true;

	}

	return false;

}

void gpu::bind_set_destroy ( device on, bind_set which ) {

	device_record* record = device_find ( on );
	bind_set_record* found = record ? record->sets.find ( which.value ) : nullptr;

	if ( !found )
		return;

	record->graves.push ( grave { grave_kind::SET, found->native, record->frame } );
	record->sets.remove ( which.value );

}

gpu::pipeline gpu::pipeline_make ( device on, const pipeline_desc& desc ) {

	pipeline_work work;

	if ( !pipeline_prepare ( on, desc, work ) )
		return pipeline ( );

	device_record* record = device_find ( on );

	if ( !record->building ) {

		pipeline_build ( work );

		return pipeline_finish ( on, work );

	}

	pipeline_record kept = work.kept;
	pipeline made;

	kept.later = stock::create < pipeline_work > ( stock::memory_tag::GPU );
	*kept.later = stock::move ( work );
	building_add ( *record->building, kept.later );
	made.value = record->pipelines.add ( kept );
	record->pipelines_made++;

	return made;

}

bool gpu::pipelines_apart ( device on, bool apart, wait_step resting ) {

	device_record* record = device_find ( on );

	if ( !record )
		return false;

	if ( apart )
		return building_start ( *record, resting );

	building_stop ( *record );

	return true;

}

int32_t gpu::pipelines_waiting ( device on ) {

	device_record* record = device_find ( on );

	return record ? building_waiting ( record->building ) : 0;

}

bool gpu::pipeline_prepare ( device on, const pipeline_desc& desc, pipeline_work& out ) {

	device_record* record = device_find ( on );

	if ( !record || desc.layout_count < 0 || desc.layout_count > 4 || desc.draw_data_size < 0 || desc.draw_data_size > GPU_DRAW_DATA_MOST || desc.draw_data_size % 4 != 0 )
		return false;

	bool compute = desc.compute.value != 0;
	shader_record* stages [ 3 ] = { record->shaders.find ( desc.vertex.value ), record->shaders.find ( desc.pixel.value ), record->shaders.find ( desc.compute.value ) };

	if ( compute ? !stages [ 2 ] || stages [ 2 ]->desc.stage != shader_stage::COMPUTE : !stages [ 0 ] || stages [ 0 ]->desc.stage != shader_stage::VERTEX || ( stages [ 1 ] && stages [ 1 ]->desc.stage != shader_stage::PIXEL ) )
		return false;

	for ( int32_t i = 0; i < 3; i++ )
		out.shaders [ i ] = stages [ i ] ? stages [ i ]->native : nullptr;

	for ( int32_t i = 0; i < desc.layout_count; i++ ) {

		bind_layout_record* layout = record->layouts.find ( desc.layouts [ i ].value );

		if ( !layout )
			return false;

		out.layouts [ i ] = layout->native;

	}

	if ( !compute ) {

		if ( desc.color_count < 0 || desc.color_count > GPU_COLOR_TARGETS_MOST || desc.stream_count < 0 || desc.stream_count > GPU_VERTEX_STREAMS_MOST || desc.attribute_count < 0 || desc.attribute_count > GPU_VERTEX_ATTRIBUTES_MOST )
			return false;

		for ( int32_t i = 0; i < desc.attribute_count; i++ )
			if ( desc.attributes [ i ].stream < 0 || desc.attributes [ i ].stream >= desc.stream_count )
				return false;

		if ( desc.depth != format::UNDEFINED && !format_is_depth ( desc.depth ) )
			return false;

	}

	out.kept.desc = desc;
	out.kept.name = stock::text ( desc.name ? desc.name : "" );
	out.kept.desc.name = nullptr;
	out.kept.compute = compute;
	out.calls = record->calls;
	out.native = record->native;

	return true;

}

void gpu::pipeline_build ( pipeline_work& work ) {

	work.kept.native = work.calls->pipeline_make ( work.native, work.kept.desc, work.shaders, work.layouts, work.kept.name.get ( ) );

}

gpu::pipeline gpu::pipeline_finish ( device on, pipeline_work& work ) {

	device_record* record = device_find ( on );
	pipeline made;

	if ( !record || !work.kept.native )
		return made;

	made.value = record->pipelines.add ( work.kept );
	record->pipelines_made++;

	return made;

}

bool gpu::pipelines_copy ( device on, stock::list < uint8_t >& out ) {

	device_record* record = device_find ( on );

	return record && record->calls->pipelines_copy ( record->native, out );

}

int32_t gpu::pipelines_made ( device on ) {

	device_record* record = device_find ( on );

	return record ? record->pipelines_made : 0;

}

int32_t gpu::pipelines_found ( device on ) {

	device_record* record = device_find ( on );

	return record ? record->calls->pipelines_found ( record->native ) : 0;

}

void gpu::pipeline_destroy ( device on, pipeline which ) {

	device_record* record = device_find ( on );
	pipeline_record* found = record ? record->pipelines.find ( which.value ) : nullptr;

	if ( !found )
		return;

	building_take ( *record, *found );
	record->graves.push ( grave { grave_kind::PIPELINE, found->native, record->frame } );
	record->pipelines.remove ( which.value );

}

gpu::blend_desc gpu::blend_alpha ( ) {

	blend_desc made;

	made.on = true;
	made.color_from = blend_factor::SOURCE_ALPHA;
	made.color_to = blend_factor::ONE_MINUS_SOURCE_ALPHA;
	made.alpha_from = blend_factor::ONE;
	made.alpha_to = blend_factor::ONE_MINUS_SOURCE_ALPHA;

	return made;

}

gpu::blend_desc gpu::blend_premultiplied ( ) {

	blend_desc made;

	made.on = true;
	made.color_from = blend_factor::ONE;
	made.color_to = blend_factor::ONE_MINUS_SOURCE_ALPHA;
	made.alpha_from = blend_factor::ONE;
	made.alpha_to = blend_factor::ONE_MINUS_SOURCE_ALPHA;

	return made;

}

gpu::blend_desc gpu::blend_shine ( ) {

	blend_desc made;

	made.on = true;
	made.color_from = blend_factor::SOURCE_ALPHA;
	made.color_to = blend_factor::ONE;
	made.alpha_from = blend_factor::ZERO;
	made.alpha_to = blend_factor::ONE;

	return made;

}

gpu::blend_desc gpu::blend_multiply ( ) {

	blend_desc made;

	made.on = true;
	made.color_from = blend_factor::TARGET_COLOR;
	made.color_to = blend_factor::ZERO;
	made.alpha_from = blend_factor::ZERO;
	made.alpha_to = blend_factor::ONE;

	return made;

}

gpu::blend_desc gpu::blend_add ( ) {

	blend_desc made;

	made.on = true;
	made.color_from = blend_factor::ONE;
	made.color_to = blend_factor::ONE;
	made.alpha_from = blend_factor::ONE;
	made.alpha_to = blend_factor::ONE;

	return made;

}