#include "workshop/views/space/space.h"
#include "workshop/views/scene/scene.h"
#include "workshop/naming/naming.h"
#include "play/drawing/drawing.h"
#include "world/lines/lines.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/selectable/selectable.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool workshop::views_space_wanted ( const world::world& in, uint32_t scene ) {

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		bool solid = false;

		if ( one.valid ( ) && world::scene_of ( in, one ) == scene && views_space_counts ( in, one, solid ) )
			return true;

	}

	return false;

}

bool workshop::views_space_counts ( const world::world& in, world::entity one, bool& solid ) {

	solid = in.types.mesh_3d >= 0 && world::world_has ( in, one, in.types.mesh_3d );

	return solid || ( in.types.camera_3d >= 0 && world::world_has ( in, one, in.types.camera_3d ) ) || ( in.types.light_3d >= 0 && world::world_has ( in, one, in.types.light_3d ) );

}

void workshop::views_space_eye ( const scene_orbit& orbit, double* eye ) {

	double flat = stock::cos ( orbit.pitch );

	eye [ 0 ] = orbit.pivot [ 0 ] + orbit.distance * stock::sin ( orbit.yaw ) * flat;
	eye [ 1 ] = orbit.pivot [ 1 ] + orbit.distance * stock::sin ( orbit.pitch );
	eye [ 2 ] = orbit.pivot [ 2 ] + orbit.distance * stock::cos ( orbit.yaw ) * flat;

}

void workshop::views_space_matrix ( const scene_orbit& orbit, float aspect, float* view_projection ) {

	double eye [ 3 ] = { };

	views_space_eye ( orbit, eye );

	stock::vector3 target = { static_cast < float > ( orbit.pivot [ 0 ] - eye [ 0 ] ), static_cast < float > ( orbit.pivot [ 1 ] - eye [ 1 ] ), static_cast < float > ( orbit.pivot [ 2 ] - eye [ 2 ] ) };
	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, 0.0f }, target, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( SPACE_FIELD_Y * stock::pi_float / 180.0f, aspect > 0.0f ? aspect : 1.0f, SPACE_NEAR, SPACE_FAR );
	stock::matrix4 both = lens * look;

	stock::bytes_copy ( view_projection, &both, 64 );

}

void workshop::views_space_ray ( const scene_orbit& orbit, float x, float y, float width, float height, float px, float py, double* from, float* toward ) {

	views_space_eye ( orbit, from );

	stock::vector3 forward = stock::normalize ( stock::vector3 { static_cast < float > ( orbit.pivot [ 0 ] - from [ 0 ] ), static_cast < float > ( orbit.pivot [ 1 ] - from [ 1 ] ), static_cast < float > ( orbit.pivot [ 2 ] - from [ 2 ] ) } );
	stock::vector3 right = stock::normalize ( stock::cross ( forward, { 0.0f, 1.0f, 0.0f } ) );
	stock::vector3 above = stock::cross ( right, forward );
	float half_y = stock::tan ( SPACE_FIELD_Y * stock::pi_float / 360.0f );
	float half_x = half_y * ( height > 0.0f ? width / height : 1.0f );
	float across = width > 0.0f ? ( px - x ) / width * 2.0f - 1.0f : 0.0f;
	float up = height > 0.0f ? 1.0f - ( py - y ) / height * 2.0f : 0.0f;
	stock::vector3 way = stock::normalize ( forward + right * ( across * half_x ) + above * ( up * half_y ) );

	toward [ 0 ] = way.x;
	toward [ 1 ] = way.y;
	toward [ 2 ] = way.z;

}

bool workshop::views_space_hit_box ( const world::placed_transform& placed, float size, const double* from, const float* toward, float& distance ) {

	stock::quaternion back = stock::conjugate ( placed.rotation );
	stock::vector3 offset = { static_cast < float > ( from [ 0 ] - placed.position.x ), static_cast < float > ( from [ 1 ] - placed.position.y ), static_cast < float > ( from [ 2 ] - placed.position.z ) };
	stock::vector3 start = stock::rotate ( back, offset );
	stock::vector3 way = stock::rotate ( back, { toward [ 0 ], toward [ 1 ], toward [ 2 ] } );
	float origin [ 3 ] = { start.x, start.y, start.z };
	float step [ 3 ] = { way.x, way.y, way.z };
	float scale [ 3 ] = { placed.scale.x, placed.scale.y, placed.scale.z };
	float nearest = -SPACE_HIT_FAR;
	float farthest = SPACE_HIT_FAR;

	for ( int32_t a = 0; a < 3; a++ ) {

		float half = size > 0.0f ? size * 0.5f : stock::max ( stock::abs ( scale [ a ] ) * 0.5f, 0.05f );

		if ( stock::abs ( step [ a ] ) < 1.0e-8f ) {

			if ( stock::abs ( origin [ a ] ) > half )
				return false;

			continue;

		}

		float one = ( -half - origin [ a ] ) / step [ a ];
		float two = ( half - origin [ a ] ) / step [ a ];

		nearest = stock::max ( nearest, stock::min ( one, two ) );
		farthest = stock::min ( farthest, stock::max ( one, two ) );

	}

	if ( farthest < stock::max ( nearest, 0.0f ) )
		return false;

	distance = nearest > 0.0f ? nearest : farthest;

	return true;

}

