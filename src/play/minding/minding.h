#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "os/threading/locks/locks.h"
#include "sdk/lathe/lathe.h"

#define MINDING_FILE "choices.lines"
#define MINDING_TRIED ".lathe/choices.lines"
#define MINDING_VERSION 1
#define MINDING_MOST 1024
#define MINDING_NAME_MOST 64
#define MINDING_WORDS_MOST 4096
#define MINDING_WAIT 1000000000ll
#define MINDING_WHOLE_MOST 9007199254740992.0

namespace play {

	struct play_state;

	enum class minded_kind : uint8_t {

		NUMBER,
		SWITCH,
		WORDS

	};

	struct minded {

		stock::text name;
		minded_kind kind = minded_kind::NUMBER;
		double number = 0.0;
		stock::text words;

	};

	struct minding_state {

		stock::text path;
		stock::list < minded > kept;
		int64_t changed = 0;
		bool loaded = false;
		os::lock guard;
		minding_state* owner = nullptr;

	};

	minding_state& minding_of ( play_state& state );

	bool minding_hear ( void* given, lathe::choice_act act, const char* name, double* number, const char** words );

	bool minding_look ( const minding_state& of, minded_kind kind, const char* name, double* number, const char** words );

	bool minding_set ( minding_state& of, const minded& one );

	bool minding_drop ( minding_state& of, const char* name );

	bool minding_name ( const char* name );

	int32_t minding_find ( const minding_state& of, const char* name );

	void minding_load ( minding_state& of );

	void minding_read ( const char* letters, int32_t size, stock::list < minded >& out );

	void minding_number ( stock::lines_writer& lines, double number );

	void minding_write ( const stock::list < minded >& kept, stock::list < uint8_t >& out );

	bool minding_keep ( minding_state& of );

	void minding_settle ( play_state& state );

	void minding_forget ( play_state& state );

}