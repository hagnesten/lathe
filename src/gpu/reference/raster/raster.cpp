#include "gpu/reference/raster/raster.h"
#include "gpu/reference/rays/rays.h"
#include "gpu/reference/device/device.h"
#include "gpu/blocks/blocks.h"
#include "gpu/formats/formats.h"
#include "jobs/loops/loops.h"
#include "shade/processor/run/run.h"
#include "shade/spirv/words/words.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/half/half.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

constinit const uint8_t gpu::reference_sample_places [ 4 ] [ REFERENCE_SAMPLES_MOST ] [ 2 ] = {
	{ { 8, 8 } },
	{ { 12, 12 }, { 4, 4 } },
	{ { 6, 2 }, { 14, 6 }, { 2, 10 }, { 10, 14 } },
	{ { 9, 5 }, { 7, 11 }, { 13, 9 }, { 5, 3 }, { 3, 13 }, { 1, 7 }, { 11, 15 }, { 15, 1 } }
};

void gpu::reference_pass_start ( reference_drawing& state ) {

	pass_native& pass = state.pass;
	const int32_t area [ 4 ] = { pass.left, pass.top, pass.width, pass.height };

	for ( int32_t i = 0; i < pass.color_count; i++ ) {

		reference_view& view = *static_cast < reference_view* > ( pass.colors [ i ].view_object );

		if ( pass.colors [ i ].load == load_choice::CLEAR )
			reference_clear_view ( *view.texture, view.desc.first_mip, 1, view.desc.first_layer, view.desc.layers, pass.colors [ i ].clear, false, area );

	}

	if ( pass.has_depth && pass.depth.load == load_choice::CLEAR ) {

		reference_view& view = *static_cast < reference_view* > ( pass.depth.view_object );

		reference_clear_view ( *view.texture, view.desc.first_mip, 1, view.desc.first_layer, view.desc.layers, pass.depth.clear, true, area );

	}

	const float viewport [ 6 ] = { static_cast < float > ( pass.left ), static_cast < float > ( pass.top ), static_cast < float > ( pass.width ), static_cast < float > ( pass.height ), 0.0f, 1.0f };
	for ( int32_t i = 0; i < 6; i++ )
		state.viewport [ i ] = viewport [ i ];

	for ( int32_t i = 0; i < 4; i++ )
		state.scissor [ i ] = area [ i ];

}

void gpu::reference_pass_resolve ( const pass_native& pass ) {

	for ( int32_t i = 0; i < pass.color_count; i++ )
		if ( pass.colors [ i ].resolve_view )
			reference_view_resolve ( pass.colors [ i ], format_is_integer ( static_cast < reference_view* > ( pass.colors [ i ].view_object )->desc.pixels ) );

	if ( pass.has_depth && pass.depth.resolve_view )
		reference_view_resolve ( pass.depth, true );

}

void gpu::reference_view_resolve ( const target_native& from, bool first_only ) {

	const reference_view& source = *static_cast < const reference_view* > ( from.view_object );
	const reference_view& target = *static_cast < const reference_view* > ( from.resolve_view );
	const reference_texture& samples = *source.texture;
	reference_texture& into = *target.texture;
	int32_t bytes = format_about ( source.desc.pixels ).block_bytes;
	int32_t count = samples.desc.samples;

	for ( int32_t y = 0; y < samples.desc.height; y++ ) {

		for ( int32_t x = 0; x < samples.desc.width; x++ ) {

			int64_t first = reference_texel_at ( samples, x, y, 0, source.desc.first_layer * count, source.desc.first_mip );
			int64_t to = reference_texel_at ( into, x, y, 0, target.desc.first_layer, target.desc.first_mip );
			clear_value sum;
			uint8_t encoded [ 16 ] = { };

			if ( first_only ) {

				stock::bytes_copy ( into.bytes.data ( ) + to, samples.bytes.data ( ) + first, bytes );

				continue;

			}

			for ( int32_t s = 0; s < count; s++ ) {

				clear_value one;

				format_decode ( source.desc.pixels, samples.bytes.data ( ) + first + s * samples.layer_bytes, one );

				for ( int32_t c = 0; c < 4; c++ )
					sum.real [ c ] += one.real [ c ] / static_cast < float > ( count );

			}

			format_encode ( target.desc.pixels, sum, encoded );
			stock::bytes_copy ( into.bytes.data ( ) + to, encoded, bytes );

		}

	}

}

void gpu::reference_block_read ( format which, const uint8_t* from, int32_t pixel, clear_value& out ) {

	uint16_t rgba [ BLOCK_PIXELS * 4 ];
	image::block_kind kind = blocks_kind ( which );
	bool srgb = format_about ( which ).number == format_number::SRGB;

	image::packing_unblock ( from, kind, rgba );

	for ( int32_t c = 0; c < 4; c++ ) {

		uint16_t value = rgba [ pixel * 4 + c ];
		float stored = static_cast < float > ( value ) / 255.0f;

		if ( image::packing_is_bright ( kind ) )
			out.real [ c ] = stock::half_to_float ( value );
		else
			out.real [ c ] = srgb && c < 3 ? format_srgb_decode ( stored ) : stored;

	}

}

void gpu::reference_texel_read ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* texel ) {

	const reference_view& view = *static_cast < const reference_picture_access* > ( context )->view;
	const reference_texture& texture = *view.texture;
	int64_t at = reference_texel_at ( texture, x, y, z, view.desc.first_layer * texture.desc.samples + layer, view.desc.first_mip + mip );
	clear_value value;

	if ( at < 0 )
		return;

	if ( format_compressed ( view.desc.pixels ) )
		reference_block_read ( view.desc.pixels, texture.bytes.data ( ) + at, y % 4 * 4 + x % 4, value );
	else if ( !format_decode ( view.desc.pixels, texture.bytes.data ( ) + at, value ) )
		return;

	format_number number = format_about ( view.desc.pixels ).number;

	for ( int32_t c = 0; c < 4; c++ )
		texel [ c ] = number == format_number::UINT ? value.natural [ c ] : number == format_number::SINT ? static_cast < uint32_t > ( value.whole [ c ] ) : stock::float_bits ( value.real [ c ] );

}

