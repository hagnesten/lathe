#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "graphics/meshes/meshes.h"
#include "workshop/handling/handling.h"
#include "workshop/landscaping/landscaping.h"
#include "workshop/shell/shell.h"

#define LANDSCAPING_VIEW_NUMBER 52.0f
#define LANDSCAPING_VIEW_DRAG 0.1
#define LANDSCAPING_VIEW_FINE 0.01
#define LANDSCAPING_VIEW_PACE 8.0f
#define LANDSCAPING_VIEW_FIRST 0.016
#define LANDSCAPING_VIEW_LONGEST 0.1
#define LANDSCAPING_VIEW_AGAIN 0.15
#define LANDSCAPING_VIEW_SIDES 64

namespace workshop {

	world::entity views_landscaping_ground ( const shell& made, const world::world& in );

	bool views_landscaping_shown ( const world::world& in, world::entity one );

	bool views_landscaping_box ( const world::world& in, world::entity one, world::placed_transform& out );

	bool views_landscaping_met ( const world::world& in, world::entity one, const double* from, const float* toward, float& distance );

	bool views_landscaping_scene ( const shell& made, const world::world& in );

	bool views_landscaping_aim ( ground_brush& brush, const landscape_place& place, const handle_view& view, float x, float y );

	bool views_landscaping_begin ( shell& made, const world::world& in, const landscape_place& place );

	void views_landscaping_stroke ( shell& made, const landscape_place& place );

	bool views_landscaping_input ( shell& made, const handle_view& view, bool over );

	void views_landscaping_finish ( shell& made );

	void views_landscaping_draw ( const shell& made, const world::world& in, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	bool views_landscaping_tools ( shell& made, float x, float y );

}