#include "graphics/eclipsing/bodies/bodies.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/modeling/modeling.h"
#include "graphics/reliefs/reliefs.h"
#include "graphics/shaders/shaders.h"
#include "graphics/shifting/shifting.h"
#include "graphics/wind/wind.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::bodies_deep_source =
	"\n"
	"vertex mesh_to_pixel mesh_deep_vertex ( mesh_point point, mesh_instance from ) {\n"
	"\treturn mesh_placed ( point, from );\n"
	"}\n";

bool graphics::bodies_begin ( mesh_drawer& drawer, stock::text& problem ) {

	body_state& state = drawer.eclipse.bodies;
	shade::result code;
	stock::writer source;

	meshes_source ( source );
	source.add ( bodies_deep_source );
	state.on = drawer.on;
	state.begun = true;

	if ( !shaders_compile ( source.get ( ), "mesh_deep_vertex", code, problem ) )
		return false;

	state.vertex = shaders_make ( drawer.on, code );
	state.deep.desc = drawer.opaque.desc;
	state.deep.desc.vertex = state.vertex;
	state.deep.desc.pixel = gpu::shader ( );
	state.deep.desc.color_count = 0;
	state.deep.desc.name = "model depth";

	for ( int32_t shape = 0; shape < SOLIDS_COUNT; shape++ ) {

		const solid_range& range = drawer.solids.ranges [ 0 ] [ shape ];
		body_box& box = state.boxes [ shape ];

		for ( int32_t p = 0; p < range.point_count; p++ ) {

			const float* at = drawer.solids.points [ range.first_point + p ].position;

			for ( int32_t c = 0; c < 3; c++ ) {

				box.low [ c ] = p == 0 ? at [ c ] : stock::min ( box.low [ c ], at [ c ] );
				box.high [ c ] = p == 0 ? at [ c ] : stock::max ( box.high [ c ], at [ c ] );

			}

		}

	}

	return state.vertex.value != 0;

}

void graphics::bodies_end ( body_state& state ) {

	if ( gpu::device_valid ( state.on ) ) {

		sampling_drop ( state.on, state.deep );
		gpu::shader_destroy ( state.on, state.vertex );
		gpu::buffer_destroy ( state.on, state.placed );

	}

	state = body_state ( );

}

void graphics::bodies_row ( const float* model, const float* low, const float* high, float reach, body_row& out, float& radius ) {

	float whole = 0.0f;

	out = body_row ( );
	stock::bytes_copy ( out.middle, model + 12, 12 );

	for ( int32_t a = 0; a < 3; a++ ) {

		for ( int32_t c = 0; c < 3; c++ ) {

			out.axes [ a ] [ c ] = model [ a * 4 + c ] * ( high [ a ] - low [ a ] ) * 0.5f;
			out.middle [ c ] += model [ a * 4 + c ] * ( high [ a ] + low [ a ] ) * 0.5f;

		}

	}

	if ( reach > 0.0f ) {

		float wide [ 3 ];

		for ( int32_t c = 0; c < 3; c++ )
			wide [ c ] = stock::abs ( out.axes [ 0 ] [ c ] ) + stock::abs ( out.axes [ 1 ] [ c ] ) + stock::abs ( out.axes [ 2 ] [ c ] ) + reach;

		for ( int32_t a = 0; a < 3; a++ )
			for ( int32_t c = 0; c < 3; c++ )
				out.axes [ a ] [ c ] = a == c ? wide [ c ] : 0.0f;

	}

	for ( int32_t c = 0; c < 8; c++ ) {

		float gap = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			float side = ( c & 1 ? out.axes [ 0 ] [ k ] : -out.axes [ 0 ] [ k ] ) + ( c & 2 ? out.axes [ 1 ] [ k ] : -out.axes [ 1 ] [ k ] ) + ( c & 4 ? out.axes [ 2 ] [ k ] : -out.axes [ 2 ] [ k ] );

			gap += side * side;

		}

		whole = stock::max ( whole, gap );

	}

	radius = stock::sqrt ( whole );

}

void graphics::bodies_ball ( const float* middle, float radius, body_row& out ) {

	out = body_row ( );
	stock::bytes_copy ( out.middle, middle, 12 );

	for ( int32_t a = 0; a < 3; a++ )
		out.axes [ a ] [ a ] = radius;

}

float graphics::bodies_reach ( const mesh_drawer& drawer, const mesh_item& item ) {

	const material_slot* look = materials_find ( drawer, item.material );

	return look ? wind_reach ( drawer.wind, *look ) + shifting_reach ( drawer, item.material ) : 0.0f;

}