uint64_t workshop::views_space_pick ( const shell& made, const world::world& in, const double* from, const float* toward, float& distance ) {

	uint64_t best = 0;

	distance = SPACE_HIT_FAR;

	if ( !made.doc )
		return 0;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		bool solid = false;
		float hit = 0.0f;

		if ( !one.valid ( ) || world::scene_of ( in, one ) != made.doc->scene || !views_space_counts ( in, one, solid ) )
			continue;

		if ( views_space_hit_box ( play::drawing_place ( in, one ), solid ? 0.0f : SPACE_GIZMO * 2.0f, from, toward, hit ) && hit < distance ) {

			distance = hit;
			best = world::scene_key ( in, one );

		}

	}

	return best;

}

void workshop::views_space_line ( stock::list < graphics::mesh_line >& out, const double* eye, const double* from, const double* to, const float* color ) {

	graphics::mesh_line made;

	for ( int32_t i = 0; i < 3; i++ ) {

		made.from [ i ] = static_cast < float > ( from [ i ] - eye [ i ] );
		made.to [ i ] = static_cast < float > ( to [ i ] - eye [ i ] );

	}

	for ( int32_t i = 0; i < 4; i++ )
		made.color [ i ] = color [ i ];

	out.push ( made );

}

void workshop::views_space_grid ( const double* eye, bool dark, stock::list < graphics::mesh_line >& out ) {

	const float minor [ 4 ] = { dark ? 0.6f : 0.2f, dark ? 0.62f : 0.22f, dark ? 0.66f : 0.26f, 0.16f };
	const float major [ 4 ] = { dark ? 0.6f : 0.2f, dark ? 0.62f : 0.22f, dark ? 0.66f : 0.26f, 0.34f };
	const float x_axis [ 4 ] = { 0.86f, 0.32f, 0.3f, 0.8f };
	const float z_axis [ 4 ] = { 0.3f, 0.52f, 0.92f, 0.8f };
	double reach = static_cast < double > ( SPACE_GRID_HALF );
	double lift = stock::max ( 0.002, stock::abs ( eye [ 1 ] ) * SPACE_GRID_LIFT );

	for ( int32_t i = -SPACE_GRID_HALF; i <= SPACE_GRID_HALF; i++ ) {

		double at = static_cast < double > ( i );
		const double along_z [ 2 ] [ 3 ] = { { at, lift, -reach }, { at, lift, reach } };
		const double along_x [ 2 ] [ 3 ] = { { -reach, lift, at }, { reach, lift, at } };
		const float* tone = i == 0 ? nullptr : i % SPACE_GRID_MAJOR == 0 ? major : minor;

		views_space_line ( out, eye, along_z [ 0 ], along_z [ 1 ], tone ? tone : z_axis );
		views_space_line ( out, eye, along_x [ 0 ], along_x [ 1 ], tone ? tone : x_axis );

	}

}