void gpu::reference_texel_write ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, const uint32_t* texel ) {

	const reference_view& view = *static_cast < const reference_picture_access* > ( context )->view;
	reference_texture& texture = *view.texture;
	int64_t at = reference_texel_at ( texture, x, y, z, view.desc.first_layer + layer, view.desc.first_mip );
	clear_value value;
	uint8_t encoded [ 16 ] = { };

	if ( at < 0 )
		return;

	for ( int32_t c = 0; c < 4; c++ ) {

		value.natural [ c ] = texel [ c ];
		value.whole [ c ] = static_cast < int32_t > ( texel [ c ] );
		value.real [ c ] = stock::float_from_bits ( texel [ c ] );

	}

	if ( format_encode ( view.desc.pixels, value, encoded ) )
		stock::bytes_copy ( texture.bytes.data ( ) + at, encoded, format_about ( view.desc.pixels ).block_bytes );

}

void gpu::reference_filter_of ( const sampler_desc& desc, shade::processor_filter& into ) {

	const int32_t modes [ 6 ] = { 0, 1, 2, 3, 3, 3 };
	const float borders [ 3 ] [ 4 ] = { { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f } };
	address axes [ 3 ] = { desc.u, desc.v, desc.w };

	into.linear_larger = desc.larger == filter::LINEAR;
	into.linear_smaller = desc.smaller == filter::LINEAR;
	into.linear_mips = desc.between_mips == filter::LINEAR;

	for ( int32_t a = 0; a < 3; a++ ) {

		into.address [ a ] = modes [ static_cast < int32_t > ( axes [ a ] ) ];

		if ( static_cast < int32_t > ( axes [ a ] ) >= 3 )
			for ( int32_t c = 0; c < 4; c++ )
				into.border [ c ] = borders [ static_cast < int32_t > ( axes [ a ] ) - 3 ] [ c ];

	}

	into.comparing = desc.comparing;
	into.compare = static_cast < int32_t > ( desc.compare_with );
	into.lod_bias = desc.lod_bias;
	into.lod_least = desc.lod_least;
	into.lod_most = desc.lod_most;
	into.slant_most = stock::min ( desc.anisotropy, REFERENCE_SLANT_MOST );

}

shade::processor_picture gpu::reference_picture_of ( int32_t set, int32_t slot, reference_picture_access& entry ) {

	shade::processor_picture made;

	made.set = set;
	made.binding = slot;

	if ( !entry.view )
		return made;

	const reference_view& view = *entry.view;
	const texture_desc& texture = view.texture->desc;

	made.width = reference_mip_size ( texture.width, view.desc.first_mip );
	made.height = reference_mip_size ( texture.height, view.desc.first_mip );
	made.depth = reference_mip_size ( texture.depth, view.desc.first_mip );
	made.layers = view.desc.layers * texture.samples;
	made.mips = view.desc.mips;
	made.context = &entry;
	made.read = reference_texel_read;
	made.write = reference_texel_write;

	return made;

}

void gpu::reference_bindings_fill ( reference_drawing& state, shade::processor_bindings& into, stock::list < reference_picture_access >& access ) {

	int32_t pictures = 0;

	for ( int32_t s = 0; s < 4; s++ ) {

		if ( !state.sets [ s ] )
			continue;

		pictures += state.sets [ s ]->items.count ( );

		for ( const reference_shelf& table : state.sets [ s ]->tables )
			pictures += table.views.count ( );

	}

	access.clear ( );
	access.reserve ( pictures + 1 );

	for ( int32_t s = 0; s < 4; s++ ) {

		if ( !state.sets [ s ] )
			continue;

		for ( const bind_native& item : state.sets [ s ]->items ) {

			if ( item.kind == bind_kind::UNIFORM_BUFFER || item.kind == bind_kind::STORAGE_BUFFER ) {

				reference_buffer& data = *static_cast < reference_buffer* > ( item.buffer_object );
				shade::processor_buffer made;

				made.set = s;
				made.binding = item.slot;
				made.bytes = data.bytes.data ( ) + item.offset;
				made.size = item.size;
				into.buffers.push ( made );

			} else if ( item.kind == bind_kind::RAY_SCENE ) {

				into.scenes.push ( { s, item.slot, item.rays_object, reference_ray_trace } );

			} else if ( item.kind == bind_kind::SAMPLER ) {

				shade::processor_filter made;

				made.set = s;
				made.binding = item.slot;
				reference_filter_of ( static_cast < reference_sampler* > ( item.sampler_object )->desc, made );
				into.filters.push ( made );

			} else {

				into.pictures.push ( reference_picture_of ( s, item.slot, access.push ( reference_picture_access { static_cast < reference_view* > ( item.view_object ) } ) ) );

			}

		}

		for ( const reference_shelf& table : state.sets [ s ]->tables )
			for ( reference_view* view : table.views )
				into.pictures.push ( reference_picture_of ( s, table.slot, access.push ( reference_picture_access { view } ) ) );

	}

	into.draw_data = state.draw_data_size > 0 ? state.draw_data : nullptr;
	into.draw_data_size = state.draw_data_size;
	into.plain = state.list->device->plain;

}