bool graphics::bodies_wall ( const mesh_drawer& drawer, const mesh_item* items, const repeat_draw& of ) {

	const mesh_item& item = items [ of.item ];

	return of.paint < 0 && of.thin < 0 && of.shifted == 0 && of.made.surface [ 3 ] <= 0.0f && of.made.lit [ 1 ] == stock::floor ( of.made.lit [ 1 ] * 0.25f + 0.5f ) * 4.0f && !item.liquid && materials_wall ( drawer, item.material );

}

void graphics::bodies_solids ( mesh_drawer& drawer, const mesh_item* items, int32_t count ) {

	repeat_draw made;

	made.slot = -1;
	made.points = drawer.points;
	made.look = meshes_plain_set ( drawer, false );

	for ( int32_t shape = 0; shape < SOLIDS_COUNT; shape++ ) {

		const solid_range& range = drawer.solids.ranges [ 0 ] [ shape ];

		for ( int32_t i = 0; i < count; i++ ) {

			if ( static_cast < int32_t > ( items [ i ].shape ) != shape || !meshes_solid_here ( drawer, items [ i ], false ) )
				continue;

			made.item = i;
			made.first_index = range.first_index;
			made.index_count = range.index_count;
			made.made = meshes_instance ( items [ i ] );
			made.made.surface [ 2 ] = 0.0f;
			made.made.surface [ 3 ] = 0.0f;
			drawer.repeats.draws.push ( made );

		}

	}

}

bool graphics::bodies_groups ( mesh_drawer& drawer, const mesh_item* items, int32_t count ) {

	body_state& state = drawer.eclipse.bodies;
	int32_t slot = -1;
	bool fine = true;

	drawer.repeats.draws.clear ( );
	drawer.repeats.all = true;
	flakes_open ( drawer, drawer.eclipse.flakes.view, flakes_ready ( drawer ) ? flake_way::BOTH : flake_way::NONE );
	bodies_solids ( drawer, items, count );

	int32_t solids = drawer.repeats.draws.count ( );

	for ( int32_t i = 0; fine && i < count; i++ )
		fine = !modeling_here ( drawer, items [ i ], false, MESH_BLEND_OPAQUE, slot ) || repeats_gather ( drawer, items, i, slot, false );

	drawer.repeats.all = false;
	flakes_close ( drawer );
	stock::swap ( drawer.repeats.draws, state.groups.draws );

	if ( !fine )
		return false;

	repeats_group ( state.groups, items );

	int32_t total = state.groups.draws.count ( );

	state.solids = solids > 0 ? state.groups.draws [ solids - 1 ].group + 1 : 0;
	state.rows.resize ( total );
	state.spots.resize ( total );
	state.order.resize ( total );
	state.made.resize ( total );
	state.walls.clear ( );
	state.walled = false;

	for ( int32_t g = 0; g < state.groups.groups.count ( ); g++ ) {

		const repeat_group& group = state.groups.groups [ g ];
		const repeat_draw& first = state.groups.draws [ group.first ];
		sift_family family;

		family.start = static_cast < uint32_t > ( group.start );
		family.end = static_cast < uint32_t > ( group.start + group.count );
		family.first_index [ 0 ] = static_cast < uint32_t > ( first.first_index );
		family.index_count [ 0 ] = static_cast < uint32_t > ( first.index_count );
		family.place [ 0 ] = static_cast < uint32_t > ( g );

		for ( int32_t c = 0; c < 3; c++ ) {

			family.low [ c ] = -1.0f;
			family.high [ c ] = 1.0f;

		}

		state.table.families.push ( family );
		state.walls.push ( false );

	}

	outfits_gather ( drawer, items, state.groups );

	stock::list < float > weights;
	int32_t reached = -1;
	float reach = 0.0f;

	for ( const repeat_draw& one : state.groups.draws ) {

		repeat_group& group = state.groups.groups [ one.group ];
		const mesh_item& item = items [ one.item ];
		int32_t at = group.start + group.filled++;
		bool wall = bodies_wall ( drawer, items, one );
		const mesh_model_slot* file = one.slot >= 0 ? &drawer.files [ one.slot ] : nullptr;
		const body_box& box = state.boxes [ static_cast < int32_t > ( item.shape ) ];
		float model [ 16 ];

		stock::bytes_copy ( model, one.made.model, 64 );

		if ( file && reached != one.item ) {

			float wide = 0.0f;

			reached = one.item;
			reach = bodies_reach ( drawer, item );

			if ( !file->skinning.morphs.empty ( ) ) {

				modeling_weights ( *file, item, weights );

				for ( int32_t a = 0; a < 3; a++ )
					wide += stock::sqrt ( model [ a * 4 ] * model [ a * 4 ] + model [ a * 4 + 1 ] * model [ a * 4 + 1 ] + model [ a * 4 + 2 ] * model [ a * 4 + 2 ] );

				reach += skinning_stretch ( file->skinning, weights, file->weight_firsts ) * wide;

			}

		}

		bodies_row ( model, file ? file->low : box.low, file ? file->high : box.high, file ? reach : 0.0f, state.rows [ at ], state.spots [ at ].radius );
		state.spots [ at ].layer = static_cast < uint32_t > ( one.item ) << SIFT_SHOWN_AT;
		state.order [ at ].row = static_cast < uint32_t > ( at );
		state.order [ at ].family = static_cast < uint32_t > ( one.group ) | ( wall ? SIFT_WALL : 0u );
		state.made [ at ] = one.made;

		if ( drawer.eclipse.outfits.looks [ one.group ] >= 0 )
			state.made [ at ].fill [ 0 ] = static_cast < float > ( drawer.eclipse.outfits.looks [ one.group ] );

		state.walls [ one.group ] = state.walls [ one.group ] || wall;
		state.walled = state.walled || wall;

	}

	return true;

}

