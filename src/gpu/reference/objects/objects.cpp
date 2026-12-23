#include "gpu/reference/objects/objects.h"
#include "gpu/blocks/blocks.h"
#include "gpu/formats/formats.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

int32_t gpu::reference_mip_size ( int32_t size, int32_t mip ) {

	return stock::max ( 1, size >> mip );

}

int64_t gpu::reference_texel_at ( const reference_texture& texture, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip ) {

	const texture_desc& desc = texture.desc;

	if ( mip < 0 || mip >= desc.mips || layer < 0 || layer >= texture.planes )
		return -1;

	int32_t width = reference_mip_size ( desc.width, mip );
	int32_t height = reference_mip_size ( desc.height, mip );
	int32_t depth = reference_mip_size ( desc.depth, mip );

	if ( x < 0 || y < 0 || z < 0 || x >= width || y >= height || z >= depth )
		return -1;

	const format_facts& facts = format_about ( desc.pixels );
	int64_t row = format_row_bytes ( desc.pixels, width );

	return layer * texture.layer_bytes + texture.mip_at [ mip ] + z * format_area_bytes ( desc.pixels, width, height ) + y / facts.block_height * row + static_cast < int64_t > ( x / facts.block_width ) * facts.block_bytes;

}

void* gpu::reference_buffer_make ( void* native, const buffer_desc& desc, const char* name, uint8_t*& mapped ) {

	( void ) name;

	reference_device& device = *static_cast < reference_device* > ( native );
	reference_buffer* made = stock::construct < reference_buffer > ( stock::allocate ( sizeof ( reference_buffer ), stock::memory_tag::GPU ) );

	made->desc = desc;
	made->bytes.fill ( static_cast < int32_t > ( desc.size ), 0 );
	mapped = desc.memory == memory_kind::GPU ? nullptr : made->bytes.data ( );
	device.used.bytes [ static_cast < int32_t > ( desc.memory ) ] += desc.size;

	return made;

}

void gpu::reference_buffer_drop ( void* native, void* object ) {

	reference_device& device = *static_cast < reference_device* > ( native );
	reference_buffer* found = static_cast < reference_buffer* > ( object );

	device.used.bytes [ static_cast < int32_t > ( found->desc.memory ) ] -= found->desc.size;
	stock::destruct ( found );
	stock::release ( found );

}

void gpu::reference_buffer_invalidate ( void* native, void* object, int64_t offset, int64_t size ) {

	( void ) native;
	( void ) object;
	( void ) offset;
	( void ) size;

}

void* gpu::reference_texture_make ( void* native, const texture_desc& desc, const char* name ) {

	( void ) name;

	reference_device& device = *static_cast < reference_device* > ( native );

	if ( desc.mips > REFERENCE_MIPS_MOST || ( format_compressed ( desc.pixels ) && blocks_kind ( desc.pixels ) == image::block_kind::COUNT ) )
		return nullptr;

	reference_texture* made = stock::construct < reference_texture > ( stock::allocate ( sizeof ( reference_texture ), stock::memory_tag::GPU ) );
	int64_t total = 0;

	made->desc = desc;
	made->planes = desc.layers * desc.samples;

	for ( int32_t mip = 0; mip < desc.mips; mip++ ) {

		made->mip_at [ mip ] = total;
		total += format_area_bytes ( desc.pixels, reference_mip_size ( desc.width, mip ), reference_mip_size ( desc.height, mip ) ) * reference_mip_size ( desc.depth, mip );

	}

	made->layer_bytes = total;
	made->bytes.fill ( static_cast < int32_t > ( total * made->planes ), 0 );
	device.used.bytes [ static_cast < int32_t > ( memory_kind::GPU ) ] += total * made->planes;

	return made;

}

void gpu::reference_texture_drop ( void* native, void* object ) {

	reference_device& device = *static_cast < reference_device* > ( native );
	reference_texture* found = static_cast < reference_texture* > ( object );

	device.used.bytes [ static_cast < int32_t > ( memory_kind::GPU ) ] -= found->bytes.count ( );
	stock::destruct ( found );
	stock::release ( found );

}

void* gpu::reference_view_make ( void* native, void* texture_object, const texture_desc& texture, const view_desc& desc ) {

	( void ) native;

	reference_view* made = stock::construct < reference_view > ( stock::allocate ( sizeof ( reference_view ), stock::memory_tag::GPU ) );

	made->texture = static_cast < reference_texture* > ( texture_object );
	made->desc = desc;

	if ( made->desc.pixels == format::UNDEFINED )
		made->desc.pixels = texture.pixels;

	if ( made->desc.mips == GPU_ALL_MIPS )
		made->desc.mips = texture.mips - desc.first_mip;

	if ( made->desc.layers == GPU_ALL_LAYERS )
		made->desc.layers = texture.layers - desc.first_layer;

	return made;

}

