#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"
#include "animation/skeletal/faces/faces.h"
#include "models/model/model.h"

#define FACES_TEST_CLIPS 2

namespace tests {

	int32_t faces_node ( models::model& into, const char* name, int32_t parent, stock::vector3 at, float turned = 0.0f );

	void faces_morph ( models::model& into, int32_t node, const char* name );

	void faces_weights_clip ( models::model& into, int32_t node, const char* name, const stock::list < float >& half );

	void faces_actor ( models::model& out );

	void faces_puppet ( models::model& out );

	bool faces_carry ( check& report, const models::model& from, const models::model& to, const animation::face_map* map, animation::skeleton& bones, models::model_clip& out );

	animation::pose faces_posed ( const animation::skeleton& bones, const models::model_clip& clip, float time );

	float faces_weight ( const animation::skeleton& bones, const animation::pose& at, const char* name );

	void face_names_pair_whatever_their_order ( check& report );

	void face_performances_reach_other_controls ( check& report );

	void face_joints_and_targets_drive_each_other ( check& report );

	void face_tables_mix_sources_and_clamp ( check& report );

	void face_tables_read_write_and_refuse ( check& report );

	bool faces_bench_open ( check& report, figures_bench& made );

	stock::text faces_line ( const figures_bench& made, const char* action, const char* rest = "" );

	float faces_head_turn ( float time );

	void face_tables_are_edited_and_undone ( check& report );

	void face_table_view_adds_and_removes_sources ( check& report );

	void faces_tests ( suite& into );

}