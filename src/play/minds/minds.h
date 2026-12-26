#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "stock/numbers/random/random.h"

#define MINDS_EXTENSION ".mind"
#define MINDS_FILE_MOST ( 1 << 20 )
#define MINDS_NODES_MOST 512
#define MINDS_UNDER_MOST 32
#define MINDS_FACTS_MOST 16
#define MINDS_WHEN_MOST 8
#define MINDS_ACTS_MOST 4
#define MINDS_DEPTH_MOST 32
#define MINDS_SECONDS_MOST 86400.0f
#define MINDS_PLAN_MOST 256
#define MINDS_PLAN_DEEP 12
#define MINDS_GIVES_MOST 8
#define MINDS_SCORES_MOST 4
#define MINDS_NONE -1

namespace play {

	enum class mind_kind : uint8_t {

		FIRST,
		EACH,
		TOGETHER,
		BEST,
		ANY,
		PLAN,
		ACT,
		GO,
		FIND,
		TAKE,
		LEAVE,
		WAIT,
		SET,
		MIND,
		COUNT

	};

	enum class mind_check : uint8_t {

		ABOVE,
		BELOW,
		AT_LEAST,
		AT_MOST,
		EQUAL,
		NOT_EQUAL,
		SET,
		UNSET,
		COUNT

	};

	enum class mind_curve : uint8_t {

		STRAIGHT,
		SMOOTH,
		EARLY,
		LATE,
		COUNT

	};

	enum class mind_ends : uint8_t {

		AS_IS,
		OPPOSITE,
		DONE,
		FAILED,
		COUNT

	};

	enum class mind_answer : uint8_t {

		RUNNING,
		DONE,
		FAILED

	};

	struct mind_fact {

		stock::text name;
		float value = 0.0f;

	};

	struct mind_test {

		stock::text fact;
		uint32_t key = 0;
		mind_check check = mind_check::SET;
		float value = 0.0f;

	};

	struct mind_give {

		stock::text fact;
		uint32_t key = 0;
		float value = 1.0f;
		bool more = false;

	};

	struct mind_score {

		stock::text fact;
		uint32_t key = 0;
		float from = 0.0f;
		float to = 1.0f;
		mind_curve curve = mind_curve::STRAIGHT;

	};

	struct mind_plan {

		float values [ MINDS_FACTS_MOST ] = { };
		float cost = 0.0f;
		int32_t first = MINDS_NONE;
		int32_t deep = 0;
		bool done = false;

	};

	struct mind_node {

		mind_kind kind = mind_kind::ACT;
		mind_ends ends = mind_ends::AS_IS;
		stock::text name;
		stock::text word;
		uint32_t key = 0;
		float value = 0.0f;
		float seconds = 1.0f;
		float spread = 0.0f;
		float limit = 0.0f;
		float rest = 0.0f;
		int32_t repeat = 1;
		float keep = 0.1f;
		stock::text score;
		uint32_t score_key = 0;
		float from = 0.0f;
		float to = 1.0f;
		float chance = 1.0f;
		mind_curve curve = mind_curve::STRAIGHT;
		stock::list < mind_score > also;
		float cost = 1.0f;
		stock::list < mind_give > gives;
		stock::list < mind_test > want;
		float least = 2.0f;
		float most = 10.0f;
		float near_self = 0.5f;
		float near_about = 0.0f;
		float hidden = 0.0f;
		float apart = 0.0f;
		stock::list < mind_test > when;
		int32_t depth = 0;
		int32_t parent = MINDS_NONE;
		int32_t end = 0;

	};

	struct mind_tree {

		stock::list < mind_fact > facts;
		stock::list < mind_node > nodes;
		uint64_t stamp = 0;

	};

	struct mind_memory {

		float time = 0.0f;
		float rest = 0.0f;
		float span = 0.0f;
		uint32_t ended = 0;
		uint16_t count = 0;
		int8_t at = 0;
		uint8_t active = 0;

	};

	struct mind_state {

		uint64_t stamp = 0;
		stock::random_state seed;
		int32_t acts [ MINDS_ACTS_MOST ] = { MINDS_NONE, MINDS_NONE, MINDS_NONE, MINDS_NONE };
		stock::list < mind_memory > nodes;

	};

	struct mind_run {