void workshop::views_space_box ( const world::placed_transform& placed, float size, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	double corners [ 8 ] [ 3 ] = { };
	const int32_t edges [ 12 ] [ 2 ] = { { 0, 1 }, { 1, 3 }, { 3, 2 }, { 2, 0 }, { 4, 5 }, { 5, 7 }, { 7, 6 }, { 6, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };

	for ( int32_t c = 0; c < 8; c++ ) {

		float sign [ 3 ] = { ( c & 1 ) ? 0.5f : -0.5f, ( c & 2 ) ? 0.5f : -0.5f, ( c & 4 ) ? 0.5f : -0.5f };
		stock::vector3 local = { sign [ 0 ] * ( size > 0.0f ? size : placed.scale.x ), sign [ 1 ] * ( size > 0.0f ? size : placed.scale.y ), sign [ 2 ] * ( size > 0.0f ? size : placed.scale.z ) };
		stock::vector3 turned = stock::rotate ( placed.rotation, local );

		corners [ c ] [ 0 ] = placed.position.x + turned.x;
		corners [ c ] [ 1 ] = placed.position.y + turned.y;
		corners [ c ] [ 2 ] = placed.position.z + turned.z;

	}

	for ( int32_t e = 0; e < 12; e++ )
		views_space_line ( out, eye, corners [ edges [ e ] [ 0 ] ], corners [ edges [ e ] [ 1 ] ], color );

}

void workshop::views_space_gizmos ( const world::world& in, uint32_t scene, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) || world::scene_of ( in, one ) != scene )
			continue;

		world::placed_transform placed = play::drawing_place ( in, one );
		double at [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };

		if ( in.types.camera_3d >= 0 && world::world_has ( in, one, in.types.camera_3d ) ) {

			const float signs [ 4 ] [ 2 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };
			double ends [ 4 ] [ 3 ] = { };

			for ( int32_t c = 0; c < 4; c++ ) {

				stock::vector3 corner = stock::rotate ( placed.rotation, { signs [ c ] [ 0 ] * SPACE_FRUSTUM * 0.8f, signs [ c ] [ 1 ] * SPACE_FRUSTUM * 0.45f, -SPACE_FRUSTUM } );

				ends [ c ] [ 0 ] = at [ 0 ] + corner.x;
				ends [ c ] [ 1 ] = at [ 1 ] + corner.y;
				ends [ c ] [ 2 ] = at [ 2 ] + corner.z;
				views_space_line ( out, eye, at, ends [ c ], color );

			}

			for ( int32_t c = 0; c < 4; c++ )
				views_space_line ( out, eye, ends [ c ], ends [ ( c + 1 ) % 4 ], color );

		}

		if ( in.types.light_3d >= 0 && world::world_has ( in, one, in.types.light_3d ) ) {

			stock::vector3 way = stock::rotate ( placed.rotation, { 0.0f, 0.0f, -SPACE_SUN_ARROW } );
			double end [ 3 ] = { at [ 0 ] + way.x, at [ 1 ] + way.y, at [ 2 ] + way.z };

			views_space_line ( out, eye, at, end, color );
			views_space_box ( placed, SPACE_GIZMO, eye, color, out );

		}

	}

}

void workshop::views_space_frame ( shell& made ) {

	const world::world* in = shell_world ( made );

	made.orbit = scene_orbit ( );
	made.orbit.framed = true;

	if ( !in || !made.doc )
		return;

	double least [ 3 ] = { };
	double most [ 3 ] = { };
	bool any = false;

	for ( int32_t index = 0; index < in->entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in->entities, static_cast < uint32_t > ( index ) );
		bool solid = false;

		if ( !one.valid ( ) || world::scene_of ( *in, one ) != made.doc->scene || !views_space_counts ( *in, one, solid ) || !solid )
			continue;

		uint32_t shape = 0;

		stock::bytes_copy ( &shape, world::world_read ( *in, one, in->types.mesh_3d ), 4 );

		if ( shape == lathe::MESH_3D_PLANE )
			continue;

		world::placed_transform placed = play::drawing_place ( *in, one );
		double reach = 0.5 * stock::max ( stock::max ( stock::abs ( placed.scale.x ), stock::abs ( placed.scale.y ) ), stock::abs ( placed.scale.z ) );
		double at [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };

		if ( reach > 25.0 )
			reach = 1.0;

		for ( int32_t a = 0; a < 3; a++ ) {

			least [ a ] = any ? stock::min ( least [ a ], at [ a ] - reach ) : at [ a ] - reach;
			most [ a ] = any ? stock::max ( most [ a ], at [ a ] + reach ) : at [ a ] + reach;

		}

		any = true;

	}

	if ( !any )
		return;

	double size = 0.0;

	for ( int32_t a = 0; a < 3; a++ ) {

		made.orbit.pivot [ a ] = ( least [ a ] + most [ a ] ) * 0.5;
		size = stock::max ( size, most [ a ] - least [ a ] );

	}

	made.orbit.distance = stock::clamp ( static_cast < float > ( size * 1.6 ), SPACE_NEAREST * 4.0f, SPACE_FARTHEST );

}