void gpu::reference_attribute_read ( vertex_format kind, const uint8_t* bytes, int64_t room, uint32_t* out ) {

	const int32_t sizes [ 15 ] = { 4, 8, 12, 16, 4, 8, 4, 4, 4, 4, 8, 16, 4, 4, 4 };
	int32_t size = sizes [ static_cast < int32_t > ( kind ) ];
	uint8_t raw [ 16 ] = { };
	bool whole = kind == vertex_format::UINT8X4 || kind == vertex_format::UINT1 || kind == vertex_format::UINT2 || kind == vertex_format::UINT4 || kind == vertex_format::SINT1;

	out [ 0 ] = 0;
	out [ 1 ] = 0;
	out [ 2 ] = 0;
	out [ 3 ] = whole ? 1u : stock::float_bits ( 1.0f );

	if ( room < size )
		return;

	stock::bytes_copy ( raw, bytes, size );

	switch ( kind ) {

		case vertex_format::FLOAT1:
		case vertex_format::FLOAT2:
		case vertex_format::FLOAT3:
		case vertex_format::FLOAT4:
		case vertex_format::UINT1:
		case vertex_format::UINT2:
		case vertex_format::UINT4:
		case vertex_format::SINT1:

			stock::bytes_copy ( out, raw, size );

			break;

		case vertex_format::HALF2:
		case vertex_format::HALF4:

			for ( int32_t c = 0; c < size / 2; c++ ) {

				uint16_t half = 0;

				stock::bytes_copy ( &half, raw + c * 2, 2 );
				out [ c ] = stock::float_bits ( stock::half_to_float ( half ) );

			}

			break;

		case vertex_format::UNORM8X4:
		case vertex_format::SNORM8X4:
		case vertex_format::UINT8X4:

			for ( int32_t c = 0; c < 4; c++ ) {

				if ( kind == vertex_format::UINT8X4 )
					out [ c ] = raw [ c ];
				else if ( kind == vertex_format::UNORM8X4 )
					out [ c ] = stock::float_bits ( static_cast < float > ( raw [ c ] ) / 255.0f );
				else
					out [ c ] = stock::float_bits ( stock::max ( static_cast < float > ( static_cast < int8_t > ( raw [ c ] ) ) / 127.0f, -1.0f ) );

			}

			break;

		case vertex_format::UNORM16X2:
		case vertex_format::SNORM16X2:

			for ( int32_t c = 0; c < 2; c++ ) {

				uint16_t word = 0;

				stock::bytes_copy ( &word, raw + c * 2, 2 );
				out [ c ] = kind == vertex_format::UNORM16X2 ? stock::float_bits ( static_cast < float > ( word ) / 65535.0f ) : stock::float_bits ( stock::max ( static_cast < float > ( static_cast < int16_t > ( word ) ) / 32767.0f, -1.0f ) );

			}

			break;

	}

}

bool gpu::reference_vertex_shade ( reference_raster& raster, int32_t index, int32_t instance, reference_vertex& out ) {

	reference_drawing& state = *raster.state;
	const pipeline_desc& desc = state.pipeline->desc;
	shade::processor_stage_values io;

	for ( int32_t a = 0; a < desc.attribute_count; a++ ) {

		const vertex_attribute& attribute = desc.attributes [ a ];
		const reference_stream& stream = state.streams [ attribute.stream ];
		const vertex_stream& shape = desc.streams [ attribute.stream ];

		if ( !stream.buffer || attribute.location < 0 || attribute.location >= PROCESSOR_LOCATIONS )
			continue;

		int64_t at = stream.offset + static_cast < int64_t > ( shape.per_instance ? instance : index ) * shape.stride + attribute.offset;
		int64_t room = at >= 0 ? stream.buffer->bytes.count ( ) - at : 0;

		reference_attribute_read ( attribute.kind, stream.buffer->bytes.data ( ) + ( at >= 0 ? at : 0 ), room, io.locations [ attribute.location ] );

	}

	io.vertex_index = static_cast < uint32_t > ( index );
	io.instance_index = static_cast < uint32_t > ( instance );

	if ( !shade::processor_invoke ( raster.vertex_run, &io, 1 ) )
		return false;

	for ( int32_t i = 0; i < 4; i++ )
		out.clip [ i ] = io.position [ i ];

	for ( int32_t l = 0; l < PROCESSOR_LOCATIONS; l++ )
		for ( int32_t c = 0; c < 4; c++ )
			out.words [ l ] [ c ] = io.locations [ l ] [ c ];

	return true;

}

gpu::reference_vertex gpu::reference_vertex_between ( const reference_vertex& a, const reference_vertex& b, double t ) {

	reference_vertex made;

	for ( int32_t i = 0; i < 4; i++ )
		made.clip [ i ] = a.clip [ i ] + ( b.clip [ i ] - a.clip [ i ] ) * t;

	for ( int32_t l = 0; l < PROCESSOR_LOCATIONS; l++ ) {

		for ( int32_t c = 0; c < 4; c++ ) {

			double x = stock::float_from_bits ( a.words [ l ] [ c ] );
			double y = stock::float_from_bits ( b.words [ l ] [ c ] );

			made.words [ l ] [ c ] = stock::float_bits ( static_cast < float > ( x + ( y - x ) * t ) );

		}

	}

	return made;

}

int32_t gpu::reference_clip ( const reference_vertex* corners, reference_vertex* out ) {

	reference_vertex work [ 2 ] [ REFERENCE_CLIPPED_MOST ];
	int32_t count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		work [ 0 ] [ i ] = corners [ i ];

	for ( int32_t plane = 0; plane < 2; plane++ ) {

		const reference_vertex* from = work [ plane ];
		reference_vertex* into = plane == 0 ? work [ 1 ] : out;
		int32_t made = 0;

		for ( int32_t i = 0; i < count; i++ ) {

			const reference_vertex& a = from [ i ];
			const reference_vertex& b = from [ ( i + 1 ) % count ];
			double da = plane == 0 ? a.clip [ 2 ] : a.clip [ 3 ] - a.clip [ 2 ];
			double db = plane == 0 ? b.clip [ 2 ] : b.clip [ 3 ] - b.clip [ 2 ];

			if ( da >= 0.0 && made < REFERENCE_CLIPPED_MOST )
				into [ made++ ] = a;

			if ( ( da >= 0.0 ) != ( db >= 0.0 ) && made < REFERENCE_CLIPPED_MOST )
				into [ made++ ] = reference_vertex_between ( a, b, da / ( da - db ) );

		}

		count = made;

	}

	return count;

}

bool gpu::reference_depth_passes ( compare operation, float fragment, float stored ) {

	switch ( operation ) {

		case compare::NEVER: return false;
		case compare::LESS: return fragment < stored;
		case compare::EQUAL: return fragment == stored;
		case compare::LESS_EQUAL: return fragment <= stored;
		case compare::GREATER: return fragment > stored;
		case compare::NOT_EQUAL: return fragment != stored;
		case compare::GREATER_EQUAL: return fragment >= stored;
		default: return true;

	}

}