void graphics::bodies_single ( body_state& state, int32_t item, const body_row& row, float radius, int32_t first_index, int32_t index_count ) {

	sift_family family;
	sift_spot spot;
	sift_entry entry;
	uint32_t at = static_cast < uint32_t > ( state.rows.count ( ) );

	family.start = at;
	family.end = at + 1;
	family.single = 1;
	family.first_index [ 0 ] = static_cast < uint32_t > ( first_index );
	family.index_count [ 0 ] = static_cast < uint32_t > ( index_count );
	family.place [ 0 ] = static_cast < uint32_t > ( state.table.families.count ( ) );

	for ( int32_t c = 0; c < 3; c++ ) {

		family.low [ c ] = -1.0f;
		family.high [ c ] = 1.0f;

	}

	spot.radius = radius;
	spot.layer = static_cast < uint32_t > ( item ) << SIFT_SHOWN_AT;
	entry.row = at;
	entry.family = family.place [ 0 ];

	if ( state.singles [ item ] < 0 )
		state.singles [ item ] = static_cast < int32_t > ( family.place [ 0 ] );

	state.rows.push ( row );
	state.spots.push ( spot );
	state.order.push ( entry );
	state.table.families.push ( family );

}

void graphics::bodies_sheets ( mesh_drawer& drawer, const mesh_item* items, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !sheets_here ( drawer, items [ i ], false ) )
			continue;

		const mesh_sheet& sheet = *items [ i ].sheet.get ( );
		body_row row;
		float radius = 0.0f;

		bodies_row ( items [ i ].model, sheet.low, sheet.high, bodies_reach ( drawer, items [ i ] ), row, radius );
		bodies_single ( drawer.eclipse.bodies, i, row, radius, items [ i ].sheet_first, items [ i ].sheet_count > 0 ? items [ i ].sheet_count : sheet.corners.count ( ) );

	}

}

void graphics::bodies_pictures ( mesh_drawer& drawer, const mesh_item* items, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !meshes_picture_here ( drawer, items [ i ], false ) )
			continue;

		const solid_range& range = drawer.solids.ranges [ 0 ] [ static_cast < int32_t > ( items [ i ].shape ) ];
		const body_box& box = drawer.eclipse.bodies.boxes [ static_cast < int32_t > ( items [ i ].shape ) ];
		body_row row;
		float radius = 0.0f;

		bodies_row ( items [ i ].model, box.low, box.high, bodies_reach ( drawer, items [ i ] ), row, radius );
		bodies_single ( drawer.eclipse.bodies, i, row, radius, range.first_index, range.index_count );

	}

}

