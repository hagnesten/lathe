#include "workshop/views/aiming/aiming.h"
#include "graphics/canvas/canvas.h"
#include "play/telling/telling.h"
#include "stock/strings/writer/writer.h"
#include "workshop/errands/errands.h"
#include "workshop/latching/latching.h"
#include "workshop/views/measure/measure.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "world/lines/lines.h"

const code::errand* workshop::views_aiming_held ( shell& made ) {

	if ( made.aims.tool.empty ( ) )
		return nullptr;

	made.aims.lines.clear ( );
	made.aims.words.clear ( );

	const code::errand* found = code::errands_find ( made.aims.tool );

	if ( found && found->aims && !made.play.playing )
		return found;

	aiming_drop ( made.aims );

	return nullptr;

}

bool workshop::views_aiming_space ( shell& made, const world::world& in, const handle_view& view, bool over ) {

	const code::errand* one = views_aiming_held ( made );

	if ( !one )
		return false;

	lathe::aim aim;

	if ( over && !made.scene.orbiting ) {

		latch_spot spot;
		double from [ 3 ] = { };
		stock::vector3 toward;

		handling_ray ( view, made.ui.pointer.x, made.ui.pointer.y, from, toward );
		aim.over = latching_surface ( made.latches, in, journal_span ( *made.doc ), world::entity ( ), from, toward, spot );

		if ( aim.over ) {

			aim.on = world::scene_key ( in, spot.on );

		} else {

			const view_grid& grid = made.hiding.grid;
			stock::vector3 up = stock::rotate ( grid.turn, { 0.0f, 1.0f, 0.0f } );
			stock::vector3 away = { static_cast < float > ( grid.at [ 0 ] - from [ 0 ] ), static_cast < float > ( grid.at [ 1 ] - from [ 1 ] ), static_cast < float > ( grid.at [ 2 ] - from [ 2 ] ) };
			float facing = stock::dot ( up, toward );
			float far = facing != 0.0f ? stock::dot ( up, away ) / facing : -1.0f;

			aim.over = far > 0.0f && far < static_cast < float > ( MEASURING_FAR );
			spot.normal = up;

			if ( aim.over )
				handling_offset ( from, toward, far, spot.at );

		}

		aim.point = { spot.at [ 0 ], spot.at [ 1 ], spot.at [ 2 ] };
		aim.normal = { spot.normal.x, spot.normal.y, spot.normal.z };

	}

	views_aiming_run ( made, in, *one, aim );

	return true;

}

bool workshop::views_aiming_flat ( shell& made, float x, float y, float width, float height, bool over ) {

	const code::errand* one = views_aiming_held ( made );

	if ( !one || !made.doc || !made.doc->in )
		return false;

	lathe::aim aim;
	double at [ 2 ] = { };

	aim.flat = true;
	aim.over = over && !made.scene.panning;
	aim.normal = { 0.0f, 0.0f, 1.0f };

	if ( aim.over ) {

		views_scene_to_world ( made.scene.camera, x, y, width, height, made.ui.pointer.x, made.ui.pointer.y, at [ 0 ], at [ 1 ] );
		aim.point = { at [ 0 ], at [ 1 ], 0.0 };

	}

	views_aiming_run ( made, *made.doc->in, *one, aim );

	return true;

}

void workshop::views_aiming_run ( shell& made, const world::world& in, const code::errand& one, lathe::aim& aim ) {

	const gui::pointer_state& pointer = made.ui.pointer;
	aim_visit visit;
	lathe::aim_calls calls;

	aim.pressed = aim.over && pointer.down && !made.ui.was_down && !pointer.alt;
	made.aims.dragging = aim.pressed || made.aims.dragging;
	aim.held = made.aims.dragging && pointer.down;
	aim.released = made.aims.dragging && !pointer.down;
	aim.shift = pointer.shift;
	aim.control = pointer.control;

	if ( aim.released )
		made.aims.dragging = false;

	views_aiming_calls ( calls );
	visit.made = &made;
	visit.in = &in;
	visit.tool = one.name;
	visit.answer = paning_words ( made.panes.answers, one.name, "answer", "" )->value;
	aim.calls = &calls;
	aim.self = &visit;
	one.aims ( aim );

}