float gpu::reference_blend_factor ( blend_factor factor, const float* source, const float* target, int32_t channel ) {

	switch ( factor ) {

		case blend_factor::ZERO: return 0.0f;
		case blend_factor::ONE: return 1.0f;
		case blend_factor::SOURCE_COLOR: return source [ channel ];
		case blend_factor::ONE_MINUS_SOURCE_COLOR: return 1.0f - source [ channel ];
		case blend_factor::TARGET_COLOR: return target [ channel ];
		case blend_factor::ONE_MINUS_TARGET_COLOR: return 1.0f - target [ channel ];
		case blend_factor::SOURCE_ALPHA: return source [ 3 ];
		case blend_factor::ONE_MINUS_SOURCE_ALPHA: return 1.0f - source [ 3 ];
		case blend_factor::TARGET_ALPHA: return target [ 3 ];
		case blend_factor::ONE_MINUS_TARGET_ALPHA: return 1.0f - target [ 3 ];
		case blend_factor::CONSTANT: return 0.0f;
		default: return 1.0f;

	}

}

void gpu::reference_pixel_store ( reference_raster& raster, int32_t x, int32_t y, int32_t sample, const shade::processor_stage_values& lane, double depth ) {

	reference_drawing& state = *raster.state;
	const pipeline_desc& desc = state.pipeline->desc;
	const pass_native& pass = state.pass;
	float fragment = static_cast < float > ( lane.depth_written ? stock::min ( stock::max ( static_cast < double > ( lane.depth ), 0.0 ), 1.0 ) : depth );

	if ( pass.has_depth && ( desc.depth_test || desc.depth_write ) ) {

		reference_view& view = *static_cast < reference_view* > ( pass.depth.view_object );
		reference_texture& texture = *view.texture;
		int64_t at = reference_texel_at ( texture, x, y, 0, view.desc.first_layer * texture.desc.samples + sample, view.desc.first_mip );
		clear_value stored;

		if ( at >= 0 ) {

			format_decode ( texture.desc.pixels, texture.bytes.data ( ) + at, stored );

			if ( desc.depth_test && !reference_depth_passes ( desc.depth_compare, fragment, stored.depth ) )
				return;

			if ( desc.depth_write ) {

				uint8_t encoded [ 8 ] = { };

				format_encode_depth ( texture.desc.pixels, fragment, encoded );
				stock::bytes_copy ( texture.bytes.data ( ) + at, encoded, texture.desc.pixels == format::D24_UNORM_S8_UINT ? 3 : texture.desc.pixels == format::D16_UNORM ? 2 : 4 );

			}

		}

	}

	for ( int32_t t = 0; t < pass.color_count && t < desc.color_count; t++ ) {

		reference_view& view = *static_cast < reference_view* > ( pass.colors [ t ].view_object );
		reference_texture& texture = *view.texture;
		format pixels = view.desc.pixels;
		const format_facts& facts = format_about ( pixels );
		const blend_desc& blend = desc.blends [ t ];
		int64_t at = reference_texel_at ( texture, x, y, 0, view.desc.first_layer * texture.desc.samples + sample, view.desc.first_mip );
		clear_value old;
		clear_value written;
		uint8_t encoded [ 16 ] = { };

		if ( at < 0 )
			continue;

		format_decode ( pixels, texture.bytes.data ( ) + at, old );
		written = old;

		bool integer = facts.number == format_number::UINT || facts.number == format_number::SINT;
		float low = facts.number == format_number::SNORM ? -1.0f : 0.0f;
		bool clamped = facts.number == format_number::UNORM || facts.number == format_number::SRGB || facts.number == format_number::SNORM;
		float source [ 4 ] = { };

		for ( int32_t c = 0; c < 4; c++ ) {

			source [ c ] = stock::float_from_bits ( lane.locations [ t ] [ c ] );

			if ( clamped )
				source [ c ] = stock::min ( stock::max ( source [ c ], low ), 1.0f );

		}

		for ( int32_t c = 0; c < 4; c++ ) {

			if ( ( blend.writes & ( 1u << c ) ) == 0 )
				continue;

			if ( integer ) {

				written.natural [ c ] = lane.locations [ t ] [ c ];
				written.whole [ c ] = static_cast < int32_t > ( lane.locations [ t ] [ c ] );

				continue;

			}

			if ( !blend.on ) {

				written.real [ c ] = source [ c ];

				continue;

			}

			bool alpha = c == 3;
			float from = reference_blend_factor ( alpha ? blend.alpha_from : blend.color_from, source, old.real, c );
			float to = reference_blend_factor ( alpha ? blend.alpha_to : blend.color_to, source, old.real, c );
			blend_op operation = alpha ? blend.alpha_op : blend.color_op;
			float s = source [ c ] * from;
			float d = old.real [ c ] * to;
			float result = s + d;

			if ( operation == blend_op::SUBTRACT )
				result = s - d;
			else if ( operation == blend_op::REVERSE_SUBTRACT )
				result = d - s;
			else if ( operation == blend_op::MIN )
				result = stock::min ( source [ c ], old.real [ c ] );
			else if ( operation == blend_op::MAX )
				result = stock::max ( source [ c ], old.real [ c ] );

			written.real [ c ] = clamped ? stock::min ( stock::max ( result, low ), 1.0f ) : result;

		}

		if ( format_encode ( pixels, written, encoded ) )
			stock::bytes_copy ( texture.bytes.data ( ) + at, encoded, facts.block_bytes );

	}

}

int64_t gpu::reference_edge ( const reference_spread& spread, int32_t e, int64_t px, int64_t py ) {

	const reference_corner& from = spread.corners [ ( e + 1 ) % 3 ];
	const reference_corner& to = spread.corners [ ( e + 2 ) % 3 ];

	return ( to.x - from.x ) * ( py - from.y ) - ( to.y - from.y ) * ( px - from.x );

}

