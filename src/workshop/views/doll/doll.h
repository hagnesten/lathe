#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "animation/skeletal/ragdolls/ragdolls.h"
#include "animation/skeletal/shelf/shelf.h"
#include "graphics/meshes/meshes.h"
#include "play/doll_lines/doll_lines.h"
#include "workshop/handling/handling.h"
#include "workshop/shell/shell.h"

#define DOLL_LABEL 88.0f
#define DOLL_FIELD 64.0f
#define DOLL_PARTS 260.0f
#define DOLL_PARTS_NARROW 150.0f
#define DOLL_KIND 36.0f
#define DOLL_MASS 52.0f
#define DOLL_NARROW 600.0f
#define DOLL_FOCUS_REACH 3.0f
#define DOLL_NOTE 420.0f
#define DOLL_KNOB 9.0f
#define DOLL_KEYS 7300

namespace workshop {

	struct doll_field {

		const char* label = "";
		const char* name = "";
		int32_t numbers = 1;
		double step = 0.01;
		int32_t decimals = 2;
		bool angle = false;
		float* value = nullptr;

	};

	struct doll_scene {

		const animation::shelf_model* model = nullptr;
		animation::ragdoll_plan plan;
		play::doll_sketch at;
		uint64_t id = 0;
		int32_t part = -1;

	};

	void views_doll ( shell& made, world::entity one, const animation::shelf_model& model, stock::text& wanted );

	void views_doll_parts ( shell& made, const animation::shelf_model& model, const animation::ragdoll_plan& plan, bool narrow );

	void views_doll_part ( shell& made, uint64_t id, const animation::shelf_model& model, const animation::ragdoll_part& part, bool narrow, stock::text& wanted );

	bool views_doll_numbers ( shell& made, const doll_field& field, int32_t row, bool narrow, bool& trying );

	void views_doll_more ( shell& made, uint64_t id, const animation::shelf_model& model, const animation::ragdoll_plan& plan, stock::text& wanted );

	stock::text views_doll_line ( const shell& made, const char* action, uint64_t id, const animation::shelf_model& model, int32_t joint );

	bool views_doll_scene ( const shell& made, const world::world& in, doll_scene& out );

	void views_doll_focus ( const shell& made, const world::world& in, stock::vector3d& middle, float& reach );

	bool views_doll_draw ( const shell& made, const world::world& in, const handle_view& view, stock::list < graphics::mesh_line >& out );

	void views_doll_knobs ( const doll_scene& shown, const handle_view& view, stock::vector3d* out );

	int32_t views_doll_under ( const doll_scene& shown, const handle_view& view, float px, float py );

	bool views_doll_drag ( shell& made, const world::world& in, const handle_view& view, bool started );

	void views_doll_drop ( shell& made, const doll_scene& shown );

}