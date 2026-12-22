#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "stock/codecs/sha/sha.h"
#include "stock/strings/text/text.h"
#include "net/transport/handshake/handshake.h"
#include "workshop/journal/journal.h"

#define SHARING_SECRET_LETTERS 12
#define SHARING_GUEST_LABEL "lathe guest 1"
#define SHARING_HOST_LABEL "lathe host 1"
#define SHARING_NAME_MOST 48
#define SHARING_TITLE_MOST 256
#define SHARING_OPS_MOST 65536
#define SHARING_PART 32768
#define SHARING_SCENE_MOST 67108864
#define SHARING_CHOSEN_MOST 8
#define SHARING_WORDS_MOST 256
#define SHARING_PEOPLE_MOST 16

namespace workshop {

	enum class share_word : uint8_t {

		NONE,
		KNOCK,
		OPENED,
		REFUSED,
		LET_IN,
		SCENE,
		STEP,
		PEOPLE,
		PLACES,
		ACTIVITY,
		CHECK,
		AGAIN

	};

	enum class share_refusal : uint8_t {

		NONE,
		VERSION,
		SECRET,
		NOT_WANTED,
		CLOSED,
		LOST

	};

	struct share_place {

		uint32_t person = 0;
		bool space = false;
		double at [ 3 ] = { };
		float yaw = 0.0f;
		float pitch = 0.0f;
		float reach = 0.0f;
		stock::list < uint64_t > chosen;

	};

	struct share_activity {

		uint32_t person = 0;
		stock::text actor;
		stock::text tool;
		stock::text summary;
		stock::text result;
		bool fine = false;

	};

	void words_text ( stock::pack_writer& out, const stock::text& given, int32_t most );

	bool words_text ( stock::pack_reader& in, stock::text& out, int32_t most );

	void words_step ( stock::pack_writer& out, uint32_t person, const journal_step& given );

	bool words_step ( stock::pack_reader& in, uint32_t& person, journal_step& out );

	bool words_op_fine ( const journal_op& given );

	bool words_path_fine ( const stock::text& path );

	bool words_file_fine ( const stock::text& path );

	bool words_scene_fine ( const stock::text& path );

	void words_place ( stock::pack_writer& out, const share_place& given );

	bool words_place ( stock::pack_reader& in, share_place& out );

	void words_activity ( stock::pack_writer& out, const share_activity& given );

	bool words_activity ( stock::pack_reader& in, share_activity& out );

	bool words_invite ( const stock::text& given, stock::text& place, stock::text& secret );

	stock::text words_grouped ( const char* letters, int32_t count );

	void words_proof ( const stock::text& secret, const char* label, const net::handshake_script& said, uint8_t* out );

	const char* words_refusal ( share_refusal why );

}