bool gpu::reference_quads ( reference_raster& raster, const reference_spread& spread, shade::processor_run& run, int32_t qy ) {

	const reference_corner* corners = spread.corners;
	int32_t samples = raster.state->pipeline->desc.samples;
	const uint8_t ( &places ) [ REFERENCE_SAMPLES_MOST ] [ 2 ] = reference_sample_places [ samples == 1 ? 0 : samples == 2 ? 1 : samples == 4 ? 2 : 3 ];

	for ( int32_t qx = spread.limits [ 0 ] & ~1; qx < spread.limits [ 2 ]; qx += 2 ) {

		uint32_t covered [ 4 ] = { };
		double weights [ 4 ] [ 3 ] = { };
		bool any = false;

		for ( int32_t l = 0; l < 4; l++ ) {

			int32_t px = qx + ( l & 1 );
			int32_t py = qy + ( l >> 1 );
			int64_t sx = static_cast < int64_t > ( px ) * REFERENCE_SUBPIXEL + REFERENCE_SUBPIXEL / 2;
			int64_t sy = static_cast < int64_t > ( py ) * REFERENCE_SUBPIXEL + REFERENCE_SUBPIXEL / 2;

			for ( int32_t e = 0; e < 3; e++ )
				weights [ l ] [ e ] = static_cast < double > ( reference_edge ( spread, e, sx, sy ) ) / static_cast < double > ( spread.area );

			if ( px < spread.limits [ 0 ] || px >= spread.limits [ 2 ] || py < spread.limits [ 1 ] || py >= spread.limits [ 3 ] )
				continue;

			for ( int32_t s = 0; s < samples; s++ ) {

				bool inside = true;

				for ( int32_t e = 0; e < 3; e++ ) {

					int64_t value = reference_edge ( spread, e, sx + ( places [ s ] [ 0 ] - 8 ) * REFERENCE_SUBPIXEL / 16, sy + ( places [ s ] [ 1 ] - 8 ) * REFERENCE_SUBPIXEL / 16 );

					inside = inside && ( value > 0 || ( value == 0 && spread.top_left [ e ] ) );

				}

				covered [ l ] |= inside ? 1u << s : 0u;

			}

			any = any || covered [ l ] != 0;

		}

		if ( !any )
			continue;

		shade::processor_stage_values lanes [ 4 ];
		double depths [ 4 ] = { };

		for ( int32_t l = 0; l < 4; l++ ) {

			double denominator = 0.0;

			for ( int32_t e = 0; e < 3; e++ ) {

				denominator += weights [ l ] [ e ] * corners [ e ].inverse_w;
				depths [ l ] += weights [ l ] [ e ] * corners [ e ].depth;

			}

			lanes [ l ].position [ 0 ] = static_cast < float > ( qx + ( l & 1 ) ) + 0.5f;
			lanes [ l ].position [ 1 ] = static_cast < float > ( qy + ( l >> 1 ) ) + 0.5f;
			lanes [ l ].position [ 2 ] = static_cast < float > ( depths [ l ] );
			lanes [ l ].position [ 3 ] = static_cast < float > ( denominator );
			lanes [ l ].front_facing = spread.front;
			lanes [ l ].helper = covered [ l ] == 0;

			for ( int32_t k = 0; k < raster.input_count; k++ ) {

				int32_t location = raster.inputs [ k ];

				for ( int32_t ch = 0; ch < 4; ch++ ) {

					if ( raster.flat [ location ] ) {

						lanes [ l ].locations [ location ] [ ch ] = spread.provoking->words [ location ] [ ch ];

						continue;

					}

					double sum = 0.0;

					for ( int32_t e = 0; e < 3; e++ )
						sum += weights [ l ] [ e ] * corners [ e ].inverse_w * stock::float_from_bits ( corners [ e ].source->words [ location ] [ ch ] );

					lanes [ l ].locations [ location ] [ ch ] = stock::float_bits ( static_cast < float > ( denominator != 0.0 ? sum / denominator : 0.0 ) );

				}

			}

		}

		if ( raster.has_pixel && !shade::processor_invoke ( run, lanes, 4 ) )
			return false;

		for ( int32_t l = 0; l < 4; l++ )
			for ( int32_t s = 0; s < samples; s++ )
				if ( ( covered [ l ] & lanes [ l ].coverage & 1u << s ) != 0 && !lanes [ l ].killed )
					reference_pixel_store ( raster, qx + ( l & 1 ), qy + ( l >> 1 ), s, lanes [ l ], depths [ l ] + ( ( places [ s ] [ 0 ] - 8 ) * spread.depth_across + ( places [ s ] [ 1 ] - 8 ) * spread.depth_down ) * REFERENCE_SUBPIXEL / 16 );

	}

	return true;

}

bool gpu::reference_split ( reference_raster& raster, const reference_spread& spread ) {

	int32_t top = spread.limits [ 1 ] & ~1;
	int32_t rows = ( spread.limits [ 3 ] - top + 1 ) / 2;
	int32_t quads = ( spread.limits [ 2 ] - spread.limits [ 0 ] ) / 2 * rows;

	if ( !raster.has_pixel || rows < REFERENCE_ROWS_AT_ONCE || quads < REFERENCE_SPLIT_LEAST || raster.pixel_run.module->writes )
		return false;

	jobs::pool* pool = reference_rows ( *raster.state->list->device );

	if ( !pool )
		return false;

	if ( raster.beside.empty ( ) ) {

		raster.beside.resize ( REFERENCE_ROWS_AT_ONCE );

		for ( shade::processor_run& run : raster.beside )
			if ( !shade::processor_prepare ( run, *raster.pixel_run.module, raster.bound ) )
				raster.failed = true;

	}

	jobs::parallel_for ( *pool, REFERENCE_ROWS_AT_ONCE, 1, [ & ] ( const jobs::piece& part ) {

		shade::processor_run& run = raster.beside [ static_cast < int32_t > ( part.index ) ];

		for ( int32_t row = static_cast < int32_t > ( part.index ); row < rows && !run.failed; row += REFERENCE_ROWS_AT_ONCE )
			reference_quads ( raster, spread, run, top + row * 2 );

	} );

	for ( const shade::processor_run& run : raster.beside )
		raster.failed = raster.failed || run.failed;

	return true;

}

