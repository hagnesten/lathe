#include "gpu/resources/resources.h"
#include "stock/essentials/check/check.h"
#include "gpu/device/device.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

gpu::buffer gpu::buffer_make ( device on, const buffer_desc& desc ) {

	device_record* record = device_find ( on );
	buffer made;

	if ( !record || desc.size <= 0 || static_cast < int32_t > ( desc.memory ) < 0 || desc.memory >= memory_kind::COUNT )
		return made;

	buffer_record kept;

	kept.desc = desc;
	kept.name = stock::text ( desc.name ? desc.name : "" );
	kept.desc.name = nullptr;
	kept.native = record->calls->buffer_make ( record->native, desc, kept.name.get ( ), kept.mapped );

	if ( !kept.native )
		return made;

	made.value = record->buffers.add ( kept );

	if ( made.value == 0 )
		record->calls->buffer_drop ( record->native, kept.native );

	return made;

}

void gpu::buffer_destroy ( device on, buffer which ) {

	device_record* record = device_find ( on );
	buffer_record* found = record ? record->buffers.find ( which.value ) : nullptr;

	if ( !found )
		return;

	grave dead;

	dead.kind = grave_kind::BUFFER;
	dead.object = found->native;
	dead.frame = record->frame;
	record->graves.push ( dead );
	record->buffers.remove ( which.value );

}

const gpu::buffer_desc* gpu::buffer_about ( device on, buffer which ) {

	device_record* record = device_find ( on );
	buffer_record* found = record ? record->buffers.find ( which.value ) : nullptr;

	return found ? &found->desc : nullptr;

}

uint8_t* gpu::buffer_mapped ( device on, buffer which ) {

	device_record* record = device_find ( on );
	buffer_record* found = record ? record->buffers.find ( which.value ) : nullptr;

	LATHE_CHECK ( !found || found->desc.memory != memory_kind::UPLOAD || !buffer_in_flight ( on, which ) );

	return found ? found->mapped : nullptr;

}

bool gpu::buffer_in_flight ( device on, buffer which ) {

	device_record* record = device_find ( on );
	buffer_record* found = record ? record->buffers.find ( which.value ) : nullptr;

	return found && found->read_frame != 0 && found->read_frame < record->frame && record->frame - found->read_frame < GPU_FRAMES_IN_FLIGHT;

}

int32_t gpu::texture_mip_size ( int32_t size, int32_t mip ) {

	return stock::max ( 1, size >> mip );

}

bool gpu::texture_desc_valid ( const texture_desc& desc, stock::text& why ) {

	int32_t largest = stock::max ( desc.width, stock::max ( desc.height, desc.depth ) );
	int32_t mips_most = 1;

	while ( ( largest >> mips_most ) > 0 )
		mips_most++;

	if ( desc.width < 1 || desc.height < 1 || desc.depth < 1 || desc.layers < 1 )
		why = stock::text ( "a texture needs a size of at least one in every direction" );
	else if ( desc.pixels <= format::UNDEFINED || desc.pixels >= format::COUNT )
		why = stock::text ( "the texture has no format" );
	else if ( desc.mips < 1 || desc.mips > mips_most )
		why = stock::text ( "the mip count does not fit the size" );
	else if ( desc.samples != 1 && desc.samples != 2 && desc.samples != 4 && desc.samples != 8 )
		why = stock::text ( "samples must be 1, 2, 4 or 8" );
	else if ( desc.samples > 1 && desc.mips > 1 )
		why = stock::text ( "a multisampled texture has one mip" );
	else if ( desc.samples > 1 && ( desc.kind != texture_kind::FLAT || ( desc.uses & GPU_TEXTURE_STORAGE ) != 0 ) )
		why = stock::text ( "a multisampled texture is flat and only drawn into or read" );
	else if ( desc.kind != texture_kind::VOLUME && desc.depth != 1 )
		why = stock::text ( "only volume textures have depth" );
	else if ( desc.kind == texture_kind::VOLUME && desc.layers != 1 )
		why = stock::text ( "volume textures have one layer" );
	else if ( ( desc.kind == texture_kind::CUBE || desc.kind == texture_kind::CUBE_ARRAY ) && ( desc.width != desc.height || desc.layers % 6 != 0 ) )
		why = stock::text ( "cube textures are square with six layers per cube" );
	else if ( desc.kind == texture_kind::CUBE && desc.layers != 6 )
		why = stock::text ( "a cube has six layers" );
	else if ( desc.kind == texture_kind::FLAT && desc.layers != 1 )
		why = stock::text ( "a flat texture has one layer; use a flat array" );
	else if ( format_compressed ( desc.pixels ) && ( desc.uses & ( GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_DEPTH_TARGET | GPU_TEXTURE_STORAGE ) ) != 0 )
		why = stock::text ( "compressed textures cannot be drawn into" );
	else if ( format_is_depth ( desc.pixels ) != ( ( desc.uses & GPU_TEXTURE_DEPTH_TARGET ) != 0 ) && ( desc.uses & ( GPU_TEXTURE_DEPTH_TARGET | GPU_TEXTURE_COLOR_TARGET ) ) != 0 )
		why = stock::text ( "depth formats are depth targets and color formats are color targets" );
	else if ( desc.uses == 0 )
		why = stock::text ( "a texture needs at least one use" );
	else
		return true;

	return false;

}

