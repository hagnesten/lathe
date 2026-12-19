#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define CLIPBOARD_TRIES 8
#define CLIPBOARD_REST 2000000ll
#define CLIPBOARD_DELAY_SIZE 65536

namespace os {

	struct window;

	struct clipboard_kept {

		void* owner = nullptr;
		char* block = nullptr;
		int64_t size = 0;
		int64_t room = 0;
		int32_t renders = 0;
		bool held = false;

	};

	extern clipboard_kept clipboard_now;

	bool clipboard_read ( const window* owner, stock::text& out );

	bool clipboard_read_narrow ( const window* owner, stock::text& out );

	bool clipboard_write ( const window* owner, const stock::text& words );

	bool clipboard_select ( const window* owner, const stock::text& words );

	bool clipboard_read_selection ( const window* owner, stock::text& out );

	bool clipboard_open ( const window* owner );

	bool clipboard_open_handle ( void* handle );

	void clipboard_watch ( window* on, bool watching );

	void clipboard_changed_all ( );

	bool clipboard_delayed ( );

	uint32_t clipboard_sequence ( );

	uint32_t clipboard_owner_process ( );

	bool clipboard_message ( void* handle, uint32_t message, uintptr_t wparam, intptr_t& result );

	void clipboard_closing ( window* closing );

	void clipboard_render_all ( void* handle );

	bool clipboard_keep_delayed ( const char* letters, int64_t size, void* owner );

	void clipboard_let_go ( );

	void* clipboard_wide_block ( const char* letters, int64_t size );

	uint32_t clipboard_code_page ( );

	bool clipboard_take_wide ( stock::text& out );

	bool clipboard_take_narrow ( stock::text& out );

	stock::text clipboard_from_wide ( const wchar_t* letters, int32_t amount );

	stock::text clipboard_from_narrow ( const char* bytes, int32_t size, uint32_t code_page );

	void clipboard_to_wide ( const stock::text& words, stock::list < wchar_t >& out );

	void clipboard_to_wide ( const char* letters, int32_t size, stock::list < wchar_t >& out );

}