		const mind_tree* tree = nullptr;
		mind_state* state = nullptr;
		uint32_t* keys = nullptr;
		float* values = nullptr;
		uint32_t answers [ MINDS_ACTS_MOST ] = { };
		float step = 0.0f;

	};

	const char* minds_kind_name ( mind_kind kind );

	const char* minds_check_name ( mind_check check );

	const char* minds_ends_name ( mind_ends ends );

	bool minds_kind_find ( const char* name, mind_kind& out );

	bool minds_check_find ( const char* name, mind_check& out );

	bool minds_ends_find ( const char* name, mind_ends& out );

	bool minds_holds ( mind_kind kind );

	bool minds_read ( const char* letters, int32_t size, mind_tree& out, stock::text& why );

	bool minds_read_node ( const stock::json_document& json, int32_t node, int32_t depth, mind_tree& into, stock::text& why );

	bool minds_read_tests ( const stock::json_document& json, int32_t from, stock::list < mind_test >& into, stock::text& why );

	bool minds_read_scores ( const stock::json_document& json, int32_t from, mind_node& into, stock::text& why );

	void minds_read_gives ( const stock::json_document& json, int32_t from, stock::list < mind_give >& into );

	void minds_write_tests ( const stock::list < mind_test >& from, stock::json_writer& to );

	void minds_write_score ( const mind_score& one, stock::json_writer& to );

	const char* minds_curve_name ( mind_curve curve );

	bool minds_curve_find ( const char* name, mind_curve& out );

	bool minds_engine ( mind_kind kind );

	bool minds_act_kind ( mind_kind kind );

	const char* minds_word_name ( mind_kind kind );

	void minds_say_gives ( const stock::list < mind_give >& from, stock::text& out );

	bool minds_hear_gives ( const stock::text& words, stock::list < mind_give >& out );

	void minds_say_tests ( const stock::list < mind_test >& from, stock::text& out );

	bool minds_hear_tests ( const stock::text& words, stock::list < mind_test >& out );

	void minds_say_scores ( const stock::list < mind_score >& from, stock::text& out );

	bool minds_hear_scores ( const stock::text& words, stock::list < mind_score >& out );

	void minds_split ( const stock::text& words, char at, stock::list < stock::text >& out );

	void minds_settle ( mind_tree& of );

	stock::text minds_title ( const mind_tree& of, int32_t node );

	bool minds_fine ( const mind_tree& of, stock::text& why );

	bool minds_fine_node ( const mind_tree& of, int32_t node, stock::text& why );

	int32_t minds_acts ( const mind_tree& of, int32_t node );

	void minds_write ( const mind_tree& from, stock::text& out );

	void minds_write_node ( const mind_tree& from, int32_t node, stock::json_writer& to );

	void minds_put ( mind_tree& into, int32_t at, const mind_tree& what, int32_t from, int32_t depth );

	bool minds_fact ( const mind_run& of, uint32_t key, float& out );

	bool minds_fact_set ( mind_run& of, uint32_t key, float value );

	bool minds_holding ( const mind_run& of, const mind_node& node );

	bool minds_passing ( const uint32_t* keys, const float* values, const stock::list < mind_test >& tests );

	void minds_giving ( const uint32_t* keys, float* values, const stock::list < mind_give >& gives );

	int32_t minds_plan ( const mind_run& of, int32_t node, const int32_t* children, int32_t count, uint32_t tried );

	mind_answer minds_planned ( mind_run& of, int32_t node );

	float minds_scored ( const mind_run& of, uint32_t key, float from, float to, mind_curve curve );

	void minds_start ( const mind_tree& tree, uint64_t seed, mind_state& out );

	void minds_leave ( mind_run& of, int32_t node );

	void minds_think ( mind_run& of );

	mind_answer minds_step ( mind_run& of, int32_t node );

	mind_answer minds_work ( mind_run& of, int32_t node );

	mind_answer minds_first ( mind_run& of, int32_t node );

	mind_answer minds_each ( mind_run& of, int32_t node );

	mind_answer minds_together ( mind_run& of, int32_t node );

	mind_answer minds_chosen ( mind_run& of, int32_t node );

	mind_answer minds_act ( mind_run& of, int32_t node );

	float minds_score ( const mind_run& of, int32_t node );

	bool minds_ready ( const mind_run& of, int32_t node );

	void minds_gather ( const mind_run& of, int32_t ( &out ) [ MINDS_ACTS_MOST ] );

}