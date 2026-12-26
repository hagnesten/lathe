#include "gpu/reference/commands/commands.h"
#include "gpu/reference/raster/raster.h"
#include "gpu/reference/rays/rays.h"
#include "gpu/formats/formats.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "os/time/clock/clock.h"

gpu::reference_command& gpu::reference_record ( void* list, reference_step kind ) {

	reference_list& into = *static_cast < reference_list* > ( list );
	reference_command made;

	made.kind = kind;

	return into.commands.push ( made );

}

void* gpu::reference_commands_begin ( void* native, int32_t slot ) {

	reference_device& device = *static_cast < reference_device* > ( native );
	reference_list* made = nullptr;

	if ( device.spare.empty ( ) ) {

		made = stock::construct < reference_list > ( stock::allocate ( sizeof ( reference_list ), stock::memory_tag::GPU ) );

	} else {

		made = static_cast < reference_list* > ( device.spare.back ( ) );
		device.spare.pop ( );

	}

	made->device = &device;
	made->slot = slot;
	device.lists [ slot ].push ( made );

	return made;

}

uint64_t gpu::reference_commands_submit ( void* native, void* list ) {

	reference_device& device = *static_cast < reference_device* > ( native );

	reference_execute ( *static_cast < reference_list* > ( list ) );

	return ++device.submitted;

}

void gpu::reference_slot_reset ( void* native, int32_t slot ) {

	reference_device& device = *static_cast < reference_device* > ( native );

	for ( void* each : device.lists [ slot ] ) {

		reference_list* found = static_cast < reference_list* > ( each );

		found->commands.clear ( );
		found->passes.clear ( );
		found->bytes.clear ( );
		device.spare.push ( found );

	}

	device.lists [ slot ].clear ( );

}

void gpu::reference_copy_buffer ( void* native, void* list, void* from, int64_t from_offset, void* to, int64_t to_offset, int64_t size ) {

	( void ) native;

	reference_command& step = reference_record ( list, reference_step::COPY_BUFFER );

	step.first = from;
	step.second = to;
	step.numbers [ 0 ] = from_offset;
	step.numbers [ 1 ] = to_offset;
	step.numbers [ 2 ] = size;

}

void gpu::reference_fill_buffer ( void* native, void* list, void* target, int64_t offset, int64_t size, uint32_t value ) {

	( void ) native;

	reference_command& step = reference_record ( list, reference_step::FILL_BUFFER );

	step.first = target;
	step.numbers [ 0 ] = offset;
	step.numbers [ 1 ] = size;
	step.numbers [ 2 ] = value;

}

void gpu::reference_copy_buffer_texture ( void* native, void* list, void* buffer_object, void* texture_object, const texture_desc& texture, const texture_copy& region, bool into_texture ) {

	( void ) native;
	( void ) texture;

	reference_command& step = reference_record ( list, reference_step::COPY_TEXTURE );

	step.first = buffer_object;
	step.second = texture_object;
	step.region = region;
	step.flag = into_texture;

}

void gpu::reference_clear_texture ( void* native, void* list, void* texture_object, const texture_desc& texture, const clear_value& value ) {

	( void ) native;
	( void ) texture;

	reference_command& step = reference_record ( list, reference_step::CLEAR_TEXTURE );

	step.first = texture_object;
	step.clear = value;

}

void gpu::reference_pass_begin ( void* native, void* list, const pass_native& pass ) {

	( void ) native;

	reference_list& into = *static_cast < reference_list* > ( list );
	reference_command& step = reference_record ( list, reference_step::PASS_BEGIN );

	step.extra = into.passes.count ( );
	into.passes.push ( pass );

}

void gpu::reference_pass_end ( void* native, void* list ) {

	( void ) native;

	reference_record ( list, reference_step::PASS_END );

}

void gpu::reference_pipeline_set ( void* native, void* list, void* pipeline_object ) {

	( void ) native;

	reference_record ( list, reference_step::PIPELINE ).first = pipeline_object;

}

void gpu::reference_set_use ( void* native, void* list, void* pipeline_object, int32_t index, void* set_object ) {

	( void ) native;
	( void ) pipeline_object;

	reference_command& step = reference_record ( list, reference_step::SET );

	step.first = set_object;
	step.numbers [ 0 ] = index;

}

