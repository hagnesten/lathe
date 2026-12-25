#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/matrices/matrices.h"
#include "stock/strings/text/text.h"
#include "models/alembic/archive/archive.h"
#include "models/forms/surfaces/surfaces.h"
#include "models/forms/trimming/trimming.h"
#include "models/gathering/gathering.h"
#include "models/model/model.h"
#include "models/strands/strands.h"

#define ALEMBIC_FRAMES_MOST 256
#define ALEMBIC_MOVED_MOST 268435456ll
#define ALEMBIC_STILL 0.0000001f

namespace models {

	struct alembic_values {

		stock::list < float > values;
		stock::list < int32_t > indices;
		bool corners = false;
		bool points = false;

		int32_t at ( int32_t point, int32_t corner ) const;

	};

	struct alembic_mesh {

		int32_t object = -1;
		int32_t node = -1;
		archive_property points;
		archive_property normals;
		stock::list < int32_t > frames;
		stock::list < float > times;
		stock::list < float > widths;
		strand_plan plan;
		form_quilt patch;
		stock::list < form_spot > spots;
		bool strands = false;
		bool patched = false;

	};

	struct alembic_scene {

		archive from;
		gathering shape;
		stock::list < int32_t > node_of;
		stock::list < stock::list < archive_property > > steps;
		stock::list < alembic_mesh > meshes;
		double start = 0.0;
		double end = 0.0;
		bool moves = false;

	};

	bool alembic_load ( const stock::text& path, model& out, stock::text& why );

	bool alembic_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why );

	bool alembic_nodes ( alembic_scene& in, model& out );

	bool alembic_local ( archive& from, const stock::list < archive_property >& values, int32_t sample, stock::matrix4& out );

	stock::matrix4 alembic_step ( int32_t kind, const double* values );

	int32_t alembic_step_size ( int32_t kind );

	void alembic_span ( alembic_scene& in, const archive_property& one );

	bool alembic_inner ( archive& from, const archive_object& object, const char* name, stock::list < archive_property >& out );

	bool alembic_values_read ( archive& from, const stock::list < archive_property >& geometry, const char* name, int32_t width, int32_t sample, alembic_values& out );

	bool alembic_build ( alembic_scene& in, int32_t object, model& out );

	bool alembic_strand ( const stock::text& schema );

	bool alembic_strands ( alembic_scene& in, int32_t object, model& out );

	bool alembic_strands_kind ( archive& from, const stock::list < archive_property >& geometry, strand_set& out );

	bool alembic_strands_even ( archive& from, strand_set& out );

	bool alembic_strands_still ( archive& from, const archive_property& points );

	bool alembic_looks ( alembic_scene& in, int32_t object, int32_t count, stock::list < int32_t >& looks );

	bool alembic_frames ( alembic_scene& in, alembic_mesh& mesh, int32_t base, const stock::list < int32_t >& normal_of, model& out );

	void alembic_bends ( const model& in, int32_t first_index, int32_t index_count, int32_t base, const stock::list < int32_t >& point_of, const stock::list < stock::vector3 >& places, stock::list < stock::vector3 >& out );

	bool alembic_clip ( alembic_scene& in, model& out );

}