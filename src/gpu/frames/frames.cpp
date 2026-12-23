#include "gpu/frames/frames.h"
#include "gpu/device/device.h"
#include "gpu/surfaces/surfaces.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void gpu::frame_begin ( device on ) {

	device_record* record = device_find ( on );

	if ( !record || record->in_frame )
		return;

	record->frame++;

	int32_t slot = frame_slot ( record->frame );

	if ( record->ended_frames [ slot ] != 0 )
		record->calls->wait_for ( record->native, record->ended_values [ slot ], GPU_WAIT_FOREVER );

	timing_settle ( *record, slot );
	record->calls->slot_reset ( record->native, slot );

	for ( upload_chunk& chunk : record->uploads [ slot ] )
		chunk.used = 0;

	graves_settle ( *record, false );
	record->in_frame = true;

}

void gpu::frame_end ( device on ) {

	device_record* record = device_find ( on );

	if ( !record || !record->in_frame )
		return;

	record->lists.each ( [ & ] ( uint32_t value, commands_record& each ) {

		if ( each.frame == record->frame && each.open )
			commands_submit ( on, commands { value } );

	} );

	surfaces_present ( on );

	int32_t slot = frame_slot ( record->frame );

	record->ended_values [ slot ] = record->calls->signal ( record->native );
	record->ended_frames [ slot ] = record->frame;
	record->last_submit = record->ended_values [ slot ];
	record->in_frame = false;
	timing_counted ( *record );

	stock::list < uint32_t > spent;

	record->lists.each ( [ & ] ( uint32_t value, commands_record& each ) {

		if ( each.frame == record->frame )
			spent.push ( value );

	} );

	for ( uint32_t value : spent )
		record->lists.remove ( value );

}

uint64_t gpu::frame_number ( device on ) {

	device_record* record = device_find ( on );

	return record ? record->frame : 0;

}

gpu::commands gpu::commands_begin ( device on ) {

	device_record* record = device_find ( on );
	commands made;

	if ( !record || !record->in_frame )
		return made;

	commands_record kept;

	kept.native = record->calls->commands_begin ( record->native, frame_slot ( record->frame ) );
	kept.frame = record->frame;
	kept.open = kept.native != nullptr;

	if ( !kept.open )
		return made;

	made.value = record->lists.add ( kept );

	return made;

}

uint64_t gpu::commands_submit ( device on, commands list ) {

	device_record* record = device_find ( on );
	commands_record* found = record ? record->lists.find ( list.value ) : nullptr;

	if ( !found || !found->open || found->frame != record->frame )
		return 0;

	found->open = false;
	record->last_submit = record->calls->commands_submit ( record->native, found->native );

	return record->last_submit;

}

bool gpu::finished ( device on, uint64_t ticket ) {

	device_record* record = device_find ( on );

	return record && record->calls->completed ( record->native ) >= ticket;

}

bool gpu::wait_for ( device on, uint64_t ticket, int64_t timeout ) {

	device_record* record = device_find ( on );

	return record && record->calls->wait_for ( record->native, ticket, timeout );

}

void gpu::wait_idle ( device on ) {

	device_record* record = device_find ( on );

	if ( record ) {

		record->calls->wait_idle ( record->native );
		graves_settle ( *record, false );

	}

}

gpu::upload_slice gpu::upload ( device on, int64_t size, int64_t alignment ) {

	device_record* record = device_find ( on );
	upload_slice made;

	if ( !record || !record->in_frame || size <= 0 || alignment <= 0 || ( alignment & ( alignment - 1 ) ) != 0 )
		return made;

	stock::list < upload_chunk >& chunks = record->uploads [ frame_slot ( record->frame ) ];

	for ( upload_chunk& chunk : chunks ) {

		int64_t at = ( chunk.used + alignment - 1 ) & ~( alignment - 1 );

		if ( at + size > chunk.size )
			continue;

		chunk.used = at + size;
		made.write = chunk.mapped + at;
		made.from = chunk.handle;
		made.offset = at;

		return made;

	}

	int64_t least = chunks.empty ( ) ? GPU_UPLOAD_LEAST : stock::min < int64_t > ( chunks.back ( ).size * 2, GPU_UPLOAD_CHUNK );
	buffer_desc desc;

	desc.size = stock::max < int64_t > ( least, ( size + alignment + 65535 ) & ~65535ll );
	desc.uses = GPU_BUFFER_COPY_SOURCE | GPU_BUFFER_VERTEX | GPU_BUFFER_INDEX | GPU_BUFFER_UNIFORM | GPU_BUFFER_STORAGE | GPU_BUFFER_INDIRECT | GPU_BUFFER_RAYS;
	desc.memory = memory_kind::UPLOAD;
	desc.name = "upload";

	buffer fresh = buffer_make ( on, desc );
	buffer_record* inner = record->buffers.find ( fresh.value );

	if ( !inner || !inner->mapped )
		return made;

	inner->internal = true;

	upload_chunk chunk;

	chunk.handle = fresh;
	chunk.mapped = inner->mapped;
	chunk.size = desc.size;
	chunk.used = size;
	chunks.push ( chunk );
	made.write = chunk.mapped;
	made.from = fresh;
	made.offset = 0;

	return made;

}