void gpu::reference_draw_data ( void* native, void* list, void* pipeline_object, const void* data, int32_t size ) {

	( void ) native;
	( void ) pipeline_object;

	reference_list& into = *static_cast < reference_list* > ( list );
	reference_command& step = reference_record ( list, reference_step::DRAW_DATA );

	step.extra = into.bytes.count ( );
	step.numbers [ 0 ] = size;
	into.bytes.add ( static_cast < const uint8_t* > ( data ), size );

}

void gpu::reference_vertices_set ( void* native, void* list, int32_t stream, void* buffer_object, int64_t offset ) {

	( void ) native;

	reference_command& step = reference_record ( list, reference_step::VERTICES );

	step.first = buffer_object;
	step.numbers [ 0 ] = stream;
	step.numbers [ 1 ] = offset;

}

void gpu::reference_indices_set ( void* native, void* list, void* buffer_object, int64_t offset, bool wide ) {

	( void ) native;

	reference_command& step = reference_record ( list, reference_step::INDICES );

	step.first = buffer_object;
	step.numbers [ 0 ] = offset;
	step.flag = wide;

}

void gpu::reference_viewport_set ( void* native, void* list, float x, float y, float width, float height, float near, float far ) {

	( void ) native;

	reference_command& step = reference_record ( list, reference_step::VIEWPORT );
	const float values [ 6 ] = { x, y, width, height, near, far };

	for ( int32_t i = 0; i < 6; i++ )
		step.reals [ i ] = values [ i ];

}

void gpu::reference_scissor_set ( void* native, void* list, int32_t x, int32_t y, int32_t width, int32_t height ) {

	( void ) native;

	reference_command& step = reference_record ( list, reference_step::SCISSOR );

	step.numbers [ 0 ] = x;
	step.numbers [ 1 ] = y;
	step.numbers [ 2 ] = width;
	step.numbers [ 3 ] = height;

}

void gpu::reference_draw ( void* native, void* list, int32_t vertices, int32_t instances, int32_t first_vertex, int32_t first_instance ) {

	( void ) native;

	reference_command& step = reference_record ( list, reference_step::DRAW );

	step.numbers [ 0 ] = vertices;
	step.numbers [ 1 ] = instances;
	step.numbers [ 2 ] = first_vertex;
	step.numbers [ 3 ] = first_instance;

}

void gpu::reference_draw_indexed ( void* native, void* list, int32_t indices, int32_t instances, int32_t first_index, int32_t vertex_offset, int32_t first_instance ) {

	( void ) native;

	reference_command& step = reference_record ( list, reference_step::DRAW_INDEXED );

	step.numbers [ 0 ] = indices;
	step.numbers [ 1 ] = instances;
	step.numbers [ 2 ] = first_index;
	step.numbers [ 3 ] = first_instance;
	step.numbers [ 4 ] = vertex_offset;

}

void gpu::reference_draw_indirect ( void* native, void* list, void* buffer_object, int64_t offset, int32_t count, int32_t stride, bool indexed ) {

	( void ) native;

	reference_command& step = reference_record ( list, reference_step::DRAW_INDIRECT );

	step.first = buffer_object;
	step.numbers [ 0 ] = offset;
	step.numbers [ 1 ] = count;
	step.numbers [ 2 ] = stride;
	step.flag = indexed;

}

void gpu::reference_dispatch ( void* native, void* list, int32_t x, int32_t y, int32_t z ) {

	( void ) native;

	reference_command& step = reference_record ( list, reference_step::DISPATCH );

	step.numbers [ 0 ] = x;
	step.numbers [ 1 ] = y;
	step.numbers [ 2 ] = z;

}

void gpu::reference_dispatch_indirect ( void* native, void* list, void* buffer_object, int64_t offset ) {

	( void ) native;

	reference_command& step = reference_record ( list, reference_step::DISPATCH_INDIRECT );

	step.first = buffer_object;
	step.numbers [ 0 ] = offset;

}

void gpu::reference_label_begin ( void* native, void* list, const char* name ) {

	( void ) native;
	( void ) list;
	( void ) name;

}

void gpu::reference_label_end ( void* native, void* list ) {

	( void ) native;
	( void ) list;

}

bool gpu::reference_timestamps_ready ( void* native, stock::text& why ) {

	( void ) native;

	why = stock::text ( );

	return true;

}

bool gpu::reference_timestamp_write ( void* native, void* list, int32_t slot, int32_t index ) {

	reference_device& device = *static_cast < reference_device* > ( native );

	if ( slot < 0 || slot >= GPU_FRAMES_IN_FLIGHT || index < 0 )
		return false;

	if ( device.stamps [ slot ].count ( ) <= index )
		device.stamps [ slot ].resize ( index + 1 );

	reference_command& step = reference_record ( list, reference_step::TIMESTAMP );

	step.numbers [ 0 ] = slot;
	step.numbers [ 1 ] = index;

	return true;

}

