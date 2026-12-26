#include "play/paneling/paneling.h"
#include "play/drawing/drawing.h"
#include "play/framing/framing.h"
#include "play/interface/interface.h"
#include "play/marking/marking.h"
#include "play/presenting/presenting.h"
#include "play/probing/probing.h"
#include "play/readying/readying.h"
#include "os/time/clock/clock.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"

constinit play::paneling_hold play::paneling_now;

void play::paneling_close ( ) {

	stock::spin_hold held ( paneling_now.guard );

	if ( !paneling_now.open )
		return;

	for ( panel_slot* one : *paneling_now.open )
		stock::destroy ( one );

	stock::destroy ( paneling_now.open );
	paneling_now.open = nullptr;

}

stock::name play::paneling_name ( const world::world& in, world::entity one ) {

	const world::world* where = &in;
	uint64_t key = stock::hash_bytes ( &one, sizeof ( one ), stock::hash_bytes ( &where, sizeof ( where ) ) );

	return stock::name ( stock::writer ( ).add ( "panel " ).natural ( key ).get ( ) );

}

bool play::paneling_read ( const world::world& in, world::entity one, panel_form& out ) {

	lathe::interface_panel panel;

	if ( in.types.interface_panel < 0 || !world::cells_read ( in, one, in.types.interface_panel, panel ) || panel.size.x <= 0.0f || panel.size.y <= 0.0f )
		return false;

	out.one = one;
	out.placed = drawing_place ( in, one );
	out.width = panel.size.x;
	out.height = panel.size.y;
	out.bend = stock::clamp ( panel.curve, -PANELING_BEND_MOST, PANELING_BEND_MOST ) * stock::pi_float / 180.0f;
	out.bend = stock::abs ( out.bend ) < PANELING_FLAT ? 0.0f : out.bend;
	out.reach = panel.reach;
	out.across = static_cast < int32_t > ( stock::clamp ( panel.across, static_cast < uint32_t > ( PANELING_SIDE_LEAST ), static_cast < uint32_t > ( PANELING_SIDE_MOST ) ) );
	out.down = static_cast < int32_t > ( stock::clamp ( panel.down, static_cast < uint32_t > ( PANELING_SIDE_LEAST ), static_cast < uint32_t > ( PANELING_SIDE_MOST ) ) );
	out.lit = panel.lit;
	out.clicks = panel.clicks;

	return true;

}

stock::vector3 play::paneling_point ( const panel_form& of, float across, stock::vector3& normal ) {

	if ( of.bend == 0.0f ) {

		normal = { 0.0f, 0.0f, 1.0f };

		return { ( across - 0.5f ) * of.width, 0.0f, 0.0f };

	}

	float side = of.bend > 0.0f ? 1.0f : -1.0f;
	float radius = of.width / stock::abs ( of.bend );
	float turn = ( across - 0.5f ) * stock::abs ( of.bend );
	float sine = stock::sin ( turn );
	float cosine = stock::cos ( turn );

	normal = { -side * sine, 0.0f, cosine };

	return { radius * sine, 0.0f, side * radius * ( 1.0f - cosine ) };

}

