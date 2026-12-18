#include "gui/input/input.h"

bool gui::input_hits ( const pointer_state& pointer, float x, float y, float width, float height ) {

	return pointer.inside && pointer.x >= x && pointer.y >= y && pointer.x < x + width && pointer.y < y + height;

}