void gpu::reference_view_drop ( void* native, void* object ) {

	( void ) native;

	reference_view* found = static_cast < reference_view* > ( object );

	stock::destruct ( found );
	stock::release ( found );

}

void* gpu::reference_sampler_make ( void* native, const sampler_desc& desc, const char* name ) {

	( void ) native;
	( void ) name;

	reference_sampler* made = stock::construct < reference_sampler > ( stock::allocate ( sizeof ( reference_sampler ), stock::memory_tag::GPU ) );

	made->desc = desc;

	return made;

}

void gpu::reference_sampler_drop ( void* native, void* object ) {

	( void ) native;

	reference_sampler* found = static_cast < reference_sampler* > ( object );

	stock::destruct ( found );
	stock::release ( found );

}

void* gpu::reference_shader_make ( void* native, const shader_desc& desc, const char* name ) {

	( void ) native;
	( void ) name;

	reference_shader* made = stock::construct < reference_shader > ( stock::allocate ( sizeof ( reference_shader ), stock::memory_tag::GPU ) );
	stock::text why;
	const int32_t models [ 3 ] = { 0, 4, 5 };

	made->stage = desc.stage;

	if ( !shade::processor_load ( desc.words, static_cast < int32_t > ( desc.word_count ), made->module, why ) || made->module.model != models [ static_cast < int32_t > ( desc.stage ) ] ) {

		stock::destruct ( made );
		stock::release ( made );

		return nullptr;

	}

	return made;

}

void gpu::reference_shader_drop ( void* native, void* object ) {

	( void ) native;

	reference_shader* found = static_cast < reference_shader* > ( object );

	stock::destruct ( found );
	stock::release ( found );

}

void* gpu::reference_layout_make ( void* native, const bind_layout_desc& desc ) {

	( void ) native;

	reference_layout* made = stock::construct < reference_layout > ( stock::allocate ( sizeof ( reference_layout ), stock::memory_tag::GPU ) );

	made->desc = desc;

	return made;

}

void gpu::reference_layout_drop ( void* native, void* object ) {

	( void ) native;

	reference_layout* found = static_cast < reference_layout* > ( object );

	stock::destruct ( found );
	stock::release ( found );

}

void* gpu::reference_set_make ( void* native, void* layout_object, const bind_native* items, int32_t count ) {

	( void ) native;

	reference_set* made = stock::construct < reference_set > ( stock::allocate ( sizeof ( reference_set ), stock::memory_tag::GPU ) );

	made->layout = static_cast < reference_layout* > ( layout_object );
	made->items.add ( items, count );

	for ( int32_t e = 0; e < made->layout->desc.count; e++ ) {

		const bind_entry& entry = made->layout->desc.entries [ e ];

		if ( !bind_entry_table ( entry ) )
			continue;

		reference_shelf& table = made->tables.push ( reference_shelf ( ) );

		table.slot = entry.slot;
		table.views.fill ( entry.count, nullptr );

	}

	return made;

}

void gpu::reference_table_put ( void* native, void* set_object, int32_t slot, int32_t at, void* view_object ) {

	( void ) native;

	for ( reference_shelf& table : static_cast < reference_set* > ( set_object )->tables )
		if ( table.slot == slot )
			table.views [ at ] = static_cast < reference_view* > ( view_object );

}

void gpu::reference_set_drop ( void* native, void* object ) {

	( void ) native;

	reference_set* found = static_cast < reference_set* > ( object );

	stock::destruct ( found );
	stock::release ( found );

}

void* gpu::reference_pipeline_make ( void* native, const pipeline_desc& desc, void* const* shaders, void* const* layouts, const char* name ) {

	( void ) native;
	( void ) name;

	reference_pipeline* made = stock::construct < reference_pipeline > ( stock::allocate ( sizeof ( reference_pipeline ), stock::memory_tag::GPU ) );

	made->desc = desc;
	made->compute = shaders [ 2 ] != nullptr;

	for ( int32_t i = 0; i < 3; i++ )
		made->shaders [ i ] = static_cast < reference_shader* > ( shaders [ i ] );

	for ( int32_t i = 0; i < desc.layout_count && i < 4; i++ )
		made->layouts [ i ] = static_cast < reference_layout* > ( layouts [ i ] );

	return made;

}

void gpu::reference_pipeline_drop ( void* native, void* object ) {

	( void ) native;

	reference_pipeline* found = static_cast < reference_pipeline* > ( object );

	stock::destruct ( found );
	stock::release ( found );

}