bool play::paneling_meet ( const panel_form& of, const panel_ray& ray, panel_met& out ) {

	stock::quaternion back = stock::conjugate ( of.placed.rotation );
	stock::vector3 scale = of.placed.scale;

	if ( stock::abs ( scale.x * scale.y * scale.z ) < 0.000001f )
		return false;

	stock::vector3 from = stock::rotate ( back, stock::relative ( ray.from, of.placed.position ) );
	stock::vector3 way = stock::rotate ( back, ray.way );
	float times [ 2 ] = { -1.0f, -1.0f };

	from = { from.x / scale.x, from.y / scale.y, from.z / scale.z };
	way = { way.x / scale.x, way.y / scale.y, way.z / scale.z };

	float radius = of.bend != 0.0f ? of.width / stock::abs ( of.bend ) : 0.0f;
	float side = of.bend > 0.0f ? 1.0f : -1.0f;

	if ( of.bend == 0.0f ) {

		if ( way.z == 0.0f )
			return false;

		times [ 0 ] = -from.z / way.z;

	} else {

		float deep = from.z - side * radius;
		float a = way.x * way.x + way.z * way.z;
		float b = from.x * way.x + deep * way.z;
		float c = from.x * from.x + deep * deep - radius * radius;
		float inside = b * b - a * c;

		if ( a < 0.0000001f || inside < 0.0f )
			return false;

		float root = stock::sqrt ( inside );

		times [ 0 ] = ( -b - root ) / a;
		times [ 1 ] = ( -b + root ) / a;

	}

	for ( float time : times ) {

		stock::vector3 at = from + way * time;
		stock::vector3 normal;

		if ( time <= 0.0f )
			continue;

		float across = of.bend == 0.0f ? at.x / of.width + 0.5f : stock::atan2 ( at.x, radius - side * at.z ) / stock::abs ( of.bend ) + 0.5f;
		float down = 0.5f - at.y / of.height;

		if ( across < 0.0f || across > 1.0f || down < 0.0f || down > 1.0f )
			continue;

		paneling_point ( of, across, normal );

		if ( stock::dot ( normal, way ) >= 0.0f )
			continue;

		out.x = across * static_cast < float > ( of.across );
		out.y = down * static_cast < float > ( of.down );
		out.distance = time;

		return true;

	}

	return false;

}

bool play::paneling_box ( const world::world& in, world::entity one, world::placed_transform& placed ) {

	panel_form of;

	if ( !paneling_read ( in, one, of ) )
		return false;

	stock::vector3 normal;
	float wide = of.width * 0.5f;
	float deep = 0.0f;

	if ( of.bend != 0.0f ) {

		float half = stock::abs ( of.bend ) * 0.5f;

		wide = half >= stock::pi_float * 0.5f ? of.width / stock::abs ( of.bend ) : paneling_point ( of, 1.0f, normal ).x;
		deep = paneling_point ( of, 1.0f, normal ).z;

	}

	stock::vector3 middle = stock::rotate ( of.placed.rotation, { 0.0f, 0.0f, deep * 0.5f * of.placed.scale.z } );

	placed = of.placed;
	placed.position = { placed.position.x + static_cast < double > ( middle.x ), placed.position.y + static_cast < double > ( middle.y ), placed.position.z + static_cast < double > ( middle.z ) };
	placed.scale = placed.scale * stock::vector3 { wide * 2.0f, of.height, stock::max ( stock::abs ( deep ), PANELING_THIN ) };

	return true;

}

