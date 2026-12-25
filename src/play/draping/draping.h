#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "world/world/world.h"
#include "physics/geometry/frames/frames.h"
#include "physics/soft/forms/forms.h"
#include "physics/soft/softness/softness.h"
#include "physics/soft/tearing/tearing.h"
#include "play/forming/forming.h"
#include "play/mixing/mixing.h"
#include "world/links/transforms/transforms.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"

#define DRAPING_HEAD_BYTES 88
#define DRAPING_HOLD_BYTES 24
#define DRAPING_CELLS_MOST 255
#define DRAPING_SMALLEST 0.001f
#define DRAPING_LIGHTEST 0.001f
#define DRAPING_RATE_LEAST 30.0f
#define DRAPING_RATE_MOST 3840.0f
#define DRAPING_JUMP 250.0f
#define DRAPING_NUDGE 0.001f
#define DRAPING_TURNED 0.99999f
#define DRAPING_SKIN 0.005f
#define DRAPING_SETTLE_STEPS 20
#define DRAPING_SETTLE_STEP 0.1f
#define DRAPING_SETTLE_RATE 120.0f
#define DRAPING_SETTLE_DAMPING 6.0f

namespace play {

	struct drape_head {

		uint64_t key = 0;
		uint64_t shape = 0;
		uint64_t set = 0;
		stock::vector3 position;
		stock::quaternion rotation;
		int32_t count = 0;
		int32_t holds = 0;
		float quiet = 0.0f;
		int32_t splits = 0;
		int32_t tears = 0;
		stock::vector3 from;
		int32_t spare = 0;

	};

	struct drape_hold {

		uint64_t pin = 0;
		int32_t point = 0;
		stock::vector3 at;

	};

	struct drape {

		drape_head head;
		stock::list < drape_hold > holds;
		physics::soft_rips rips;
		physics::soft_state state;
		stock::vector3 block;

	};

	struct drape_pin {

		world::entity cloth;
		uint64_t key = 0;
		physics::far_pose place;
		float radius = 0.0f;

	};

	struct drape_soft {

		forming_weave want;
		const char* model = "";
		const char* picture = "";
		const char* material = "";
		stock::vector4 color;
		float metal = 0.0f;
		float rough = 0.0f;
		float strength = 0.0f;
		uint32_t hold = lathe::CLOTH_LOOSE;
		physics::soft_rule rule;
		uint64_t mark = 0;

	};

	struct drape_work {

		world::entity one;
		stock::shared < physics::soft_form > form;
		physics::soft_rule rule;
		stock::list < physics::soft_pin > pins;
		physics::soft_run run;
		bool taken = false;
		uint64_t mark = 0;
		float strength = 0.0f;
		physics::far_pose fit;

	};

	struct drape_tick {

		stock::list < drape > now;
		stock::list < drape_work > work;
		bool any = false;

	};

	void draping_ready ( world::world& in, shared_space& of, float step, int64_t tick, stock::list < drape >& before, drape_tick& out );

	void draping_items ( drape_tick& from, float step, stock::list < mix_item >& out );

	void draping_end ( world::world& in, shared_space& of, float step, jobs::pool* workers, drape_tick& from );

	void draping_gather ( const world::world& in, stock::list < world::entity >& out );

	bool draping_soft ( const world::world& in, world::entity one );

	bool draping_told ( const world::world& in, world::entity one );

	bool draping_same ( uint64_t key, const drape& of, forming_cloth& cloth );

	void draping_look_up ( const world::world& in, world::entity one, drape_soft& out );

	void draping_cloth ( const world::world& in, const lathe::cloth_3d& from, drape_soft& out );

	void draping_body ( const world::world& in, const lathe::soft_body_3d& from, drape_soft& out );

	void draping_hair ( const world::world& in, const lathe::hair_3d& from, drape_soft& out );

	world::entity draping_character ( const world::world& in, world::entity one, int32_t& joint );

	bool draping_joint ( const world::world& in, world::entity within, world::entity one, world::placed_transform& out );

	void draping_guards ( const world::world& in, world::entity within, world::entity one, const physics::far_pose& head, float reach, stock::list < physics::soft_guard >& out );

	void draping_ride ( const physics::soft_rule& rule, physics::soft_state& of );

	physics::far_pose draping_place ( const world::world& in, world::entity within, world::entity one );

	void draping_pins ( const world::world& in, stock::list < drape_pin >& out );

	int32_t draping_edges ( const drape_soft& what, const forming_cloth& cloth );

	bool draping_edge ( const drape_soft& what, int32_t point );

	bool draping_held ( const drape_soft& what, const forming_cloth& cloth, int32_t point );

	void draping_settle ( const physics::space& in, const physics::soft_form& form, physics::soft_rule rule, const stock::list < physics::soft_pin >& pins, physics::soft_state& of );

	void draping_hold ( const forming_cloth& cloth, const drape_soft& what, const physics::far_pose& at, world::entity one, const stock::list < drape_pin >& pins, drape& of, stock::list < physics::soft_pin >& out );

	void draping_catch ( const drape_pin& pin, drape& of );

	bool draping_moved ( const physics::pose& from, const physics::pose& to, bool body, float step );

	void draping_carry ( const physics::far_pose& to, drape& of );

	void draping_follow ( world::world& in, world::entity one, const physics::far_pose& to );

	void draping_read ( const world::world& in, stock::list < drape >& out );

	void draping_save ( world::world& in, const stock::list < drape >& from );

	int32_t draping_bytes ( const drape_head& head );

	bool draping_find ( const world::world& in, uint64_t key, int32_t& at, drape_head& head );

	bool draping_lift ( const world::world& in, world::entity one, stock::list < uint8_t >& out );

	void draping_lay ( world::world& in, const stock::list < uint8_t >& from );

	stock::vector3 draping_speed ( const stock::list < uint8_t >& of );

	void draping_hasten ( stock::list < uint8_t >& of, stock::vector3 to );

	bool draping_shown ( const world::world& in, world::entity one, const stock::list < drape >& all, forming_cloth& cloth, stock::list < stock::vector3 >& points, stock::vector3& block );

}