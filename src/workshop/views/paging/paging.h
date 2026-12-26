#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "graphics/canvas/canvas.h"
#include "gui/nodes/nodes.h"
#include "play/pages/pages.h"
#include "workshop/shell/shell.h"

#define PAGING_FIELD_INDEX 500
#define PAGING_SIDE 300.0f
#define PAGING_NARROW 640.0f
#define PAGING_BELOW 0.5f
#define PAGING_HANDLE 9.0f
#define PAGING_STARTS 4.0f
#define PAGING_TINT 0.18f
#define PAGING_FAINT 0.45f
#define PAGING_GAP 8.0f
#define PAGING_TREE_SHARE 0.4f

namespace workshop {

	void views_paging ( shell& made );

	void views_paging_follow ( shell& made );

	stock::text views_paging_path ( const world::world& in, uint64_t id );

	gui::glyph views_paging_glyph ( play::page_kind kind );

	stock::text views_paging_title ( const play::page_node& of );

	stock::writer views_paging_line ( const shell& made, const char* action, bool widget );

	void views_paging_bar ( shell& made );

	void views_paging_tools ( shell& made, const play::page_sheet& of, stock::text& wanted );

	void views_paging_tree ( shell& made, const play::page_sheet& of, int32_t& picked );

	void views_paging_fields ( shell& made, const play::page_sheet& of, stock::text& wanted );

	void views_paging_field ( shell& made, const play::page_node& one, int32_t field, stock::text& wanted );

	void views_paging_screen ( shell& made, const play::page_sheet& of, int32_t at, bool editing, int32_t& picked, stock::text& wanted );

	int32_t views_paging_over ( const shell& made );

	int32_t views_paging_under ( const paging_sheet& sheet, int32_t screen, float x, float y );

	bool views_paging_box ( const paging_sheet& sheet, int32_t screen, int32_t node, float* out );

	bool views_paging_handle ( const paging_sheet& sheet, int32_t screen, int32_t node, float x, float y );

	void views_paging_begin ( shell& made, const play::page_sheet& of, int32_t screen, bool editing, int32_t& picked );

	void views_paging_drag ( shell& made, const play::page_sheet& of );

	void views_paging_target ( paging_sheet& sheet, const play::page_sheet& of );

	void views_paging_drop ( shell& made, stock::text& wanted );

	void views_paging_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_paging_show ( shell& made, play::page_file& file, int32_t screen, graphics::canvas& paint );

	void views_paging_open ( gui::stage& stage, const play::page_sheet& of, int32_t node );

	void views_paging_marks ( const shell& made, const play::page_sheet& of, int32_t screen, graphics::canvas& paint );

}