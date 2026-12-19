#include "gui/widgets/boxes/boxes.h"

int32_t gui::row ( context& ui, const char* key, float gap, float padding, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::BOX, key, index );

	ui.nodes [ at ].axis = node_axis::ROW;
	ui.nodes [ at ].gap = gap;
	ui.nodes [ at ].padding = padding;
	nodes_push ( ui, at );

	return at;

}

int32_t gui::column ( context& ui, const char* key, float gap, float padding, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::BOX, key, index );

	ui.nodes [ at ].axis = node_axis::COLUMN;
	ui.nodes [ at ].gap = gap;
	ui.nodes [ at ].padding = padding;
	nodes_push ( ui, at );

	return at;

}

int32_t gui::panel ( context& ui, const char* key, tone fill, float gap, float padding, int32_t index ) {

	int32_t at = column ( ui, key, gap, padding, index );

	ui.nodes [ at ].fill = fill;
	ui.nodes [ at ].radius = ui.look ? ui.look->radius : 0.0f;

	return at;

}

int32_t gui::grid ( context& ui, const char* key, float cell_width, float cell_height, float gap, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::BOX, key, index );
	node& one = ui.nodes [ at ];
	const node* before = nodes_before ( ui, one.id );

	one.wraps = true;
	one.cell_width = cell_width;
	one.cell_height = cell_height;
	one.gap = gap;
	one.last_width = before ? before->width : 0.0f;
	nodes_push ( ui, at );

	return at;

}

int32_t gui::overlay ( context& ui, const char* key, float x, float y, float width, float height, tone fill ) {

	int32_t at = column ( ui, key );
	node& one = ui.nodes [ at ];

	one.placed = true;
	one.place_x = x;
	one.place_y = y;
	one.want_width = width;
	one.want_height = height;
	one.fill = fill;
	one.radius = ui.look ? ui.look->radius : 0.0f;

	return at;

}

void gui::blocking ( context& ui, int32_t at ) {

	ui.nodes [ at ].blocks = true;

}

void gui::end ( context& ui ) {

	nodes_pop ( ui );

}

void gui::size ( context& ui, int32_t at, float width, float height ) {

	ui.nodes [ at ].want_width = width;
	ui.nodes [ at ].want_height = height;

}

void gui::grow ( context& ui, int32_t at, float weight ) {

	ui.nodes [ at ].grow = weight;

}

void gui::align ( context& ui, int32_t at, node_align how ) {

	ui.nodes [ at ].align = how;

}

int32_t gui::space ( context& ui, const char* key, float weight, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::BOX, key, index );

	ui.nodes [ at ].grow = weight;

	return at;

}