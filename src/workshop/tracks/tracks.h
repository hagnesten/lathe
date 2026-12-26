#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "sdk/lathe/lathe.h"

#define TRACKS_FINE 24
#define TRACKS_STEPS_MOST 4096
#define TRACKS_VERTICES_MOST 2000000
#define TRACKS_ACROSS 4

namespace workshop {

	struct track_step {

		stock::vector3 at;
		stock::vector3 along = { 1.0f, 0.0f, 0.0f };
		stock::vector3 side = { 0.0f, 0.0f, 1.0f };
		stock::vector3 up = { 0.0f, 1.0f, 0.0f };
		float far = 0.0f;

	};

	struct track_line {

		stock::list < stock::vector3 > points;
		stock::list < float > fars;
		float length = 0.0f;
		bool closed = false;

	};

	struct track_rise {

		void* self = nullptr;
		bool ( *height ) ( void* self, stock::vector3& point, float lift ) = nullptr;

	};

	void tracks_line ( const lathe::path_3d& path, track_line& out );

	track_step tracks_at ( const track_line& line, float far, bool upright );

	int32_t tracks_count ( float length, float spacing );

	void tracks_strip ( const track_line& line, const lathe::path_3d& path, const track_rise& rise, models::model& out );

	bool tracks_bend ( const track_line& line, const lathe::path_3d& path, const track_rise& rise, const models::model& from, models::model& out, stock::text& why );

	void tracks_vertex ( models::model& into, stock::vector3 at, stock::vector3 normal, float u, float v );

}