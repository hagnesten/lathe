#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "code/loader/host/host.h"
#include "gui/game/stage/stage.h"
#include "play/pages/pages.h"
#include "play/telling/telling.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

#define PRESENTING_DEPTH_MOST 8
#define PRESENTING_REPEATS_MOST 1024
#define PRESENTING_LINKS_MOST 8
#define PRESENTING_WIDE 1.0f
#define PRESENTING_DIGITS_MOST 6

namespace play {

	struct page_value {

		bool found = false;
		bool wordy = false;
		bool linked = false;
		double number = 0.0;
		stock::text words;
		world::entity link;

	};

	struct page_given {

		stock::text name;
		stock::text words;

	};

	struct page_place {

		int32_t node = 0;
		int32_t at = -1;

	};

	struct page_run {

		world::world* in = nullptr;
		gui::stage* stage = nullptr;
		code::module_output* output = nullptr;
		page_file* file = nullptr;
		const page_sheet* sheet = nullptr;
		world::entity about;
		int32_t index = 0;
		int32_t depth = 0;
		bool drafts = false;
		bool marked = false;
		int32_t open = -1;
		stock::list < page_given > given;
		stock::list < page_place >* places = nullptr;
		stock::text clicked;
		int32_t clicked_index = 0;

	};

	void presenting_show ( code::module_output& output, world::world& in, const lathe::ui_page_ask& ask, lathe::ui_page_told& out );

	void presenting_all ( code::module_output& output, world::world& in );

	void presenting_check ( telling_state& telling, const world::world& in );

	void presenting_sheet ( page_run& run );

	void presenting_given ( page_run& run, const stock::text& from, const page_run* above );

	void presenting_node ( page_run& run, int32_t node );

	void presenting_each ( page_run& run, int32_t node, int32_t index );

	void presenting_one ( page_run& run, int32_t node, int32_t index );

	bool presenting_item ( page_run& run, int32_t node, int32_t index, lathe::ui_result& got );

	void presenting_shape ( page_run& run, const page_node& of );

	void presenting_after ( page_run& run, const page_node& of, int32_t index, const lathe::ui_result& got );

	void presenting_change ( page_run& run, const page_node& of, const lathe::ui_result& got );

	void presenting_part ( page_run& run, int32_t node, int32_t index );

	stock::text presenting_fill ( page_run& run, const stock::text& from );

	void presenting_say ( const page_value& from, int32_t digits, stock::writer& out );

	double presenting_number ( page_run& run, const stock::text& from, double fallback );

	bool presenting_holds ( page_run& run, const stock::text& from );

	page_value presenting_value ( page_run& run, const stock::text& from );

	int32_t presenting_split ( const stock::text& from, const char* mark, bool last );

	bool presenting_compare ( const page_value& a, const page_value& b, int32_t how );

	page_value presenting_path ( page_run& run, world::entity about, const stock::text& path, int32_t depth );

	page_value presenting_word ( const page_run& run, const stock::text& name );

	page_value presenting_choice ( const page_run& run, const stock::text& name );

	page_value presenting_row ( page_run& run, int32_t type, const stock::text& rest );

	page_value presenting_field ( page_run& run, const world::type_record& of, const uint8_t* cell, const stock::text& rest, int32_t depth );

	bool presenting_index ( page_run& run, stock::text& rest, page_value& out );

	page_value presenting_leaf ( const world::world& in, world::field_kind kind, const world::field_record& field, const uint8_t* at );

}