void play::paneling_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	if ( in.types.interface_panel < 0 )
		return;

	while ( world::query_each ( in, in.types.interface_panel, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			panel_form of;
			graphics::mesh_item item;
			graphics::mesh_sheet sheet;

			if ( !framing_shown ( in, one, sees ) || !paneling_read ( in, one, of ) )
				continue;

			int32_t columns = of.bend == 0.0f ? 1 : stock::max ( PANELING_COLUMNS_LEAST, static_cast < int32_t > ( stock::ceil ( stock::abs ( of.bend ) / PANELING_COLUMN ) ) );

			for ( int32_t i = 0; i <= columns; i++ ) {

				float across = static_cast < float > ( i ) / static_cast < float > ( columns );
				stock::vector3 normal;
				stock::vector3 at = paneling_point ( of, across, normal );

				for ( int32_t k = 0; k < 2; k++ ) {

					const float place [ 3 ] = { at.x, k == 0 ? of.height * 0.5f : of.height * -0.5f, at.z };
					const float picture [ 2 ] = { across, static_cast < float > ( k ) };

					graphics::sheets_point ( sheet, place, &normal.x, picture );

				}

			}

			for ( int32_t i = 0; i < columns; i++ ) {

				uint32_t first = static_cast < uint32_t > ( i * 2 );
				const uint32_t corners [ 6 ] = { first, first + 1, first + 3, first, first + 3, first + 2 };

				sheet.corners.add ( corners, 6 );

			}

			graphics::sheets_seal ( sheet );
			item.sheet = stock::shared < graphics::mesh_sheet > ( stock::move ( sheet ), stock::memory_tag::RENDER );
			item.picture = stock::name ( stock::writer ( ).add ( LIVING_PREFIX ).add ( paneling_name ( in, one ).get ( ) ).get ( ) );
			item.blend = MESH_BLEND_ALPHA;
			item.casts = false;
			item.rough = 0.8f;
			item.layers = drawing_layers ( in, one );
			item.mark = marking_number ( in, one );
			item.order = drawing_order ( in, one );
			item.bright = !of.lit;

			for ( int32_t i = 0; i < 3 && !of.lit; i++ ) {

				item.color [ i ] = 0.0f;
				item.glow [ i ] = 1.0f;

			}

			stock::matrix4 model;
			const stock::vector3 sides [ 3 ] = {
				stock::rotate ( of.placed.rotation, { of.placed.scale.x, 0.0f, 0.0f } ),
				stock::rotate ( of.placed.rotation, { 0.0f, of.placed.scale.y, 0.0f } ),
				stock::rotate ( of.placed.rotation, { 0.0f, 0.0f, of.placed.scale.z } )
			};
			stock::vector3 at = stock::relative ( of.placed.position, origin );

			for ( int32_t i = 0; i < 3; i++ )
				model.columns [ i ] = { sides [ i ].x, sides [ i ].y, sides [ i ].z, 0.0f };

			model.columns [ 3 ] = { at.x, at.y, at.z, 1.0f };
			stock::bytes_copy ( item.model, &model, 64 );
			out.push ( item );

		}

	}

}

void play::paneling_aim ( world::world& in, const gui::stage& main, float width, float height, panel_ray& out ) {

	drawing_seat seats [ DRAWING_EYES_MOST ];
	const gui::pointer_state& pointer = main.pointer;
	int32_t count = drawing_seats ( in, in.types.camera_3d, seats );

	if ( !pointer.looking && ( !pointer.inside || gui::nodes_over_block ( main.ui ) ) )
		return;

	for ( int32_t i = 0; i < count; i++ ) {

		drawing_eye eye;
		drawing_box box;

		if ( seats [ i ].whole )
			drawing_find_eye ( in, eye );
		else
			drawing_eye_read ( in, seats [ i ], eye );

		if ( !drawing_part ( { eye.part [ 0 ], eye.part [ 1 ], eye.part [ 2 ], eye.part [ 3 ] }, width, height, box ) )
			continue;

		if ( !pointer.looking && ( pointer.x < box.left || pointer.y < box.top || pointer.x > box.left + box.width || pointer.y > box.top + box.height ) )
			continue;

		float across = pointer.looking ? 0.0f : ( pointer.x - box.left ) / box.width * 2.0f - 1.0f;
		float up = pointer.looking ? 0.0f : 1.0f - ( pointer.y - box.top ) / box.height * 2.0f;
		float wide = box.width / box.height;
		stock::vector3 right_way = stock::rotate ( eye.turn, { 1.0f, 0.0f, 0.0f } );
		stock::vector3 up_way = stock::rotate ( eye.turn, { 0.0f, 1.0f, 0.0f } );
		stock::vector3 ahead = stock::rotate ( eye.turn, { 0.0f, 0.0f, -1.0f } );
		float half = eye.flat > 0.0f ? eye.flat * 0.5f : stock::tan ( eye.field_y * stock::pi_float / 360.0f );
		stock::vector3 aside = right_way * ( ( across + 2.0f * eye.shift [ 0 ] ) * half * wide ) + up_way * ( ( up + 2.0f * eye.shift [ 1 ] ) * half );

		out.from = eye.place;
		out.way = eye.flat > 0.0f ? ahead : stock::normalize ( ahead + aside );
		out.on = true;
		out.down = pointer.looking ? pointer.aimed || main.steer.confirm : pointer.down;
		out.wheel = main.ui.pointer.wheel;

		if ( eye.flat > 0.0f )
			out.from = { eye.place.x + static_cast < double > ( aside.x ), eye.place.y + static_cast < double > ( aside.y ), eye.place.z + static_cast < double > ( aside.z ) };

		return;

	}

}

