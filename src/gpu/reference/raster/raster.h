#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/reference/commands/commands.h"
#include "shade/processor/state/state.h"

#define REFERENCE_SUBPIXEL 256
#define REFERENCE_CLIPPED_MOST 9
#define REFERENCE_SAMPLES_MOST 8
#define REFERENCE_SPLIT_LEAST 64

namespace gpu {

	extern const uint8_t reference_sample_places [ 4 ] [ REFERENCE_SAMPLES_MOST ] [ 2 ];

	struct reference_vertex {

		double clip [ 4 ] = { };
		uint32_t words [ PROCESSOR_LOCATIONS ] [ 4 ] = { };

	};

	struct reference_corner {

		int64_t x = 0;
		int64_t y = 0;
		double depth = 0.0;
		double inverse_w = 0.0;
		const reference_vertex* source = nullptr;

	};

	struct reference_picture_access {

		reference_view* view = nullptr;

	};

	struct reference_raster {

		reference_drawing* state = nullptr;
		shade::processor_bindings bound;
		stock::list < reference_picture_access > access;
		shade::processor_run vertex_run;
		shade::processor_run pixel_run;
		stock::list < shade::processor_run > beside;
		bool has_pixel = false;
		int32_t inputs [ PROCESSOR_LOCATIONS ] = { };
		int32_t input_count = 0;
		bool flat [ PROCESSOR_LOCATIONS ] = { };
		int32_t limits [ 4 ] = { };
		bool failed = false;

	};

	struct reference_spread {

		reference_corner corners [ 3 ];
		const reference_vertex* provoking = nullptr;
		int64_t area = 0;
		int32_t limits [ 4 ] = { };
		bool top_left [ 3 ] = { };
		bool front = false;
		double depth_across = 0.0;
		double depth_down = 0.0;

	};

	void reference_pass_start (reference_drawing& state );

	void reference_pass_resolve ( const pass_native& pass );

	void reference_view_resolve ( const target_native& from, bool first_only );

	void reference_block_read ( format which, const uint8_t* from, int32_t pixel, clear_value& out );

	void reference_texel_read ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* texel );

	void reference_texel_write ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, const uint32_t* texel );

	void reference_filter_of ( const sampler_desc& desc, shade::processor_filter& into );

	shade::processor_picture reference_picture_of ( int32_t set, int32_t slot, reference_picture_access& entry );

	void reference_bindings_fill ( reference_drawing& state, shade::processor_bindings& into, stock::list < reference_picture_access >& access );

	void reference_attribute_read ( vertex_format kind, const uint8_t* bytes, int64_t room, uint32_t* out );

	bool reference_vertex_shade ( reference_raster& raster, int32_t index, int32_t instance, reference_vertex& out );

	reference_vertex reference_vertex_between ( const reference_vertex& a, const reference_vertex& b, double t );

	int32_t reference_clip ( const reference_vertex* corners, reference_vertex* out );

	bool reference_depth_passes ( compare operation, float fragment, float stored );

	float reference_blend_factor ( blend_factor factor, const float* source, const float* target, int32_t channel );

	void reference_pixel_store ( reference_raster& raster, int32_t x, int32_t y, int32_t sample, const shade::processor_stage_values& lane, double depth );

	int64_t reference_edge ( const reference_spread& spread, int32_t e, int64_t px, int64_t py );

	bool reference_quads ( reference_raster& raster, const reference_spread& spread, shade::processor_run& run, int32_t qy );

	bool reference_split ( reference_raster& raster, const reference_spread& spread );

	void reference_triangle (reference_raster& raster, const reference_vertex& a, const reference_vertex& b, const reference_vertex& c, const reference_vertex& provoking, bool front );

	void reference_band ( reference_raster& raster, const reference_vertex& from, const reference_vertex& to, double across_x, double across_y );

	void reference_point ( reference_raster& raster, const reference_vertex& at );

	void reference_line ( reference_raster& raster, const reference_vertex& from, const reference_vertex& to );

	void reference_draw_run ( reference_drawing& state, int32_t count, int32_t instances, int32_t first, int32_t first_instance, bool indexed, int32_t vertex_offset );

	void reference_dispatch_run ( reference_drawing& state, int32_t x, int32_t y, int32_t z );

}