void workshop::views_space_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const world::world* in = shell_world ( made );
	graphics::scene_view view;
	double eye [ 3 ] = { };
	const float dark_sky [ 4 ] = { 0.15f, 0.155f, 0.165f, 1.0f };
	const float light_sky [ 4 ] = { 0.8f, 0.81f, 0.83f, 1.0f };
	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );
	const float gizmo [ 4 ] = { made.dark ? 0.78f : 0.25f, made.dark ? 0.8f : 0.27f, made.dark ? 0.84f : 0.3f, 0.9f };

	if ( width <= 0.0f || height <= 0.0f )
		return;

	views_space_eye ( made.orbit, eye );
	views_space_matrix ( made.orbit, width / height, view.view_projection );

	for ( int32_t i = 0; i < 4; i++ )
		view.clear [ i ] = made.dark ? dark_sky [ i ] : light_sky [ i ];

	if ( in && made.doc ) {

		world::world& open = const_cast < world::world& > ( *in );
		stock::vector3d origin = { eye [ 0 ], eye [ 1 ], eye [ 2 ] };
		world::entity chosen = made.selected ? world::scenes_find ( *in, made.selected ) : world::entity ( );
		bool solid = false;

		play::drawing_light ( open, view.light );
		play::drawing_meshes_gather ( open, origin, view.items );
		views_space_gizmos ( *in, made.doc->scene, eye, gizmo, view.lines );

		if ( chosen.valid ( ) && views_space_counts ( *in, chosen, solid ) )
			views_space_box ( play::drawing_place ( *in, chosen ), solid ? 0.0f : SPACE_GIZMO * 2.0f, eye, accent, view.lines );

	}

	views_space_grid ( eye, made.dark, view.lines );
	graphics::canvas_scene ( paint, view, x, y, width, height );

}

void workshop::views_space ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );

	if ( !in || !made.doc )
		return;

	if ( !made.orbit.framed )
		views_space_frame ( made );

	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	float px = ui.pointer.x;
	float py = ui.pointer.y;

	if ( over && ui.pointer.wheel != 0.0f )
		made.orbit.distance = stock::clamp ( made.orbit.distance * static_cast < float > ( stock::pow ( static_cast < double > ( SPACE_ZOOM ), static_cast < double > ( ui.pointer.wheel ) ) ), SPACE_NEAREST, SPACE_FARTHEST );

	if ( ui.pointer.panning && ( over || made.was_orbiting ) ) {

		if ( made.was_orbiting ) {

			float dx = px - made.orbit_x;
			float dy = py - made.orbit_y;

			if ( ui.pointer.right ) {

				made.orbit.yaw -= dx * SPACE_TURN;
				made.orbit.pitch = stock::clamp ( made.orbit.pitch + dy * SPACE_TURN, -SPACE_PITCH_MOST, SPACE_PITCH_MOST );

			} else {

				double eye [ 3 ] = { };

				views_space_eye ( made.orbit, eye );

				stock::vector3 forward = stock::normalize ( stock::vector3 { static_cast < float > ( made.orbit.pivot [ 0 ] - eye [ 0 ] ), static_cast < float > ( made.orbit.pivot [ 1 ] - eye [ 1 ] ), static_cast < float > ( made.orbit.pivot [ 2 ] - eye [ 2 ] ) } );
				stock::vector3 right = stock::normalize ( stock::cross ( forward, { 0.0f, 1.0f, 0.0f } ) );
				stock::vector3 above = stock::cross ( right, forward );
				float per_pixel = made.orbit.distance * 2.0f * stock::tan ( SPACE_FIELD_Y * stock::pi_float / 360.0f ) / stock::max ( height, 1.0f );

				made.orbit.pivot [ 0 ] += static_cast < double > ( -right.x * dx + above.x * dy ) * per_pixel;
				made.orbit.pivot [ 1 ] += static_cast < double > ( -right.y * dx + above.y * dy ) * per_pixel;
				made.orbit.pivot [ 2 ] += static_cast < double > ( -right.z * dx + above.z * dy ) * per_pixel;

			}

		}

		made.was_orbiting = true;
		made.orbit_x = px;
		made.orbit_y = py;

	} else {

		made.was_orbiting = false;

	}

	views_space_move ( made, *in, x, y, width, height );

}