bool gpu::reference_timestamps_read ( void* native, int32_t slot, int32_t count, uint64_t* into ) {

	reference_device& device = *static_cast < reference_device* > ( native );

	if ( slot < 0 || slot >= GPU_FRAMES_IN_FLIGHT || count < 0 || count > device.stamps [ slot ].count ( ) || !into )
		return false;

	stock::bytes_copy ( into, device.stamps [ slot ].data ( ), static_cast < int64_t > ( count ) * 8 );

	return true;

}

void gpu::reference_copy_texture_run ( const reference_command& step ) {

	reference_buffer& buffer = *static_cast < reference_buffer* > ( step.first );
	reference_texture& texture = *static_cast < reference_texture* > ( step.second );
	const texture_copy& region = step.region;
	format pixels = texture.desc.pixels;
	const format_facts& facts = format_about ( pixels );
	int32_t texel_bytes = facts.block_bytes;
	int32_t part_at = 0;
	int32_t moved = texel_bytes;

	if ( region.part == texture_part::DEPTH ) {

		texel_bytes = pixels == format::D16_UNORM ? 2 : 4;
		moved = pixels == format::D24_UNORM_S8_UINT ? 3 : texel_bytes;

	} else if ( region.part == texture_part::STENCIL ) {

		texel_bytes = 1;
		moved = 1;
		part_at = pixels == format::D24_UNORM_S8_UINT ? 3 : 4;

	}

	int32_t row_pixels = ( ( region.row_pixels > 0 ? region.row_pixels : region.width ) + facts.block_width - 1 ) / facts.block_width;
	int32_t rows = ( ( region.rows > 0 ? region.rows : region.height ) + facts.block_height - 1 ) / facts.block_height;
	int32_t run = region.part == texture_part::COLOR ? ( region.width + facts.block_width - 1 ) / facts.block_width : 1;

	for ( int32_t layer = 0; layer < region.layers; layer++ ) {

		for ( int32_t z = 0; z < region.depth; z++ ) {

			for ( int32_t y = 0; y < region.height; y += facts.block_height ) {

				for ( int32_t x = 0; x < region.width; x += run * facts.block_width ) {

					int64_t buffer_at = region.buffer_offset + ( ( static_cast < int64_t > ( layer ) * region.depth + z ) * rows + y / facts.block_height ) * row_pixels * texel_bytes + static_cast < int64_t > ( x / facts.block_width ) * texel_bytes;
					int64_t texel_at = reference_texel_at ( texture, region.x + x, region.y + y, region.z + z, region.first_layer + layer, region.mip );

					if ( texel_at < 0 || reference_texel_at ( texture, region.x + x + ( run - 1 ) * facts.block_width, region.y + y, region.z + z, region.first_layer + layer, region.mip ) < 0 || buffer_at < 0 || buffer_at + static_cast < int64_t > ( run ) * texel_bytes > buffer.bytes.count ( ) )
						continue;

					uint8_t* texel = texture.bytes.data ( ) + texel_at + part_at;
					uint8_t* word = buffer.bytes.data ( ) + buffer_at;

					if ( step.flag ) {

						stock::bytes_copy ( texel, word, static_cast < int64_t > ( run ) * moved );

					} else {

						stock::bytes_zero ( word, static_cast < int64_t > ( run ) * texel_bytes );
						stock::bytes_copy ( word, texel, static_cast < int64_t > ( run ) * moved );

					}

				}

			}

		}

	}

}

