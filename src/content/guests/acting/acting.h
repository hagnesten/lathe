#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/motions/motions.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "content/guests/casting/casting.h"
#include "content/guests/turning/turning.h"

#define ACTING_CLIP_ID 7400000
#define ACTING_CLIP_KIND 74
#define ACTING_FRAMES 30.0f
#define ACTING_HUMAN 3
#define ACTING_CUES_MOST 256
#define ACTING_TAKES_MOST 1024
#define ACTING_NAMES_MOST 1000

namespace content {

	struct guest_cue {

		float time = 0.0f;
		stock::text name;

	};

	struct guest_take {

		stock::text name;
		stock::text of;
		int64_t id = 0;
		float first = 0.0f;
		float last = 0.0f;
		bool loop = false;
		stock::list < guest_cue > cues;

	};

	struct guest_reel {

		stock::text name;
		float length = 0.0f;
		float start = 0.0f;
		float rate = 0.0f;

	};

	struct guest_player {

		int32_t file = CENSUS_NONE;
		bool fine = false;
		bool human = false;
		float unit = 1.0f;
		animation::skeleton bones;
		animation::anatomy body;
		stock::list < guest_reel > reels;
		stock::list < guest_take > takes;
		stock::table < int64_t, stock::text > names;

	};

	struct guest_clip {

		guest_link link;
		int32_t file = CENSUS_NONE;
		stock::text plain;
		stock::text name;
		stock::text of;
		float start = 0.0f;
		float length = 0.0f;
		bool fine = false;
		bool cut = false;
		bool drawn = false;
		bool loop = false;
		stock::list < guest_cue > cues;
		stock::list < animation::motion_track > tracks;

	};

	struct guest_play {

		int32_t file = CENSUS_NONE;
		stock::text to;
		stock::text letters;
		stock::text why;

	};

	struct guest_troupe {

		guest_company& company;
		guest_tally& tally;
		stock::text prefix;
		stock::list < guest_player* > players;
		stock::table < int32_t, int32_t > player_at;
		stock::list < guest_clip > clips;
		stock::table < guest_link, int32_t > clip_at;
		stock::table < int32_t, animation::motion_set > motions;
		stock::table < int32_t, stock::list < stock::text > > borrows;
		int32_t held = CENSUS_NONE;
		stock::list < models::model_clip > reels;

		~guest_troupe ( );

	};

	void acting_plan ( guest_company& company, const stock::text& prefix, guest_tally& tally, stock::list < guest_play >& out );

	bool acting_wanted ( const guest_company& company, int32_t file );

	stock::text acting_place ( const guest_company& company, int32_t file );

	stock::text acting_beside ( const stock::text& path, const char* ending );

	const guest_player& acting_player ( guest_troupe& troupe, int32_t file );

	void acting_marks ( const stock::text& path, guest_player& out );

	void acting_take ( const sheet& from, int32_t node, guest_take& out );

	void acting_human ( const sheet& from, int32_t list, guest_player& out );

	int32_t acting_part ( const stock::text& name );

	int32_t acting_clip ( guest_troupe& troupe, const guest_link& link );

	bool acting_clip_model ( guest_troupe& troupe, guest_clip& out );

	bool acting_clip_sheet ( guest_troupe& troupe, guest_clip& out );

	const guest_take* acting_take_find ( const guest_player& in, int64_t id );

	const guest_reel* acting_reel_find ( const guest_player& in, const stock::text& name );

	void acting_name ( guest_troupe& troupe );

	bool acting_name_free ( const guest_troupe& troupe, const guest_clip& clip, const stock::text& name, const stock::table < stock::text, int32_t >& taken );

	void acting_lend ( guest_troupe& troupe, int32_t model, int32_t clip );

	void acting_lend_drawn ( guest_troupe& troupe, const guest_player& to, const guest_clip& clip );

	void acting_lend_copied ( guest_troupe& troupe, const guest_player& to, const guest_player& from, const guest_clip& clip );

	void acting_cut ( guest_troupe& troupe, const guest_clip& clip );

	void acting_borrow ( guest_troupe& troupe, int32_t to, int32_t from );

	void acting_fit ( const guest_player& to, float unit, animation::motion_track& track );

	void acting_write ( guest_troupe& troupe, stock::list < guest_play >& out );

}