void gpu::reference_triangle ( reference_raster& raster, const reference_vertex& a, const reference_vertex& b, const reference_vertex& c, const reference_vertex& provoking, bool front ) {

	const float* view = raster.state->viewport;
	const reference_vertex* sources [ 3 ] = { &a, &b, &c };
	reference_spread spread;
	reference_corner* corners = spread.corners;

	for ( int32_t i = 0; i < 3; i++ ) {

		const reference_vertex& vertex = *sources [ i ];
		double w = vertex.clip [ 3 ];

		if ( !( w > 0.0 ) )
			return;

		double x = view [ 0 ] + ( vertex.clip [ 0 ] / w + 1.0 ) * view [ 2 ] * 0.5;
		double y = view [ 1 ] + ( 1.0 - vertex.clip [ 1 ] / w ) * view [ 3 ] * 0.5;

		corners [ i ].x = static_cast < int64_t > ( stock::floor ( x * REFERENCE_SUBPIXEL + 0.5 ) );
		corners [ i ].y = static_cast < int64_t > ( stock::floor ( y * REFERENCE_SUBPIXEL + 0.5 ) );
		corners [ i ].depth = view [ 4 ] + vertex.clip [ 2 ] / w * ( view [ 5 ] - view [ 4 ] );
		corners [ i ].inverse_w = 1.0 / w;
		corners [ i ].source = &vertex;

	}

	int64_t area = ( corners [ 1 ].x - corners [ 0 ].x ) * ( corners [ 2 ].y - corners [ 0 ].y ) - ( corners [ 2 ].x - corners [ 0 ].x ) * ( corners [ 1 ].y - corners [ 0 ].y );

	if ( area == 0 )
		return;

	if ( area < 0 ) {

		reference_corner kept = corners [ 1 ];

		corners [ 1 ] = corners [ 2 ];
		corners [ 2 ] = kept;
		area = -area;

	}

	int64_t least_x = stock::min ( corners [ 0 ].x, stock::min ( corners [ 1 ].x, corners [ 2 ].x ) );
	int64_t most_x = stock::max ( corners [ 0 ].x, stock::max ( corners [ 1 ].x, corners [ 2 ].x ) );
	int64_t least_y = stock::min ( corners [ 0 ].y, stock::min ( corners [ 1 ].y, corners [ 2 ].y ) );
	int64_t most_y = stock::max ( corners [ 0 ].y, stock::max ( corners [ 1 ].y, corners [ 2 ].y ) );

	spread.provoking = &provoking;
	spread.front = front;
	spread.area = area;
	spread.limits [ 0 ] = static_cast < int32_t > ( stock::max < int64_t > ( raster.limits [ 0 ], least_x / REFERENCE_SUBPIXEL - 1 ) );
	spread.limits [ 1 ] = static_cast < int32_t > ( stock::max < int64_t > ( raster.limits [ 1 ], least_y / REFERENCE_SUBPIXEL - 1 ) );
	spread.limits [ 2 ] = static_cast < int32_t > ( stock::min < int64_t > ( raster.limits [ 2 ], most_x / REFERENCE_SUBPIXEL + 2 ) );
	spread.limits [ 3 ] = static_cast < int32_t > ( stock::min < int64_t > ( raster.limits [ 3 ], most_y / REFERENCE_SUBPIXEL + 2 ) );

	for ( int32_t e = 0; e < 3; e++ ) {

		const reference_corner& from = corners [ ( e + 1 ) % 3 ];
		const reference_corner& to = corners [ ( e + 2 ) % 3 ];
		int64_t dx = to.x - from.x;
		int64_t dy = to.y - from.y;

		spread.top_left [ e ] = ( dy == 0 && dx > 0 ) || dy < 0;
		spread.depth_across -= static_cast < double > ( dy ) / static_cast < double > ( area ) * corners [ e ].depth;
		spread.depth_down += static_cast < double > ( dx ) / static_cast < double > ( area ) * corners [ e ].depth;

	}

	if ( reference_split ( raster, spread ) )
		return;

	for ( int32_t qy = spread.limits [ 1 ] & ~1; qy < spread.limits [ 3 ] && !raster.failed; qy += 2 )
		raster.failed = !reference_quads ( raster, spread, raster.pixel_run, qy );

}

void gpu::reference_band ( reference_raster& raster, const reference_vertex& from, const reference_vertex& to, double across_x, double across_y ) {

	const float* view = raster.state->viewport;
	reference_vertex corners [ 4 ] = { from, from, to, to };

	for ( int32_t i = 0; i < 4; i++ ) {

		double side = i == 0 || i == 3 ? 1.0 : -1.0;

		corners [ i ].clip [ 0 ] += side * across_x / view [ 2 ] * corners [ i ].clip [ 3 ];
		corners [ i ].clip [ 1 ] -= side * across_y / view [ 3 ] * corners [ i ].clip [ 3 ];

	}

	reference_triangle ( raster, corners [ 0 ], corners [ 1 ], corners [ 2 ], from, true );
	reference_triangle ( raster, corners [ 0 ], corners [ 2 ], corners [ 3 ], from, true );

}

void gpu::reference_point ( reference_raster& raster, const reference_vertex& at ) {

	reference_drawing& state = *raster.state;
	const float* view = state.viewport;
	double w = at.clip [ 3 ];

	if ( !( w > 0.0 ) || at.clip [ 2 ] < 0.0 || at.clip [ 2 ] > w )
		return;

	if ( state.pipeline->desc.samples > 1 ) {

		reference_vertex left = at;
		reference_vertex right = at;

		left.clip [ 0 ] -= w / view [ 2 ];
		right.clip [ 0 ] += w / view [ 2 ];
		reference_band ( raster, left, right, 0.0, 1.0 );

		return;

	}

	int32_t x = static_cast < int32_t > ( stock::floor ( view [ 0 ] + ( at.clip [ 0 ] / w + 1.0 ) * view [ 2 ] * 0.5 ) );
	int32_t y = static_cast < int32_t > ( stock::floor ( view [ 1 ] + ( 1.0 - at.clip [ 1 ] / w ) * view [ 3 ] * 0.5 ) );

	if ( x < raster.limits [ 0 ] || x >= raster.limits [ 2 ] || y < raster.limits [ 1 ] || y >= raster.limits [ 3 ] )
		return;

	shade::processor_stage_values lane;
	double depth = view [ 4 ] + at.clip [ 2 ] / w * ( view [ 5 ] - view [ 4 ] );

	lane.position [ 0 ] = static_cast < float > ( x ) + 0.5f;
	lane.position [ 1 ] = static_cast < float > ( y ) + 0.5f;
	lane.position [ 2 ] = static_cast < float > ( depth );
	lane.position [ 3 ] = static_cast < float > ( 1.0 / w );

	for ( int32_t l = 0; l < PROCESSOR_LOCATIONS; l++ )
		for ( int32_t c = 0; c < 4; c++ )
			lane.locations [ l ] [ c ] = at.words [ l ] [ c ];

	if ( raster.has_pixel && !shade::processor_invoke ( raster.pixel_run, &lane, 1 ) ) {

		raster.failed = true;

		return;

	}

	if ( !lane.killed )
		reference_pixel_store ( raster, x, y, 0, lane, depth );

}

