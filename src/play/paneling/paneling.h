#pragma once

#include "code/live/screen/screen.h"
#include "gui/game/stage/stage.h"
#include "graphics/meshes/meshes.h"
#include "sdk/lathe/lathe.h"
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/positions/positions.h"
#include "stock/math/vectors/vectors.h"
#include "stock/threading/atomic/atomic.h"
#include "world/links/transforms/transforms.h"
#include "world/world/world.h"

#define PANELING_MOST 12
#define PANELING_FACES 0x8000u
#define PANELING_FACE_STEP 64u
#define PANELING_FACE_SPANS 512u
#define PANELING_SIDE_LEAST 8
#define PANELING_SIDE_MOST 4096
#define PANELING_FLAT 0.001f
#define PANELING_BEND_MOST 350.0f
#define PANELING_COLUMN 0.08f
#define PANELING_COLUMNS_LEAST 4
#define PANELING_BEFORE 0.02f
#define PANELING_KEPT_NANOSECONDS 5000000000ll
#define PANELING_GAME_NANOSECONDS 250000000ll
#define PANELING_THIN 0.01f

namespace play {

	struct panel_form {

		world::entity one;
		world::placed_transform placed;
		float width = 1.0f;
		float height = 1.0f;
		float bend = 0.0f;
		float reach = 0.0f;
		int32_t across = PANELING_SIDE_LEAST;
		int32_t down = PANELING_SIDE_LEAST;
		bool lit = false;
		bool clicks = true;

	};

	struct panel_ray {

		stock::vector3d from;
		stock::vector3 way;
		bool on = false;
		bool down = false;
		float wheel = 0.0f;

	};

	struct panel_met {

		float x = 0.0f;
		float y = 0.0f;
		float distance = 0.0f;

	};

	struct panel_slot {

		const world::world* in = nullptr;
		const graphics::canvas* paint = nullptr;
		world::entity one;
		gui::stage stage;
		int64_t used = 0;
		int64_t played = 0;
		bool armed = false;

	};

	struct paneling_hold {

		stock::spin guard;
		stock::list < panel_slot* >* open = nullptr;
		uint32_t faces = 0;

	};

	extern paneling_hold paneling_now;

	void paneling_close ( );

	stock::name paneling_name ( const world::world& in, world::entity one );

	bool paneling_read ( const world::world& in, world::entity one, panel_form& out );

	stock::vector3 paneling_point ( const panel_form& of, float across, stock::vector3& normal );

	bool paneling_meet ( const panel_form& of, const panel_ray& ray, panel_met& out );

	bool paneling_box ( const world::world& in, world::entity one, world::placed_transform& placed );

	void paneling_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

	void paneling_aim ( world::world& in, const gui::stage& main, float width, float height, panel_ray& out );

	bool paneling_hidden ( world::world& in, const panel_ray& ray, world::entity one, float distance );

	panel_slot* paneling_slot ( const world::world& in, world::entity one, int64_t now );

	void paneling_dress ( gui::stage& stage, const gui::stage& main, int64_t now );

	void paneling_draw ( const code::module_output& output, world::world& in, const code::live_screen& screen, const gui::stage& main, const panel_form& of, panel_slot& slot, float wheel );

	void paneling_show ( const code::module_output& output, world::world& in, const code::live_screen& screen, gui::stage& main, const panel_ray& ray, const stock::vector3d& eye, bool plays );

	void paneling_play ( const code::module_output& output, world::world& in, const code::live_screen& screen, float width, float height );

}