void graphics::bodies_skinned ( mesh_drawer& drawer, const mesh_item* items, int32_t count ) {

	int32_t slot = -1;
	stock::list < stock::matrix4 > deltas;
	stock::list < stock::matrix4 > joints;
	stock::list < skin_box > reaches;
	stock::list < float > weights;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !modeling_here ( drawer, items [ i ], false, MESH_BLEND_OPAQUE, slot ) || !drawer.files [ slot ].skinning.skinned )
			continue;

		const mesh_model_slot& file = drawer.files [ slot ];
		const float nowhere [ 3 ] = { };
		float middle [ 3 ] = { };
		float radius = 0.0f;
		body_row row;

		modeling_pose ( file, items [ i ], deltas );
		skinning_joints ( file.skins, file.nodes, deltas, joints );
		reaches = file.skinning.reaches;

		if ( !file.skinning.morphs.empty ( ) ) {

			modeling_weights ( file, items [ i ], weights );

			float stretch = skinning_stretch ( file.skinning, weights, file.weight_firsts );

			for ( skin_box& box : reaches ) {

				for ( int32_t c = 0; c < 3; c++ ) {

					box.low [ c ] -= stretch;
					box.high [ c ] += stretch;

				}

			}

		}

		if ( !reaches.empty ( ) && skinning_ball ( reaches, joints, items [ i ].model, middle, radius ) )
			radius += bodies_reach ( drawer, items [ i ] );
		else
			radius = BODIES_FAR;

		bodies_ball ( radius < BODIES_FAR ? middle : nowhere, radius, row );
		radius *= 1.7320509f;

		for ( const models::model_part& part : file.parts ) {

			if ( part.skin < 0 || !meshes_part_drawn ( items [ i ], part ) )
				continue;

			detail_pick picks [ 2 ];
			int32_t picked = details_pick ( part, meshes_skinned_allowed ( drawer, file, items [ i ] ), drawer.details.fade, picks );

			for ( int32_t d = 0; d < picked; d++ )
				bodies_single ( drawer.eclipse.bodies, i, row, radius, picks [ d ].first_index, picks [ d ].index_count );

		}

	}

}

void graphics::bodies_drop ( gpu::device on, body_sent& of ) {

	sent_rows* const all [ ] = { &of.rows, &of.spots, &of.order, &of.about, &of.made };

	for ( sent_rows* one : all )
		sending_drop ( on, *one );

}

bool graphics::bodies_gather ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, body_sent& into ) {

	body_state& state = drawer.eclipse.bodies;
	sift_table& table = state.table;

	table.families.clear ( );
	table.rows = 0;
	table.draws = 0;
	table.packed = 0;
	state.singles.fill ( count, -1 );

	if ( !bodies_groups ( drawer, items, count ) )
		return false;

	table.packed = table.families.count ( );
	bodies_sheets ( drawer, items, count );
	bodies_pictures ( drawer, items, count );
	bodies_skinned ( drawer, items, count );
	table.rows = state.rows.count ( );
	table.draws = table.families.count ( );

	if ( table.rows == 0 )
		return true;

	int64_t rows = table.rows;
	int64_t about = static_cast < int64_t > ( table.draws ) * static_cast < int64_t > ( sizeof ( sift_family ) );
	int64_t made = static_cast < int64_t > ( state.made.count ( ) ) * MESH_INSTANCE_BYTES;
	int64_t sent = 0;
	bool fine = sending_rows ( state.on, list, into.rows, state.rows.data ( ), rows * static_cast < int64_t > ( sizeof ( body_row ) ), "model rows", table.rows_from, sent ) && sending_rows ( state.on, list, into.spots, state.spots.data ( ), rows * static_cast < int64_t > ( sizeof ( sift_spot ) ), "model spots", table.spots_from, sent );

	fine = fine && sending_rows ( state.on, list, into.order, state.order.data ( ), rows * static_cast < int64_t > ( sizeof ( sift_entry ) ), "model order", table.order_from, sent ) && sending_rows ( state.on, list, into.about, table.families.data ( ), about, "model families", table.about_from, sent );
	fine = fine && ( made == 0 || sending_rows ( state.on, list, into.made, state.made.data ( ), made, "model copies", state.made_from, sent ) );
	drawer.eclipse.left [ static_cast < int32_t > ( tools::profile_left::ROWS ) ] += table.rows;
	drawer.eclipse.left [ static_cast < int32_t > ( tools::profile_left::ROWS_SENT ) ] += sent;

	return fine;

}

bool graphics::bodies_place ( mesh_drawer& drawer, gpu::commands list, sift_view& into, sift_part part ) {

	body_state& state = drawer.eclipse.bodies;

	if ( state.table.packed == 0 )
		return true;

	return sifting_copy ( drawer.eclipse.sifts, list, into, part, state.made_from, state.placed );

}

