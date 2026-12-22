#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "net/transport/endpoint/endpoint.h"
#include "workshop/sharing/words/words.h"

#define SHARING_VERSION 1
#define SHARING_PROTOCOL 0x4552414853485441ull
#define SHARING_PORT 27017
#define SHARING_RATE 4000000
#define SHARING_TIMEOUT 30000000000ll
#define SHARING_KNOCK_MOST 5000000000ll
#define SHARING_FINISH_MOST 1000000000ll
#define SHARING_FINISH_STEP 2000000ll
#define SHARING_PLACES_EVERY 100000000ll
#define SHARING_CHECK_EVERY 2000000000ll
#define SHARING_GOODBYE 500000000ll
#define SHARING_ACTIVITY_MOST 1000
#define SHARING_BEHIND_MOST 131072

namespace workshop {

	enum class share_state : uint8_t {

		OFF,
		KNOCKING,
		WAITING,
		LOADING,
		OPEN

	};

	struct share_person {

		uint32_t id = 0;
		int32_t link = -1;
		stock::text name;
		share_state state = share_state::KNOCKING;
		bool editing = false;
		int64_t since = 0;
		int64_t leaving = 0;
		share_place place;

	};

	struct share_heard {

		uint32_t person = 0;
		journal_step step;

	};

	typedef bool ( *share_opener ) ( void* given, const stock::text& file, stock::text& why );

	struct share_opening {

		stock::text name;
		stock::text relay;
		bool everywhere = false;
		int32_t port = SHARING_PORT;
		net::wire_hub* hub = nullptr;
		uint64_t seed = 0;
		stock::text note;
		bool ( *entropy ) ( void* into, int64_t size ) = os::entropy_fill;
		stock::text file;
		share_opener open = nullptr;
		void* given = nullptr;

	};

	struct share_session {

		document* doc = nullptr;
		net::endpoint link;
		bool hosting = false;
		share_state state = share_state::OFF;
		share_refusal ended = share_refusal::NONE;
		stock::text name;
		stock::text place;
		stock::text secret;
		stock::text welcome;
		uint32_t welcomed = 0;
		stock::text note;
		stock::text file;
		share_opener open = nullptr;
		void* given = nullptr;
		uint32_t me = 0;
		bool editing = false;
		uint32_t next_person = 1;
		stock::list < share_person > people;
		stock::list < share_heard > heard;
		stock::list < share_activity > activity;
		int64_t activities = 0;
		share_place mine;
		int64_t watched = -1;
		bool following = false;
		bool shown = false;
		share_place seen;
		int32_t waiting = 0;
		int64_t number = 0;
		int64_t checked = 0;
		int64_t check_due = 0;
		int64_t places_due = 0;
		stock::list < char > arriving;
		int32_t arriving_size = 0;
		stock::text problem;
		int32_t loads = 0;
		int32_t undone = 0;

	};

	bool sharing_begin ( share_session& of, document& doc, const share_opening& how, net::link_settings& linking );

	bool sharing_host ( share_session& of, document& doc, const share_opening& how, int64_t now, stock::text& why );

	bool sharing_join ( share_session& of, document& doc, const char* invite, const share_opening& how, int64_t now, stock::text& why );

	void sharing_stop ( share_session& of, share_refusal why, int64_t now );

	bool sharing_settled ( const share_session& of );

	void sharing_finish ( share_session& of );

	stock::text sharing_invite ( const share_session& of );

	stock::text sharing_invite_with ( const share_session& of, const stock::text& secret );

	bool sharing_welcome ( share_session& of, stock::text& invite );

	void sharing_welcome_end ( share_session& of, int64_t now );

	bool sharing_let_in ( share_session& of, uint32_t person, bool editing );

	bool sharing_remove ( share_session& of, uint32_t person, int64_t now );

	bool sharing_look ( share_session& of, uint32_t person, bool follow );

	const share_place* sharing_look_next ( share_session& of );

	bool sharing_place_same ( const share_place& a, const share_place& b );

	void sharing_place_changed ( share_session& of );

	bool sharing_editable ( const share_session& of );

	void sharing_tell ( share_session& of, const share_activity& one );

	void sharing_update ( share_session& of, int64_t now );

	void sharing_events ( share_session& of, int64_t now );

	void sharing_hear ( share_session& of, int32_t link, const net::delivered& got, int64_t now );

	void sharing_host_hears ( share_session& of, share_person& from, share_word word, stock::pack_reader& in, int64_t now );

	void sharing_guest_hears ( share_session& of, share_word word, stock::pack_reader& in, int64_t now );

	void sharing_knocked ( share_session& of, share_person& from, stock::pack_reader& in, int64_t now );

	void sharing_send ( share_session& of, int32_t link, stock::pack_writer& made, net::channel on = net::channel::RELIABLE );

	void sharing_send_all ( share_session& of, stock::pack_writer& made, net::channel on = net::channel::RELIABLE );

	void sharing_send_scene ( share_session& of, const share_person& to );

	void sharing_ask_again ( share_session& of );

	void sharing_send_people ( share_session& of );

	void sharing_send_places ( share_session& of );

	void sharing_send_check ( share_session& of );

	void sharing_keep_activity ( share_session& of, const share_activity& one );

	void sharing_own_steps ( share_session& of );

	void sharing_heard_steps ( share_session& of );

	void sharing_guest_takes ( share_session& of, share_heard& given );

	bool sharing_same_ops ( const journal_step& a, const journal_step& b );

	bool sharing_load ( document& doc, const char* letters, int32_t size, stock::text& why );

	bool sharing_open_file ( share_session& of, const stock::text& file );

	stock::text sharing_scene ( const document& doc );

	uint64_t sharing_hash ( const document& doc );

	share_person* sharing_person ( share_session& of, uint32_t id );

	share_person* sharing_linked ( share_session& of, int32_t link );

	void sharing_forget ( share_session& of, int32_t index );

	bool sharing_secret ( bool ( *entropy ) ( void* into, int64_t size ), stock::text& out );

}