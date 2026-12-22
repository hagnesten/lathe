#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/process/spawn/spawn.h"
#include "workshop/actions/actions.h"
#include "workshop/sharing/session/session.h"

#define ASSISTING_TOOLS ".lathe/assistant.json"
#define ASSISTING_FILE "assistant.lines"
#define ASSISTING_LINES_MOST 1000

namespace workshop {

	enum class assistant_voice : uint8_t {

		ASKED,
		DID,
		SAID,
		FAILED

	};

	struct assistant_line {

		assistant_voice voice = assistant_voice::SAID;
		stock::text words;

	};

	struct assistant_session {

		stock::text command;
		stock::text file;
		os::process run;
		stock::text tools;
		int32_t taken = 0;
		int64_t activities = 0;
		bool shares = false;
		stock::list < assistant_line > lines;
		int64_t added = 0;

	};

	void assisting_register ( action_registry& registry );

	bool assisting_command ( action_context& at, const action_values& given, action_result& out );

	bool assisting_ask ( action_context& at, const action_values& given, action_result& out );

	bool assisting_stop ( action_context& at, const action_values& given, action_result& out );

	bool assisting_words ( const stock::text& command, const stock::text& tools, stock::list < stock::text >& out, stock::text& why );

	stock::text assisting_tools ( const stock::text& lathe, const stock::text& project, const stock::text& invite );

	stock::text assisting_request ( const action_context& at, const stock::text& request );

	bool assisting_update ( assistant_session& of, share_session& sharing, int64_t now );

	void assisting_take ( assistant_session& of, bool ended );

	void assisting_end ( assistant_session& of, share_session& sharing, int64_t now );

	void assisting_add ( assistant_session& of, assistant_voice voice, const stock::text& words );

	void assisting_read ( assistant_session& of );

	bool assisting_keep ( const assistant_session& of );

}