bool graphics::bodies_deepen ( mesh_drawer& drawer, gpu::commands list, const sift_view& from, const float* constants, sift_part part ) {

	body_state& state = drawer.eclipse.bodies;

	if ( !state.walled )
		return true;

	int64_t at = static_cast < int64_t > ( part );
	gpu::pipeline deep = sampling_take ( drawer.on, state.deep, from.samples );
	bool fine = deep.value && gpu::pipeline_set ( list, deep ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 2, meshes_plain_set ( drawer, false ) ) && gpu::vertices_set ( list, 1, state.placed, at * from.rows * MESH_INSTANCE_BYTES );

	for ( int32_t g = 0, end = 0; fine && g < state.table.packed; g = end ) {

		end = g + 1;

		if ( !state.walls [ g ] )
			continue;

		const repeat_draw& first = state.groups.draws [ state.groups.groups [ g ].first ];

		while ( end < state.table.packed && state.walls [ end ] && outfits_beside ( first, state.groups.draws [ state.groups.groups [ end ].first ] ) )
			end++;

		fine = gpu::vertices_set ( list, 0, first.points, first.points_at ) && gpu::indices_set ( list, first.slot < 0 ? drawer.indices : drawer.files [ first.slot ].indices, 0, true ) && bodies_run ( drawer, list, from, part, g, end - g );

	}

	return fine;

}

bool graphics::bodies_run ( const mesh_drawer& drawer, gpu::commands list, const sift_view& from, sift_part part, int32_t first, int32_t count ) {

	bool many = gpu::device_features ( drawer.on ).multi_draw_indirect;
	int64_t at = static_cast < int64_t > ( part ) * from.draws + first;
	bool fine = true;

	for ( int32_t d = 0; fine && d < ( many ? 1 : count ); d++ )
		fine = gpu::draw_indirect ( list, from.args, ( at + d ) * SIFT_ARGS_BYTES, many ? count : 1, SIFT_ARGS_BYTES, true );

	return fine;

}

bool graphics::bodies_draw ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, bool solids ) {

	const body_state& state = drawer.eclipse.bodies;
	const sift_view& from = drawer.eclipsed->moving;
	const outfit_state& outfits = drawer.eclipse.outfits;
	int32_t end = solids ? state.solids : state.table.packed;
	int32_t start = solids ? 0 : state.solids;
	int64_t at = static_cast < int64_t > ( sift_part::ALL );

	if ( start == end )
		return solids || !drawer.eclipsed->flaked.drawn || flakes_draw ( drawer, list, items, drawer.eclipse.flakes.view, false );

	bool fine = gpu::vertices_set ( list, 1, state.placed, at * from.rows * MESH_INSTANCE_BYTES );

	for ( int32_t g = start, count = 0; fine && g < end; g += count ) {

		const repeat_draw& first = state.groups.draws [ state.groups.groups [ g ].first ];

		count = solids ? end - start : outfits.runs [ g ];

		if ( count > 1 && !solids )
			fine = outfits_use ( drawer, list );
		else if ( !solids )
			fine = meshes_part_paint ( drawer, list, items [ first.item ], first.thin ) && gpu::bind_set_use ( list, 2, first.look );

		if ( !solids )
			fine = fine && gpu::vertices_set ( list, 0, first.points, first.points_at ) && gpu::indices_set ( list, first.slot < 0 ? drawer.indices : drawer.files [ first.slot ].indices, 0, true );

		fine = fine && bodies_run ( drawer, list, from, sift_part::ALL, g, count );
		drawer.draws++;

	}

	return fine && ( solids || !drawer.eclipsed->flaked.drawn || flakes_draw ( drawer, list, items, drawer.eclipse.flakes.view, false ) );

}

bool graphics::bodies_draw_one ( mesh_drawer& drawer, gpu::commands list, int32_t item, int32_t which, int32_t index_count, int32_t first_index, int32_t slot, gpu::buffer instances, int64_t offset, int32_t stride, int32_t written ) {

	const body_state& state = drawer.eclipse.bodies;

	drawer.draws++;

	if ( !drawer.eclipse.moving || item < 0 || state.singles [ item ] < 0 ) {

		drawer.triangles += index_count / 3;

		return gpu::vertices_set ( list, slot, instances, offset ) && gpu::draw_indexed ( list, index_count, 1, first_index, 0, written );

	}

	const sift_view& from = drawer.eclipsed->moving;
	int64_t at = static_cast < int64_t > ( sift_part::ALL ) * from.draws + state.singles [ item ] + which;

	return gpu::vertices_set ( list, slot, instances, offset + static_cast < int64_t > ( written ) * stride ) && gpu::draw_indirect ( list, from.args, at * SIFT_ARGS_BYTES, 1, SIFT_ARGS_BYTES, true );

}