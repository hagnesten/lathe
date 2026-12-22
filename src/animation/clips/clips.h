#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"

#define CLIPS_TRACKS_MOST 1024
#define CLIPS_KEYS_MOST 65536
#define CLIPS_NAMES_MOST 4096
#define CLIPS_TRACK_BYTES 12
#define CLIPS_KEY_BYTES 28
#define CLIPS_SELF 0xFFFFFFFFu
#define CLIPS_LINEAR 0u
#define CLIPS_STEP 1u
#define CLIPS_BEZIER 2u
#define CLIPS_CURVES 3u
#define CLIPS_SOLVE_STEPS 24
#define CLIPS_LENGTH_MOST 3600.0f

namespace animation {

	struct clip_key {

		float time = 0.0f;
		float value = 0.0f;
		uint32_t curve = CLIPS_LINEAR;
		float handles [ 4 ] = { 0.33333334f, 0.0f, 0.6666667f, 1.0f };

	};

	struct clip_track {

		uint32_t target = CLIPS_SELF;
		uint32_t channel = 0;
		stock::list < clip_key > keys;

	};

	struct clip_data {

		stock::list < clip_track > tracks;
		stock::list < stock::text > names;
		float length = 1.0f;
		float rate = 30.0f;
		bool loop = true;

	};

	bool clips_is ( const world::world& in, world::entity one );

	bool clips_decode ( const uint8_t* bytes, int32_t size, int32_t names, stock::list < clip_track >& out, stock::text& why );

	void clips_encode ( const stock::list < clip_track >& tracks, stock::list < uint8_t >& out );

	void clips_names_split ( const char* letters, stock::list < stock::text >& out );

	stock::text clips_names_join ( const stock::list < stock::text >& names );

	bool clips_read ( const world::world& in, world::entity one, clip_data& out, stock::text& why );

	bool clips_write ( world::world& in, world::entity one, const clip_data& data );

	float clips_curve ( const clip_key& from, float share );

	float clips_sample ( const clip_track& track, float time );

	int32_t clips_key_at ( const clip_track& track, float time );

	float clips_wrap ( float time, float length, bool loop );

	int32_t clips_track_find ( const clip_data& data, uint32_t target, uint32_t channel );

	int32_t clips_name_find ( clip_data& data, const char* name, bool add );

	const char* clips_field ( const clip_data& data, uint32_t channel );

	const char* clips_channel_name ( const clip_data& data, uint32_t channel );

	bool clips_channel_find ( clip_data& data, const char* name, bool add, uint32_t& out );

	int32_t clips_key_set ( clip_track& track, const clip_key& key );

	bool clips_key_remove ( clip_track& track, float time );

	float clips_snap ( float time, float rate );

}