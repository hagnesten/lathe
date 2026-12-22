#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "animation/skeletal/machines/machines.h"
#include "play/characters/characters.h"
#include "workshop/rehearsing/rehearsing.h"
#include "workshop/shell/shell.h"

#define REHEARSAL_BESIDE 760.0f
#define REHEARSAL_WIDE 0.7f
#define REHEARSAL_TILE 10.0

namespace workshop {

	void views_rehearsal_button ( shell& made, int32_t which, stock::text& wanted );

	bool views_rehearsal_beside ( const shell& made, int32_t which, float width );

	void views_rehearsal ( shell& made, int32_t which, uint64_t id, stock::text& wanted );

	void views_rehearsal_bar ( shell& made, const rehearsal& kept, stock::text& wanted );

	void views_rehearsal_input ( shell& made, rehearsal& kept, float x, float y, float width, float height );

	void views_rehearsal_draw_animation ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_rehearsal_draw_machine ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_rehearsal_draw ( shell& made, rehearsal& kept, graphics::canvas& paint, float x, float y, float width, float height );

	bool views_rehearsal_running ( const shell& made, const animation::machine& shown, play::character_work& out );

}