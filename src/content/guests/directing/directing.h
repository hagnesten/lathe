#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "animation/skeletal/machines/machines.h"
#include "content/guests/acting/acting.h"
#include "content/guests/casting/casting.h"
#include "content/guests/sheets/sheets.h"

#define DIRECTING_WHOLE 91
#define DIRECTING_SWAPPED 221
#define DIRECTING_STATE 1102
#define DIRECTING_STATES 1107
#define DIRECTING_MOVE 1101
#define DIRECTING_TREE 206
#define DIRECTING_MASK 319
#define DIRECTING_DEEPEST 16
#define DIRECTING_AIMS_MOST 64
#define DIRECTING_LATEST 0.95f
#define DIRECTING_SHAPES 13

namespace content {

	struct guest_aim {

		int32_t state = 0;
		stock::list < animation::machine_condition > conditions;

	};

	struct guest_scene {

		guest_troupe& troupe;
		const sheet& from;
		int32_t file = CENSUS_NONE;
		animation::machine& made;
		animation::machine_layer* layer = nullptr;
		stock::table < int64_t, int32_t > page_at;
		stock::table < int64_t, int32_t > state_at;
		stock::table < int64_t, int64_t > above;
		stock::table < int64_t, int64_t > home;
		stock::table < int64_t, guest_link > motions;
		stock::table < stock::text, bool > used;

	};

	void directing_gather ( guest_troupe& troupe, int32_t file );

	void directing_clips ( guest_troupe& troupe, int32_t file, stock::list < int32_t >& out );

	int32_t directing_source ( guest_troupe& troupe, int32_t file );

	void directing_machine ( guest_troupe& troupe, int32_t file, guest_play& out );

	bool directing_swapped ( guest_troupe& troupe, const sheet& from, animation::machine& out, stock::text& why );

	bool directing_whole ( guest_scene& scene, stock::text& why );

	void directing_parameters ( guest_scene& scene, int32_t node );

	void directing_used ( guest_scene& scene );

	void directing_layer ( guest_scene& scene, int32_t node, int32_t layers );

	void directing_states ( guest_scene& scene, int64_t machine, int64_t above, const stock::text& head, float x, float y, int32_t depth );

	void directing_state ( guest_scene& scene, int64_t id, int64_t machine, const stock::text& head, float x, float y );

	void directing_play ( guest_scene& scene, const guest_link& link, bool mirror, animation::machine_state& out );

	void directing_tree ( guest_scene& scene, int32_t node, bool mirror, animation::machine_state& out );

	int32_t directing_first ( guest_scene& scene, const guest_link& link, int32_t depth );

	void directing_moves ( guest_scene& scene, int64_t machine );

	void directing_move ( guest_scene& scene, int32_t from, int64_t machine, int32_t node );

	bool directing_targets ( guest_scene& scene, int32_t node, int64_t machine, const stock::list < animation::machine_condition >& before, int32_t depth, stock::list < guest_aim >& out );

	bool directing_enter ( guest_scene& scene, int64_t machine, const stock::list < animation::machine_condition >& before, int32_t depth, stock::list < guest_aim >& out );

	bool directing_leave ( guest_scene& scene, int64_t machine, const stock::list < animation::machine_condition >& before, int32_t depth, stock::list < guest_aim >& out );

	bool directing_conditions ( guest_scene& scene, int32_t node, stock::list < animation::machine_condition >& out );

	void directing_mask ( guest_scene& scene, const guest_link& link );

	bool directing_mask_body ( const guest_player& player, const stock::text& letters, stock::list < stock::text >& out, bool& whole );

	const guest_player* directing_player ( const guest_scene& scene );

	void directing_cues ( guest_scene& scene );

	void directing_note ( guest_scene& scene, const char* what );

	int32_t directing_node ( const guest_scene& scene, int64_t id, int32_t type );

	bool directing_dropped ( const guest_scene& scene, int32_t node );

}