void workshop::views_space_move ( shell& made, const world::world& in, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	bool started = ui.pointer.down && !ui.was_down;
	float px = ui.pointer.x;
	float py = ui.pointer.y;
	double from [ 3 ] = { };
	float toward [ 3 ] = { };

	views_space_ray ( made.orbit, x, y, width, height, px, py, from, toward );

	if ( started && over && made.lifting.id == 0 ) {

		float hit = 0.0f;
		uint64_t picked = views_space_pick ( made, in, from, toward, hit );
		world::entity one = picked ? world::scenes_find ( in, picked ) : world::entity ( );
		double lx = 0.0;
		double ly = 0.0;
		double lz = 0.0;

		made.selected = picked;

		if ( one.valid ( ) )
			made.status = stock::text ( stock::writer ( ).add ( "Selected " ).add ( naming_title ( in, one ) ).get ( ) );

		if ( one.valid ( ) && !made.play.playing && views_scene_local ( in, one, lx, ly, lz ) ) {

			world::placed_transform placed = play::drawing_place ( in, one );

			made.lifting = space_drag ( );
			made.lifting.id = picked;
			made.lifting.height = placed.position.y;
			made.lifting.local [ 0 ] = lx;
			made.lifting.local [ 1 ] = ly;
			made.lifting.local [ 2 ] = lz;
			made.lifting.from_x = px;
			made.lifting.from_y = py;

			for ( int32_t a = 0; a < 3; a++ )
				made.lifting.start [ a ] = from [ a ] + static_cast < double > ( toward [ a ] * hit );

			if ( stock::abs ( toward [ 1 ] ) > 1.0e-4f ) {

				double along = ( made.lifting.height - from [ 1 ] ) / static_cast < double > ( toward [ 1 ] );

				if ( along > 0.0 )
					for ( int32_t a = 0; a < 3; a++ )
						made.lifting.start [ a ] = from [ a ] + static_cast < double > ( toward [ a ] ) * along;

			}

		}

	}

	if ( made.lifting.id && ui.pointer.down && !made.play.playing ) {

		bool far = stock::abs ( px - made.lifting.from_x ) + stock::abs ( py - made.lifting.from_y ) >= SPACE_DRAG_START;
		double along = stock::abs ( toward [ 1 ] ) > 1.0e-4f ? ( made.lifting.height - from [ 1 ] ) / static_cast < double > ( toward [ 1 ] ) : -1.0;

		if ( ( far || made.lifting.moved ) && along > 0.0 && along < static_cast < double > ( SPACE_FAR ) ) {

			double nx = made.lifting.local [ 0 ] + from [ 0 ] + static_cast < double > ( toward [ 0 ] ) * along - made.lifting.start [ 0 ];
			double nz = made.lifting.local [ 2 ] + from [ 2 ] + static_cast < double > ( toward [ 2 ] ) * along - made.lifting.start [ 2 ];

			nx = ui.pointer.control ? views_scene_snap ( nx, 0.5 ) : stock::round ( nx * 1000.0 ) / 1000.0;
			nz = ui.pointer.control ? views_scene_snap ( nz, 0.5 ) : stock::round ( nz * 1000.0 ) / 1000.0;

			if ( !made.lifting.moved ) {

				journal_begin ( *made.doc, "Move entity", made.at ? made.at->actor.get ( ) : "" );
				made.lifting.moved = true;

			}

			stock::writer value;

			value.fixed ( nx, 3 ).letter ( ' ' ).fixed ( made.lifting.local [ 1 ], 3 ).letter ( ' ' ).fixed ( nz, 3 );
			journal_set ( *made.doc, made.lifting.id, "position.value", value.get ( ) );

		}

	}

	if ( made.lifting.id && !ui.pointer.down ) {

		world::entity moved = world::scenes_find ( in, made.lifting.id );

		if ( made.lifting.moved && journal_end ( *made.doc ) && moved.valid ( ) )
			shell_say ( made, stock::text ( stock::writer ( ).add ( "moved " ).add ( naming_title ( in, moved ) ).get ( ) ).get ( ) );

		made.lifting = space_drag ( );

	}

}

void workshop::views_space_modes ( shell& made, float x, float y ) {

	gui::context& ui = made.ui;
	int32_t bar = gui::overlay ( ui, "modes", x + made.look.space, y + made.look.space, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ bar ].axis = gui::node_axis::ROW;
	ui.nodes [ bar ].padding = 2.0f;
	ui.nodes [ bar ].gap = 2.0f;
	gui::blocking ( ui, bar );

	if ( views_space_mode_button ( made, "2D", !made.scene_3d ) )
		made.scene_3d = false;

	if ( views_space_mode_button ( made, "3D", made.scene_3d ) )
		made.scene_3d = true;

	gui::end ( ui );

}

bool workshop::views_space_mode_button ( shell& made, const char* words, bool picked ) {

	gui::context& ui = made.ui;
	int32_t at = ui.nodes.count ( );
	bool clicked = gui::selectable ( ui, words, picked );

	ui.nodes [ at ].flat = true;
	ui.nodes [ at ].padding = made.look.space;
	ui.nodes [ at ].want_height = made.look.control_height - 2.0f;

	return clicked;

}