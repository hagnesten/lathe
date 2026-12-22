#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/dxf/tags/tags.h"
#include "models/gathering/gathering.h"

#define DXF_DEPTH_MOST 16
#define DXF_CORNERS_MOST 33554432
#define DXF_COPIES_MOST 1048576
#define DXF_WORK_MOST 268435456ll
#define DXF_BY_BLOCK 0
#define DXF_BY_LAYER 256
#define DXF_TRUE_COLOR 0x1000000
#define DXF_FAR_AWAY 10000.0
#define DXF_ARC_STEP 0.1308996938995747
#define DXF_MESH_CLOSED_ALONG 1
#define DXF_MESH_FITTED 4
#define DXF_MESH_GRID 16
#define DXF_MESH_CLOSED_ACROSS 32
#define DXF_MESH_FACES 64

namespace models {

	struct dxf_point {

		double x = 0.0;
		double y = 0.0;
		double z = 0.0;

	};

	struct dxf_frame {

		dxf_point along = { 1.0, 0.0, 0.0 };
		dxf_point across = { 0.0, 1.0, 0.0 };
		dxf_point up = { 0.0, 0.0, 1.0 };
		dxf_point origin;

	};

	struct dxf_layer {

		stock::text name;
		int32_t color = 7;
		bool hidden = false;

	};

	struct dxf_block {

		stock::text name;
		dxf_point base;
		int32_t first = 0;
		int32_t end = 0;

	};

	struct dxf_face {

		int32_t first = 0;
		int32_t count = 0;
		int32_t look = 0;

	};

	struct dxf_place {

		dxf_frame frame;
		stock::text layer;
		int32_t color = 7;
		int32_t depth = 0;

	};

	struct dxf_entity {

		int32_t first = 0;
		int32_t end = 0;
		dxf_point points [ 4 ];
		dxf_point facing = { 0.0, 0.0, 1.0 };
		stock::text layer;
		int32_t color = DXF_BY_LAYER;
		double thick = 0.0;
		double sizes [ 6 ] = { 0.0, 1.0, 1.0, 1.0, 0.0, 0.0 };
		double turn = 0.0;
		double turn_end = 0.0;
		int32_t numbers [ 5 ] = { };
		int32_t look = 0;
		int32_t shade = 7;

	};

	struct dxf_drawing {

		dxf_document from;
		gathering shape;
		stock::list < dxf_layer > layers;
		stock::list < dxf_block > blocks;
		stock::list < dxf_point > corners;
		stock::list < dxf_face > faces;
		double unit = 1.0;
		int64_t work = 0;
		int32_t copies = 0;
		stock::text last_layer;
		int32_t last_color = -1;
		int32_t last_block_color = -1;
		int32_t last_look = 0;
		int32_t last_shade = 7;
		bool last_shown = false;
		bool solids = false;

	};

	bool dxf_load ( const stock::text& path, model& out, stock::text& why );

	bool dxf_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why );

	dxf_point dxf_add ( const dxf_point& a, const dxf_point& b, double by );

	dxf_point dxf_cross ( const dxf_point& a, const dxf_point& b );

	dxf_point dxf_unit ( const dxf_point& a );

	dxf_point dxf_placed ( const dxf_frame& frame, const dxf_point& point );

	dxf_frame dxf_inside ( const dxf_frame& outer, const dxf_frame& inner );

	dxf_frame dxf_facing ( const dxf_point& up );

	void dxf_color ( int32_t color, float* out );

	double dxf_unit_of ( int32_t code );

	int32_t dxf_next ( const dxf_drawing& in, int32_t at );

	void dxf_header ( dxf_drawing& in, int32_t at, int32_t end );

	void dxf_layers ( dxf_drawing& in, int32_t at, int32_t end );

	void dxf_blocks ( dxf_drawing& in, int32_t at, int32_t end );

	int32_t dxf_layer_find ( const dxf_drawing& in, const stock::text& name );

	void dxf_entity_read ( const dxf_drawing& in, int32_t at, dxf_entity& out );

	bool dxf_look ( dxf_drawing& in, const dxf_place& place, dxf_entity& one );

	int32_t dxf_look_make ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one, bool& shown );

	bool dxf_face_add ( dxf_drawing& in, const dxf_place& place, int32_t look, const dxf_point* points, int32_t count );

	bool dxf_entities ( dxf_drawing& in, const dxf_place& place, int32_t at, int32_t end );

	bool dxf_insert ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one );

	bool dxf_solid ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one );

	bool dxf_wall ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one, const stock::list < dxf_point >& line, bool closed );

	void dxf_bend ( stock::list < dxf_point >& line, const dxf_point& to, double bulge );

	bool dxf_round ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one, bool whole );

	bool dxf_light_line ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one );

	bool dxf_polyline ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one, int32_t& next, int32_t end );

	bool dxf_grid ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one, const stock::list < dxf_point >& points );

	bool dxf_mesh ( dxf_drawing& in, const dxf_place& place, const dxf_entity& one );

	bool dxf_build ( dxf_drawing& in, model& out, stock::text& why );

}