gpu::texture gpu::texture_make ( device on, const texture_desc& desc ) {

	device_record* record = device_find ( on );
	texture made;
	stock::text why;

	if ( !record || !texture_desc_valid ( desc, why ) )
		return made;

	texture_record kept;

	kept.desc = desc;
	kept.name = stock::text ( desc.name ? desc.name : "" );
	kept.desc.name = nullptr;
	kept.native = record->calls->texture_make ( record->native, desc, kept.name.get ( ) );

	if ( !kept.native )
		return made;

	made.value = record->textures.add ( kept );

	if ( made.value == 0 ) {

		record->calls->texture_drop ( record->native, kept.native );

		return made;

	}

	if ( ( desc.uses & ( GPU_TEXTURE_SAMPLED | GPU_TEXTURE_STORAGE | GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_DEPTH_TARGET ) ) != 0 ) {

		view_desc whole;

		whole.of = made;
		whole.kind = desc.kind;
		whole.part = format_is_depth ( desc.pixels ) ? texture_part::DEPTH : texture_part::COLOR;

		view opened = view_make ( on, whole );
		view_record* inner = record->views.find ( opened.value );

		if ( inner )
			inner->internal = true;

		record->textures.find ( made.value )->whole = opened;

	}

	return made;

}

void gpu::texture_destroy ( device on, texture which ) {

	device_record* record = device_find ( on );
	texture_record* found = record ? record->textures.find ( which.value ) : nullptr;

	if ( !found )
		return;

	view_record* whole = record->views.find ( found->whole.value );

	if ( whole ) {

		grave dead;

		dead.kind = grave_kind::VIEW;
		dead.object = whole->native;
		dead.frame = record->frame;
		record->graves.push ( dead );
		record->views.remove ( found->whole.value );

	}

	grave dead;

	dead.kind = grave_kind::TEXTURE;
	dead.object = found->native;
	dead.frame = record->frame;

	record->graves.push ( dead );

	record->textures.remove ( which.value );

}

const gpu::texture_desc* gpu::texture_about ( device on, texture which ) {

	device_record* record = device_find ( on );
	texture_record* found = record ? record->textures.find ( which.value ) : nullptr;

	return found ? &found->desc : nullptr;

}

gpu::view gpu::texture_view ( device on, texture which ) {

	device_record* record = device_find ( on );
	texture_record* found = record ? record->textures.find ( which.value ) : nullptr;

	return found ? found->whole : view ( );

}

