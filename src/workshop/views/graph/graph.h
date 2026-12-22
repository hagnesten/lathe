#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"
#include "workshop/graphing/graphing.h"

#define GRAPH_NODE_WIDTH 176.0f
#define GRAPH_HEAD 26.0f
#define GRAPH_ROW 20.0f
#define GRAPH_FOOT 4.0f
#define GRAPH_DOT 4.0f
#define GRAPH_REACH 9.0f
#define GRAPH_MARGIN 32.0f
#define GRAPH_SIDE 340.0f
#define GRAPH_STACK_BELOW 700.0f
#define GRAPH_SIDE_SHARE 0.45f
#define GRAPH_NAME 88.0f
#define GRAPH_SNAP 8.0f
#define GRAPH_DRAG_START 4.0f
#define GRAPH_ZOOM_STEP 1.1f
#define GRAPH_ZOOM_LEAST 0.2f
#define GRAPH_ZOOM_MOST 2.0f
#define GRAPH_CURVE 20
#define GRAPH_VALUE_STEP 0.01
#define GRAPH_SWATCH 12.0f

namespace workshop {

	struct graph_place {

		float left = 0.0f;
		float top = 0.0f;
		float height = 0.0f;

	};

	void views_graph ( shell& made );

	void views_graph_fit ( shell& made, float x, float y, float width, float height );

	void views_graph_bar ( shell& made, stock::text& wanted );

	stock::text views_graph_free ( const shell& made );

	void views_graph_side ( shell& made, float width, float height, stock::text& wanted );

	void views_graph_picked ( shell& made, const models::wire_node& node, stock::text& wanted );

	void views_graph_named ( shell& made, const char* key, const char* words, const char* tip, int32_t index );

	void views_graph_slot ( shell& made );

	void views_graph_count ( shell& made, const models::wire_node& node, stock::text& wanted );

	void views_graph_words ( shell& made, const models::wire_node& node, const char* part, const char* words, const char* tip, bool browse, stock::text& wanted );

	void views_graph_numbers ( shell& made, const models::wire_node& node, const stock::text& part, const float* usual, int32_t count, int32_t index, stock::text& wanted );

	void views_graph_input ( shell& made, const models::wire_node& node, const models::wire_socket& input, int32_t index, stock::text& wanted );

	void views_graph_list ( shell& made, stock::text& wanted );

	stock::text views_graph_line ( const shell& made, const char* action, uint64_t node );

	stock::text views_graph_title ( const models::wire_node& node );

	const graphing_ports* views_graph_ports ( const graphing_sheet& sheet, uint64_t id );

	graph_place views_graph_place ( const shell& made, const models::wire_node& node );

	void views_graph_dot ( const graph_place& place, bool output, int32_t index, float& x, float& y );

	int32_t views_graph_socket ( const stock::list < models::wire_socket >& sockets, const stock::text& name );

	float views_graph_words_width ( const shell& made, const char* words );

	void views_graph_wire ( graphics::canvas& paint, float x0, float y0, float x1, float y1, float width, const float* color );

	void views_graph_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_graph_draw_node ( const shell& made, graphics::canvas& paint, const models::wire_node& node );

	void views_graph_pointer ( const shell& made, float x, float y, float& out_x, float& out_y );

	uint64_t views_graph_node_at ( const shell& made, float px, float py );

	void views_graph_press ( shell& made, float px, float py );

	void views_graph_release ( shell& made, float px, float py );

	void views_graph_hands ( shell& made, float x, float y, float width, float height );

}