void gpu::reference_line ( reference_raster& raster, const reference_vertex& given_from, const reference_vertex& given_to ) {

	reference_drawing& state = *raster.state;
	const float* view = state.viewport;
	reference_vertex from = given_from;
	reference_vertex to = given_to;

	for ( int32_t plane = 0; plane < 2; plane++ ) {

		double da = plane == 0 ? from.clip [ 2 ] : from.clip [ 3 ] - from.clip [ 2 ];
		double db = plane == 0 ? to.clip [ 2 ] : to.clip [ 3 ] - to.clip [ 2 ];

		if ( da < 0.0 && db < 0.0 )
			return;

		if ( da < 0.0 )
			from = reference_vertex_between ( from, to, da / ( da - db ) );
		else if ( db < 0.0 )
			to = reference_vertex_between ( from, to, da / ( da - db ) );

	}

	double w0 = from.clip [ 3 ];
	double w1 = to.clip [ 3 ];

	if ( !( w0 > 0.0 ) || !( w1 > 0.0 ) )
		return;

	double ax = view [ 0 ] + ( from.clip [ 0 ] / w0 + 1.0 ) * view [ 2 ] * 0.5;
	double ay = view [ 1 ] + ( 1.0 - from.clip [ 1 ] / w0 ) * view [ 3 ] * 0.5;
	double bx = view [ 0 ] + ( to.clip [ 0 ] / w1 + 1.0 ) * view [ 2 ] * 0.5;
	double by = view [ 1 ] + ( 1.0 - to.clip [ 1 ] / w1 ) * view [ 3 ] * 0.5;
	if ( state.pipeline->desc.samples > 1 ) {

		double far = stock::sqrt ( ( bx - ax ) * ( bx - ax ) + ( by - ay ) * ( by - ay ) );

		if ( far > 0.0 )
			reference_band ( raster, from, to, ( ay - by ) / far, ( bx - ax ) / far );

		return;

	}

	bool along_x = stock::abs ( bx - ax ) >= stock::abs ( by - ay );
	double start = along_x ? ax : ay;
	double end = along_x ? bx : by;

	if ( start > end ) {

		reference_line ( raster, to, from );

		return;

	}

	int32_t first = static_cast < int32_t > ( stock::floor ( start + 0.5 ) );
	int32_t last = static_cast < int32_t > ( stock::floor ( end + 0.5 ) );

	for ( int32_t step = first; step < last; step++ ) {

		double t = end > start ? ( static_cast < double > ( step ) + 0.5 - start ) / ( end - start ) : 0.0;

		if ( t < 0.0 || t > 1.0 )
			continue;

		double across = along_x ? ay + ( by - ay ) * t : ax + ( bx - ax ) * t;
		int32_t x = along_x ? step : static_cast < int32_t > ( stock::floor ( across ) );
		int32_t y = along_x ? static_cast < int32_t > ( stock::floor ( across ) ) : step;

		if ( x < raster.limits [ 0 ] || x >= raster.limits [ 2 ] || y < raster.limits [ 1 ] || y >= raster.limits [ 3 ] )
			continue;

		double inverse = ( 1.0 - t ) / w0 + t / w1;
		double perspective = t / w1 / inverse;
		reference_vertex point = reference_vertex_between ( from, to, perspective );
		shade::processor_stage_values lane;
		double depth = view [ 4 ] + ( ( 1.0 - t ) * from.clip [ 2 ] / w0 + t * to.clip [ 2 ] / w1 ) * ( view [ 5 ] - view [ 4 ] );

		lane.position [ 0 ] = static_cast < float > ( x ) + 0.5f;
		lane.position [ 1 ] = static_cast < float > ( y ) + 0.5f;
		lane.position [ 2 ] = static_cast < float > ( depth );
		lane.position [ 3 ] = static_cast < float > ( inverse );

		for ( int32_t l = 0; l < PROCESSOR_LOCATIONS; l++ )
			for ( int32_t c = 0; c < 4; c++ )
				lane.locations [ l ] [ c ] = raster.flat [ l ] ? from.words [ l ] [ c ] : point.words [ l ] [ c ];

		if ( raster.has_pixel && !shade::processor_invoke ( raster.pixel_run, &lane, 1 ) ) {

			raster.failed = true;

			return;

		}

		if ( !lane.killed )
			reference_pixel_store ( raster, x, y, 0, lane, depth );

	}

}