bool play::paneling_hidden ( world::world& in, const panel_ray& ray, world::entity one, float distance ) {

	const float from [ 3 ] = { static_cast < float > ( ray.from.x ), static_cast < float > ( ray.from.y ), static_cast < float > ( ray.from.z ) };
	lathe::hit met;

	if ( distance <= PANELING_BEFORE || probing_run ( in, probing_line ( from, &ray.way.x, distance - PANELING_BEFORE, LATHE_LAYERS_ALL, world::entity ( ) ), &met, nullptr, 1 ) <= 0 )
		return false;

	world::entity what = world::cells_link ( in, met.what );

	return what != one && !world::hierarchy_descends ( in, one, what );

}

play::panel_slot* play::paneling_slot ( const world::world& in, world::entity one, int64_t now ) {

	stock::spin_hold held ( paneling_now.guard );

	if ( !paneling_now.open )
		paneling_now.open = stock::create < stock::list < panel_slot* > > ( stock::memory_tag::RENDER );

	stock::list < panel_slot* >& all = *paneling_now.open;
	panel_slot* found = nullptr;

	for ( int32_t i = all.count ( ) - 1; i >= 0; i-- ) {

		panel_slot* slot = all [ i ];

		if ( slot->in == &in && slot->one == one ) {

			found = slot;

		} else if ( now - slot->used > PANELING_KEPT_NANOSECONDS ) {

			stock::destroy ( slot );
			all.remove ( i );

		}

	}

	if ( !found ) {

		found = stock::create < panel_slot > ( stock::memory_tag::RENDER );
		found->in = &in;
		found->one = one;
		found->stage.face_first = PANELING_FACES + paneling_now.faces++ % PANELING_FACE_SPANS * PANELING_FACE_STEP;
		all.push ( found );

	}

	found->used = now;

	return found;

}

void play::paneling_dress ( gui::stage& stage, const gui::stage& main, int64_t now ) {

	interface_style_want ( stage, main.sheet_root, main.sheet_path );
	interface_strings_want ( stage, main.strings_root, main.strings_folder, main.strings_language );
	interface_style_poll ( stage, now );
	interface_strings_poll ( stage, now );
	stage.fit = gui::stage_fit ( );
	stage.words_next = main.words_next;
	stage.desk = main.desk;

	if ( main.languages.current >= 0 )
		gui::strings_pick ( stage.languages, main.languages.tables [ main.languages.current ].code.get ( ) );

}

void play::paneling_draw ( const code::module_output& output, world::world& in, const code::live_screen& screen, const gui::stage& main, const panel_form& of, panel_slot& slot, float wheel ) {

	lathe::interface_page page;
	code::live_screen own = screen;
	code::module_output shown = output;
	gui::stage& stage = slot.stage;
	float width = static_cast < float > ( of.across );
	float height = static_cast < float > ( of.down );

	if ( !screen.paint || !graphics::canvas_board_open ( *screen.paint, paneling_name ( in, of.one ), of.across, of.down ) )
		return;

	own.stage = &stage;
	code::screen_output ( own, shown );
	stage.pointer.wheel = wheel;
	stage.pointer.time = main.ui.pointer.time;

	if ( stage.ui.focus != 0 && main.ui.focus == 0 )
		stage.keys = main.ui.keys;

	gui::stage_begin ( stage, screen.font, screen.face, width, height );

	if ( world::cells_read ( in, of.one, in.types.interface_page, page ) && page.on ) {

		lathe::ui_page_ask ask;
		lathe::ui_page_told told;

		ask.file = world::cells_text ( in, page.file );
		ask.about = page.about.valid ( ) ? page.about : world::cells_entity ( of.one );
		presenting_show ( shown, in, ask, told );

	}

	gui::stage_end ( stage );
	gui::stage_paint ( stage, *screen.paint );
	graphics::canvas_board_close ( *screen.paint );

}

