#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "animation/clips/clips.h"
#include "graphics/canvas/canvas.h"
#include "play/drawing/drawing.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"
#include "workshop/keyframes/keyframes.h"
#include "sdk/lathe/lathe.h"

#define DIRECTING_KINDS 9
#define DIRECTING_LANES 64
#define DIRECTING_LENGTH 10.0f
#define DIRECTING_PART 2.0f
#define DIRECTING_DEEP 8
#define DIRECTING_BEFORE 0.001f

namespace workshop {

	enum class directing_drag : uint8_t {

		NONE,
		SCRUB,
		MOVE,
		LEFT,
		RIGHT

	};

	struct directing_sheet {

		uint64_t scene = 0;
		float time = 0.0f;
		bool playing = false;
		bool posing = false;
		bool picture = true;
		double clock = 0.0;
		sheet_zoom near;
		float scroll = 0.0f;
		directing_drag drag = directing_drag::NONE;
		uint64_t part = 0;
		float from_x = 0.0f;
		float from_y = 0.0f;
		float start = 0.0f;
		float length = 0.0f;
		int32_t lane = 0;
		float next_start = 0.0f;
		float next_length = 0.0f;
		int32_t next_lane = 0;
		bool moved = false;
		graphics::scene_keep kept;

	};

	struct directed_part {

		world::entity one;
		lathe::cut_part part;
		float passed = 0.0f;
		bool within = false;

	};

	struct directed_clip {

		world::entity animator;
		animation::clip_data data;
		float time = 0.0f;

	};

	void directing_register ( action_registry& registry );

	bool directing_read ( const action_context& at, uint64_t id, world::entity& one, lathe::cutscene& out );

	void directing_open ( action_context& at, uint64_t id );

	void directing_to ( action_context& at, float time );

	void directing_pose ( action_context& at );

	void directing_gather ( const world::world& in, world::entity scene, float time, bool within, int32_t deep, stock::list < directed_part >& out );

	int32_t directing_camera ( const world::world& in, const stock::list < directed_part >& parts );

	bool directing_eye ( world::world& in, world::entity scene, float time, play::drawing_eye& out );

	float directing_span ( const world::world& in, world::entity scene, const lathe::cutscene& what );

	float directing_snap ( float time, float rate );

	int32_t directing_lane ( const world::world& in, world::entity scene, float start, float length );

	const char* directing_word ( uint32_t kind );

	const char* directing_label ( uint32_t kind );

	bool directing_scene_of ( action_context& at, const action_values& given, uint64_t& id, world::entity& one, lathe::cutscene& what, action_result& out );

	bool directing_make ( action_context& at, const action_values& given, action_result& out );

	bool directing_edit ( action_context& at, const action_values& given, action_result& out );

	bool directing_time ( action_context& at, const action_values& given, action_result& out );

	bool directing_play ( action_context& at, const action_values& given, action_result& out );

	bool directing_add ( action_context& at, const action_values& given, action_result& out );

	bool directing_place ( action_context& at, const action_values& given, action_result& out );

}