void workshop::views_aiming_draw ( const shell& made, graphics::canvas& paint, float x, float y, float width, float height ) {

	if ( made.aims.tool.empty ( ) || made.play.playing )
		return;

	for ( const aim_line& one : made.aims.lines ) {

		float ax = 0.0f;
		float ay = 0.0f;
		float bx = 0.0f;
		float by = 0.0f;

		if ( views_measure_screen ( made, one.from, x, y, width, height, ax, ay ) && views_measure_screen ( made, one.to, x, y, width, height, bx, by ) )
			graphics::canvas_line ( paint, ax, ay, bx, by, 2.0f, one.ink );

	}

	for ( const aim_words& one : made.aims.words ) {

		float ax = 0.0f;
		float ay = 0.0f;

		if ( views_measure_screen ( made, one.at, x, y, width, height, ax, ay ) )
			views_scene_tag ( made, paint, one.said.get ( ), ax + SPACE_TAG_GAP, ay - SPACE_TAG_GAP, x + width );

	}

}

void workshop::views_aiming_calls ( lathe::aim_calls& out ) {

	out.line = views_aiming_line;
	out.words = views_aiming_words;
	out.say = views_aiming_say;
	out.run = views_aiming_command;
	out.answer = views_aiming_answer;
	out.keep = views_aiming_keep;
	out.selected_count = views_aiming_count;
	out.selected = views_aiming_selected;

}

void workshop::views_aiming_line ( void* self, const lathe::vector3d* from, const lathe::vector3d* to, const lathe::vector4* ink ) {

	shell& made = *static_cast < aim_visit* > ( self )->made;

	if ( made.aims.lines.count ( ) < AIMING_LINES_MOST )
		made.aims.lines.push ( { { from->x, from->y, from->z }, { to->x, to->y, to->z }, { ink->x, ink->y, ink->z, ink->w } } );

}

void workshop::views_aiming_words ( void* self, const lathe::vector3d* at, const char* said, const lathe::report_value* given, int32_t count ) {

	aim_visit& visit = *static_cast < aim_visit* > ( self );
	stock::writer out;

	if ( visit.made->aims.words.count ( ) >= AIMING_WORDS_MOST )
		return;

	play::telling_write ( *visit.in, said ? said : "", given, count, out );
	visit.made->aims.words.push ( { { at->x, at->y, at->z }, out.take ( ) } );

}

void workshop::views_aiming_say ( void* self, const char* said, const lathe::report_value* given, int32_t count ) {

	aim_visit& visit = *static_cast < aim_visit* > ( self );
	stock::writer out;

	play::telling_write ( *visit.in, said ? said : "", given, count, out );
	visit.made->status = out.take ( );

}

void workshop::views_aiming_command ( void* self, const char* command, const lathe::report_value* given, int32_t count ) {

	aim_visit& visit = *static_cast < aim_visit* > ( self );

	if ( visit.made->panes.lines.count ( ) < PANING_LINES_MOST )
		visit.made->panes.lines.push ( { visit.tool, errands_command ( *visit.in, command ? command : "", given, count ) } );

}

const char* workshop::views_aiming_answer ( void* self ) {

	return static_cast < aim_visit* > ( self )->answer.get ( );

}

double* workshop::views_aiming_keep ( void* self, const char* key, double fallback, bool shared ) {

	aim_visit& visit = *static_cast < aim_visit* > ( self );

	return paning_keep ( visit.made->panes, shared ? stock::text ( ) : visit.tool, key ? key : "", fallback );

}

int32_t workshop::views_aiming_count ( void* self ) {

	const shell& made = *static_cast < aim_visit* > ( self )->made;

	return made.chosen.count ( ) > 0 ? made.chosen.count ( ) : made.selected ? 1 : 0;

}

uint64_t workshop::views_aiming_selected ( void* self, int32_t index ) {

	const shell& made = *static_cast < aim_visit* > ( self )->made;

	if ( made.chosen.empty ( ) )
		return index == 0 ? made.selected : 0;

	return index >= 0 && index < made.chosen.count ( ) ? made.chosen [ index ] : 0;

}