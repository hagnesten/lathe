#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "models/forms/carving/carving.h"
#include "models/forms/weaving/weaving.h"
#include "models/records/records.h"
#include "models/model/model.h"

#define IFC_COLORS_MOST 65536
#define IFC_DEPTH_MOST 64
#define IFC_ROUND_STEPS 32
#define IFC_CARVED_MOST 20000
#define IFC_LINE_MOST 65536

namespace models {

	struct ifc_solid {

		form_mesh mesh;
		stock::list < int32_t > faces;
		stock::list < int32_t > looks;
		int32_t look = FORM_NO_LOOK;

	};

	struct ifc_scene {

		record_file file;
		form_weave weave;
		stock::table < int32_t, int32_t > looks;
		stock::table < int32_t, int32_t > coats;
		stock::table < int32_t, int32_t > maps;
		stock::table < int32_t, stock::list < int32_t > > openings;
		stock::table < int32_t, stock::list < int32_t > > inside;
		stock::table < int32_t, bool > placed;
		double degree = 1.0;
		int64_t faces = 0;
		int64_t missed = 0;
		int64_t sheets = 0;
		int64_t uncut = 0;
		stock::text why;

	};

	bool ifc_load ( const stock::text& path, model& out, stock::text& why );

	bool ifc_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why );

	double ifc_size ( const ifc_scene& in, int32_t unit, int32_t depth );

	void ifc_units ( ifc_scene& in );

	bool ifc_color ( const ifc_scene& in, int32_t value, int32_t depth, float* out );

	void ifc_looks ( ifc_scene& in );

	void ifc_colored ( ifc_scene& in, int32_t part, ifc_solid& solid );

	bool ifc_solid_add ( ifc_scene& in, form_shape& shape, const ifc_solid& solid );

	void ifc_links ( ifc_scene& in );

	void ifc_link ( stock::table < int32_t, stock::list < int32_t > >& into, int32_t from, int32_t to );

	int32_t ifc_look ( const ifc_scene& in, int32_t part, int32_t fallback );

	bool ifc_point ( const ifc_scene& in, int32_t part, form_point& out );

	form_frame ifc_frame ( const ifc_scene& in, int32_t part );

	form_frame ifc_place ( const ifc_scene& in, int32_t part, int32_t depth );

	form_frame ifc_operator ( const ifc_scene& in, int32_t part );

	void ifc_round ( const form_frame& frame, double wide, double tall, double first, double last, stock::list < form_point >& out );

	bool ifc_line ( const ifc_scene& in, int32_t part, int32_t depth, stock::list < form_point >& out );

	bool ifc_line_trimmed ( const ifc_scene& in, int32_t part, int32_t depth, stock::list < form_point >& out );

	bool ifc_line_indexed ( const ifc_scene& in, int32_t part, stock::list < form_point >& out );

	void ifc_arc ( const form_point& a, const form_point& b, const form_point& c, stock::list < form_point >& out );

	bool ifc_profile ( const ifc_scene& in, int32_t part, int32_t depth, stock::list < form_ring >& out );

	bool ifc_profile_steel ( const ifc_scene& in, int32_t part, form_ring& out );

	void ifc_ring_close ( form_ring& ring );

	bool ifc_drawn ( const ifc_scene& in, int32_t part, form_mesh& out );

	bool ifc_turned ( const ifc_scene& in, int32_t part, form_mesh& out );

	bool ifc_pipe ( const ifc_scene& in, int32_t part, form_mesh& out );

	void ifc_walls ( const stock::list < form_ring >& from, const stock::list < form_ring >& to, form_mesh& out );

	void ifc_mesh_add ( form_mesh& into, const form_mesh& from );

	void ifc_mesh_place ( form_mesh& mesh, const form_frame& frame );

	void ifc_mesh_flat ( form_mesh& out, const form_point* points, int32_t count );

	double ifc_mesh_volume ( const form_mesh& mesh );

	bool ifc_shell ( ifc_scene& in, int32_t part, form_mesh& out );

	bool ifc_triangles ( const ifc_scene& in, int32_t part, form_mesh& out, stock::list < int32_t >& faces );

	bool ifc_polygons ( const ifc_scene& in, int32_t part, form_mesh& out, stock::list < int32_t >& faces );

	bool ifc_item ( ifc_scene& in, int32_t part, int32_t look, int32_t depth, stock::list < ifc_solid >& out );

	bool ifc_boolean ( ifc_scene& in, int32_t part, int32_t look, int32_t depth, stock::list < ifc_solid >& out );

	bool ifc_half ( ifc_scene& in, int32_t part, form_mesh& from );

	bool ifc_shape ( ifc_scene& in, int32_t product, int32_t look, stock::list < ifc_solid >& out );

	bool ifc_product ( ifc_scene& in, int32_t product, int32_t parent, int32_t depth );

	bool ifc_hidden ( const ifc_scene& in, int32_t product );

}