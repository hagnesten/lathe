#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/formats/json/json.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "sdk/lathe/lathe.h"

#define PAGES_EXTENSION ".page"
#define PAGES_FILE_MOST 1048576
#define PAGES_NODES_MOST 2048
#define PAGES_DEPTH_MOST 32
#define PAGES_NAMES_MOST 5
#define PAGES_UNSET -1.0f

namespace play {

	enum class page_kind : int32_t {

		COLUMN,
		ROW,
		PANEL,
		GRID,
		SCROLLER,
		LIST,
		SCREEN,
		MARKER,
		TIP,
		LABEL,
		BUTTON,
		CHECK,
		SLIDER,
		PICTURE,
		PROGRESS,
		PROMPT,
		SPACE,
		PART,
		RICH,
		FLOW,
		MENU,
		COUNT

	};

	enum class page_sort : int32_t {

		WORDS,
		NUMBER,
		SWITCH,
		CHOICE,
		FILE

	};

	struct page_node {

		page_kind kind = page_kind::COLUMN;
		int32_t depth = 0;
		int32_t end = 0;
		stock::text name;
		stock::text words;
		stock::text file;
		stock::text style;
		stock::text about;
		stock::text repeat;
		stock::text shown;
		stock::text enabled;
		stock::text value;
		stock::text least;
		stock::text most;
		stock::text press;
		stock::text opens;
		stock::text tip;
		stock::text given;
		float width = 0.0f;
		float height = 0.0f;
		float grow = 0.0f;
		float gap = PAGES_UNSET;
		float padding = PAGES_UNSET;
		float columns = 0.0f;
		float lift = 0.0f;
		float at_x = 0.0f;
		float at_y = 0.0f;
		float move_x = 0.0f;
		float move_y = 0.0f;
		int32_t align = 0;
		int32_t view = 0;
		bool pinned = false;
		bool fill_x = false;
		bool fill_y = false;
		bool bleed = false;
		bool edge = false;
		bool closes = false;

	};

	struct page_sheet {

		stock::list < page_node > nodes;
		stock::text given;

	};

	struct page_field {

		const char* name = nullptr;
		const char* title = nullptr;
		const char* tip = nullptr;
		page_sort sort = page_sort::WORDS;
		uint32_t kinds = 0;
		stock::text page_node::* words = nullptr;
		float page_node::* number = nullptr;
		bool page_node::* on = nullptr;
		int32_t page_node::* choice = nullptr;
		const char* names [ PAGES_NAMES_MOST + 1 ] = { };

	};

	struct page_file {

		stock::text full;
		stock::text path;
		page_sheet made;
		stock::text problem;
		stock::list < stock::text > told;
		bool said = false;

	};

	struct page_shelf {

		stock::list < page_file* > files;
		stock::list < stock::text > waiting;

	};

	struct page_hold {

		page_shelf* open = nullptr;
		stock::spin guard;

	};

	extern page_hold pages_now;

	const char* pages_kind_name ( page_kind kind );

	bool pages_kind_find ( const char* name, page_kind& out );

	bool pages_holds ( page_kind kind );

	int32_t pages_field_count ( );

	const page_field& pages_field ( int32_t index );

	int32_t pages_field_find ( const char* name );

	bool pages_field_fits ( const page_field& field, page_kind kind );

	bool pages_put ( page_node& into, const page_field& field, const char* word, stock::text& why );

	stock::text pages_said ( const page_node& from, const page_field& field );

	void pages_settle ( page_sheet& of );

	bool pages_read ( const char* letters, int32_t size, page_sheet& out, stock::text& why );

	bool pages_read_node ( const stock::json_document& json, int32_t node, int32_t depth, page_sheet& into, stock::text& why );

	void pages_write ( const page_sheet& from, stock::text& out );

	void pages_write_node ( const page_sheet& from, int32_t node, stock::json_writer& to );

	page_file* pages_find ( const char* path );

	void pages_forget ( const stock::text& full );

	void pages_close ( );

	void pages_say ( page_file& of, const stock::text& words );

	bool pages_waiting ( stock::list < stock::text >& out );

}