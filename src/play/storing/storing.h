#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/threading/locks/locks.h"
#include "play/slots/slots.h"
#include "sdk/lathe/lathe.h"

#define STORING_ASKS_MOST 64
#define STORING_FOLDER "saves"
#define STORING_TRIED ".lathe/saves"

namespace play {

	struct play_state;

	struct storing_ask {

		lathe::save_act act = lathe::save_act::KEEP;
		stock::text slot;
		stock::text title;

	};

	struct storing_state {

		stock::text folder;
		stock::text game;
		stock::list < storing_ask > asks;
		stock::list < slot_entry > found;
		bool listed = false;
		os::lock guard;

	};

	bool storing_hear ( void* given, lathe::save_act act, const char* slot, const char* title, int32_t& number, lathe::save_facts* out );

	void storing_look ( storing_state& of );

	int32_t storing_find ( const storing_state& of, const stock::text& slot );

	bool storing_run ( play_state& state, const storing_ask& one, stock::text& why );

	bool storing_settle ( play_state& state );

	void storing_forget ( storing_state& of );

}