gpu::view gpu::view_make ( device on, const view_desc& desc ) {

	device_record* record = device_find ( on );
	texture_record* texture_found = record ? record->textures.find ( desc.of.value ) : nullptr;
	view made;

	if ( !texture_found )
		return made;

	const texture_desc& of = texture_found->desc;
	view_desc settled = desc;

	if ( settled.pixels == format::UNDEFINED )
		settled.pixels = of.pixels;

	if ( settled.mips == GPU_ALL_MIPS )
		settled.mips = of.mips - settled.first_mip;

	if ( settled.layers == GPU_ALL_LAYERS )
		settled.layers = of.layers - settled.first_layer;

	if ( settled.first_mip < 0 || settled.mips < 1 || settled.first_mip + settled.mips > of.mips )
		return made;

	if ( settled.first_layer < 0 || settled.layers < 1 || settled.first_layer + settled.layers > of.layers )
		return made;

	if ( ( settled.kind == texture_kind::CUBE && settled.layers != 6 ) || ( settled.kind == texture_kind::CUBE_ARRAY && settled.layers % 6 != 0 ) || ( settled.kind == texture_kind::FLAT && settled.layers != 1 ) )
		return made;

	if ( format_about ( settled.pixels ).block_bytes != format_about ( of.pixels ).block_bytes )
		return made;

	view_record kept;

	kept.desc = settled;
	kept.native = record->calls->view_make ( record->native, texture_found->native, of, settled );

	if ( !kept.native )
		return made;

	made.value = record->views.add ( kept );

	if ( made.value == 0 )
		record->calls->view_drop ( record->native, kept.native );

	return made;

}

void gpu::view_destroy ( device on, view which ) {

	device_record* record = device_find ( on );
	view_record* found = record ? record->views.find ( which.value ) : nullptr;

	if ( !found || found->internal )
		return;

	grave dead;

	dead.kind = grave_kind::VIEW;
	dead.object = found->native;
	dead.frame = record->frame;
	record->graves.push ( dead );
	record->views.remove ( which.value );

}

gpu::sampler gpu::sampler_make ( device on, const sampler_desc& desc ) {

	device_record* record = device_find ( on );
	sampler made;

	if ( !record || !( desc.anisotropy >= 1.0f ) || desc.lod_least > desc.lod_most )
		return made;

	sampler_record kept;

	kept.desc = desc;
	kept.name = stock::text ( desc.name ? desc.name : "" );
	kept.desc.name = nullptr;
	kept.native = record->calls->sampler_make ( record->native, desc, kept.name.get ( ) );

	if ( !kept.native )
		return made;

	made.value = record->samplers.add ( kept );

	if ( made.value == 0 )
		record->calls->sampler_drop ( record->native, kept.native );

	return made;

}

void gpu::sampler_destroy ( device on, sampler which ) {

	device_record* record = device_find ( on );
	sampler_record* found = record ? record->samplers.find ( which.value ) : nullptr;

	if ( !found )
		return;

	grave dead;

	dead.kind = grave_kind::SAMPLER;
	dead.object = found->native;
	dead.frame = record->frame;
	record->graves.push ( dead );
	record->samplers.remove ( which.value );

}

bool gpu::format_usable ( device on, format which, uint32_t texture_uses ) {

	device_record* record = device_find ( on );

	return record && which > format::UNDEFINED && which < format::COUNT && record->calls->format_usable ( record->native, which, texture_uses );

}

gpu::memory_totals gpu::memory_used ( device on ) {

	device_record* record = device_find ( on );
	memory_totals made;

	if ( record )
		record->calls->memory_used ( record->native, made );

	return made;

}

int32_t gpu::objects_alive ( device on ) {

	device_record* record = device_find ( on );

	if ( !record )
		return 0;

	int32_t internal = 0;

	record->buffers.each ( [ & ] ( uint32_t, buffer_record& each ) { internal += each.internal ? 1 : 0; } );
	record->views.each ( [ & ] ( uint32_t, view_record& each ) { internal += each.internal ? 1 : 0; } );

	return record->buffers.live + record->textures.live + record->views.live + record->samplers.live + record->shaders.live + record->layouts.live + record->sets.live + record->pipelines.live + record->ray_meshes.live + record->ray_scenes.live - internal;

}

const char* gpu::memory_kind_name ( memory_kind kind ) {

	const char* names [ static_cast < int32_t > ( memory_kind::COUNT ) ] = { "gpu", "upload", "readback" };

	return names [ static_cast < int32_t > ( kind ) ];

}