gpu::commands_record* gpu::commands_find ( commands list ) {

	device_record* record = device_only ( );
	commands_record* found = record ? record->lists.find ( list.value ) : nullptr;

	return found && found->open ? found : nullptr;

}

bool gpu::upload_to_buffer ( commands list, buffer target, int64_t offset, const void* data, int64_t size ) {

	device_record* record = device_only ( );

	if ( !record || !commands_find ( list ) || !data )
		return false;

	device on { devices_now.generation };
	upload_slice slice = upload ( on, size, 16 );

	if ( !slice.write )
		return false;

	stock::bytes_copy ( slice.write, data, size );

	return copy_buffer ( list, slice.from, slice.offset, target, offset, size );

}

bool gpu::upload_to_texture ( commands list, texture target, int32_t mip, int32_t layer, const void* data, int64_t row_bytes ) {

	device_record* record = device_only ( );
	texture_record* found = record ? record->textures.find ( target.value ) : nullptr;

	if ( !found || !commands_find ( list ) || !data || mip < 0 || mip >= found->desc.mips )
		return false;

	const texture_desc& desc = found->desc;
	const format_facts& facts = format_about ( desc.pixels );
	int32_t width = texture_mip_size ( desc.width, mip );
	int32_t height = texture_mip_size ( desc.height, mip );
	int32_t depth = texture_mip_size ( desc.depth, mip );
	int64_t tight = format_row_bytes ( desc.pixels, width );
	int64_t block_rows = ( height + facts.block_height - 1 ) / facts.block_height;
	int64_t total = tight * block_rows * depth;

	if ( row_bytes == 0 )
		row_bytes = tight;

	if ( row_bytes < tight )
		return false;

	device on { devices_now.generation };
	upload_slice slice = upload ( on, total, stock::max < int64_t > ( 16, facts.block_bytes ) );

	if ( !slice.write )
		return false;

	const uint8_t* from = static_cast < const uint8_t* > ( data );

	for ( int64_t row = 0; row < block_rows * depth; row++ )
		stock::bytes_copy ( slice.write + row * tight, from + row * row_bytes, tight );

	texture_copy region;

	region.buffer_offset = slice.offset;
	region.mip = mip;
	region.first_layer = layer;
	region.layers = 1;
	region.width = width;
	region.height = height;
	region.depth = depth;
	region.part = format_is_depth ( desc.pixels ) ? texture_part::DEPTH : texture_part::COLOR;

	return copy_to_texture ( list, slice.from, target, region );

}

bool gpu::copy_buffer ( commands list, buffer from, int64_t from_offset, buffer to, int64_t to_offset, int64_t size ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	buffer_record* source = record ? record->buffers.find ( from.value ) : nullptr;
	buffer_record* target = record ? record->buffers.find ( to.value ) : nullptr;

	if ( !found || !source || !target || size <= 0 || from_offset < 0 || to_offset < 0 )
		return false;

	if ( from_offset + size > source->desc.size || to_offset + size > target->desc.size )
		return false;

	if ( source == target && from_offset < to_offset + size && to_offset < from_offset + size )
		return false;

	source->read_frame = record->frame;
	record->calls->copy_buffer ( record->native, found->native, source->native, from_offset, target->native, to_offset, size );

	return true;

}

bool gpu::fill_buffer ( commands list, buffer target, int64_t offset, int64_t size, uint32_t value ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	buffer_record* filled = record ? record->buffers.find ( target.value ) : nullptr;

	if ( !found || !filled || offset < 0 || size <= 0 || offset % 4 != 0 || size % 4 != 0 || offset + size > filled->desc.size )
		return false;

	record->calls->fill_buffer ( record->native, found->native, filled->native, offset, size, value );

	return true;

}