void gpu::reference_draw_run ( reference_drawing& state, int32_t count, int32_t instances, int32_t first, int32_t first_instance, bool indexed, int32_t vertex_offset ) {

	if ( !state.in_pass || !state.pipeline || state.pipeline->compute || !state.pipeline->shaders [ 0 ] )
		return;

	reference_raster raster;
	const pipeline_desc& desc = state.pipeline->desc;
	const float* view = state.viewport;

	raster.state = &state;
	reference_bindings_fill ( state, raster.bound, raster.access );

	if ( !shade::processor_prepare ( raster.vertex_run, state.pipeline->shaders [ 0 ]->module, raster.bound ) )
		return;

	raster.has_pixel = state.pipeline->shaders [ 1 ] != nullptr;

	if ( raster.has_pixel ) {

		const shade::processor_module& pixel = state.pipeline->shaders [ 1 ]->module;

		if ( !shade::processor_prepare ( raster.pixel_run, pixel, raster.bound ) )
			return;

		for ( const shade::processor_variable& each : pixel.variables ) {

			if ( each.storage != SPIRV_STORAGE_INPUT || each.location < 0 || each.built >= 0 )
				continue;

			const shade::processor_type& shape = shade::processor_type_at ( pixel, each.type );
			int32_t slots = shape.kind == shade::processor_kind::MATRIX ? shape.columns : shape.kind == shade::processor_kind::ARRAY ? shape.count : 1;

			for ( int32_t s = 0; s < slots && each.location + s < PROCESSOR_LOCATIONS && raster.input_count < PROCESSOR_LOCATIONS; s++ ) {

				raster.inputs [ raster.input_count++ ] = each.location + s;
				raster.flat [ each.location + s ] = each.flat;

			}

		}

	}

	raster.limits [ 0 ] = stock::max ( stock::max ( state.pass.left, state.scissor [ 0 ] ), static_cast < int32_t > ( stock::floor ( view [ 0 ] ) ) );
	raster.limits [ 1 ] = stock::max ( stock::max ( state.pass.top, state.scissor [ 1 ] ), static_cast < int32_t > ( stock::floor ( view [ 1 ] ) ) );
	raster.limits [ 2 ] = stock::min ( stock::min ( state.pass.left + state.pass.width, state.scissor [ 0 ] + state.scissor [ 2 ] ), static_cast < int32_t > ( stock::ceil ( view [ 0 ] + view [ 2 ] ) ) );
	raster.limits [ 3 ] = stock::min ( stock::min ( state.pass.top + state.pass.height, state.scissor [ 1 ] + state.scissor [ 3 ] ), static_cast < int32_t > ( stock::ceil ( view [ 1 ] + view [ 3 ] ) ) );

	stock::list < reference_vertex > shaded;

	for ( int32_t instance = first_instance; instance < first_instance + instances && !raster.failed; instance++ ) {

		shaded.clear ( );
		shaded.reserve ( count );

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t index = first + i;

			if ( indexed ) {

				int64_t at = state.index_offset + static_cast < int64_t > ( first + i ) * ( state.wide ? 4 : 2 );
				uint32_t value = 0;

				if ( state.indices && at >= 0 && at + ( state.wide ? 4 : 2 ) <= state.indices->bytes.count ( ) )
					stock::bytes_copy ( &value, state.indices->bytes.data ( ) + at, state.wide ? 4 : 2 );

				index = static_cast < int32_t > ( value ) + vertex_offset;

			}

			reference_vertex made;

			if ( !reference_vertex_shade ( raster, index, instance, made ) ) {

				raster.failed = true;

				break;

			}

			shaded.push ( made );

		}

		int32_t total = shaded.count ( );

		switch ( desc.shape ) {

			case topology::TRIANGLES:
			case topology::TRIANGLE_STRIP: {

				bool strip = desc.shape == topology::TRIANGLE_STRIP;
				int32_t triangles = strip ? stock::max ( 0, total - 2 ) : total / 3;

				for ( int32_t t = 0; t < triangles && !raster.failed; t++ ) {

					int32_t at [ 3 ] = { strip ? t : t * 3, strip ? t + 1 + ( t & 1 ) : t * 3 + 1, strip ? t + 2 - ( t & 1 ) : t * 3 + 2 };
					reference_vertex corners [ 3 ] = { shaded [ at [ 0 ] ], shaded [ at [ 1 ] ], shaded [ at [ 2 ] ] };
					double turn = 0.0;

					turn += corners [ 0 ].clip [ 0 ] * ( corners [ 1 ].clip [ 1 ] * corners [ 2 ].clip [ 3 ] - corners [ 2 ].clip [ 1 ] * corners [ 1 ].clip [ 3 ] );
					turn -= corners [ 1 ].clip [ 0 ] * ( corners [ 0 ].clip [ 1 ] * corners [ 2 ].clip [ 3 ] - corners [ 2 ].clip [ 1 ] * corners [ 0 ].clip [ 3 ] );
					turn += corners [ 2 ].clip [ 0 ] * ( corners [ 0 ].clip [ 1 ] * corners [ 1 ].clip [ 3 ] - corners [ 1 ].clip [ 1 ] * corners [ 0 ].clip [ 3 ] );

					bool front = turn > 0.0;

					if ( ( desc.culling == cull::BACK && !front ) || ( desc.culling == cull::FRONT && front ) )
						continue;

					if ( desc.wireframe ) {

						for ( int32_t e = 0; e < 3; e++ )
							reference_line ( raster, corners [ e ], corners [ ( e + 1 ) % 3 ] );

						continue;

					}

					reference_vertex clipped [ REFERENCE_CLIPPED_MOST ];
					int32_t kept = reference_clip ( corners, clipped );

					for ( int32_t f = 1; f + 1 < kept && !raster.failed; f++ )
						reference_triangle ( raster, clipped [ 0 ], clipped [ f ], clipped [ f + 1 ], corners [ 0 ], front );

				}

				break;

			}

			case topology::LINES:
			case topology::LINE_STRIP: {

				bool strip = desc.shape == topology::LINE_STRIP;
				int32_t lines = strip ? stock::max ( 0, total - 1 ) : total / 2;

				for ( int32_t l = 0; l < lines && !raster.failed; l++ )
					reference_line ( raster, shaded [ strip ? l : l * 2 ], shaded [ strip ? l + 1 : l * 2 + 1 ] );

				break;

			}

			case topology::POINTS:

				for ( int32_t p = 0; p < total && !raster.failed; p++ )
					reference_point ( raster, shaded [ p ] );

				break;

		}

	}

}

void gpu::reference_dispatch_run ( reference_drawing& state, int32_t x, int32_t y, int32_t z ) {

	if ( !state.pipeline || !state.pipeline->compute || !state.pipeline->shaders [ 2 ] )
		return;

	shade::processor_bindings bound;
	stock::list < reference_picture_access > access;
	stock::text why;

	reference_bindings_fill ( state, bound, access );
	shade::processor_dispatch ( state.pipeline->shaders [ 2 ]->module, bound, x, y, z, why );

}