#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "world/links/transforms/transforms.h"
#include "graphics/meshes/meshes.h"

#define HANDLING_ARM 96.0f
#define HANDLING_REACH 8.0f
#define HANDLING_ROD 0.022f
#define HANDLING_TIP 0.24f
#define HANDLING_TIP_WIDTH 0.1f
#define HANDLING_KNOB 0.12f
#define HANDLING_SIDE_KNOB 11.0f
#define HANDLING_SIDE_LEAST 4.0f
#define HANDLING_SIDE_PART 0.16f
#define HANDLING_SIDE_BEHIND 0.35f
#define HANDLING_MIDDLE 0.1f
#define HANDLING_SQUARE 0.24f
#define HANDLING_SQUARE_AT 0.22f
#define HANDLING_GAP 0.14f
#define HANDLING_RING_STEPS 72
#define HANDLING_TURN_SNAP 15.0
#define HANDLING_MOVE_SNAP 0.5
#define HANDLING_SIZE_SNAP 0.25
#define HANDLING_SLOW 0.1f
#define HANDLING_SIZE_LEAST 0.001f
#define HANDLING_NEAREST 0.05f
#define HANDLING_FLAT 1.0e-6f

namespace workshop {

	enum class handle_tool : uint8_t {

		MOVE,
		TURN,
		SIZE,
		SIDES

	};

	enum class handle_part : uint8_t {

		NONE,
		X,
		Y,
		Z,
		YZ,
		ZX,
		XY,
		ALL,
		X_BACK,
		Y_BACK,
		Z_BACK

	};

	struct handle_box {

		stock::vector3 low = { -0.5f, -0.5f, -0.5f };
		stock::vector3 high = { 0.5f, 0.5f, 0.5f };

	};

	struct handle_view {

		double eye [ 3 ] = { 0.0, 0.0, 0.0 };
		float view_projection [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		stock::vector3 forward = { 0.0f, 0.0f, -1.0f };
		stock::vector3 right = { 1.0f, 0.0f, 0.0f };
		stock::vector3 above = { 0.0f, 1.0f, 0.0f };
		float spread = 1.0f;
		float x = 0.0f;
		float y = 0.0f;
		float width = 1.0f;
		float height = 1.0f;

	};

	struct handle_choice {

		handle_tool tool = handle_tool::MOVE;
		bool frame = false;
		bool own = false;
		bool snap = false;
		bool cuts = true;
		bool notes = true;
		double move_step = HANDLING_MOVE_SNAP;
		double turn_step = HANDLING_TURN_SNAP;
		double size_step = HANDLING_SIZE_SNAP;

	};

	struct handle_drag {

		uint64_t id = 0;
		handle_part part = handle_part::NONE;
		handle_tool tool = handle_tool::MOVE;
		double center [ 3 ] = { 0.0, 0.0, 0.0 };
		double grabbed [ 3 ] = { 0.0, 0.0, 0.0 };
		world::placed_transform local;
		stock::quaternion turned;
		stock::quaternion parent_turn;
		stock::quaternion frame;
		stock::vector3 parent_scale = { 1.0f, 1.0f, 1.0f };
		float last_angle = 0.0f;
		float swept = 0.0f;
		float from_x = 0.0f;
		float from_y = 0.0f;
		float hand_x = 0.0f;
		float hand_y = 0.0f;
		float seen_x = 0.0f;
		float seen_y = 0.0f;
		stock::vector3 corner;
		bool cornered = false;
		bool latched = false;
		bool joined = false;
		double latch [ 3 ] = { 0.0, 0.0, 0.0 };
		float amount [ 3 ] = { 0.0f, 0.0f, 0.0f };
		handle_box box;
		stock::vector3 scale = { 1.0f, 1.0f, 1.0f };
		bool moved = false;

	};

	bool handling_screen ( const handle_view& view, const double* at, float& sx, float& sy );

	float handling_arm ( const handle_view& view, const double* at );

	void handling_ray ( const handle_view& view, float px, float py, double* from, stock::vector3& toward );

	float handling_segment ( float px, float py, float ax, float ay, float bx, float by );

	stock::vector3 handling_axis ( int32_t index, const stock::quaternion& turn );

	int32_t handling_index ( handle_part part );

	stock::quaternion handling_frame ( handle_tool tool, bool own, const stock::quaternion& ground, const world::placed_transform& placed );

	bool handling_along ( handle_part part, int32_t axis );

	handle_part handling_line ( handle_part part );

	void handling_face ( const world::placed_transform& placed, const handle_box& box, handle_part part, double* out );

	handle_part handling_sides_hit ( const handle_view& view, const world::placed_transform& placed, const handle_box& box, float px, float py );

	bool handling_sides_faces ( const handle_view& view, const world::placed_transform& placed, const handle_box& box, handle_part part, handle_part across );

	float handling_sides_knob ( const handle_view& view, const world::placed_transform& placed, const handle_box& box );

	void handling_sides_draw ( const handle_view& view, const world::placed_transform& placed, const handle_box& box, handle_part hot, stock::list < graphics::mesh_item >& items );

	stock::vector3 handling_held ( handle_part part, const stock::quaternion& frame, stock::vector3 shift );

	void handling_offset ( const double* center, stock::vector3 way, float amount, double* out );

	float handling_side ( const handle_view& view, const double* center, stock::vector3 axis );

	handle_part handling_hit ( const handle_view& view, handle_tool tool, bool own, const stock::quaternion& ground, const world::placed_transform& placed, float px, float py );

	bool handling_inside ( const float* xs, const float* ys, float px, float py );

	bool handling_point ( const handle_view& view, handle_part part, const stock::quaternion& frame, const double* center, float px, float py, double* out );

	float handling_angle ( const handle_view& view, const double* center, float px, float py );

	void handling_draw ( const handle_view& view, handle_tool tool, bool own, const stock::quaternion& ground, const world::placed_transform& placed, handle_part hot, stock::list < graphics::mesh_item >& items, stock::list < graphics::mesh_line >& lines );

	void handling_rod ( const double* eye, const double* from, const double* to, float width, const float* color, graphics::solid shape, stock::list < graphics::mesh_item >& out );

	void handling_block ( const double* eye, const double* at, const stock::quaternion& turn, float size, const float* color, graphics::solid shape, stock::list < graphics::mesh_item >& out );

	void handling_ring ( const handle_view& view, const stock::quaternion& frame, const double* center, int32_t index, float arm, const float* color, stock::list < graphics::mesh_item >* items, stock::list < float >* screen );

	void handling_rim ( const handle_view& view, const double* center, float arm, stock::list < graphics::mesh_line >& lines );

	void handling_color ( handle_part part, handle_part hot, float alpha, float* out );

}