int64_t gpu::texture_copy_bytes ( const texture_desc& texture, const texture_copy& region ) {

	const format_facts& facts = format_about ( texture.pixels );
	int32_t row_pixels = region.row_pixels > 0 ? region.row_pixels : region.width;
	int32_t rows = region.rows > 0 ? region.rows : region.height;
	int64_t row_bytes = format_row_bytes ( texture.pixels, row_pixels );
	int64_t block_rows = ( rows + facts.block_height - 1 ) / facts.block_height;

	if ( region.part == texture_part::DEPTH )
		row_bytes = static_cast < int64_t > ( row_pixels ) * ( texture.pixels == format::D16_UNORM ? 2 : 4 );
	else if ( region.part == texture_part::STENCIL )
		row_bytes = row_pixels;

	return row_bytes * block_rows * region.depth * region.layers;

}

bool gpu::texture_copy_fits ( const texture_desc& texture, const texture_copy& region ) {

	const format_facts& facts = format_about ( texture.pixels );

	if ( region.mip < 0 || region.mip >= texture.mips || region.first_layer < 0 || region.layers < 1 || region.first_layer + region.layers > texture.layers )
		return false;

	int32_t width = texture_mip_size ( texture.width, region.mip );
	int32_t height = texture_mip_size ( texture.height, region.mip );
	int32_t depth = texture_mip_size ( texture.depth, region.mip );

	if ( region.x < 0 || region.y < 0 || region.z < 0 || region.width < 1 || region.height < 1 || region.depth < 1 )
		return false;

	if ( region.x + region.width > width || region.y + region.height > height || region.z + region.depth > depth )
		return false;

	if ( region.x % facts.block_width != 0 || region.y % facts.block_height != 0 )
		return false;

	if ( ( region.width % facts.block_width != 0 && region.x + region.width != width ) || ( region.height % facts.block_height != 0 && region.y + region.height != height ) )
		return false;

	if ( ( region.row_pixels != 0 && region.row_pixels < region.width ) || ( region.rows != 0 && region.rows < region.height ) )
		return false;

	if ( region.part == texture_part::COLOR && facts.depth )
		return false;

	if ( region.part == texture_part::DEPTH && !facts.depth )
		return false;

	if ( region.part == texture_part::STENCIL && !facts.stencil )
		return false;

	return region.buffer_offset >= 0 && region.buffer_offset % stock::max ( 4, facts.block_bytes ) == 0;

}

bool gpu::copy_to_texture ( commands list, buffer from, texture to, const texture_copy& region ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	buffer_record* source = record ? record->buffers.find ( from.value ) : nullptr;
	texture_record* target = record ? record->textures.find ( to.value ) : nullptr;

	if ( !found || !source || !target || !texture_copy_fits ( target->desc, region ) )
		return false;

	if ( region.buffer_offset + texture_copy_bytes ( target->desc, region ) > source->desc.size )
		return false;

	source->read_frame = record->frame;
	record->calls->copy_buffer_texture ( record->native, found->native, source->native, target->native, target->desc, region, true );

	return true;

}

bool gpu::copy_to_buffer ( commands list, texture from, buffer to, const texture_copy& region ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	texture_record* source = record ? record->textures.find ( from.value ) : nullptr;
	buffer_record* target = record ? record->buffers.find ( to.value ) : nullptr;

	if ( !found || !source || !target || !texture_copy_fits ( source->desc, region ) || source->desc.samples > 1 )
		return false;

	if ( region.buffer_offset + texture_copy_bytes ( source->desc, region ) > target->desc.size )
		return false;

	record->calls->copy_buffer_texture ( record->native, found->native, target->native, source->native, source->desc, region, false );

	return true;

}

bool gpu::clear_texture ( commands list, texture target, const clear_value& value ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );
	texture_record* cleared = record ? record->textures.find ( target.value ) : nullptr;

	if ( !found || !cleared || format_compressed ( cleared->desc.pixels ) )
		return false;

	record->calls->clear_texture ( record->native, found->native, cleared->native, cleared->desc, value );

	return true;

}

bool gpu::read ( device on, buffer from, uint64_t ticket, int64_t offset, void* into, int64_t size, bool wait ) {

	device_record* record = device_find ( on );
	buffer_record* source = record ? record->buffers.find ( from.value ) : nullptr;

	if ( !source || !source->mapped || !into || offset < 0 || size < 0 || offset + size > source->desc.size )
		return false;

	if ( record->calls->completed ( record->native ) < ticket ) {

		if ( !wait || !record->calls->wait_for ( record->native, ticket, GPU_WAIT_FOREVER ) )
			return false;

	}

	record->calls->buffer_invalidate ( record->native, source->native, offset, size );
	stock::bytes_copy ( into, source->mapped + offset, size );

	return true;

}