void play::paneling_show ( const code::module_output& output, world::world& in, const code::live_screen& screen, gui::stage& main, const panel_ray& ray, const stock::vector3d& eye, bool plays ) {

	stock::list < panel_form > near;
	world::query_walk walk;
	world::query_chunk chunk;
	panel_met met;
	int64_t now = os::clock_now ( );
	int32_t aimed = -1;

	if ( in.types.interface_panel < 0 )
		return;

	auto apart = [ & ] ( const panel_form& one ) {

		return stock::length ( stock::relative ( one.placed.position, eye ) );

	};

	while ( world::query_each ( in, in.types.interface_panel, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			panel_form made;

			if ( !world::world_shown ( in, chunk.ids [ r ] ) || !paneling_read ( in, chunk.ids [ r ], made ) )
				continue;

			int32_t at = near.count ( );

			if ( at < PANELING_MOST )
				near.push ( made );
			else if ( apart ( made ) >= apart ( near [ --at ] ) )
				continue;

			for ( ; at > 0 && apart ( near [ at - 1 ] ) > apart ( made ); at-- )
				near [ at ] = near [ at - 1 ];

			near [ at ] = made;

		}

	}

	for ( int32_t i = 0; ray.on && i < near.count ( ); i++ ) {

		panel_met one;

		if ( !paneling_meet ( near [ i ], ray, one ) || ( aimed >= 0 && one.distance >= met.distance ) )
			continue;

		aimed = i;
		met = one;

	}

	if ( aimed >= 0 && ( !near [ aimed ].clicks || met.distance > near [ aimed ].reach || paneling_hidden ( in, ray, near [ aimed ].one, met.distance ) ) )
		aimed = -1;

	for ( int32_t i = 0; i < near.count ( ); i++ ) {

		panel_slot& slot = *paneling_slot ( in, near [ i ].one, now );
		gui::pointer_state& pointer = slot.stage.pointer;
		stock::list < stock::text > pressed;

		if ( !plays && slot.paint == screen.paint && now - slot.played < PANELING_GAME_NANOSECONDS )
			continue;

		slot.paint = screen.paint;
		slot.played = plays ? now : 0;
		slot.armed = ray.down ? slot.armed : i == aimed;
		pointer.inside = i == aimed;
		pointer.down = ray.down && slot.armed;

		if ( i == aimed ) {

			pointer.x = met.x;
			pointer.y = met.y;

		}

		paneling_dress ( slot.stage, main, now );
		paneling_draw ( output, in, screen, main, near [ i ], slot, i == aimed ? ray.wheel : 0.0f );
		gui::stage_take ( slot.stage, pressed );

		for ( const stock::text& name : pressed )
			if ( plays )
				gui::stage_press ( main, name.get ( ) );

	}

}

void play::paneling_play ( const code::module_output& output, world::world& in, const code::live_screen& screen, float width, float height ) {

	drawing_eye eye;
	panel_ray ray;

	if ( !screen.stage || in.types.interface_panel < 0 || !readying_holds ( in, in.types.interface_panel ) )
		return;

	drawing_find_eye ( in, eye );
	paneling_aim ( in, *screen.stage, width, height, ray );
	paneling_show ( output, in, screen, *screen.stage, ray, eye.place, true );

}