void gpu::reference_clear_view ( reference_texture& texture, int32_t first_mip, int32_t mips, int32_t first_layer, int32_t layers, const clear_value& value, bool depth_part, const int32_t* area ) {

	format pixels = texture.desc.pixels;
	const format_facts& facts = format_about ( pixels );
	uint8_t encoded [ 16 ] = { };

	if ( facts.depth ) {

		format_encode_depth ( pixels, value.depth, encoded );

		if ( pixels == format::D24_UNORM_S8_UINT )
			encoded [ 3 ] = static_cast < uint8_t > ( value.stencil );
		else if ( pixels == format::D32_FLOAT_S8_UINT )
			encoded [ 4 ] = static_cast < uint8_t > ( value.stencil );

	} else if ( !depth_part ) {

		format_encode ( pixels, value, encoded );

	}

	for ( int32_t plane = first_layer * texture.desc.samples; plane < ( first_layer + layers ) * texture.desc.samples; plane++ ) {

		for ( int32_t mip = first_mip; mip < first_mip + mips; mip++ ) {

			int32_t width = reference_mip_size ( texture.desc.width, mip );
			int32_t height = reference_mip_size ( texture.desc.height, mip );
			int32_t depth = reference_mip_size ( texture.desc.depth, mip );
			int32_t left = area ? area [ 0 ] : 0;
			int32_t top = area ? area [ 1 ] : 0;
			int32_t right = area ? stock::min ( left + area [ 2 ], width ) : width;
			int32_t bottom = area ? stock::min ( top + area [ 3 ], height ) : height;

			for ( int32_t z = 0; z < depth; z++ ) {

				for ( int32_t y = top; y < bottom; y++ ) {

					for ( int32_t x = left; x < right; x++ ) {

						int64_t at = reference_texel_at ( texture, x, y, z, plane, mip );

						if ( at >= 0 )
							stock::bytes_copy ( texture.bytes.data ( ) + at, encoded, facts.block_bytes );

					}

				}

			}

		}

	}

}

void gpu::reference_execute ( reference_list& list ) {

	reference_drawing state;

	state.list = &list;

	for ( const reference_command& step : list.commands ) {

		switch ( step.kind ) {

			case reference_step::COPY_BUFFER: {

				reference_buffer& from = *static_cast < reference_buffer* > ( step.first );
				reference_buffer& to = *static_cast < reference_buffer* > ( step.second );

				if ( step.numbers [ 0 ] >= 0 && step.numbers [ 1 ] >= 0 && step.numbers [ 0 ] + step.numbers [ 2 ] <= from.bytes.count ( ) && step.numbers [ 1 ] + step.numbers [ 2 ] <= to.bytes.count ( ) )
					stock::bytes_move ( to.bytes.data ( ) + step.numbers [ 1 ], from.bytes.data ( ) + step.numbers [ 0 ], step.numbers [ 2 ] );

				break;

			}

			case reference_step::FILL_BUFFER: {

				reference_buffer& target = *static_cast < reference_buffer* > ( step.first );
				uint32_t value = static_cast < uint32_t > ( step.numbers [ 2 ] );

				for ( int64_t at = step.numbers [ 0 ]; at + 4 <= step.numbers [ 0 ] + step.numbers [ 1 ] && at + 4 <= target.bytes.count ( ); at += 4 )
					stock::bytes_copy ( target.bytes.data ( ) + at, &value, 4 );

				break;

			}

			case reference_step::COPY_TEXTURE:

				reference_copy_texture_run ( step );

				break;

			case reference_step::CLEAR_TEXTURE: {

				reference_texture& texture = *static_cast < reference_texture* > ( step.first );

				reference_clear_view ( texture, 0, texture.desc.mips, 0, texture.desc.layers, step.clear, false );

				break;

			}

			case reference_step::PASS_BEGIN:

				state.pass = list.passes [ step.extra ];
				state.in_pass = true;
				reference_pass_start ( state );

				break;

			case reference_step::PASS_END:

				reference_pass_resolve ( state.pass );
				state.in_pass = false;
				state.pass = pass_native ( );

				break;

			case reference_step::PIPELINE:

				state.pipeline = static_cast < reference_pipeline* > ( step.first );

				break;

			case reference_step::SET:

				if ( step.numbers [ 0 ] >= 0 && step.numbers [ 0 ] < 4 )
					state.sets [ step.numbers [ 0 ] ] = static_cast < reference_set* > ( step.first );

				break;

			case reference_step::DRAW_DATA:

				state.draw_data_size = static_cast < int32_t > ( stock::min < int64_t > ( step.numbers [ 0 ], GPU_DRAW_DATA_MOST ) );
				stock::bytes_copy ( state.draw_data, list.bytes.data ( ) + step.extra, state.draw_data_size );

				break;

			case reference_step::VERTICES:

				if ( step.numbers [ 0 ] >= 0 && step.numbers [ 0 ] < GPU_VERTEX_STREAMS_MOST ) {

					state.streams [ step.numbers [ 0 ] ].buffer = static_cast < reference_buffer* > ( step.first );
					state.streams [ step.numbers [ 0 ] ].offset = step.numbers [ 1 ];

				}

				break;

			case reference_step::INDICES:

				state.indices = static_cast < reference_buffer* > ( step.first );
				state.index_offset = step.numbers [ 0 ];
				state.wide = step.flag;

				break;

			case reference_step::VIEWPORT:

				for ( int32_t i = 0; i < 6; i++ )
					state.viewport [ i ] = step.reals [ i ];

				break;

			case reference_step::SCISSOR:

				for ( int32_t i = 0; i < 4; i++ )
					state.scissor [ i ] = static_cast < int32_t > ( step.numbers [ i ] );

				break;

			case reference_step::DRAW:

				reference_draw_run ( state, static_cast < int32_t > ( step.numbers [ 0 ] ), static_cast < int32_t > ( step.numbers [ 1 ] ), static_cast < int32_t > ( step.numbers [ 2 ] ), static_cast < int32_t > ( step.numbers [ 3 ] ), false, 0 );

				break;

			case reference_step::DRAW_INDEXED:

				reference_draw_run ( state, static_cast < int32_t > ( step.numbers [ 0 ] ), static_cast < int32_t > ( step.numbers [ 1 ] ), static_cast < int32_t > ( step.numbers [ 2 ] ), static_cast < int32_t > ( step.numbers [ 3 ] ), true, static_cast < int32_t > ( step.numbers [ 4 ] ) );

				break;

			case reference_step::DRAW_INDIRECT: {

				reference_buffer& source = *static_cast < reference_buffer* > ( step.first );

				for ( int64_t d = 0; d < step.numbers [ 1 ]; d++ ) {

					int64_t at = step.numbers [ 0 ] + d * step.numbers [ 2 ];
					uint32_t words [ 5 ] = { };

					if ( at < 0 || at + ( step.flag ? 20 : 16 ) > source.bytes.count ( ) )
						break;

					stock::bytes_copy ( words, source.bytes.data ( ) + at, step.flag ? 20 : 16 );

					if ( step.flag )
						reference_draw_run ( state, static_cast < int32_t > ( words [ 0 ] ), static_cast < int32_t > ( words [ 1 ] ), static_cast < int32_t > ( words [ 2 ] ), static_cast < int32_t > ( words [ 4 ] ), true, static_cast < int32_t > ( words [ 3 ] ) );
					else
						reference_draw_run ( state, static_cast < int32_t > ( words [ 0 ] ), static_cast < int32_t > ( words [ 1 ] ), static_cast < int32_t > ( words [ 2 ] ), static_cast < int32_t > ( words [ 3 ] ), false, 0 );

				}

				break;

			}

			case reference_step::DISPATCH:

				reference_dispatch_run ( state, static_cast < int32_t > ( step.numbers [ 0 ] ), static_cast < int32_t > ( step.numbers [ 1 ] ), static_cast < int32_t > ( step.numbers [ 2 ] ) );

				break;

			case reference_step::DISPATCH_INDIRECT: {

				const reference_buffer& source = *static_cast < const reference_buffer* > ( step.first );
				int32_t groups [ 3 ] = { };

				if ( step.numbers [ 0 ] < 0 || step.numbers [ 0 ] + 12 > source.bytes.count ( ) )
					break;

				stock::bytes_copy ( groups, source.bytes.data ( ) + step.numbers [ 0 ], 12 );
				reference_dispatch_run ( state, groups [ 0 ], groups [ 1 ], groups [ 2 ] );

				break;

			}

			case reference_step::TIMESTAMP:

				if ( list.device && step.numbers [ 0 ] >= 0 && step.numbers [ 0 ] < GPU_FRAMES_IN_FLIGHT && step.numbers [ 1 ] >= 0 && step.numbers [ 1 ] < list.device->stamps [ step.numbers [ 0 ] ].count ( ) )
					list.device->stamps [ step.numbers [ 0 ] ] [ static_cast < int32_t > ( step.numbers [ 1 ] ) ] = static_cast < uint64_t > ( os::clock_now ( ) );

				break;

			case reference_step::RAY_MESH:

				reference_ray_mesh_run ( *static_cast < reference_rays* > ( step.first ), step.mesh );

				break;

			case reference_step::RAY_SCENE:

				reference_ray_scene_run ( *static_cast < reference_rays* > ( step.first ), static_cast < const reference_buffer* > ( step.second )->bytes.data ( ) + step.numbers [ 0 ], static_cast < int32_t > ( step.numbers [ 1 ] ) );

				break;

		}

	}

}