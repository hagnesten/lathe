#include "graphics/canvas/canvas.h"
#include "fonts/file/tints/tints.h"
#include "fonts/text/spares/spares.h"
#include "graphics/lensing/lensing.h"
#include "gpu/frames/frames.h"
#include "gpu/timing/timing.h"
#include "graphics/shadows/shadows.h"
#include "graphics/skies/skies.h"
#include "graphics/softening/softening.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

void graphics::canvas_scene_clear ( scene_view& view ) {

	stock::list < mesh_lamp > lamps = stock::move ( view.light.lamps );

	lamps.clear ( );
	view.light = mesh_light ( );
	view.light.lamps = stock::move ( lamps );
	view.over_light = mesh_light ( );
	view.standing = nullptr;
	view.items.clear ( );
	view.decals.clear ( );
	view.splats.clear ( );
	view.ribbons.clear ( );
	view.shaped.clear ( );
	view.cords.clear ( );
	view.movers.clear ( );
	view.filters.clear ( );
	view.flares.clear ( );
	view.living.clear ( );
	view.herds.clear ( );
	view.waters.clear ( );
	view.into = stock::name ( );
	view.flare = flare_screen ( );
	view.moved_over = 0.0;
	view.running = false;
	view.surrounds.clear ( );
	view.silvers.clear ( );
	view.looks.clear ( );
	view.lines.clear ( );
	view.over_items.clear ( );
	view.over_lines.clear ( );
	view.shared.clear ( );
	view.wind = wind_state ( );
	view.baked = stock::name ( );
	view.baked_strength = 1.0f;

}

bool graphics::canvas_start ( canvas& paint, gpu::device on, gpu::format target ) {

	paint = canvas ( );
	paint.on = on;
	paint.format = target;

	if ( !shapes_begin ( paint.shapes, on, target ) ) {

		paint.problem = paint.shapes.problem;

		return false;

	}

	if ( !sprites_begin ( paint.sprites, on, target, true, true ) || !sprites_begin ( paint.crisp, on, target, true, false ) ) {

		paint.problem = paint.sprites.problem.empty ( ) ? paint.crisp.problem : paint.sprites.problem;

		return false;

	}

	if ( !glyphs_begin ( paint.text, on, target ) ) {

		paint.problem = paint.text.problem;

		return false;

	}

	return true;

}

void graphics::canvas_stop ( canvas& paint ) {

	canvas_targets_settle ( paint, true );
	vision_stop ( paint.vision );

	for ( const grading_table& one : paint.tables )
		gpu::texture_destroy ( paint.on, one.strip );

	if ( gpu::device_valid ( paint.meshes.on ) )
		meshes_end ( paint.meshes );

	if ( paint.texels.ready )
		texels_end ( paint.texels, paint.on );

	if ( gpu::device_valid ( paint.resolving.on ) )
		resolving_end ( paint.resolving );

	if ( gpu::device_valid ( paint.behind.on ) )
		behind_end ( paint.behind );

	if ( gpu::device_valid ( paint.mixing.on ) )
		mixing_end ( paint.mixing );

	outlines_end ( paint.outlines );

	if ( gpu::device_valid ( paint.creases.on ) )
		creases_end ( paint.creases );

	canvas_traced_end ( paint );

	if ( gpu::device_valid ( paint.streaks.on ) )
		streaks_end ( paint.streaks );

	filters_end ( paint.post, paint.filters );

	if ( gpu::device_valid ( paint.flares.on ) )
		flares_end ( paint.flares );

	if ( gpu::device_valid ( paint.clouds.on ) )
		clouds_end ( paint.clouds );

	if ( gpu::device_valid ( paint.hazes.on ) )
		hazes_end ( paint.hazes );

	if ( gpu::device_valid ( paint.post.on ) )
		post_end ( paint.post );

	if ( paint.lights_ready ) {

		beams_end ( paint.beams );
		sprites_end ( paint.normal_sprites );
		sprites_end ( paint.multiply );
		fans_end ( paint.solids );

	}

	if ( paint.flood_ready )
		flooding_end ( paint.flood );

	if ( paint.coats_tried )
		coats_end ( paint.coats );

	if ( paint.skins_ready ) {

		fans_end ( paint.skins );
		fans_end ( paint.skins_crisp );

	}

	gpu::buffer_destroy ( paint.on, paint.probe.back );
	sheaves_settle ( paint.sheaves, paint.on, paint.frame, true );
	pictures_stop ( paint.pictures, paint.on );
	shapes_end ( paint.shapes );
	sprites_end ( paint.sprites );
	sprites_end ( paint.crisp );

	if ( paint.laid_ready )
		sprites_end ( paint.laid );

	glyphs_end ( paint.text );
	paint = canvas ( );

}

void graphics::canvas_begin ( canvas& paint, int32_t width, int32_t height ) {

	const float same [ 6 ] = { 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f };

	shapes_clear ( paint.shapes );
	sprites_clear ( paint.sprites );
	sprites_clear ( paint.crisp );
	beams_clear ( paint.beams );
	sprites_clear ( paint.normal_sprites );
	sprites_clear ( paint.multiply );
	fans_clear ( paint.solids );
	flooding_clear ( paint.flood );
	fans_clear ( paint.skins );
	fans_clear ( paint.skins_crisp );
	paint.normal_pending.clear ( );
	paint.normal_pending_cuts.clear ( );
	paint.normal_cuts.clear ( );
	paint.normal_any = false;
	paint.stencils.clear ( );
	paint.stencil_items.clear ( );
	paint.cuts.clear ( );
	paint.cut = STENCIL_NONE;
	paint.stenciling = false;
	paint.coats.uses.clear ( );
	paint.coat = COATS_NONE;
	sprites_clear ( paint.laid );
	paint.coarse.clear ( );
	paint.coarse_items.clear ( );
	paint.boards.clear ( );
	paint.coarsing = false;
	paint.prepared = false;
	paint.runs.clear ( );
	paint.sheaf_draws.clear ( );
	glyphs_clear ( paint.text );
	paint.items.clear ( );
	paint.scene_count = 0;
	paint.smallest = 1.0f;
	paint.layers.clear ( );
	paint.visions.clear ( );
	paint.frame++;
	canvas_targets_settle ( paint, false );
	flooding_settle ( paint.flood, paint.frame );
	sheaves_settle ( paint.sheaves, paint.on, paint.frame, false );
	paint.width = width;
	paint.height = height;
	paint.clips [ 0 ] [ 0 ] = 0;
	paint.clips [ 0 ] [ 1 ] = 0;
	paint.clips [ 0 ] [ 2 ] = width;
	paint.clips [ 0 ] [ 3 ] = height;
	paint.clip_depth = 1;

	for ( int32_t i = 0; i < 6; i++ )
		paint.transforms [ 0 ] [ i ] = same [ i ];

	paint.transform_depth = 1;
	sprites_camera_pixels ( width, height, true, paint.camera );
	inking_follow ( paint.pictures, paint.on );

}

void graphics::canvas_note ( canvas& paint, canvas_kind kind, int32_t first, int32_t count ) {

	if ( count <= 0 )
		return;

	int32_t coat = kind == canvas_kind::SPRITE || kind == canvas_kind::CRISP || kind == canvas_kind::MESH ? paint.coat : COATS_NONE;
	const int32_t* clip = paint.clips [ paint.clip_depth - 1 ];
	stock::list < canvas_item >& into = paint.stenciling ? paint.stencil_items : paint.coarsing ? paint.coarse_items : paint.items;
	int32_t start = paint.stenciling ? paint.stencils.back ( ).first : paint.coarsing ? paint.coarse.back ( ).first : 0;

	paint.prepared = false;

	if ( into.count ( ) > start ) {

		canvas_item& last = into.back ( );
		bool same_clip = last.clip [ 0 ] == clip [ 0 ] && last.clip [ 1 ] == clip [ 1 ] && last.clip [ 2 ] == clip [ 2 ] && last.clip [ 3 ] == clip [ 3 ];

		if ( last.kind == kind && same_clip && last.cut == paint.cut && last.coat == coat && last.first + last.count == first ) {

			last.count += count;

			return;

		}

	}

	canvas_item made;

	made.kind = kind;
	made.first = first;
	made.count = count;
	made.cut = paint.cut;
	made.coat = coat;

	for ( int32_t i = 0; i < 4; i++ )
		made.clip [ i ] = clip [ i ];

	into.push ( made );

}

void graphics::canvas_place ( const canvas& paint, float x, float y, float& out_x, float& out_y ) {

	const float* m = paint.transforms [ paint.transform_depth - 1 ];

	out_x = m [ 0 ] * x + m [ 2 ] * y + m [ 4 ];
	out_y = m [ 1 ] * x + m [ 3 ] * y + m [ 5 ];

}

float graphics::canvas_scale ( const canvas& paint ) {

	const float* m = paint.transforms [ paint.transform_depth - 1 ];

	return stock::sqrt ( m [ 0 ] * m [ 0 ] + m [ 1 ] * m [ 1 ] );

}

float graphics::canvas_turn ( const canvas& paint ) {

	const float* m = paint.transforms [ paint.transform_depth - 1 ];

	return m [ 1 ] == 0.0f && m [ 0 ] >= 0.0f ? 0.0f : stock::atan2 ( m [ 1 ], m [ 0 ] );

}

void graphics::canvas_shape ( canvas& paint, const shape& one ) {

	shape placed = one;
	float scale = canvas_scale ( paint );

	canvas_place ( paint, one.center [ 0 ], one.center [ 1 ], placed.center [ 0 ], placed.center [ 1 ] );
	placed.size [ 0 ] *= scale;
	placed.size [ 1 ] *= scale;
	placed.radius *= scale;
	placed.outline *= scale;
	placed.angle += canvas_turn ( paint );

	for ( int32_t i = 0; i < 4; i++ )
		placed.gradient [ i ] *= scale;

	placed.layer = 0;
	placed.order = 0.0f;

	if ( paint.coat >= 0 && canvas_coat_shape ( paint, placed ) )
		return;

	int32_t first = paint.shapes.requests.count ( );

	shapes_add ( paint.shapes, placed );
	canvas_note ( paint, canvas_kind::SHAPE, first, 1 );

}

void graphics::canvas_rectangle ( canvas& paint, float x, float y, float width, float height, const float* color ) {

	canvas_shape ( paint, shape_rectangle ( x, y, width, height, color ) );

}

void graphics::canvas_rounded ( canvas& paint, float x, float y, float width, float height, float radius, const float* color ) {

	shape made = shape_rectangle ( x, y, width, height, color );

	made.radius = radius;
	canvas_shape ( paint, made );

}

void graphics::canvas_frame ( canvas& paint, float x, float y, float width, float height, float radius, float thickness, const float* color ) {

	shape made = shape_rectangle ( x, y, width, height, color );

	made.radius = radius;
	made.outline = thickness;
	canvas_shape ( paint, made );

}

void graphics::canvas_circle ( canvas& paint, float x, float y, float radius, const float* color ) {

	canvas_shape ( paint, shape_circle ( x, y, radius, color ) );

}

void graphics::canvas_line ( canvas& paint, float x0, float y0, float x1, float y1, float width, const float* color ) {

	canvas_shape ( paint, shape_line ( x0, y0, x1, y1, width, line_cap::BUTT, color ) );

}

void graphics::canvas_sprite ( canvas& paint, gpu::texture page, const float* source, float x, float y, float width, float height, const float* tint ) {

	sprite one;
	float scale = canvas_scale ( paint );

	one.page = page;

	for ( int32_t i = 0; source && i < 4; i++ )
		one.source [ i ] = source [ i ];

	for ( int32_t i = 0; tint && i < 4; i++ )
		one.tint [ i ] = tint [ i ];

	canvas_place ( paint, x, y, one.position [ 0 ], one.position [ 1 ] );
	one.size [ 0 ] = width * scale;
	one.size [ 1 ] = height * scale;
	one.pivot [ 0 ] = 0.0f;
	one.pivot [ 1 ] = 0.0f;
	one.angle = canvas_turn ( paint );

	int32_t first = paint.sprites.requests.count ( );

	sprites_add ( paint.sprites, one );
	canvas_note ( paint, canvas_kind::SPRITE, first, 1 );

}

void graphics::canvas_sprite_placed ( canvas& paint, const sprite& one, bool crisp ) {

	sprite placed = one;
	float scale = canvas_scale ( paint );
	sprite_drawer& drawer = crisp ? paint.crisp : paint.sprites;

	canvas_place ( paint, one.position [ 0 ], one.position [ 1 ], placed.position [ 0 ], placed.position [ 1 ] );
	placed.size [ 0 ] = one.size [ 0 ] * scale;
	placed.size [ 1 ] = one.size [ 1 ] * scale;
	placed.angle = one.angle + canvas_turn ( paint );

	int32_t first = drawer.requests.count ( );

	sprites_add ( drawer, placed );
	canvas_note ( paint, crisp ? canvas_kind::CRISP : canvas_kind::SPRITE, first, 1 );

}

bool graphics::canvas_game_picture ( canvas& paint, const stock::text& path, const float* center, const float* size, float angle, const float* window, const float* tint, bool flip_x, bool flip_y, bool crisp, const char* normals ) {

	const float whole [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const stock::text* worn = canvas_coat_picture ( paint );
	int32_t at = pictures_full ( paint.pictures, paint.on, worn ? *worn : path, paint.content_root );

	if ( worn )
		window = whole;

	if ( at < 0 || size [ 0 ] <= 0.0f || size [ 1 ] <= 0.0f )
		return false;

	picture_slot& slot = paint.pictures.slots [ at ];
	sprite one;
	bool plain = paint.coat == COATS_NONE;

	crisp = crisp && !slot.inked;
	inking_ask ( slot, size [ 0 ] * canvas_scale ( paint ), size [ 1 ] * canvas_scale ( paint ), window );

	one.page = pictures_window ( paint.pictures, slot, window, plain, one.source );
	one.position [ 0 ] = center [ 0 ];
	one.position [ 1 ] = center [ 1 ];
	one.size [ 0 ] = size [ 0 ];
	one.size [ 1 ] = size [ 1 ];
	one.angle = angle;
	one.flip_x = flip_x;
	one.flip_y = flip_y;

	if ( plain && paint.pictures.cuts )
		one.hull = pictures_hull ( slot, window, flip_x, flip_y );

	for ( int32_t c = 0; c < 4; c++ )
		one.tint [ c ] = tint [ c ];

	canvas_sprite_placed ( paint, one, crisp );

	if ( slot.live )
		sights_sprite ( slot.sight, ( crisp ? paint.crisp : paint.sprites ).requests.back ( ), window, paint.clips [ paint.clip_depth - 1 ] );

	canvas_normal_note ( paint, ( crisp ? paint.crisp : paint.sprites ).requests.back ( ), normals, window );

	return true;

}

void graphics::canvas_sheaf_ask ( picture_slot& slot, const sprite_sheaf& from, const sheaf_run& run, float scale ) {

	for ( int32_t i = run.first; slot.inked && i < run.first + run.count; i++ ) {

		const sprite_instance& one = from.instances [ i ];
		const float window [ 4 ] = { 0.0f, 0.0f, static_cast < float > ( one.uv_high [ 0 ] - one.uv_low [ 0 ] ) / 65535.0f, static_cast < float > ( one.uv_high [ 1 ] - one.uv_low [ 1 ] ) / 65535.0f };

		inking_ask ( slot, one.size [ 0 ] * scale, one.size [ 1 ] * scale, window );

	}

}

void graphics::canvas_sheaf_windows ( canvas& paint, const sprite_sheaf& from, sheaf_slot& slot ) {

	slot.windows.clear ( );

	for ( int32_t i = 0; slot.send_count > 0 && i < from.run_count; i++ ) {

		const sheaf_run& run = from.runs [ i ];
		int32_t at = slot.pictures [ run.name ];
		sheaf_window window;

		if ( at < 0 )
			continue;

		picture_slot& shown = paint.pictures.slots [ at ];
		bool paged = pictures_paged ( paint.pictures, shown );

		window.first = run.first;
		window.count = run.count;
		window.hulls = paint.pictures.cuts && !shown.hulls.seen.empty ( ) ? &shown.hulls : nullptr;

		if ( paged ) {

			window.left = static_cast < float > ( shown.spot.x + PAGES_EDGE ) / PAGES_SIDE;
			window.top = static_cast < float > ( shown.spot.y + PAGES_EDGE ) / PAGES_SIDE;
			window.wide = static_cast < float > ( shown.width ) / PAGES_SIDE;
			window.high = static_cast < float > ( shown.height ) / PAGES_SIDE;

		}

		if ( paged || window.hulls )
			slot.windows.push ( window );

	}

}

bool graphics::canvas_sheaf ( canvas& paint, const sprite_sheaf& from, const float* affine, const sheaf_run* runs, int32_t run_count ) {

	int32_t taken = sheaves_take ( paint.sheaves, from, paint.frame );

	if ( taken < 0 )
		return false;

	sheaf_slot& slot = paint.sheaves.slots [ taken ];
	canvas_sheaf_draw made;
	int32_t first = paint.sheaf_draws.count ( );

	if ( slot.given_away != paint.pictures.given_away )
		slot.pictures.clear ( );

	for ( int32_t i = 0; i < from.name_count; i++ ) {

		if ( i == slot.pictures.count ( ) )
			slot.pictures.push ( pictures_named ( paint.pictures, paint.on, from.names [ i ], paint.content_root ) );

		if ( slot.pictures [ i ] >= 0 )
			paint.pictures.slots [ slot.pictures [ i ] ].used = ++paint.pictures.clock;

	}

	if ( slot.given_away != paint.pictures.given_away || slot.layout != paint.pictures.layout || slot.arranged != from.arranged ) {

		slot.send_first = 0;
		slot.send_count = from.count;

	}

	slot.given_away = paint.pictures.given_away;
	slot.layout = paint.pictures.layout;
	slot.arranged = from.arranged;
	canvas_sheaf_windows ( paint, from, slot );
	if ( !sheaves_send ( paint.sheaves, slot, paint.on, from ) ) {

		slot.stamp = 0;

		return false;

	}

	canvas_transform_push ( paint, affine );

	const float* m = paint.transforms [ paint.transform_depth - 1 ];

	made.instances = slot.buffer;
	made.camera [ 0 ] = paint.camera [ 0 ] * m [ 0 ];
	made.camera [ 1 ] = paint.camera [ 5 ] * m [ 1 ];
	made.camera [ 4 ] = paint.camera [ 0 ] * m [ 2 ];
	made.camera [ 5 ] = paint.camera [ 5 ] * m [ 3 ];
	made.camera [ 10 ] = paint.camera [ 10 ];
	made.camera [ 12 ] = paint.camera [ 0 ] * m [ 4 ] + paint.camera [ 12 ];
	made.camera [ 13 ] = paint.camera [ 5 ] * m [ 5 ] + paint.camera [ 13 ];
	made.camera [ 15 ] = 1.0f;

	float scale = canvas_scale ( paint );

	canvas_transform_pop ( paint );

	for ( int32_t i = 0; i < run_count; i++ ) {

		int32_t at = slot.pictures [ runs [ i ].name ];

		if ( at < 0 || paint.pictures.slots [ at ].failed )
			continue;

		picture_slot& shown = paint.pictures.slots [ at ];
		bool follows = paint.sheaf_draws.count ( ) > first;

		made.page = pictures_paged ( paint.pictures, shown ) ? paint.pictures.shared.pages [ shown.spot.page ] : shown.texture;
		made.first = runs [ i ].first;
		made.count = runs [ i ].count;
		made.crisp = runs [ i ].crisp && !shown.inked;
		canvas_sheaf_ask ( shown, from, runs [ i ], scale );
		made.cut = paint.pictures.cuts && shown.hulls.cut;

		if ( follows ) {

			canvas_sheaf_draw& last = paint.sheaf_draws.back ( );

			if ( last.page.value == made.page.value && last.crisp == made.crisp && last.first + last.count == made.first ) {

				last.count += made.count;
				last.cut = last.cut || made.cut;

				continue;

			}

		}

		paint.sheaf_draws.push ( made );

	}

	canvas_note ( paint, canvas_kind::SHEAF, first, paint.sheaf_draws.count ( ) - first );

	return true;

}

void graphics::canvas_normal_note ( canvas& paint, const sprite& placed, const char* normals, const float* window ) {

	if ( paint.stenciling )
		return;

	sprite marked = placed;
	bool has = false;

	marked.hull = sprite_hull ( );

	if ( normals && normals [ 0 ] ) {

		int32_t at = pictures_full ( paint.pictures, paint.on, stock::text ( normals ), paint.content_root );

		if ( at >= 0 ) {

			const picture_slot& slot = paint.pictures.slots [ at ];

			marked.page = pictures_window ( paint.pictures, slot, window, true, marked.source );
			has = true;

		}

	}

	lighting_normal_tint ( marked.angle, has, marked.flip_x, marked.flip_y, marked.tint );
	paint.normal_pending.push ( marked );
	paint.normal_pending_cuts.push ( paint.cut );
	paint.normal_any = paint.normal_any || has;

}

bool graphics::canvas_lights_start ( canvas& paint ) {

	if ( paint.lights_tried )
		return paint.lights_ready;

	gpu::blend_desc adding = gpu::blend_add ( );
	gpu::blend_desc doubling = gpu::blend_multiply ( );
	gpu::blend_desc plain;

	doubling.color_to = gpu::blend_factor::SOURCE_COLOR;
	paint.lights_tried = true;
	paint.lights_ready = beams_begin ( paint.beams, paint.on ) && sprites_begin ( paint.normal_sprites, paint.on, gpu::format::RGBA8_UNORM, true, false, false, &plain, lighting_normal_source, "normal_vertex", "normal_pixel" ) && sprites_begin ( paint.multiply, paint.on, paint.format, true, true, false, &doubling ) && fans_begin ( paint.solids, paint.on, gpu::format::RGBA8_UNORM, adding, false );

	const stock::text* problems [ 4 ] = { &paint.beams.problem, &paint.normal_sprites.problem, &paint.multiply.problem, &paint.solids.problem };

	for ( const stock::text* problem : problems )
		if ( !problem->empty ( ) )
			paint.problem = *problem;

	return paint.lights_ready;

}

bool graphics::canvas_skins_start ( canvas& paint ) {

	if ( !paint.skins_tried ) {

		gpu::blend_desc over = gpu::blend_alpha ( );

		paint.skins_tried = true;
		paint.skins_ready = fans_begin ( paint.skins, paint.on, paint.format, over, true ) && fans_begin ( paint.skins_crisp, paint.on, paint.format, over, false );

		if ( !paint.skins_ready )
			paint.problem = !paint.skins.problem.empty ( ) ? paint.skins.problem : paint.skins_crisp.problem;

	}

	return paint.skins_ready;

}

bool graphics::canvas_stencils_start ( canvas& paint ) {

	bool fine = stencils_ready ( paint.shapes.gate, paint.on, paint.shapes.problem ) && stencils_ready ( paint.sprites.gate, paint.on, paint.sprites.problem ) && stencils_ready ( paint.crisp.gate, paint.on, paint.crisp.problem );

	if ( paint.skins_ready )
		fine = fine && stencils_ready ( paint.skins.gate, paint.on, paint.skins.problem ) && stencils_ready ( paint.skins_crisp.gate, paint.on, paint.skins_crisp.problem );

	if ( paint.lights_ready )
		fine = fine && stencils_ready ( paint.normal_sprites.gate, paint.on, paint.normal_sprites.problem );

	return fine;

}

bool graphics::canvas_coarse_start ( canvas& paint ) {

	if ( paint.laid_tried )
		return paint.laid_ready;

	gpu::blend_desc over = gpu::blend_premultiplied ( );

	paint.laid_tried = true;
	paint.laid_ready = sprites_begin ( paint.laid, paint.on, paint.format, true, false, false, &over );

	if ( !paint.laid_ready )
		paint.problem = paint.laid.problem;

	return paint.laid_ready;

}

bool graphics::canvas_coarse_open ( canvas& paint, float x, float y, float step, int32_t across, int32_t down ) {

	if ( paint.coarsing || paint.stenciling || !( step > 1.0f ) || across <= 0 || down <= 0 || !canvas_coarse_start ( paint ) )
		return false;

	coarse_layer made;

	made.first = paint.coarse_items.count ( );
	made.step = step;
	made.across = across;
	made.down = down;
	made.page = stencils_page ( paint.coarse_pages, paint.on, paint.format, across, down, paint.frame );

	if ( made.page == STENCIL_NONE )
		return false;

	canvas_place ( paint, x, y, made.corner [ 0 ], made.corner [ 1 ] );
	paint.coarse.push ( made );
	paint.coarsing = true;

	return true;

}

void graphics::canvas_coarse_close ( canvas& paint ) {

	if ( !paint.coarsing )
		return;

	coarse_layer& last = paint.coarse.back ( );
	int32_t first = paint.laid.requests.count ( );
	sprite over;

	last.count = paint.coarse_items.count ( ) - last.first;
	paint.coarsing = false;
	paint.cut = STENCIL_NONE;
	over.page = paint.coarse_pages [ last.page ].picture;
	over.size [ 0 ] = static_cast < float > ( last.across ) * last.step;
	over.size [ 1 ] = static_cast < float > ( last.down ) * last.step;
	over.position [ 0 ] = last.corner [ 0 ] + over.size [ 0 ] * 0.5f;
	over.position [ 1 ] = last.corner [ 1 ] + over.size [ 1 ] * 0.5f;
	sprites_add ( paint.laid, over );
	canvas_note ( paint, canvas_kind::LAID, first, 1 );

}

bool graphics::canvas_coarse_render ( canvas& paint, gpu::commands list ) {

	if ( paint.coarse.empty ( ) )
		return true;

	tools::mark_scope marked ( "coarse", tools::mark_group::PASS );
	bool fine = canvas_prepare ( paint );

	for ( const coarse_layer& one : paint.coarse )
		fine = fine && canvas_layer_render ( paint, list, one );

	return fine;

}

bool graphics::canvas_layer_render ( canvas& paint, gpu::commands list, const coarse_layer& one ) {

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( paint.on, paint.coarse_pages [ one.page ].picture );
	pass.color_count = 1;
	pass.width = one.across;
	pass.height = one.down;
	pass.name = "coarse";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( one.across ), static_cast < float > ( one.down ) );

	bool fine = canvas_items_draw ( paint, list, paint.coarse_items, one.first, one.count, &one );

	gpu::pass_end ( list );

	return fine;

}

bool graphics::canvas_board_open ( canvas& paint, stock::name name, int32_t across, int32_t down ) {

	if ( paint.coarsing || paint.stenciling || paint.clip_depth >= CANVAS_DEPTH || paint.transform_depth >= CANVAS_DEPTH || across <= 0 || down <= 0 )
		return false;

	const float same [ 6 ] = { 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f };
	const int32_t whole [ 4 ] = { 0, 0, across, down };
	canvas_board made;

	made.name = name;
	made.layer.first = paint.coarse_items.count ( );
	made.layer.across = across;
	made.layer.down = down;
	made.layer.page = stencils_page ( paint.coarse_pages, paint.on, paint.format, across, down, paint.frame );

	if ( made.layer.page == STENCIL_NONE )
		return false;

	stock::bytes_copy ( paint.clips [ paint.clip_depth++ ], whole, sizeof ( whole ) );
	stock::bytes_copy ( paint.transforms [ paint.transform_depth++ ], same, sizeof ( same ) );
	paint.boards.push ( made );
	paint.coarse.push ( made.layer );
	paint.coarsing = true;

	return true;

}

void graphics::canvas_board_close ( canvas& paint ) {

	if ( !paint.coarsing || paint.boards.empty ( ) )
		return;

	coarse_layer& last = paint.boards.back ( ).layer;

	last.count = paint.coarse_items.count ( ) - last.first;
	paint.coarse.pop ( );
	paint.coarsing = false;
	paint.cut = STENCIL_NONE;
	paint.clip_depth--;
	paint.transform_depth--;

}

bool graphics::canvas_boards_render ( canvas& paint, gpu::commands list ) {

	if ( paint.boards.empty ( ) || paint.scene_count == 0 )
		return true;

	tools::mark_scope marked ( "boards", tools::mark_group::PASS );
	bool fine = canvas_prepare ( paint );

	for ( const canvas_board& one : paint.boards )
		fine = fine && canvas_layer_render ( paint, list, one.layer ) && living_show ( paint.meshes, list, one.name, paint.coarse_pages [ one.layer.page ].picture, one.layer.across, one.layer.down, true );

	return fine;

}

bool graphics::canvas_scenes_start ( canvas& paint, int32_t samples ) {

	if ( !paint.meshes_tried ) {

		paint.meshes_tried = true;

		if ( !meshes_begin ( paint.meshes, paint.on, gpu::format::RGBA16_FLOAT, gpu::format::D32_FLOAT, samples ) )
			paint.problem = paint.meshes.problem;
		else if ( !resolving_begin ( paint.resolving, paint.on, gpu::format::RGBA16_FLOAT ) )
			paint.problem = paint.resolving.problem;
		else if ( !behind_begin ( paint.behind, paint.on, gpu::format::RGBA16_FLOAT ) )
			paint.problem = paint.behind.problem;
		else if ( !mixing_begin ( paint.mixing, paint.on, gpu::format::RGBA16_FLOAT, gpu::format::D32_FLOAT ) )
			paint.problem = paint.mixing.problem;
		else if ( !creases_begin ( paint.creases, paint.on ) )
			paint.problem = paint.creases.problem;
		else if ( !streaks_begin ( paint.streaks, paint.on ) )
			paint.problem = paint.streaks.problem;
		else if ( !post_begin ( paint.post, paint.on, gpu::format::RGBA16_FLOAT, gpu::format::RGBA8_UNORM ) )
			paint.problem = paint.post.problem;
		else if ( !flares_begin ( paint.flares, paint.post ) )
			paint.problem = paint.flares.problem;
		else if ( !hazes_begin ( paint.hazes, paint.meshes, paint.post.light ) )
			paint.problem = paint.hazes.problem;

	}

	return paint.meshes.samples != 0 && paint.resolving.pipeline.value && paint.behind.pipeline.value && paint.mixing.pixels [ 1 ].value && paint.creases.smooth_pipelines [ 1 ].value && paint.streaks.pipeline.value && paint.post.finish_pipeline.value && paint.flares.add.value && paint.hazes.lay_pipeline.value;

}

bool graphics::canvas_ready ( canvas& paint, const ready_wish& wish ) {

	bool fine = ( !wish.skins || canvas_skins_start ( paint ) ) && ( !wish.lights || canvas_lights_start ( paint ) ) && ( !wish.stencils || canvas_stencils_start ( paint ) ) && ( !wish.coarse || canvas_coarse_start ( paint ) );

	paint.beams.codes.root = paint.content_root;

	for ( const stock::text& one : wish.shines )
		if ( paint.lights_ready )
			shines_find ( paint.beams.codes, one.get ( ) );

	if ( !wish.coats.empty ( ) && canvas_coats_start ( paint ) ) {

		for ( const stock::text& one : wish.coats ) {

			const coat_look& look = paint.coats.looks [ coats_find ( paint.coats, one.get ( ) ) ];
			bool adding = look.look.blend == models::material_blend::ADD;

			for ( int32_t i = 0; !look.failed && i < ( wish.stencils ? 4 : 2 ); i++ )
				if ( paint.coats.codes [ look.code ].pixel.value )
					coats_pipeline ( paint.coats, paint.coats.codes [ look.code ], ( i % 2 == 0 ? paint.sprites : paint.crisp ).gate.plain, i >= 2, adding );

		}

	}

	if ( wish.samples.empty ( ) || !canvas_scenes_start ( paint, sampling_fit ( paint.on, wish.samples [ 0 ] ) ) )
		return fine && wish.samples.empty ( );

	paint.meshes.content_root = paint.content_root;

	for ( int32_t samples : wish.samples )
		fine = fine && ( !wish.mixed || mixing_ready ( paint.mixing, sampling_fit ( paint.on, samples ) ) );

	for ( const stock::text& file : wish.filters )
		filters_file ( paint.meshes, paint.post, paint.filters, stock::name ( file.get ( ) ) );

	if ( wish.traced && ( canvas_rays_given ( paint ) || paint.meshes.rules.wants ( cull_rule::OWN_RAYS ) ) )
		fine = canvas_traced_start ( paint ) && fine;

	if ( wish.clouds ) {

		fine = canvas_clouds_start ( paint ) && fine;

		for ( int32_t samples : wish.samples )
			fine = fine && sampling_take ( paint.on, paint.clouds.lay_pipeline, sampling_fit ( paint.on, samples ) ).value;

	}

	if ( wish.surrounds && !paint.meshes.surrounds.seen.value )
		fine = surrounds_begin ( paint.meshes.surrounds, paint.on ) && fine;

	return readying_make ( paint.meshes, wish ) && fine;

}
bool graphics::canvas_game_mesh ( canvas& paint, const stock::text& path, const float* points, const float* corners, int32_t count, const float* tint, bool crisp ) {

	if ( !points || !corners || count < 3 )
		return false;

	const stock::text* worn = canvas_coat_picture ( paint );
	int32_t at = canvas_skins_start ( paint ) ? pictures_full ( paint.pictures, paint.on, worn ? *worn : path, paint.content_root ) : -1;

	if ( at < 0 )
		return false;

	picture_slot& slot = paint.pictures.slots [ at ];

	crisp = crisp && !slot.inked;
	inking_ask_mesh ( slot, points, corners, count, canvas_scale ( paint ) );

	fan_drawer& drawer = crisp ? paint.skins_crisp : paint.skins;
	canvas_run run;
	float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	for ( int32_t c = 0; tint && c < 4; c++ )
		color [ c ] = tint [ c ];

	if ( slot.live )
		sights_whole ( slot.sight, static_cast < float > ( paint.width ), static_cast < float > ( paint.height ) );

	run.page = slot.texture;
	run.first = drawer.vertices.count ( );
	run.crisp = crisp;

	for ( int32_t t = 0; t + 2 < count; t += 3 ) {

		float placed [ 3 ] [ 2 ] = { };

		for ( int32_t k = 0; k < 3; k++ )
			canvas_place ( paint, points [ ( t + k ) * 2 ], points [ ( t + k ) * 2 + 1 ], placed [ k ] [ 0 ], placed [ k ] [ 1 ] );

		fans_triangle ( drawer, placed [ 0 ], placed [ 1 ], placed [ 2 ], corners + t * 2, corners + ( t + 1 ) * 2, corners + ( t + 2 ) * 2, color );

	}

	run.count = drawer.vertices.count ( ) - run.first;
	paint.runs.push ( run );
	canvas_note ( paint, canvas_kind::MESH, paint.runs.count ( ) - 1, 1 );

	return true;

}

bool graphics::canvas_live ( canvas& paint, const stock::text& key, const stock::text& name, int32_t width, int32_t height, const stock::list < stock::list < uint8_t > >& levels, uint64_t version ) {

	if ( levels.empty ( ) )
		return false;

	if ( paint.pictures.patient )
		meshes_picture_file ( paint.meshes, stock::name ( name.get ( ) ), true );

	if ( paint.meshes_tried || paint.pictures.patient )
		meshes_live ( paint.meshes, stock::name ( name.get ( ) ), width, height, levels, version );

	return pictures_live ( paint.pictures, paint.on, key, width, height, levels [ 0 ].data ( ), version ) >= 0;

}

bool graphics::canvas_live_pieces ( canvas& paint, const stock::text& key, const stock::text& name, int32_t width, int32_t height, int32_t levels, stock::list < live_piece >&& pieces, uint64_t version ) {

	if ( pieces.empty ( ) )
		return false;

	if ( paint.pictures.patient )
		meshes_picture_file ( paint.meshes, stock::name ( name.get ( ) ), true );

	if ( paint.meshes_tried || paint.pictures.patient )
		meshes_live_pieces ( paint.meshes, stock::name ( name.get ( ) ), width, height, levels, pieces, version );

	return pictures_live_pieces ( paint.pictures, paint.on, key, width, height, stock::move ( pieces ) ) >= 0;

}

void graphics::canvas_own_pictures ( const canvas& paint, stock::list < mesh_item >& items ) {

	for ( const stock::text& name : paint.pictures.owners [ paint.pictures.owner ].names ) {

		stock::name shown ( name.get ( ) );
		stock::name own ( pictures_owner_name ( paint.pictures, name ).get ( ) );

		for ( mesh_item& item : items )
			if ( item.picture == shown )
				item.picture = own;

	}

}

void graphics::canvas_own_materials ( canvas& paint, scene_view& view ) {

	bool owned = paint.pictures.owner > 0 && !paint.pictures.owners [ paint.pictures.owner ].names.empty ( );
	stock::list < stock::name > asked;
	stock::list < stock::name > given;
	bool changed = false;

	if ( owned )
		paint.meshes.content_root = paint.content_root;

	for ( int32_t i = 0; owned && i < view.items.count ( ); i++ ) {

		mesh_item& item = view.items [ i ];

		if ( item.material.empty ( ) )
			continue;

		int32_t at = asked.find ( item.material );

		if ( at < 0 ) {

			at = asked.count ( );
			asked.push ( item.material );
			given.push ( materials_owned ( paint.meshes, item.material, paint.pictures ) );

		}

		item.material = given [ at ];

	}

	if ( !view.standing )
		return;

	for ( int32_t m = 1; m < view.standing->materials.count ( ); m++ ) {

		stock::name path = view.standing->asked [ m ];
		stock::name shown = owned ? materials_owned ( paint.meshes, path, paint.pictures ) : path;

		changed = changed || !( view.standing->materials [ m ] == shown );
		view.standing->materials [ m ] = shown;

	}

	if ( changed )
		view.standing->change = batches_change ( );

}

graphics::picture_sight graphics::canvas_sight ( canvas& paint, const stock::text& key, const stock::text& name ) {

	const int32_t* at = paint.pictures.places.find ( key );
	picture_sight made;

	if ( at ) {

		sights_join ( made, paint.pictures.slots [ *at ].sight );
		paint.pictures.slots [ *at ].sight = picture_sight ( );

	}

	for ( mesh_picture_slot& one : paint.meshes.picture_files ) {

		if ( !( one.path == stock::name ( name.get ( ) ) ) )
			continue;

		sights_join ( made, one.sight );
		one.sight = picture_sight ( );

	}

	return made;

}

void graphics::canvas_sight_item ( canvas& paint, const mesh_item& item, const scene_view& view, int32_t width, int32_t height ) {

	int32_t at = meshes_picture_file ( paint.meshes, item.picture );

	if ( at < 0 || paint.meshes.picture_files [ at ].live_version == 0 )
		return;

	picture_sight& sight = paint.meshes.picture_files [ at ].sight;

	if ( item.file.empty ( ) && item.shape == solid::CARD )
		sights_card ( sight, item.model, view.view_projection, static_cast < float > ( width ), static_cast < float > ( height ) );
	else
		sights_whole ( sight, static_cast < float > ( width ), static_cast < float > ( height ) );

}

int32_t graphics::canvas_reload ( canvas& paint, const stock::text& path ) {

	int32_t done = pictures_reload ( paint.pictures, paint.on, path ) + texels_reload ( paint.texels, path );

	if ( paint.coats_tried )
		done += coats_reload ( paint.coats, path );

	if ( paint.lights_ready )
		done += shines_reload ( paint.beams.codes, path );

	if ( paint.meshes_tried ) {

		paint.meshes.content_root = paint.content_root;
		paint.meshes.said = notes ( );
		done += meshes_reload ( paint.meshes, path );
		done += filters_reload ( paint.meshes, paint.post, paint.filters, path );

	}

	return done;

}

void graphics::canvas_picture_feed ( canvas& paint, const stock::text& path, int32_t width, int32_t height, const uint8_t* rgba, uint64_t version ) {

	pictures_live ( paint.pictures, paint.on, pictures_full_key ( path, paint.content_root ), width, height, rgba, version );

}

void graphics::canvas_material ( canvas& paint, stock::name path, const models::material& look ) {

	if ( paint.coats_tried )
		coats_show ( paint.coats, path.get ( ), look );

	if ( !paint.meshes_tried )
		return;

	paint.meshes.content_root = paint.content_root;
	materials_show ( paint.meshes, path, look );

}

bool graphics::canvas_live_picture ( canvas& paint, const stock::text& key, int32_t width, int32_t height, const uint8_t* rgba, uint64_t version, float x, float y, float shown_width, float shown_height ) {

	int32_t at = pictures_live ( paint.pictures, paint.on, key, width, height, rgba, version );

	if ( at < 0 || shown_width <= 0.0f || shown_height <= 0.0f )
		return false;

	const picture_slot& slot = paint.pictures.slots [ at ];
	sprite one;

	one.page = slot.texture;
	one.source [ 2 ] = static_cast < float > ( slot.width );
	one.source [ 3 ] = static_cast < float > ( slot.height );
	one.position [ 0 ] = x + shown_width * 0.5f;
	one.position [ 1 ] = y + shown_height * 0.5f;
	one.size [ 0 ] = shown_width;
	one.size [ 1 ] = shown_height;
	canvas_sprite_placed ( paint, one, true );

	return true;

}

bool graphics::canvas_picture ( canvas& paint, const stock::text& path, float x, float y, float width, float height ) {

	float dots = canvas_scale ( paint );

	if ( width <= 0.0f || height <= 0.0f || dots <= 0.0f )
		return false;

	int32_t at = pictures_find_shown ( paint.pictures, paint.on, path, static_cast < int32_t > ( stock::round ( stock::max ( width, height ) * dots ) ) );

	if ( at < 0 )
		return false;

	const picture_slot& slot = paint.pictures.slots [ at ];
	float scale = stock::min ( width / static_cast < float > ( slot.width ), height / static_cast < float > ( slot.height ) ) * dots;
	float shown_width = stock::round ( static_cast < float > ( slot.width ) * scale ) / dots;
	float shown_height = stock::round ( static_cast < float > ( slot.height ) * scale ) / dots;
	float left = stock::round ( ( x + ( width - shown_width ) * 0.5f ) * dots ) / dots;
	float top = stock::round ( ( y + ( height - shown_height ) * 0.5f ) * dots ) / dots;
	float source [ 4 ];

	pictures_spot ( slot, source );
	canvas_sprite ( paint, slot.texture, source, left, top, shown_width, shown_height, nullptr );

	return true;

}

bool graphics::canvas_picture_made ( canvas& paint, const stock::text& key, picture_maker maker, float x, float y, float width, float height ) {

	int32_t side = static_cast < int32_t > ( stock::ceil ( stock::max ( width, height ) * canvas_scale ( paint ) ) );
	int32_t at = pictures_made ( paint.pictures, paint.on, key, side, maker );

	if ( at < 0 || width <= 0.0f || height <= 0.0f )
		return false;

	const picture_slot& slot = paint.pictures.slots [ at ];
	float scale = stock::min ( width / static_cast < float > ( slot.width ), height / static_cast < float > ( slot.height ) ) * canvas_scale ( paint );
	float shown_width = static_cast < float > ( slot.width ) * scale / canvas_scale ( paint );
	float shown_height = static_cast < float > ( slot.height ) * scale / canvas_scale ( paint );

	canvas_sprite ( paint, slot.texture, nullptr, x + stock::round ( ( width - shown_width ) * 0.5f ), y + stock::round ( ( height - shown_height ) * 0.5f ), shown_width, shown_height, nullptr );

	return true;

}

bool graphics::canvas_letters ( canvas& paint, const fonts::face& font, uint32_t face_id, float size, const fonts::text_layout& layout, float x, float y, const float* color, fonts::text_layout& plain ) {

	bool any = false;

	for ( int32_t i = 0; i < layout.glyphs.count ( ); i++ ) {

		const fonts::placed_glyph& placed = layout.glyphs [ i ];
		const fonts::face& from = fonts::spares_face ( font, placed.spare );
		bool colored = fonts::tints_any ( from ) && fonts::tints_kind ( from, placed.glyph ) != fonts::tint_kind::NONE;

		if ( !colored ) {

			if ( any )
				plain.glyphs.push ( placed );

			continue;

		}

		for ( int32_t k = 0; !any && k < i; k++ )
			plain.glyphs.push ( layout.glyphs [ k ] );

		any = true;

		float dots = size * canvas_scale ( paint );
		const ink::letter_picture* made = ink::letters_find ( paint.letters, from, fonts::spares_face_id ( font, face_id, placed.spare ), placed.glyph, dots, color );
		int32_t at = made->width > 0 ? pictures_live ( paint.pictures, paint.on, made->name, made->width, made->height, made->rgba.data ( ), 1 ) : -1;

		if ( at < 0 )
			continue;

		sprite one;

		one.page = paint.pictures.slots [ at ].texture;
		one.source [ 2 ] = static_cast < float > ( made->width );
		one.source [ 3 ] = static_cast < float > ( made->height );
		canvas_place ( paint, x + placed.x, y + placed.y, one.position [ 0 ], one.position [ 1 ] );
		one.position [ 0 ] = stock::round ( one.position [ 0 ] ) + static_cast < float > ( made->left );
		one.position [ 1 ] = stock::round ( one.position [ 1 ] ) + static_cast < float > ( made->top );
		one.size [ 0 ] = one.source [ 2 ];
		one.size [ 1 ] = one.source [ 3 ];
		one.pivot [ 0 ] = 0.0f;
		one.pivot [ 1 ] = 0.0f;
		one.tint [ 3 ] = color [ 3 ];

		int32_t first = paint.crisp.requests.count ( );

		sprites_add ( paint.crisp, one );
		canvas_note ( paint, canvas_kind::CRISP, first, 1 );

	}

	return any;

}

void graphics::canvas_text ( canvas& paint, const fonts::face& font, uint32_t face_id, float size, const fonts::text_layout& layout, float x, float y, const float* color ) {

	fonts::text_layout plain;

	if ( canvas_letters ( paint, font, face_id, size, layout, x, y, color, plain ) ) {

		if ( !plain.glyphs.empty ( ) )
			canvas_text ( paint, font, face_id, size, plain, x, y, color );

		return;

	}

	float place_x = 0.0f;
	float place_y = 0.0f;
	float scale = canvas_scale ( paint );
	int32_t first = paint.text.sprites.requests.count ( );

	canvas_place ( paint, x, y, place_x, place_y );

	if ( stock::abs ( scale - 1.0f ) < CANVAS_SAME_SCALE ) {

		glyphs_add ( paint.text, font, face_id, size, layout, place_x, place_y, color, 0 );

	} else {

		fonts::text_layout scaled = layout;

		for ( fonts::placed_glyph& one : scaled.glyphs ) {

			one.x *= scale;
			one.y *= scale;

		}

		glyphs_add ( paint.text, font, face_id, size * scale, scaled, stock::round ( place_x ), stock::round ( place_y ), color, 0 );

	}

	canvas_note ( paint, canvas_kind::TEXT, first, paint.text.sprites.requests.count ( ) - first );

}

void graphics::canvas_clip_push ( canvas& paint, float x, float y, float width, float height ) {

	if ( paint.clip_depth >= CANVAS_DEPTH )
		return;

	float corners [ 4 ] [ 2 ] = { };
	const float points [ 4 ] [ 2 ] = { { x, y }, { x + width, y }, { x, y + height }, { x + width, y + height } };

	for ( int32_t i = 0; i < 4; i++ )
		canvas_place ( paint, points [ i ] [ 0 ], points [ i ] [ 1 ], corners [ i ] [ 0 ], corners [ i ] [ 1 ] );

	float least_x = stock::min ( stock::min ( corners [ 0 ] [ 0 ], corners [ 1 ] [ 0 ] ), stock::min ( corners [ 2 ] [ 0 ], corners [ 3 ] [ 0 ] ) );
	float most_x = stock::max ( stock::max ( corners [ 0 ] [ 0 ], corners [ 1 ] [ 0 ] ), stock::max ( corners [ 2 ] [ 0 ], corners [ 3 ] [ 0 ] ) );
	float least_y = stock::min ( stock::min ( corners [ 0 ] [ 1 ], corners [ 1 ] [ 1 ] ), stock::min ( corners [ 2 ] [ 1 ], corners [ 3 ] [ 1 ] ) );
	float most_y = stock::max ( stock::max ( corners [ 0 ] [ 1 ], corners [ 1 ] [ 1 ] ), stock::max ( corners [ 2 ] [ 1 ], corners [ 3 ] [ 1 ] ) );
	const int32_t* outer = paint.clips [ paint.clip_depth - 1 ];
	int32_t* made = paint.clips [ paint.clip_depth++ ];
	int32_t left = stock::max ( outer [ 0 ], static_cast < int32_t > ( stock::round ( least_x ) ) );
	int32_t top = stock::max ( outer [ 1 ], static_cast < int32_t > ( stock::round ( least_y ) ) );
	int32_t right = stock::min ( outer [ 0 ] + outer [ 2 ], static_cast < int32_t > ( stock::round ( most_x ) ) );
	int32_t bottom = stock::min ( outer [ 1 ] + outer [ 3 ], static_cast < int32_t > ( stock::round ( most_y ) ) );

	made [ 0 ] = left;
	made [ 1 ] = top;
	made [ 2 ] = stock::max ( 0, right - left );
	made [ 3 ] = stock::max ( 0, bottom - top );

}

void graphics::canvas_clip_pop ( canvas& paint ) {

	if ( paint.clip_depth > 1 )
		paint.clip_depth--;

}

void graphics::canvas_transform_push ( canvas& paint, const float* affine ) {

	if ( paint.transform_depth >= CANVAS_DEPTH )
		return;

	const float* m = paint.transforms [ paint.transform_depth - 1 ];
	float* made = paint.transforms [ paint.transform_depth++ ];

	made [ 0 ] = m [ 0 ] * affine [ 0 ] + m [ 2 ] * affine [ 1 ];
	made [ 1 ] = m [ 1 ] * affine [ 0 ] + m [ 3 ] * affine [ 1 ];
	made [ 2 ] = m [ 0 ] * affine [ 2 ] + m [ 2 ] * affine [ 3 ];
	made [ 3 ] = m [ 1 ] * affine [ 2 ] + m [ 3 ] * affine [ 3 ];
	made [ 4 ] = m [ 0 ] * affine [ 4 ] + m [ 2 ] * affine [ 5 ] + m [ 4 ];
	made [ 5 ] = m [ 1 ] * affine [ 4 ] + m [ 3 ] * affine [ 5 ] + m [ 5 ];

}

void graphics::canvas_transform_pop ( canvas& paint ) {

	if ( paint.transform_depth > 1 )
		paint.transform_depth--;

}

bool graphics::canvas_upload ( canvas& paint, gpu::commands list ) {

	tools::mark_scope marked ( "canvas upload", tools::mark_group::PASS );
	bool letters = glyphs_upload ( paint.text, list );
	bool pictures = pictures_upload ( paint.pictures, paint.on, list );
	bool sheaves = sheaves_upload ( paint.sheaves, list );
	bool scenes = canvas_scenes_render ( paint, list );
	bool coats = !paint.coats_tried || coats_upload ( paint.coats, list );
	bool stencils = canvas_stencils_render ( paint, list );
	bool coarse = canvas_coarse_render ( paint, list );
	bool boards = canvas_boards_render ( paint, list );
	bool lights = canvas_lights_render ( paint, list );

	return letters && pictures && sheaves && scenes && coats && stencils && coarse && boards && lights;

}

float graphics::canvas_sized ( canvas& paint, const scene_view& view ) {

	if ( view.scaling.rate <= 0.0f )
		return scaling_of ( view.scaling, 0 );

	int32_t at = 0;

	while ( at < paint.scalings.count ( ) && paint.scalings [ at ].camera != view.camera )
		at++;

	if ( at == paint.scalings.count ( ) ) {

		scaling_eye made;

		made.camera = view.camera;
		paint.scalings.push ( made );

	}

	scaling_eye& eye = paint.scalings [ at ];

	eye.used = paint.frame;

	if ( !paint.timed ) {

		stock::text why;

		paint.timed = true;
		gpu::timing_want ( paint.on, true, why, gpu::timing_asker::SCALING );

	}

	const gpu::timing_frame* timed = gpu::timing_last ( paint.on );

	if ( timed && scaling_step ( eye, view.scaling, timed->frame, scaling_spent ( *timed ) ) )
		eye.changed = gpu::frame_number ( paint.on );

	return scaling_of ( view.scaling, eye.steps );

}
int32_t graphics::canvas_smoothing ( canvas& paint, int32_t wanted ) {

	int32_t samples = sampling_fit ( paint.on, sampling_of ( wanted ) );
	sampled_pipeline* more [ 2 ];
	int32_t count = 0;

	if ( paint.still || paint.meshes.samples == 0 )
		return wanted;

	if ( switching_used ( paint.mixing.pipelines [ 0 ] ) || switching_used ( paint.mixing.pipelines [ 1 ] ) )
		more [ count++ ] = &paint.mixing.pipelines [ samples > 1 ? 1 : 0 ];

	if ( switching_used ( paint.clouds.lay_pipeline ) )
		more [ count++ ] = &paint.clouds.lay_pipeline;

	int32_t shown = switching_samples ( paint.meshes, more, count, samples );

	if ( shown == samples )
		return wanted;

	return POST_ALIASED + sampling_slot ( shown );

}

bool graphics::canvas_scene ( canvas& paint, const scene_view& view, float x, float y, float width, float height ) {

	float scale = canvas_scale ( paint );
	int32_t smoothing = canvas_smoothing ( paint, view.post.anti_aliasing == POST_TEMPORAL && lensing_wanted ( view.post.focus ) ? POST_SAMPLES_4 : view.post.anti_aliasing );
	int32_t across = smoothing == POST_SUPERSAMPLE ? 2 : 1;
	bool kept = !view.into.empty ( );
	float finer = scale * ( paint.still ? paint.still->finer : 1.0f );
	int32_t shown_wide = kept ? stock::clamp ( view.into_size [ 0 ], LIVING_SIDE_LEAST, LIVING_SIDE_MOST ) : static_cast < int32_t > ( stock::round ( width * finer ) );
	int32_t shown_high = kept ? stock::clamp ( view.into_size [ 1 ], LIVING_SIDE_LEAST, LIVING_SIDE_MOST ) : static_cast < int32_t > ( stock::round ( height * finer ) );
	int32_t samples = sampling_fit ( paint.on, sampling_of ( smoothing ) );

	if ( shown_wide <= 0 || shown_high <= 0 )
		return false;

	float share = ( paint.still ? 1.0f : canvas_sized ( paint, view ) ) * static_cast < float > ( across );
	scene_size size;

	size.width = stock::max ( static_cast < int32_t > ( stock::round ( static_cast < float > ( shown_wide ) * share ) ), 1 );
	size.height = stock::max ( static_cast < int32_t > ( stock::round ( static_cast < float > ( shown_high ) * share ) ), 1 );
	bool small = share < 1.0f;
	bool gathered = small && smoothing == POST_TEMPORAL;

	size.lit_width = gathered ? shown_wide : size.width;
	size.lit_height = gathered ? shown_high : size.height;
	size.shown_width = small && !gathered ? shown_wide : 0;
	size.shown_height = small && !gathered ? shown_high : 0;

	paint.smallest = stock::min ( paint.smallest, share );

	if ( !canvas_scenes_start ( paint, samples ) )
		return false;

	int32_t target = canvas_target ( paint, size, samples );

	if ( target < 0 )
		return false;

	if ( paint.scene_count == paint.scenes.count ( ) )
		paint.scenes.push ( scene_request ( ) );

	scene_request& request = paint.scenes [ paint.scene_count++ ];

	request.view = view;
	request.view.post.anti_aliasing = smoothing;
	request.view.first_marked = marking_last ( request.view.items );

	if ( paint.pictures.owner > 0 )
		canvas_own_pictures ( paint, request.view.items );

	canvas_own_materials ( paint, request.view );

	request.target = target;
	request.still = paint.still;
	request.size [ 0 ] = kept ? 0.0f : width * scale;
	request.size [ 1 ] = kept ? 0.0f : height * scale;

	if ( kept )
		return true;

	canvas_place ( paint, x, y, request.place [ 0 ], request.place [ 1 ] );
	canvas_sprite ( paint, size.shown_width > 0 ? paint.targets [ target ].shown : paint.targets [ target ].color, nullptr, x, y, width, height, nullptr );

	return true;

}

int32_t graphics::canvas_target ( canvas& paint, const scene_size& size, int32_t samples ) {

	int32_t oldest = -1;

	for ( int32_t i = 0; i < paint.targets.count ( ); i++ ) {

		scene_target& one = paint.targets [ i ];

		if ( one.taken )
			continue;

		if ( oldest < 0 || one.used < paint.targets [ oldest ].used )
			oldest = i;

		if ( one.width != size.width || one.height != size.height || one.samples != samples || one.lit_width != size.lit_width || one.lit_height != size.lit_height || one.shown_width != size.shown_width || one.shown_height != size.shown_height )
			continue;

		one.taken = true;
		one.used = paint.frame;

		return i;

	}

	bool full = paint.targets.count ( ) >= CANVAS_TARGETS_MOST;

	if ( full && oldest < 0 )
		return -1;

	gpu::texture_desc color;
	gpu::texture_desc light;
	gpu::texture_desc depth;
	scene_target made;

	color.width = size.lit_width;
	color.height = size.lit_height;
	color.pixels = gpu::format::RGBA8_UNORM;
	color.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	color.name = "scene color";
	light = color;
	light.width = size.width;
	light.height = size.height;
	light.pixels = gpu::format::RGBA16_FLOAT;
	light.uses |= GPU_TEXTURE_COPY_SOURCE;
	light.name = "scene light";
	depth.width = size.width;
	depth.height = size.height;
	depth.pixels = gpu::format::D32_FLOAT;
	depth.samples = samples;
	depth.uses = GPU_TEXTURE_DEPTH_TARGET | GPU_TEXTURE_SAMPLED;
	depth.name = "scene depth";
	made.color = gpu::texture_make ( paint.on, color );
	made.light = gpu::texture_make ( paint.on, light );
	made.depth = gpu::texture_make ( paint.on, depth );
	made.samples = samples;
	made.width = size.width;
	made.height = size.height;
	made.lit_width = size.lit_width;
	made.lit_height = size.lit_height;
	made.shown_width = size.shown_width;
	made.shown_height = size.shown_height;
	made.used = paint.frame;
	made.taken = true;

	if ( size.shown_width > 0 ) {

		color.width = size.shown_width;
		color.height = size.shown_height;
		color.name = "scene shown";
		made.shown = gpu::texture_make ( paint.on, color );

	}

	if ( samples > 1 ) {

		light.samples = samples;
		light.name = "scene samples";
		made.drawn = gpu::texture_make ( paint.on, light );
		made.drawn_set = resolving_set ( paint.resolving, made.drawn );

	}

	if ( !made.color.value || ( size.shown_width > 0 && !made.shown.value ) || !made.light.value || !made.depth.value || ( samples > 1 && !made.drawn_set.value ) ) {

		canvas_target_drop ( paint, made );

		return -1;

	}

	if ( full ) {

		canvas_target_end ( paint, paint.targets [ oldest ] );
		paint.targets [ oldest ] = made;

		return oldest;

	}

	paint.targets.push ( made );

	return paint.targets.count ( ) - 1;

}

void graphics::canvas_target_drop ( canvas& paint, const scene_target& target ) {

	holding_drop ( paint.on, target.held );
	gpu::bind_set_destroy ( paint.on, target.drawn_set );
	gpu::texture_destroy ( paint.on, target.drawn );
	gpu::texture_destroy ( paint.on, target.color );
	gpu::texture_destroy ( paint.on, target.shown );
	gpu::texture_destroy ( paint.on, target.light );
	gpu::texture_destroy ( paint.on, target.lensed );
	gpu::texture_destroy ( paint.on, target.depth );

}

int32_t graphics::canvas_scene_probed ( canvas& paint ) {

	light_probe& probe = paint.probe;

	if ( probe.state != probe_state::ASKED )
		return -1;

	for ( int32_t s = paint.scene_count - 1; s >= 0; s-- ) {

		const scene_request& one = paint.scenes [ s ];

		if ( probe.x >= one.place [ 0 ] && probe.y >= one.place [ 1 ] && probe.x < one.place [ 0 ] + one.size [ 0 ] && probe.y < one.place [ 1 ] + one.size [ 1 ] )
			return s;

	}

	probe.state = probe_state::MISSED;

	return -1;

}

bool graphics::canvas_scene_light ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* seen ) {

	bool fine = silvers_draw ( paint, list, view, seen, target ) && canvas_scene_sift ( paint, list, view, target, seen );

	if ( canvas_scene_nearby ( view ) )
		fine = fine && canvas_scene_surfaces ( paint, list, view, target, seen );
	else if ( target.creases.width > 0 )
		creases_drop ( paint.creases, target.creases );

	const crease_settings& crease = view.post.crease;
	bool mirrored = view.post.mirror.strength > 0.0f || crease.bounce > 0.0f || view.post.spill.strength * view.post.spill.rays > 0.0f;

	if ( !mirrored && target.mirror.light.mips > 0 )
		mirrors_drop ( paint.behind, target.mirror );

	fine = fine && canvas_scene_marks ( paint, list, view, target, seen ) && canvas_scene_movers ( paint, list, view, seen, target ) && canvas_scene_clouds ( paint, list, view, seen, target ) && canvas_scene_rays ( paint, list, view, target, seen );

	for ( int32_t turn = mirrored && ( !target.mirror.known || target.mirror.camera != view.camera ) ? 0 : 1; fine && turn < 2; turn++ ) {

		const mirror_picture* before = target.mirror.known && target.mirror.camera == view.camera ? &target.mirror : nullptr;

		if ( canvas_scene_creases ( view ) )
			fine = creases_draw ( list, paint.creases, target.creases, seen, view.eye, crease, before, view.light.origin );

		fine = fine && canvas_scene_spread ( paint, list, view, target, seen ) && meshes_samples ( paint.meshes, target.samples ) && canvas_scene_draw ( paint, list, view, target, seen, view.light, false ) && ( !mirrored || mirrors_keep ( paint.behind, list, target.light, target.width, target.height, view.view_projection, view.light.origin, view.camera, target.mirror ) );

	}

	fine = fine && canvas_scene_held ( paint, list, view, target ) && canvas_scene_veil ( paint, list, view, seen, target ) && canvas_scene_haze ( paint, list, view, seen, target ) && canvas_scene_soften ( paint, list, view, seen, target );
	paint.meshes.eclipsed = nullptr;

	return fine;

}

bool graphics::canvas_scene_lensed ( canvas& paint, gpu::commands list, scene_view& view, scene_target& target ) {

	const focus_settings& focus = view.post.focus;
	float whole [ 16 ];
	float eye [ 3 ];
	bool fine = true;

	stock::bytes_copy ( whole, view.view_projection, sizeof ( whole ) );
	stock::bytes_copy ( eye, view.eye, sizeof ( eye ) );

	for ( int32_t i = focus.samples - 1; fine && i >= 0; i-- ) {

		lensing_shift ( focus, lensing_place ( i, focus.samples, focus.blades ), whole, eye, view.view_projection, view.eye );
		fine = canvas_scene_light ( paint, list, view, target, view.view_projection ) && lensing_add ( paint.post, list, target.light, target.width, target.height, i == focus.samples - 1, focus.samples, target.lensed );

	}

	stock::bytes_copy ( view.view_projection, whole, sizeof ( whole ) );
	stock::bytes_copy ( view.eye, eye, sizeof ( eye ) );

	return fine;

}

bool graphics::canvas_scenes_render ( canvas& paint, gpu::commands list ) {

	int32_t probed = canvas_scene_probed ( paint );

	paint.meshes.eclipse.triangles = 0;

	for ( int64_t& left : paint.meshes.eclipse.left )
		left = 0;

	if ( paint.scene_count == 0 )
		return true;

	tools::mark_scope marked ( "3d scenes", tools::mark_group::PASS );
	bool fine = meshes_fill ( paint.meshes, list );

	paint.meshes.content_root = paint.content_root;
	paint.meshes.packs = paint.packs;
	paint.meshes.priming = paint.priming;
	meshes_follow ( paint.meshes );
	givens_begin ( paint.meshes );

	for ( int32_t s = 0; s < paint.scene_count; s++ ) {

		paint.meshes.mixes = paint.meshes.mixes || paint.scenes [ s ].view.post.see_through == POST_MIXED;

		for ( const shaped_mesh& one : paint.scenes [ s ].view.shaped )
			shaped_take ( paint.meshes, one );

		for ( const cord_mesh& one : paint.scenes [ s ].view.cords )
			cords_take ( paint.meshes, one );

		showing_find ( paint.meshes, paint.scenes [ s ].view.baked );
		waters_show ( paint.meshes, paint.scenes [ s ].view.waters );

		for ( mesh_item& item : paint.scenes [ s ].view.items ) {

			showing_take ( paint.meshes, paint.scenes [ s ].view.baked, item );

			if ( !item.file.empty ( ) )
				meshes_file ( paint.meshes, item.file, item.passing );

			paint.meshes.pours = paint.meshes.pours || item.liquid;
			materials_file ( paint.meshes, item.material );
			givens_take ( paint.meshes, item );
			canvas_sight_item ( paint, item, paint.scenes [ s ].view, paint.targets [ paint.scenes [ s ].target ].width, paint.targets [ paint.scenes [ s ].target ].height );
			meshes_picture_file ( paint.meshes, item.bumps, false );
			meshes_picture_file ( paint.meshes, item.depths, false );

		}

		for ( const decal_item& one : paint.scenes [ s ].view.decals ) {

			materials_file ( paint.meshes, one.material );
			meshes_picture_file ( paint.meshes, one.picture );

		}

		for ( const splat_item& one : paint.scenes [ s ].view.splats )
			stowing_ask ( paint.meshes, one.file );

		paint.scenes [ s ].view.deep_filters = filters_ready ( paint.meshes, paint.post, paint.filters, paint.scenes [ s ].view.filters, paint.scenes [ s ].view.mark_filters );
		meshes_picture_file ( paint.meshes, paint.scenes [ s ].view.post.dirt );
		meshes_picture_file ( paint.meshes, paint.scenes [ s ].view.post.bloom_shape );
		lampshades_gather ( paint.meshes, paint.scenes [ s ].view.light );

		for ( const living_item& one : paint.scenes [ s ].view.living )
			living_take ( paint.meshes, one, static_cast < double > ( paint.scenes [ s ].view.light.time ) );

		for ( const herd_item& one : paint.scenes [ s ].view.herds )
			herding_take ( paint.meshes, one, static_cast < double > ( paint.scenes [ s ].view.light.time ) );

		if ( paint.scenes [ s ].view.standing )
			for ( stock::name path : paint.scenes [ s ].view.standing->materials )
				materials_file ( paint.meshes, path );

	}

	shaped_let_go ( paint.meshes );
	showing_let_go ( paint.meshes );
	priming_step ( paint.meshes );
	materials_gather ( paint.meshes );
	materials_watch ( paint.meshes, paint.width, paint.height );
	rations_begin ( paint.meshes );
	trims_again ( paint.meshes );
	trims_begin ( paint.meshes );

	for ( int32_t s = 0; s < paint.scene_count; s++ ) {

		const scene_view& view = paint.scenes [ s ].view;
		const scene_target& target = paint.targets [ paint.scenes [ s ].target ];

		rations_view ( paint.meshes, rations_look ( view.view_projection, view.eye, static_cast < float > ( stock::max ( target.height, target.lit_height ) ) ), view.light.origin, view.standing, view.items.data ( ), view.items.count ( ) );

		for ( const decal_item& one : view.decals )
			rations_raise ( paint.meshes, one.material, RATIONS_WHOLE );

		detail_view seen;

		details_view ( view.view_projection, static_cast < float > ( stock::max ( target.height, target.lit_height ) ), view.detail.error, view.detail.fade, seen );
		trims_view ( paint.meshes, seen, view.eye, view.items.data ( ), view.items.count ( ) );

	}

	for ( int32_t s = 0; s < paint.scene_count; s++ )
		if ( paint.scenes [ s ].view.light.sky && !paint.scenes [ s ].view.light.air.on && !paint.scenes [ s ].view.light.sky_picture.empty ( ) )
			if ( !skies_load ( paint.meshes, list, paint.scenes [ s ].view.light.sky_picture ) )
				notes_say ( paint.meshes.said, paint.meshes.sky_problem );

	if ( paint.scene_count > 0 ) {

		int32_t fewer [ MESH_PICTURE_GROUPS ];

		for ( int32_t g = 0; g < MESH_PICTURE_GROUPS; g++ ) {

			fewer [ g ] = paint.scenes [ 0 ].view.light.fewer [ g ];

			for ( int32_t s = 1; s < paint.scene_count; s++ )
				fewer [ g ] = stock::min ( fewer [ g ], paint.scenes [ s ].view.light.fewer [ g ] );

		}

		meshes_fewer ( paint.meshes, fewer );

	}

	rations_end ( paint.meshes );

	fine = fine && lampshades_load ( paint.meshes, list ) && stowing_upload ( paint.meshes, list ) && meshes_files_upload ( paint.meshes, list ) && trims_run ( paint.meshes, list ) && showing_upload ( paint.meshes, list ) && meshes_pictures_upload ( paint.meshes, list ) && living_run ( paint.meshes, list ) && herding_run ( paint.meshes, list ) && slides_run ( paint.meshes, list ) && finishes_bake ( paint.meshes, list );

	int64_t shifting = 0;

	for ( int32_t s = 0; s < paint.scene_count; s++ )
		shifting += shifting_wanted ( paint.meshes, paint.scenes [ s ].view.items.data ( ), paint.scenes [ s ].view.items.count ( ) );

	fine = fine && shifting_turn ( paint.meshes, shifting );

	still_order* still = paint.still;

	for ( int32_t s = 0; fine && s < paint.scene_count; s++ ) {

		scene_request& request = paint.scenes [ s ];
		scene_target& target = paint.targets [ request.target ];
		mesh_light& light = request.view.light;

		paint.still = request.still;
		meshes_slant ( paint.meshes, light.slanted );
		stock::bytes_copy ( paint.meshes.origin, light.origin, sizeof ( light.origin ) );
		paint.meshes.shared = request.view.shared;
		paint.meshes.wind = request.view.wind;
		showing_pick ( paint.meshes, request.view.baked, request.view.baked_strength );

		for ( mesh_item& item : request.view.items )
			item.baked_strength = item.baked >= 0 ? paint.meshes.baked.strength : 0.0f;

		paint.meshes.shading = cloud_shadow ( );
		paint.meshes.cloud_shade = gpu::texture ( );
		paint.meshes.detail = request.view.detail;
		paint.meshes.finer = stock::log2 ( static_cast < float > ( target.width ) / static_cast < float > ( target.lit_width ) );
		texels_snap ( request.view.view_projection, light.origin, request.view.items, request.view.looks );

		fine = materials_upload ( paint.meshes, list ) && shifting_run ( paint.meshes, list, request.view.items.data ( ), request.view.items.count ( ), light.time ) && skies_air ( paint.meshes, list, light ) && canvas_scene_overcast ( paint, list, request.view ) && ( !request.view.standing || ( standing_send ( paint.meshes.standing, list, *request.view.standing ) && palettes_send ( paint.meshes, list, *request.view.standing ) ) ) && ( paint.still || canvas_scene_shadows ( paint, list, request.view, target ) );

		if ( fine && !request.view.looks.empty ( ) && ( !meshes_samples ( paint.meshes, 1 ) || !texels_pass ( paint.texels, paint.meshes, list, request.view.view_projection, request.view.eye, light, request.view.items, request.view.looks ) ) ) {

			paint.problem = paint.texels.problem;
			fine = false;

		}

		if ( !fine )
			break;

		steady_eye* steady = !paint.still && request.view.post.anti_aliasing == POST_TEMPORAL ? canvas_steady ( paint, request.view.camera, target.lit_width, target.lit_height ) : nullptr;
		float shifted [ 16 ];

		if ( steady )
			steadying_shift ( *steady, target.width, target.height, request.view.view_projection, shifted );

		const float* seen = steady ? shifted : request.view.view_projection;
		gpu::texture traced;
		bool lensed = !paint.still && lensing_wanted ( request.view.post.focus );

		if ( !lensed && target.lensed.value ) {

			gpu::texture_destroy ( paint.on, target.lensed );
			target.lensed = gpu::texture ( );

		}

		if ( paint.still )
			fine = canvas_scene_traced ( paint, list, request.view, target, traced );
		else if ( lensed )
			fine = canvas_scene_lensed ( paint, list, request.view, target );
		else
			fine = canvas_scene_light ( paint, list, request.view, target, seen );

		if ( fine && s == probed && !paint.still )
			fine = probing_copy ( paint.on, list, target.light, target.width, target.height, ( paint.probe.x - request.place [ 0 ] ) / request.size [ 0 ], ( paint.probe.y - request.place [ 1 ] ) / request.size [ 1 ], paint.probe );

		if ( fine && steady ) {

			steady_frame gathered;

			gathered.light = target.light;
			gathered.depth = target.depth;
			gathered.own = target.motion.own;
			gathered.marks = target.held.shown ? target.held.picture : gpu::texture ( );
			gathered.view_projection = request.view.view_projection;
			gathered.origin = light.origin;
			gathered.time = request.view.time;
			gathered.moved_over = request.view.moved_over;
			gathered.gain = stock::exp2 ( request.view.post.exposure );
			fine = steadying_mix ( paint.post, list, gathered, *steady );

		}

		gpu::texture lit = paint.still ? traced : steady ? steady->pictures [ steady->now ] : lensed ? target.lensed : target.light;

		if ( fine && !lensed && request.view.post.focus.scale > 0.0f && target.creases.width > 0 ) {

			fine = ( target.focus.width > 0 || focusing_make ( paint.post, target.lit_width, target.lit_height, target.focus ) ) && focusing_draw ( paint.post, list, lit, target.creases, seen, request.view.eye, request.view.post.focus, target.focus );
			lit = target.focus.light;

		} else if ( target.focus.width > 0 ) {

			focusing_drop ( paint.post, target.focus );

		}

		fine = fine && canvas_scene_moved ( paint, list, request.view, lit, target ) && canvas_scene_flares ( paint, list, request.view, seen, lit, target ) && canvas_scene_filter ( paint, list, request.view, seen, true, lit, target, lit );

		gpu::texture picture = target.color;

		if ( fine && filters_count ( request.view.filters, false ) > 0 )
			picture = filters_between ( paint.on, target.lit_width, target.lit_height, false, target.filtered.shown [ 0 ] );

		fine = fine && canvas_scene_finish ( paint, list, request.view, lit, target, picture ) && canvas_scene_filter ( paint, list, request.view, seen, false, picture, target, picture );

		if ( fine && ( !request.view.over_items.empty ( ) || !request.view.over_lines.empty ( ) ) )
			fine = canvas_scene_draw ( paint, list, request.view, target, request.view.view_projection, request.view.over_light, true ) && post_over ( paint.post, list, target.light, target.color, target.lit_width, target.lit_height );

		if ( fine && target.shown.value )
			fine = enlarging_draw ( paint.post, list, target.color, target.shown, request.view.scaling.sharp );

		if ( fine && !request.view.into.empty ( ) )
			fine = living_show ( paint.meshes, list, request.view.into, target.shown.value ? target.shown : target.color, request.view.into_size [ 0 ], request.view.into_size [ 1 ] );

	}

	paint.still = still;

	return fine;

}

bool graphics::canvas_scene_alone ( const scene_view& view ) {

	bool traced = view.post.mirror.rays > 0.0f || view.post.spill.strength * view.post.spill.rays > 0.0f || view.light.sun_traced;

	for ( int32_t i = 0; !traced && i < view.light.lamps.count ( ); i++ )
		traced = view.light.lamps [ i ].traced;

	return !traced && view.surrounds.empty ( ) && view.silvers.empty ( ) && view.looks.empty ( );

}

bool graphics::canvas_scene_shadows ( canvas& paint, gpu::commands list, scene_view& view, const scene_target& target ) {

	const mesh_item* items = view.items.data ( );
	int32_t count = view.items.count ( );

	float high = static_cast < float > ( target.lit_height );
	mesh_drawer& meshes = paint.meshes;

	stays_casters ( meshes, view.light, view.items.data ( ), count, view.standing );
	reaching_view ( meshes, view.view_projection, view.light.origin, canvas_scene_alone ( view ) );

	if ( target.crowding.width > 0 && !meshes.sun_lacking )
		crowding_mark ( view.light, target.lamps, target.crowd );

	reaching_lamps ( meshes, view.view_projection, view.eye, high, view.light, view.standing, items, count );

	bool fine = shadows_pass ( meshes, list, view.light, view.standing, items, count ) && shelves_draw ( meshes, list, view.light, view.view_projection, view.eye, high, view.standing, items, count );

	meshes.eclipse.left [ static_cast < int32_t > ( tools::profile_left::CASTERS ) ] += meshes.reaching.told [ 0 ];
	meshes.eclipse.left [ static_cast < int32_t > ( tools::profile_left::CASTERS_LEFT ) ] += meshes.reaching.told [ 1 ];
	meshes.eclipse.left [ static_cast < int32_t > ( tools::profile_left::SHADOWS ) ] += meshes.stays.told [ 0 ];
	meshes.eclipse.left [ static_cast < int32_t > ( tools::profile_left::SHADOWS_KEPT ) ] += meshes.stays.told [ 1 ];
	reaching_end ( meshes );

	return fine && surrounds_draw ( meshes, list, view );

}

bool graphics::canvas_scene_traced ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, gpu::texture& light ) {

	return ( !canvas_scene_nearby ( view ) || canvas_scene_surfaces ( paint, list, view, target, view.view_projection ) ) && canvas_scene_movers ( paint, list, view, view.view_projection, target ) && developing_take ( *paint.still, paint.on, list, view, paint.content_root, target.width, target.height, light );

}

bool graphics::canvas_scene_movers ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target ) {

	bool wanted = target.creases.width > 0 && ( view.post.motion.shutter > 0.0f || ( view.post.anti_aliasing == POST_TEMPORAL && view.moved_over > 0.0 ) );

	if ( target.motion.width > 0 && !wanted )
		streaks_drop ( paint.on, target.motion );

	if ( target.motion.whole.value && view.post.motion.shutter <= 0.0f )
		streaks_blur_drop ( paint.on, target.motion );

	return !wanted || ( ( target.motion.width > 0 || streaks_make ( paint.streaks, target.width, target.height, target.creases, target.motion ) ) && streaks_boxes ( paint.streaks, paint.meshes, list, view.movers, view_projection, view.eye, target.motion ) );

}

bool graphics::canvas_scene_moved ( canvas& paint, gpu::commands list, const scene_view& view, gpu::texture& light, scene_target& target ) {

	streak_frame now;

	if ( view.post.motion.shutter <= 0.0f || target.motion.width == 0 )
		return true;

	now.view_projection = view.view_projection;
	now.eye = view.eye;
	now.origin = view.light.origin;
	now.camera = view.camera;
	now.time = view.time;

	bool fine = streaks_draw ( paint.post, list, light, target.creases, now, view.post.motion, target.motion );

	light = target.motion.light;

	return fine;

}

bool graphics::canvas_rays_given ( const canvas& paint ) {

	return gpu::device_features ( paint.on ).ray_tracing && paint.meshes.rules.wants ( cull_rule::CARD_RAYS );

}

void graphics::canvas_traced_end ( canvas& paint ) {

	if ( !gpu::device_valid ( paint.meeting.on ) )
		return;

	around_end ( paint.around );
	around_end ( paint.shading );
	around_end ( paint.clear );
	meeting_end ( paint.meeting );
	settling_end ( paint.settling );
	relighting_end ( paint.relighting );
	lamping_end ( paint.lamping );
	lamping_end ( paint.crowding );
	creasing_end ( paint.creasing );
	paint.meshes.met = nullptr;
	paint.meshes.met_over = nullptr;

}

bool graphics::canvas_traced_start ( canvas& paint ) {

	bool own = !canvas_rays_given ( paint );

	if ( gpu::device_valid ( paint.meeting.on ) && paint.meshes.walks == own )
		return paint.meshes.met != nullptr;

	if ( gpu::device_valid ( paint.meeting.on ) ) {

		paints_unmet ( paint.meshes );
		canvas_traced_end ( paint );

	}

	paint.meshes.walks = own;

	if ( !meeting_begin ( paint.meeting, paint.meshes ) || !settling_begin ( paint.settling, paint.on ) || !relighting_begin ( paint.relighting, paint.on ) || !lamping_begin ( paint.lamping, paint.on, own ) || !crowding_begin ( paint.crowding, paint.on, own ) || !creasing_begin ( paint.creasing, paint.on, own ) ) {

		paint.problem = !paint.creasing.problem.empty ( ) ? paint.creasing.problem : !paint.meeting.problem.empty ( ) ? paint.meeting.problem : !paint.settling.problem.empty ( ) ? paint.settling.problem : !paint.relighting.problem.empty ( ) ? paint.relighting.problem : paint.lamping.problem;

		return false;

	}

	if ( !around_begin ( paint.around, paint.on, own ) || !around_begin ( paint.shading, paint.on, own ) || !around_begin ( paint.clear, paint.on, own ) ) {

		paint.problem = !paint.around.walk.problem.empty ( ) ? paint.around.walk.problem : !paint.around.bending.problem.empty ( ) ? paint.around.bending.problem : !paint.shading.bending.problem.empty ( ) ? paint.shading.bending.problem : paint.clear.bending.problem;

		return false;

	}

	paint.clear.clear = true;

	paint.meshes.met = &paint.meeting.plain;
	paint.meshes.met_over = &paint.meeting.over;
	paints_reload ( paint.meshes, stock::text ( ) );

	return true;

}

bool graphics::canvas_rays_fit ( canvas& paint, const scene_target& target, float rays, meeting_picture& met, settling_picture& settled ) {

	int32_t step = rays < 0.75f ? 2 : 1;

	if ( met.width > 0 && ( rays <= 0.0f || met.step != step ) ) {

		meeting_drop ( paint.meeting, met );
		settling_drop ( paint.settling, settled );

	}

	return rays <= 0.0f || met.width > 0 || ( meeting_make ( paint.meeting, target.width, target.height, step, met ) && settling_make ( paint.settling, met.width, met.height, settled ) );

}

bool graphics::canvas_lamps_fit ( canvas& paint, bool wanted, scene_target& target ) {

	if ( !wanted && target.lamping.width > 0 ) {

		meeting_drop ( paint.meeting, target.lamping );
		settling_drop ( paint.settling, target.lamped );
		target.lamps = lamping_choice ( );
		meeting_drop ( paint.meeting, target.crowding );
		settling_drop ( paint.settling, target.crowded );
		target.crowd = crowding_choice ( );

	}

	return !wanted || target.lamping.width > 0 || ( lamping_make ( paint.lamping, target.width, target.height, target.lamping ) && settling_make ( paint.settling, target.width, target.height, target.lamped ) );

}

bool graphics::canvas_relit_fit ( canvas& paint, bool wanted, const meeting_picture& met, relighting_picture& relit ) {

	if ( relit.width > 0 && ( !wanted || relit.width != relighting_size ( met.width ) || relit.height != relighting_size ( met.height ) ) )
		relighting_drop ( paint.relighting, relit );

	return !wanted || relit.width > 0 || relighting_make ( paint.relighting, met.width, met.height, relit );

}

bool graphics::canvas_creased_fit ( canvas& paint, bool wanted, scene_target& target ) {

	if ( !wanted && target.creasing.width > 0 )
		meeting_drop ( paint.meeting, target.creasing );

	bool fine = !wanted || target.creasing.width > 0 || creasing_make ( paint.creasing, target.width, target.height, target.creasing );

	target.creases.rayed = target.creasing.light;

	return fine;

}

bool graphics::canvas_scene_gloss ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection, bool wanted ) {

	if ( !wanted )
		return true;

	if ( !meshes_samples ( paint.meshes, 1 ) || !meeting_gloss_begin ( list, paint.meeting, target.creases, target.gloss ) )
		return false;

	paint.meshes.glossing = true;

	bool fine = meshes_draw ( paint.meshes, list, view_projection, view.eye, static_cast < float > ( target.lit_height ), view.light, view.standing, view.items.data ( ), view.items.count ( ) );

	paint.meshes.glossing = false;
	gpu::pass_end ( list );

	return fine;

}

bool graphics::canvas_scene_rays ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection ) {

	const mirror_settings& mirror = view.post.mirror;
	const spill_settings& spill = view.post.spill;
	bool lit = view.light.output == MESH_OUTPUT_LIT;
	bool given = canvas_rays_given ( paint );
	bool own = !given && paint.meshes.rules.wants ( cull_rule::OWN_RAYS );
	bool able = lit && ( given || ( own && paint.meshes.rules.wants ( cull_rule::OWN_RAYS_ALL ) ) );
	float mirrored = able && mirror.strength > 0.0f ? mirror.rays : 0.0f;
	float spilled = lit && ( given || own ) && spill.strength > 0.0f ? spill.rays : 0.0f;
	bool sunned = able && view.light.sun_traced && view.light.sun_shadows;
	bool lamped = false;

	for ( int32_t i = 0; able && !lamped && i < view.light.lamps.count ( ); i++ )
		lamped = view.light.lamps [ i ].traced && view.light.lamps [ i ].shadows;

	const crease_settings& crease = view.post.crease;
	bool creased = able && crease.strength > 0.0f && crease.rays_reach > 0.0f;
	bool glossy = mirrored > 0.0f || spilled > 0.0f || sunned || lamped;
	bool wanted = glossy || creased;

	if ( !canvas_creased_fit ( paint, creased && canvas_traced_start ( paint ), target ) )
		return false;

	if ( !canvas_lamps_fit ( paint, lamped && canvas_traced_start ( paint ), target ) || !canvas_rays_fit ( paint, target, sunned && canvas_traced_start ( paint ) ? 1.0f : 0.0f, target.sunning, target.sunned ) )
		return false;

	if ( ( wanted && !canvas_traced_start ( paint ) ) || !canvas_rays_fit ( paint, target, mirrored, target.met, target.settled ) || !canvas_rays_fit ( paint, target, spilled, target.spilling, target.spilled ) || !canvas_relit_fit ( paint, mirrored > 0.0f && spilled > 0.0f, target.met, target.relit ) )
		return false;

	if ( !glossy ) {

		gpu::texture_destroy ( paint.on, target.gloss );
		target.gloss = gpu::texture ( );

	}

	if ( !wanted )
		return true;

	if ( !canvas_scene_gloss ( paint, list, view, target, view_projection, glossy ) )
		return false;

	float reach = stock::max ( mirrored > 0.0f ? mirror.rays_reach : 0.0f, spilled > 0.0f ? spill.reach : 0.0f );

	reach = stock::max ( reach, creased ? crease.rays_reach : 0.0f );

	bool fine = ( reach <= 0.0f || around_gather ( paint.meshes, paint.around, list, view.eye, view.light.origin, reach, view.standing, view.items.data ( ), view.items.count ( ), view.light.sees ) );

	meeting_view from;

	from.view_projection = view_projection;
	from.eye = view.eye;
	from.light = &view.light;
	from.surfaces = &target.creases;
	from.gloss = target.gloss;
	from.reach = reach;
	from.rough = mirror.rays_rough;
	from.spill = spilled > 0.0f ? spill.strength : 0.0f;
	from.turn = target.settled.known && target.settled.camera == view.camera ? target.settled.turn : 0;
	from.before = spilled > 0.0f && target.mirror.known && target.mirror.camera == view.camera ? &target.mirror : nullptr;

	from.camera = view.camera;
	from.relighting = &paint.relighting;
	from.relit = target.relit.width > 0 ? &target.relit : nullptr;

	if ( fine && creased )
		fine = creasing_draw ( paint.creasing, paint.around, list, from, crease, target.creasing );

	if ( fine && mirrored > 0.0f )
		fine = around_gather ( paint.meshes, paint.clear, list, view.eye, view.light.origin, mirror.rays_reach, view.standing, view.items.data ( ), view.items.count ( ), view.light.sees ) && meeting_draw ( paint.meeting, paint.meshes, paint.around, list, from, target.met ) && meeting_clear ( paint.meeting, paint.meshes, paint.around, paint.clear, paint.behind, list, from, target.met ) && settling_draw ( paint.settling, list, from, target.met, view.camera, target.settled );

	from.relit = nullptr;
	from.matte = true;
	from.turn = target.spilled.known && target.spilled.camera == view.camera ? target.spilled.turn : 0;
	from.before = target.mirror.known && target.mirror.camera == view.camera ? &target.mirror : nullptr;

	if ( fine && spilled > 0.0f )
		fine = meeting_draw ( paint.meeting, paint.meshes, paint.around, list, from, target.spilling ) && settling_draw ( paint.settling, list, from, target.spilling, view.camera, target.spilled );

	return fine && ( !( sunned || lamped ) || canvas_shade_rays ( paint, list, view, target, from, sunned, lamped ) );

}

bool graphics::canvas_crowd_rays ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, meeting_view& from ) {

	if ( target.crowd.at.empty ( ) ) {

		meeting_drop ( paint.meeting, target.crowding );
		settling_drop ( paint.settling, target.crowded );

		return true;

	}

	if ( target.crowding.width == 0 && ( !lamping_make ( paint.crowding, target.width, target.height, target.crowding ) || !settling_make ( paint.settling, target.width, target.height, target.crowded ) ) )
		return false;

	from.fresh = 0;
	from.turn = target.crowded.known && target.crowded.camera == view.camera ? target.crowded.turn : 0;
	paint.meshes.eclipse.left [ static_cast < int32_t > ( tools::profile_left::CROWDED ) ] += target.crowd.at.count ( );

	return crowding_draw ( paint.crowding, paint.shading, list, from, target.crowd, target.crowding ) && settling_draw ( paint.settling, list, from, target.crowding, view.camera, target.crowded );

}

bool graphics::canvas_shade_rays ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, meeting_view& from, bool sunned, bool lamped ) {

	if ( lamped ) {

		if ( target.lamped.camera != view.camera )
			target.lamps = lamping_choice ( );

		lamping_choose ( view.light, view.view_projection, view.eye, target.lamps );
		target.crowd.at.clear ( );
		target.crowd.reach = 0.0f;

		if ( target.lamps.count == LAMPING_MOST && paint.meshes.rules.wants ( cull_rule::CROWDS ) )
			crowding_choose ( view.light, view.view_projection, view.eye, target.lamps, target.crowd );

	}

	lamped = lamped && target.lamps.count > 0;

	if ( !sunned && !lamped )
		return true;

	from.shade = true;
	from.matte = false;
	paint.shading.casting = true;
	paint.shading.casters = sunned ? view.light.sun_casters : target.lamps.casters;

	bool fine = around_gather ( paint.meshes, paint.shading, list, view.eye, view.light.origin, stock::max ( sunned ? view.light.shadow_reach : 0.0f, lamped ? stock::max ( target.lamps.reach, target.crowd.reach ) : 0.0f ), view.standing, view.items.data ( ), view.items.count ( ), view.light.sees );

	if ( fine && sunned ) {

		from.turn = target.sunned.known && target.sunned.camera == view.camera ? target.sunned.turn : 0;
		from.reach = view.light.shadow_reach;
		fine = meeting_trace ( paint.meeting, paint.shading, list, from, target.sunning ) && settling_draw ( paint.settling, list, from, target.sunning, view.camera, target.sunned );

	}

	if ( fine && lamped ) {

		from.lamps = true;
		from.fresh = target.lamps.fresh;
		from.turn = target.lamped.known && target.lamped.camera == view.camera ? target.lamped.turn : 0;
		fine = lamping_draw ( paint.lamping, paint.shading, list, from, target.lamps, target.lamping ) && settling_draw ( paint.settling, list, from, target.lamping, view.camera, target.lamped ) && canvas_crowd_rays ( paint, list, view, target, from );

	}

	return fine;

}

bool graphics::canvas_scene_creases ( const scene_view& view ) {

	return view.light.output == MESH_OUTPUT_LIT && ( view.post.crease.strength > 0.0f || view.post.crease.bounce > 0.0f );

}

bool graphics::canvas_scene_nearby ( const scene_view& view ) {

	bool wanted = canvas_scene_creases ( view ) || view.post.focus.scale > 0.0f || view.post.motion.shutter > 0.0f || ( view.post.anti_aliasing == POST_TEMPORAL && view.moved_over > 0.0 ) || view.post.mirror.strength > 0.0f || view.post.spill.strength * view.post.spill.rays > 0.0f || view.light.sun_contact > 0.0f || view.light.sun_traced;

	for ( int32_t i = 0; !wanted && i < view.light.lamps.count ( ); i++ )
		wanted = view.light.lamps [ i ].contact > 0.0f || view.light.lamps [ i ].traced;

	return ( wanted && view.light.output == MESH_OUTPUT_LIT ) || !view.decals.empty ( ) || !view.waters.empty ( ) || view.deep_filters || !view.flares.empty ( ) || hazes_wanted ( view ) || ( view.clouds.over && clouds_wanted ( view ) ) || fogs_soften ( view.light, view.view_projection );

}

bool graphics::canvas_scene_sift ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* seen ) {

	eclipse_order order;

	order.matrix = seen;
	order.eye = view.eye;
	order.light = &view.light;
	order.standing = view.standing;
	order.items = view.items.data ( );
	order.count = view.items.count ( );
	order.carding = !view.looks.empty ( );
	order.depth = target.depth;
	order.pixels_high = static_cast < float > ( target.lit_height );
	order.width = target.width;
	order.height = target.height;
	order.samples = target.samples;
	order.nearby = canvas_scene_nearby ( view ) || spreading_wanted ( paint.meshes, view );
	paint.meshes.eclipsed = &target.sifted;

	return eclipses_draw ( paint.meshes, list, order, target.sifted );

}

bool graphics::canvas_scene_surfaces ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection ) {

	tools::mark_scope marked ( "surfaces", tools::mark_group::PASS );
	crease_picture& into = target.creases;

	bool lit = view.post.crease.bounce > 0.0f;

	into.traced = false;

	if ( into.width > 0 && into.lit != lit )
		creases_drop ( paint.creases, into );

	if ( ( into.width == 0 && !creases_make ( paint.creases, target.width, target.height, lit, into ) ) || !meshes_samples ( paint.meshes, 1 ) || !creases_surface ( list, paint.creases, into ) )
		return false;

	paint.meshes.surfacing = true;

	bool fine = meshes_draw ( paint.meshes, list, view_projection, view.eye, static_cast < float > ( target.lit_height ), view.light, view.standing, view.items.data ( ), view.items.count ( ) );

	paint.meshes.surfacing = false;
	gpu::pass_end ( list );

	return fine;

}

bool graphics::canvas_scene_spread ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection ) {

	if ( !spreading_wanted ( paint.meshes, view ) ) {

		if ( target.spread.width > 0 )
			spreading_drop ( paint.on, target.spread );

		return true;

	}

	if ( ( target.spread.width == 0 && !spreading_make ( paint.on, target.width, target.height, target.spread ) ) || !meshes_samples ( paint.meshes, 1 ) || !spreading_surface ( list, paint.on, target.spread ) )
		return false;

	paint.meshes.spreading = true;
	paint.meshes.nearby = target.creases.width > 0 ? &target.creases : nullptr;

	bool fine = meshes_draw ( paint.meshes, list, view_projection, view.eye, static_cast < float > ( target.lit_height ), view.light, view.standing, view.items.data ( ), view.items.count ( ) );

	paint.meshes.spreading = false;
	paint.meshes.nearby = nullptr;
	gpu::pass_end ( list );

	return fine && spreading_draw ( paint.post, list, target.spread, view_projection, view.eye );

}

bool graphics::canvas_scene_marks ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection ) {

	int32_t count = view.items.count ( ) - view.first_marked;

	if ( !view.mark_filters || count == 0 ) {

		if ( target.marks.width > 0 )
			marking_drop ( paint.on, target.marks );

		return true;

	}

	if ( ( target.marks.width == 0 && !marking_make ( paint.on, target.width, target.height, target.marks ) ) || !meshes_samples ( paint.meshes, 1 ) || !marking_begin ( list, paint.on, target.marks ) )
		return false;

	paint.meshes.marking = true;

	bool fine = meshes_draw ( paint.meshes, list, view_projection, view.eye, static_cast < float > ( target.lit_height ), view.light, nullptr, view.items.data ( ) + view.first_marked, count );

	paint.meshes.marking = false;
	gpu::pass_end ( list );

	return fine;

}

bool graphics::canvas_scene_draw ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection, const mesh_light& light, bool over ) {

	const stock::list < mesh_item >& items = over ? view.over_items : view.items;
	const stock::list < mesh_line >& lines = over ? view.over_lines : view.lines;
	bool mixed = !over && view.post.see_through == POST_MIXED && gpu::device_features ( paint.on ).independent_blend;
	gpu::pass_desc pass;

	if ( !mixed && target.mixing.width > 0 )
		mixing_drop ( paint.mixing, target.mixing );

	if ( view.splats.empty ( ) && target.veil.width > 0 )
		veils_drop ( paint.on, target.veil );

	pass.colors [ 0 ].target = gpu::texture_view ( paint.on, target.samples > 1 ? target.drawn : target.light );

	for ( int32_t c = 0; !over && c < 4; c++ )
		pass.colors [ 0 ].clear.real [ c ] = view.clear [ c ];

	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( paint.on, target.depth );
	pass.depth.clear.depth = 0.0f;

	if ( !over && target.sifted.laid && ( target.sifted.ledger.told || paint.meshes.rules.wants ( cull_rule::DEPTH ) ) )
		pass.depth.load = gpu::load_choice::LOAD;

	if ( !over )
		target.sifted.laid = false;

	pass.width = target.width;
	pass.height = target.height;
	pass.name = over ? "scene handles" : "scene";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( target.width ), static_cast < float > ( target.height ) );
	gpu::scissor_set ( list, 0, 0, target.width, target.height );

	behind_scene behind;

	behind.by = &paint.behind;
	behind.into = &target.behind;
	behind.resolving = &paint.resolving;
	behind.samples_set = target.drawn_set;
	behind.light = target.light;
	behind.samples = target.samples;
	behind.gain = !paint.still && lensing_wanted ( view.post.focus ) ? 0.0f : stock::exp2 ( view.post.exposure );
	behind.pass = pass;
	paint.meshes.behind = over ? nullptr : &behind;
	paint.meshes.mixing.by = mixed ? &paint.mixing : nullptr;
	paint.meshes.mixing.into = &target.mixing;
	paint.meshes.nearby = over || target.creases.width == 0 ? nullptr : &target.creases;
	paint.meshes.spread = over ? gpu::texture ( ) : target.spread.change;
	paint.meshes.decals = over ? nullptr : &view.decals;
	paint.meshes.laid = splat_scene ( );
	paint.meshes.clouds = &paint.clouds;
	paint.meshes.clouded = over || target.clouded.width == 0 ? nullptr : &target.clouded;
	paint.meshes.ribbons.points = over ? nullptr : &view.ribbons;
	paint.meshes.mirror.settings = view.post.mirror;
	paint.meshes.silvers = over ? nullptr : &target.silvers;
	paint.meshes.traced = over || target.met.width == 0 ? gpu::texture ( ) : target.settled.smooth [ ( SETTLING_SMOOTHS - 1 ) % 2 ];
	paint.meshes.spilled = over || target.spilling.width == 0 ? gpu::texture ( ) : target.spilled.smooth [ ( SETTLING_SMOOTHS - 1 ) % 2 ];
	paint.meshes.sunned = over || target.sunning.width == 0 ? gpu::texture ( ) : target.sunned.smooth [ ( SETTLING_SHADE_SMOOTHS - 1 ) % 2 ];
	paint.meshes.sun_lacking = paint.shading.lacking;
	paint.meshes.lamped = over || target.lamping.width == 0 || target.lamps.count == 0 ? gpu::texture ( ) : target.lamped.smooth [ ( SETTLING_SHADE_SMOOTHS - 1 ) % 2 ];
	paint.meshes.lamped_by = &target.lamps;
	paint.meshes.crowded = over || target.crowding.width == 0 ? gpu::texture ( ) : target.crowded.smooth [ ( SETTLING_SHADE_SMOOTHS - 1 ) % 2 ];
	paint.meshes.crowded_by = &target.crowd;
	paint.meshes.spill = view.post.spill.strength;
	paint.meshes.mirror.before = paint.meshes.nearby && target.mirror.known && target.mirror.camera == view.camera ? &target.mirror : nullptr;

	const stock::list < mesh_item >& plain = paint.texels.plain;
	float high = static_cast < float > ( target.lit_height );
	bool fine = meshes_backdrop_draw ( paint.meshes, list, view_projection, view.eye, high, light );

	if ( !over && !view.looks.empty ( ) ) {

		paint.meshes.decals = nullptr;
		paint.meshes.ribbons.points = nullptr;
		fine = fine && texels_draw ( paint.texels, paint.meshes, list, texel_part::COLOR, view.view_projection, view.eye, items.data ( ), view.looks.data ( ) ) && meshes_bodies_draw ( paint.meshes, list, view_projection, view.eye, high, light, nullptr, plain.data ( ), plain.count ( ) );
		paint.meshes.decals = &view.decals;
		paint.meshes.ribbons.points = &view.ribbons;
		paint.meshes.carding = true;

	}

	if ( !over )
		paint.meshes.laid = { &view.splats, &target.veil, static_cast < float > ( target.width ), static_cast < float > ( target.height ) };

	fine = fine && meshes_bodies_draw ( paint.meshes, list, view_projection, view.eye, high, light, over ? nullptr : view.standing, items.data ( ), items.count ( ) ) && meshes_draw_lines ( paint.meshes, list, view_projection, lines.data ( ), lines.count ( ) );

	if ( !over && view.outlined )
		fine = fine && outlines_draw ( paint.outlines, paint.meshes, list, target.sifted, target.samples );

	paint.meshes.carding = false;
	paint.meshes.behind = nullptr;
	paint.meshes.mixing = mixing_scene ( );
	paint.meshes.nearby = nullptr;
	paint.meshes.spread = gpu::texture ( );
	paint.meshes.decals = nullptr;
	paint.meshes.laid = splat_scene ( );
	paint.meshes.clouded = nullptr;
	paint.meshes.ribbons.points = nullptr;
	paint.meshes.mirror.before = nullptr;
	paint.meshes.silvers = nullptr;
	paint.meshes.traced = gpu::texture ( );
	paint.meshes.spilled = gpu::texture ( );
	paint.meshes.sunned = gpu::texture ( );
	paint.meshes.lamped = gpu::texture ( );
	paint.meshes.lamped_by = nullptr;
	paint.meshes.crowded = gpu::texture ( );
	paint.meshes.crowded_by = nullptr;
	gpu::pass_end ( list );

	if ( !fine || target.samples == 1 )
		return fine;

	return resolving_draw ( paint.resolving, list, target.drawn_set, target.light, target.width, target.height, target.samples, over || ( !paint.still && lensing_wanted ( view.post.focus ) ) ? 0.0f : stock::exp2 ( view.post.exposure ) );

}

bool graphics::canvas_clouds_start ( canvas& paint ) {

	if ( !gpu::device_valid ( paint.clouds.on ) && !clouds_begin ( paint.clouds, paint.meshes ) )
		paint.problem = paint.clouds.problem;

	return paint.clouds.problem.empty ( );

}

bool graphics::canvas_scene_overcast ( canvas& paint, gpu::commands list, scene_view& view ) {

	paint.meshes.overcasts = false;
	paint.meshes.airy = view.light.air.on;

	if ( !overcast_wanted ( view ) )
		return true;

	if ( !canvas_clouds_start ( paint ) )
		return false;

	if ( !overcast_paint ( paint.meshes.overcast, paint.clouds, paint.meshes, list, view ) ) {

		paint.problem = paint.meshes.overcast.problem;

		return false;

	}

	paint.meshes.overcasts = true;

	return true;

}

bool graphics::canvas_scene_clouds ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target ) {

	if ( !clouds_wanted ( view ) ) {

		if ( target.clouded.width > 0 )
			clouds_drop ( paint.on, target.clouded );

		return true;

	}

	if ( !canvas_clouds_start ( paint ) || ( target.clouded.width == 0 && !clouds_make ( paint.clouds, target.width, target.height, target.clouded ) ) )
		return false;

	paint.meshes.nearby = view.clouds.over ? &target.creases : nullptr;

	bool fine = clouds_draw ( paint.clouds, paint.meshes, list, view, view_projection, target.width, target.height, target.clouded );

	paint.meshes.nearby = nullptr;

	return fine;

}

bool graphics::canvas_scene_veil ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target ) {

	if ( !clouds_wanted ( view ) || !view.clouds.over )
		return true;

	float constants [ MESH_DRAW_DATA / 4 ];
	int64_t offset = 0;

	paint.meshes.nearby = &target.creases;
	meshes_constants ( view_projection, view.eye, view.light, constants );

	bool fine = meshes_lamps_write ( paint.meshes, view_projection, view.eye, view.light, offset, constants [ 31 ] );
	gpu::bind_set lit = fine ? meshes_lamp_set ( paint.meshes, offset, target.clouded.before ) : gpu::bind_set ( );

	paint.meshes.nearby = nullptr;

	return lit.value && hazes_pass ( paint.hazes, list, paint.hazes.lay_pipeline, lit, constants, target.light, target.width, target.height, "clouds over solid things" );

}

bool graphics::canvas_scene_haze ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target ) {

	if ( !hazes_wanted ( view ) ) {

		if ( target.hazed.light.value )
			hazes_drop ( paint.on, target.hazed );

		return true;

	}

	if ( !target.hazed.light.value && !hazes_make ( paint.on, target.width, target.height, target.hazed ) )
		return false;

	paint.meshes.nearby = &target.creases;

	bool fine = hazes_draw ( paint.hazes, paint.meshes, list, view, view_projection, target.light, target.width, target.height, target.hazed );

	paint.meshes.nearby = nullptr;

	return fine;

}

bool graphics::canvas_scene_soften ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target ) {

	if ( fogs_soften ( view.light, view.view_projection ) )
		return softening_draw ( paint.post, list, view.light, view_projection, view.eye, target.creases, target.light, target.width, target.height, target.softer );

	if ( target.softer.count > 0 )
		post_chain_drop ( paint.post, target.softer );

	return true;

}

bool graphics::canvas_scene_flares ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, gpu::texture& light, scene_target& target ) {

	flare_run run;

	if ( view.flares.empty ( ) && !view.flare.on ) {

		if ( target.flared.light.value )
			flares_drop ( paint.post, target.flared );

		return true;

	}

	run.items = &view.flares;
	run.screen = view.flare;
	run.surfaces = view.flares.empty ( ) ? nullptr : &target.creases;
	run.view_projection = view_projection;
	run.eye = view.eye;
	run.width = target.lit_width;
	run.height = target.lit_height;

	if ( ( !target.flared.light.value && !flares_make ( paint.on, run.width, run.height, target.flared ) ) || !flares_draw ( paint.flares, paint.post, list, run, light, target.flared ) )
		return false;

	light = target.flared.light;

	return true;

}

bool graphics::canvas_scene_filter ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, bool light, gpu::texture from, scene_target& target, gpu::texture& out ) {

	gpu::texture* kept = light ? target.filtered.light : target.filtered.shown;
	filter_run run;

	out = from;

	if ( filters_count ( view.filters, light ) == 0 ) {

		filters_drop ( paint.on, kept );

		return true;

	}

	run.items = &view.filters;
	run.surfaces = view.deep_filters ? &target.creases : nullptr;
	run.marks = target.marks.width > 0 ? &target.marks : nullptr;
	run.view_projection = view_projection;
	run.eye = view.eye;
	run.time = view.time;
	run.quality = view.light.quality;
	run.width = target.lit_width;
	run.height = target.lit_height;

	return filters_draw ( paint.meshes, paint.post, paint.filters, list, run, light, from, light ? gpu::texture ( ) : target.color, kept, out );

}

bool graphics::canvas_scene_held ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target ) {

	held_view of;

	of.depth = target.depth;
	of.width = target.width;
	of.height = target.height;
	of.samples = target.samples;
	of.view_projection = view.view_projection;
	of.eye = view.eye;

	return holding_draw ( paint.texels, paint.meshes, paint.resolving, list, of, view.items, view.looks, target.held );

}

bool graphics::canvas_scene_finish ( canvas& paint, gpu::commands list, const scene_view& view, gpu::texture light, scene_target& target, gpu::texture into ) {

	post_light from;

	from.light = light;

	if ( target.held.shown ) {

		from.palettes = paint.texels.palette_rows;
		from.marks = target.held.picture;

	}

	if ( view.post.eye.automatic ) {

		exposure_eye* eye = canvas_eye ( paint, view.camera );

		if ( !eye || !exposure_measure ( paint.post, list, light, *eye, view.time, view.post.eye ) )
			return false;

		from.eye = eye->values [ eye->now ];

	}

	if ( view.post.eye.shadows > 0.0f || view.post.eye.highlights > 0.0f ) {

		if ( !exposure_spread ( paint.post, list, light, target.lit_width, target.lit_height, target.around ) )
			return false;

		from.around = target.around.pictures [ 0 ];

	} else if ( target.around.width > 0 ) {

		exposure_around_drop ( paint.post, target.around );

	}

	if ( view.post.bloom > 0.0f ) {

		gpu::texture shape = meshes_picture_found ( paint.meshes, view.post.bloom_shape );

		from.shaped = shape.value != 0;

		if ( !from.shaped )
			glows_drop ( paint.post, target.glow );

		if ( from.shaped ? !glows_draw ( paint.post, list, from, shape, target.lit_width, target.lit_height, view.post, target.chain, target.glow ) : !post_bloom ( paint.post, list, light, from.eye, target.lit_width, target.lit_height, target.chain, view.post ) )
			return false;

		from.glow = target.chain.levels [ 0 ];
		from.dirt = meshes_picture_found ( paint.meshes, view.post.dirt );

	} else if ( target.chain.count > 0 ) {

		post_chain_drop ( paint.post, target.chain );
		glows_drop ( paint.post, target.glow );

	}

	if ( view.post.grading.on ) {

		const grading_table* table = canvas_table ( paint, list, view.post.grading.table );

		if ( !grading_rows_send ( paint.post, list, view.post.grading, table, target.grading ) )
			return false;

		from.grading = target.grading.rows;
		from.table = table ? table->strip : gpu::texture ( );

	}

	return post_finish ( paint.post, list, from, into, target.lit_width, target.lit_height, view.time, view.post );

}

graphics::exposure_eye* graphics::canvas_eye ( canvas& paint, uint64_t camera ) {

	for ( exposure_eye& one : paint.eyes ) {

		if ( one.camera == camera ) {

			one.used = paint.frame;

			return &one;

		}

	}

	exposure_eye made;

	if ( !exposure_eye_make ( paint.post, made ) )
		return nullptr;

	made.camera = camera;
	made.used = paint.frame;
	paint.eyes.push ( made );

	return &paint.eyes.back ( );

}

graphics::steady_eye* graphics::canvas_steady ( canvas& paint, uint64_t camera, int32_t width, int32_t height ) {

	int32_t at = 0;

	while ( at < paint.steadied.count ( ) && paint.steadied [ at ].camera != camera )
		at++;

	if ( at == paint.steadied.count ( ) ) {

		steady_eye made;

		made.camera = camera;
		paint.steadied.push ( made );

	}

	steady_eye& eye = paint.steadied [ at ];

	eye.used = paint.frame;

	return steadying_eye_ready ( paint.post, eye, width, height ) ? &eye : nullptr;

}

const graphics::grading_table* graphics::canvas_table ( canvas& paint, gpu::commands list, stock::name path ) {

	if ( path.empty ( ) )
		return nullptr;

	for ( const grading_table& one : paint.tables )
		if ( one.path == path )
			return &one;

	grading_table made;

	made.path = path;
	grading_table_load ( paint.post, list, meshes_path ( paint.meshes, stock::text ( path.get ( ) ) ), made );
	notes_say ( paint.meshes.said, made.problem );
	paint.tables.push ( stock::move ( made ) );

	return &paint.tables.back ( );

}

void graphics::canvas_casters ( canvas& paint, const flat_lighting& lighting, float x, float y ) {

	const float middle [ 2 ] = { 0.5f, 0.5f };
	const float solid [ 4 ] = { 0.0f, 0.0f, 1.0f, 0.0f };
	float scale = canvas_scale ( paint );
	const float* from = lighting.points;
	stock::list < stock::vector2 > outline;

	for ( int32_t i = 0; i < lighting.caster_count; i++ ) {

		int32_t count = lighting.casters [ i ];

		outline.clear ( );

		for ( int32_t p = 0; p < count; p++ )
			outline.push ( { ( from [ p * 2 ] - x ) * scale, ( from [ p * 2 + 1 ] - y ) * scale } );

		from += count * 2;
		beams_outline ( paint.beams, outline.data ( ), count );

		for ( int32_t p = 2; p < count; p++ )
			fans_triangle ( paint.solids, &outline [ 0 ].x, &outline [ p - 1 ].x, &outline [ p ].x, middle, middle, middle, solid );

	}

}

bool graphics::canvas_glows ( canvas& paint, const flat_lighting& lighting, float x, float y, light_layer& layer ) {

	if ( lighting.glow_count == 0 && lighting.flood.strength <= 0.0f )
		return true;

	if ( !paint.flood_tried ) {

		paint.flood_tried = true;
		paint.flood_ready = flooding_begin ( paint.flood, paint.on );

		if ( !paint.flood_ready )
			paint.problem = paint.flood.problem;

	}

	if ( !paint.flood_ready )
		return false;

	float scale = canvas_scale ( paint );
	int32_t white = pictures_made ( paint.pictures, paint.on, stock::text ( LIGHTING_WHITE_KEY ), 1, lighting_white );

	layer.flood = lighting.flood;
	layer.flood.depth *= scale;
	layer.glow_first = paint.flood.spans.count ( );

	for ( int32_t i = 0; i < lighting.glow_count; i++ ) {

		flat_glow one = lighting.glows [ i ];
		int32_t page = one.picture ? pictures_full ( paint.pictures, paint.on, stock::text ( one.picture ), paint.content_root ) : white;

		if ( page < 0 )
			continue;

		one.center [ 0 ] = ( one.center [ 0 ] - x ) * scale;
		one.center [ 1 ] = ( one.center [ 1 ] - y ) * scale;
		one.size [ 0 ] *= scale;
		one.size [ 1 ] *= scale;
		flooding_add ( paint.flood, one, paint.pictures.slots [ page ].texture, layer.glow_first );

	}

	layer.glow_count = paint.flood.spans.count ( ) - layer.glow_first;

	return true;

}

bool graphics::canvas_lights ( canvas& paint, const flat_lighting& lighting, float x, float y, float width, float height ) {

	float scale = canvas_scale ( paint );
	int32_t wide = static_cast < int32_t > ( stock::round ( width * scale ) );
	int32_t high = static_cast < int32_t > ( stock::round ( height * scale ) );

	if ( wide <= 0 || high <= 0 || !canvas_lights_start ( paint ) )
		return false;

	int32_t flat = pictures_made ( paint.pictures, paint.on, stock::text ( LIGHTING_FLAT_KEY ), 1, lighting_flat );
	int32_t white = pictures_made ( paint.pictures, paint.on, stock::text ( LIGHTING_WHITE_KEY ), 1, lighting_white );
	const scene_size size = { wide, high, wide, high };
	int32_t target = flat >= 0 && white >= 0 ? canvas_target ( paint, size ) : -1;

	if ( target < 0 ) {

		paint.normal_pending.clear ( );
		paint.normal_pending_cuts.clear ( );
		paint.normal_any = false;

		return false;

	}

	light_layer layer;
	float left = 0.0f;
	float top = 0.0f;

	canvas_place ( paint, x, y, left, top );

	for ( int32_t c = 0; c < 3; c++ )
		layer.ambient [ c ] = lighting.ambient [ c ] * LIGHTING_HELD;

	layer.target = target;
	layer.surface = paint.normal_any || lighting.caster_count > 0 ? canvas_target ( paint, size ) : -1;
	layer.solid_first = paint.solids.vertices.count ( );
	paint.beams.points.clear ( );
	paint.beams.outlines.clear ( );
	canvas_casters ( paint, lighting, x, y );
	layer.solid_count = paint.solids.vertices.count ( ) - layer.solid_first;

	if ( paint.normal_any ) {

		layer.normal_first = paint.normal_sprites.requests.count ( );

		for ( const sprite& one : paint.normal_pending ) {

			sprite moved = one;

			moved.position [ 0 ] -= left;
			moved.position [ 1 ] -= top;
			sprites_add ( paint.normal_sprites, moved );

		}

		layer.normal_count = paint.normal_sprites.requests.count ( ) - layer.normal_first;
		layer.corner [ 0 ] = left;
		layer.corner [ 1 ] = top;
		paint.normal_cuts.add ( paint.normal_pending_cuts.data ( ), paint.normal_pending_cuts.count ( ) );

	}

	paint.normal_pending.clear ( );
	paint.normal_pending_cuts.clear ( );
	paint.normal_any = false;

	gpu::texture surface = layer.surface >= 0 ? paint.targets [ layer.surface ].color : paint.pictures.slots [ flat ].texture;
	gpu::texture plain = paint.pictures.slots [ white ].texture;
	const stock::polygon_box shown = { 0.0f, 0.0f, static_cast < float > ( wide ), static_cast < float > ( high ) };

	layer.span_first = paint.beams.spans.count ( );
	paint.beams.codes.root = paint.content_root;

	for ( int32_t i = 0; i < lighting.light_count; i++ ) {

		flat_light one = lighting.lights [ i ];
		int32_t shape = one.picture && one.picture [ 0 ] ? pictures_full ( paint.pictures, paint.on, stock::text ( one.picture ), paint.content_root ) : -1;
		float* lengths [ 5 ] = { &one.half [ 0 ], &one.half [ 1 ], &one.radius, &one.height, &one.soft };

		one.center [ 0 ] = ( one.center [ 0 ] - x ) * scale;
		one.center [ 1 ] = ( one.center [ 1 ] - y ) * scale;

		for ( float* each : lengths )
			*each *= scale;

		one.across [ 0 ] += x * one.unit;
		one.across [ 1 ] -= y * one.unit;
		one.unit /= scale;

		if ( shape < 0 )
			one.picture = nullptr;

		beams_add ( paint.beams, one, surface, shape >= 0 ? paint.pictures.slots [ shape ].texture : plain, shown );

	}

	layer.span_count = paint.beams.spans.count ( ) - layer.span_first;

	if ( !canvas_glows ( paint, lighting, x, y, layer ) )
		return false;

	paint.layers.push ( layer );

	sprite over;

	over.page = paint.targets [ target ].light;
	over.source [ 2 ] = static_cast < float > ( wide );
	over.source [ 3 ] = static_cast < float > ( high );
	over.position [ 0 ] = left;
	over.position [ 1 ] = top;
	over.size [ 0 ] = width * scale;
	over.size [ 1 ] = height * scale;
	over.pivot [ 0 ] = 0.0f;
	over.pivot [ 1 ] = 0.0f;
	over.angle = canvas_turn ( paint );

	int32_t first = paint.multiply.requests.count ( );

	sprites_add ( paint.multiply, over );
	canvas_note ( paint, canvas_kind::MULTIPLY, first, 1 );

	return true;

}

bool graphics::canvas_surface ( canvas& paint, gpu::commands list, const light_layer& layer ) {

	const scene_target& target = paint.targets [ layer.surface ];
	int32_t white = pictures_made ( paint.pictures, paint.on, stock::text ( LIGHTING_WHITE_KEY ), 1, lighting_white );
	gpu::pass_desc pass;
	float camera [ 16 ] = { };

	pass.colors [ 0 ].target = gpu::texture_view ( paint.on, target.color );
	pass.colors [ 0 ].clear.real [ 0 ] = 0.5f;
	pass.colors [ 0 ].clear.real [ 1 ] = 0.5f;
	pass.color_count = 1;
	pass.width = target.width;
	pass.height = target.height;
	pass.name = "light surface";

	if ( white < 0 || !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( target.width ), static_cast < float > ( target.height ) );
	gpu::scissor_set ( list, 0, 0, target.width, target.height );
	sprites_camera_pixels ( target.width, target.height, true, camera );

	bool fine = true;
	int32_t end = layer.normal_first + layer.normal_count;

	for ( int32_t first = layer.normal_first; fine && first < end; ) {

		int32_t next = first + 1;
		stencil_cut cut;

		while ( next < end && paint.normal_cuts [ next ] == paint.normal_cuts [ first ] )
			next++;

		fine = sprites_draw_span ( paint.normal_sprites, list, camera, first, next - first, canvas_cut_read ( paint, paint.normal_cuts [ first ], layer.corner, 1.0f, cut ) );
		first = next;

	}

	fine = fine && fans_draw_span ( paint.solids, list, camera, paint.pictures.slots [ white ].texture, layer.solid_first, layer.solid_count );

	gpu::pass_end ( list );

	return fine;

}

bool graphics::canvas_lights_render ( canvas& paint, gpu::commands list ) {

	if ( paint.layers.empty ( ) )
		return true;

	tools::mark_scope marked ( "2d lights", tools::mark_group::PASS );
	bool fine = beams_prepare ( paint.beams ) && sprites_prepare ( paint.normal_sprites ) && fans_prepare ( paint.solids ) && flooding_prepare ( paint.flood );
	int32_t flat = pictures_made ( paint.pictures, paint.on, stock::text ( LIGHTING_FLAT_KEY ), 1, lighting_flat );

	for ( const light_layer& layer : paint.layers ) {

		fine = fine && ( layer.surface < 0 || canvas_surface ( paint, list, layer ) );

		if ( !fine )
			break;

		const scene_target& target = paint.targets [ layer.target ];
		gpu::pass_desc pass;
		float camera [ 16 ] = { };

		pass.colors [ 0 ].target = gpu::texture_view ( paint.on, target.light );

		for ( int32_t c = 0; c < 3; c++ )
			pass.colors [ 0 ].clear.real [ c ] = layer.ambient [ c ];

		pass.color_count = 1;
		pass.width = target.width;
		pass.height = target.height;
		pass.name = "light layer";
		fine = gpu::pass_begin ( list, pass );

		if ( !fine )
			break;

		gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( target.width ), static_cast < float > ( target.height ) );
		gpu::scissor_set ( list, 0, 0, target.width, target.height );
		sprites_camera_pixels ( target.width, target.height, true, camera );
		fine = beams_draw ( paint.beams, list, camera, layer.span_first, layer.span_count );
		gpu::pass_end ( list );

		if ( layer.glow_count > 0 || layer.flood.strength > 0.0f ) {

			gpu::texture surface = layer.surface >= 0 ? paint.targets [ layer.surface ].color : paint.pictures.slots [ flat ].texture;

			fine = fine && flooding_render ( paint.flood, list, layer.flood, target.light, surface, target.width, target.height, layer.glow_first, layer.glow_count, paint.frame );

		}

	}

	return fine;

}

void graphics::canvas_target_end ( canvas& paint, scene_target& target ) {

	sprites_forget ( paint.sprites, target.color );
	sprites_forget ( paint.sprites, target.shown );

	if ( paint.lights_ready ) {

		sprites_forget ( paint.multiply, target.light );
		beams_forget ( paint.beams, target.color );
		beams_forget ( paint.beams, target.shown );
		flooding_forget ( paint.flood );

	}

	canvas_target_drop ( paint, target );
	post_chain_drop ( paint.post, target.chain );
	behind_drop ( paint.behind, target.behind );
	mixing_drop ( paint.mixing, target.mixing );
	veils_drop ( paint.on, target.veil );
	creases_drop ( paint.creases, target.creases );
	meeting_drop ( paint.meeting, target.met );
	settling_drop ( paint.settling, target.settled );
	relighting_drop ( paint.relighting, target.relit );
	meeting_drop ( paint.meeting, target.spilling );
	settling_drop ( paint.settling, target.spilled );
	meeting_drop ( paint.meeting, target.sunning );
	settling_drop ( paint.settling, target.sunned );
	meeting_drop ( paint.meeting, target.lamping );
	settling_drop ( paint.settling, target.lamped );
	meeting_drop ( paint.meeting, target.creasing );
	target.lamps = lamping_choice ( );
	meeting_drop ( paint.meeting, target.crowding );
	settling_drop ( paint.settling, target.crowded );
	target.crowd = crowding_choice ( );
	gpu::texture_destroy ( paint.on, target.gloss );
	spreading_drop ( paint.on, target.spread );
	marking_drop ( paint.on, target.marks );
	focusing_drop ( paint.post, target.focus );
	glows_drop ( paint.post, target.glow );
	post_chain_drop ( paint.post, target.softer );
	flares_drop ( paint.post, target.flared );
	hazes_drop ( paint.on, target.hazed );
	clouds_drop ( paint.on, target.clouded );
	filters_drop ( paint.on, target.filtered.light );
	filters_drop ( paint.on, target.filtered.shown );
	streaks_drop ( paint.on, target.motion );
	mirrors_drop ( paint.behind, target.mirror );
	silvers_drop ( paint.on, target.silvers );
	eclipses_drop ( paint.on, target.sifted );
	exposure_around_drop ( paint.post, target.around );
	grading_rows_drop ( paint.post, target.grading );

}

void graphics::canvas_targets_settle ( canvas& paint, bool everything ) {

	for ( int32_t i = paint.targets.count ( ) - 1; i >= 0; i-- ) {

		scene_target& one = paint.targets [ i ];

		one.taken = false;

		if ( !everything && paint.frame - one.used < CANVAS_TARGET_IDLE )
			continue;

		canvas_target_end ( paint, one );
		paint.targets.remove ( i );

	}

	for ( int32_t i = paint.stencil_pages.count ( ) - 1; i >= 0; i-- ) {

		stencil_page& one = paint.stencil_pages [ i ];
		stencil_gate* gates [ 7 ] = { &paint.shapes.gate, &paint.sprites.gate, &paint.crisp.gate, &paint.text.sprites.gate, &paint.skins.gate, &paint.skins_crisp.gate, &paint.normal_sprites.gate };

		one.taken = false;

		if ( !everything && paint.frame - one.used < STENCIL_IDLE )
			continue;

		coats_forget ( paint.coats, one.picture );

		for ( stencil_gate* gate : gates )
			stencils_forget ( *gate, paint.on, one.picture );

		gpu::texture_destroy ( paint.on, one.picture );
		paint.stencil_pages.remove ( i );

	}

	for ( int32_t i = paint.coarse_pages.count ( ) - 1; i >= 0; i-- ) {

		stencil_page& one = paint.coarse_pages [ i ];

		one.taken = false;

		if ( !everything && paint.frame - one.used < STENCIL_IDLE )
			continue;

		if ( paint.laid_ready )
			sprites_forget ( paint.laid, one.picture );

		gpu::texture_destroy ( paint.on, one.picture );
		paint.coarse_pages.remove ( i );

	}

	for ( int32_t i = paint.steadied.count ( ) - 1; i >= 0; i-- ) {

		if ( !everything && paint.frame - paint.steadied [ i ].used < CANVAS_TARGET_IDLE )
			continue;

		steadying_eye_drop ( paint.post, paint.steadied [ i ] );
		paint.steadied.remove ( i );

	}

	for ( int32_t i = paint.eyes.count ( ) - 1; i >= 0; i-- ) {

		if ( !everything && paint.frame - paint.eyes [ i ].used < CANVAS_TARGET_IDLE )
			continue;

		exposure_eye_drop ( paint.post, paint.eyes [ i ] );
		paint.eyes.remove ( i );

	}

	for ( int32_t i = paint.scalings.count ( ) - 1; i >= 0; i-- )
		if ( everything || paint.frame - paint.scalings [ i ].used >= CANVAS_TARGET_IDLE )
			paint.scalings.remove ( i );

	if ( paint.timed && paint.scalings.empty ( ) ) {

		stock::text why;

		paint.timed = false;
		gpu::timing_want ( paint.on, false, why, gpu::timing_asker::SCALING );

	}

}

bool graphics::canvas_coats_start ( canvas& paint ) {

	if ( !paint.coats_tried ) {

		paint.coats_tried = true;

		if ( !coats_begin ( paint.coats, paint.on ) )
			paint.problem = paint.coats.problem;

	}

	paint.coats.root = paint.content_root;

	return paint.coats.repeat.value != 0;

}

void graphics::canvas_coat ( canvas& paint, const coat_wish* wish ) {

	paint.coat = COATS_NONE;

	if ( !wish || !canvas_coats_start ( paint ) )
		return;

	paint.coat = coats_use ( paint.coats, *wish, paint.transforms [ paint.transform_depth - 1 ] );

	if ( paint.coat < 0 && !paint.coats.problem.empty ( ) )
		paint.problem = paint.coats.problem;

}

const stock::text* graphics::canvas_coat_picture ( const canvas& paint ) {

	if ( paint.coat < 0 || paint.coats.uses [ paint.coat ].form == coat_form::PICTURE )
		return nullptr;

	return &paint.coats.looks [ paint.coats.uses [ paint.coat ].look ].look.pictures [ 0 ];

}

bool graphics::canvas_coat_shape ( canvas& paint, const shape& placed ) {

	if ( ( placed.kind != shape_kind::BOX && placed.kind != shape_kind::ELLIPSE ) || placed.outline > 0.0f || placed.radius > 0.0f )
		return false;

	coat_use use = paint.coats.uses [ paint.coat ];
	const stock::text& own = paint.coats.looks [ use.look ].look.pictures [ 0 ];
	int32_t at = own.empty ( ) ? -1 : pictures_full ( paint.pictures, paint.on, own, paint.content_root );
	int32_t before = paint.coat;
	sprite one;

	if ( at < 0 )
		at = pictures_made ( paint.pictures, paint.on, stock::text ( LIGHTING_WHITE_KEY ), 1, lighting_white );

	if ( at < 0 )
		return false;

	const picture_slot& slot = paint.pictures.slots [ at ];

	use.form = placed.kind == shape_kind::ELLIPSE ? coat_form::ROUND : coat_form::BOX;
	one.page = slot.texture;
	one.angle = placed.angle;

	for ( int32_t i = 0; i < 2; i++ ) {

		one.position [ i ] = placed.center [ i ];
		one.size [ i ] = placed.size [ i ] + COATS_GROWN;

	}

	for ( int32_t c = 0; c < 4; c++ )
		one.tint [ c ] = placed.color [ c ];

	if ( !stock::bytes_equal ( &paint.coats.uses.back ( ), &use, sizeof ( use ) ) )
		paint.coats.uses.push ( use );

	paint.coat = paint.coats.uses.count ( ) - 1;

	int32_t first = paint.sprites.requests.count ( );

	sprites_add ( paint.sprites, one );
	canvas_note ( paint, canvas_kind::SPRITE, first, 1 );
	paint.coat = before;

	return true;

}

bool graphics::canvas_stencil_open ( canvas& paint ) {

	if ( paint.stenciling || paint.width <= 0 || paint.height <= 0 )
		return false;

	canvas_stencil made;

	made.first = paint.stencil_items.count ( );
	made.page = stencils_page ( paint.stencil_pages, paint.on, paint.format, paint.width, paint.height, paint.frame );

	if ( made.page == STENCIL_NONE ) {

		paint.problem = stock::text ( stock::writer ( ).add ( "a view draws through at most " ).number ( STENCILS_MOST ).add ( " stencils; the rest are drawn whole" ).get ( ) );

		return false;

	}

	paint.stencils.push ( made );
	paint.stenciling = true;

	return true;

}

int32_t graphics::canvas_stencil_close ( canvas& paint ) {

	if ( !paint.stenciling )
		return STENCIL_NONE;

	canvas_stencil& last = paint.stencils.back ( );

	last.count = paint.stencil_items.count ( ) - last.first;
	paint.stenciling = false;

	return paint.stencils.count ( ) - 1;

}

void graphics::canvas_cut_by ( canvas& paint, int32_t stencil, bool outside, float edge ) {

	paint.cut = STENCIL_NONE;

	if ( stencil < 0 || stencil >= paint.stencils.count ( ) )
		return;

	canvas_cut made;

	made.stencil = stencil;
	made.outside = outside;
	made.edge = edge;
	paint.cut = paint.cuts.count ( );
	paint.cuts.push ( made );

}

const graphics::stencil_cut* graphics::canvas_cut_read ( const canvas& paint, int32_t cut, const float* shift, float step, stencil_cut& out ) {

	if ( cut < 0 || cut >= paint.cuts.count ( ) )
		return nullptr;

	const canvas_cut& from = paint.cuts [ cut ];

	out.picture = paint.stencil_pages [ paint.stencils [ from.stencil ].page ].picture;
	out.knobs [ 0 ] = from.outside ? -step : step;
	out.knobs [ 1 ] = from.edge;
	out.knobs [ 2 ] = shift ? stock::round ( shift [ 0 ] ) : 0.0f;
	out.knobs [ 3 ] = shift ? stock::round ( shift [ 1 ] ) : 0.0f;

	return &out;

}

bool graphics::canvas_stencils_render ( canvas& paint, gpu::commands list ) {

	if ( paint.stencils.empty ( ) )
		return true;

	tools::mark_scope marked ( "stencils", tools::mark_group::PASS );
	bool fine = canvas_prepare ( paint );

	for ( const canvas_stencil& one : paint.stencils ) {

		gpu::pass_desc pass;

		pass.colors [ 0 ].target = gpu::texture_view ( paint.on, paint.stencil_pages [ one.page ].picture );
		pass.color_count = 1;
		pass.width = paint.width;
		pass.height = paint.height;
		pass.name = "stencil";

		if ( !fine || !gpu::pass_begin ( list, pass ) )
			return false;

		gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( paint.width ), static_cast < float > ( paint.height ) );
		fine = canvas_items_draw ( paint, list, paint.stencil_items, one.first, one.count );
		gpu::pass_end ( list );

	}

	return fine;

}

bool graphics::canvas_prepare ( canvas& paint ) {

	if ( !paint.prepared )
		paint.prepared = shapes_prepare ( paint.shapes ) && sprites_prepare ( paint.sprites ) && sprites_prepare ( paint.crisp ) && glyphs_prepare ( paint.text ) && ( !paint.lights_ready || sprites_prepare ( paint.multiply ) ) && ( !paint.laid_ready || sprites_prepare ( paint.laid ) ) && ( !paint.skins_ready || ( fans_prepare ( paint.skins ) && fans_prepare ( paint.skins_crisp ) ) );

	return paint.prepared;

}

bool graphics::canvas_draw ( canvas& paint, gpu::commands list ) {

	tools::mark_scope marked ( "canvas draw", tools::mark_group::PASS );
	bool fine = canvas_prepare ( paint ) && canvas_items_draw ( paint, list, paint.items, 0, paint.items.count ( ) );

	paint.prepared = false;

	return fine;

}

bool graphics::canvas_items_draw ( canvas& paint, gpu::commands list, const stock::list < canvas_item >& items, int32_t first, int32_t count, const coarse_layer* layer ) {

	float camera [ 16 ] = { };
	float step = layer ? layer->step : 1.0f;
	int32_t across = layer ? layer->across : paint.width;
	int32_t down = layer ? layer->down : paint.height;
	bool fine = true;

	if ( layer )
		coarse_camera ( *layer, paint.width, paint.height, paint.camera, camera );
	else
		stock::bytes_copy ( camera, paint.camera, sizeof ( camera ) );

	for ( int32_t i = first; i < first + count && fine; i++ ) {

		const canvas_item& item = items [ i ];
		stencil_cut held;
		const stencil_cut* cut = canvas_cut_read ( paint, item.cut, layer ? layer->corner : nullptr, step, held );
		int32_t clip [ 4 ] = { item.clip [ 0 ], item.clip [ 1 ], item.clip [ 2 ], item.clip [ 3 ] };

		if ( layer )
			coarse_clip ( *layer, item.clip, clip );

		if ( clip [ 2 ] <= 0 || clip [ 3 ] <= 0 )
			continue;

		gpu::scissor_set ( list, clip [ 0 ], clip [ 1 ], clip [ 2 ], clip [ 3 ] );

		if ( item.coat >= 0 && ( item.kind == canvas_kind::SPRITE || item.kind == canvas_kind::CRISP ) ) {

			bool crisp = item.kind == canvas_kind::CRISP;

			fine = coats_sprites ( paint.coats, crisp ? paint.crisp : paint.sprites, list, camera, item.first, item.count, crisp, paint.coats.uses [ item.coat ], cut, layer );

			continue;

		}

		switch ( item.kind ) {

			case canvas_kind::SHAPE: fine = shapes_draw_span ( paint.shapes, list, camera, step, step, item.first, item.count, cut ); break;
			case canvas_kind::SPRITE: fine = sprites_draw_span ( paint.sprites, list, camera, item.first, item.count, cut ); break;
			case canvas_kind::TEXT: fine = glyphs_draw_span ( paint.text, list, camera, item.first, item.count, cut ); break;
			case canvas_kind::CRISP: fine = sprites_draw_span ( paint.crisp, list, camera, item.first, item.count, cut ); break;
			case canvas_kind::MULTIPLY: fine = sprites_draw_span ( paint.multiply, list, camera, item.first, item.count ); break;
			case canvas_kind::LAID: fine = sprites_draw_span ( paint.laid, list, camera, item.first, item.count ); break;

			case canvas_kind::MESH:

				for ( int32_t r = item.first; fine && r < item.first + item.count; r++ ) {

					const canvas_run& run = paint.runs [ r ];

					fan_drawer& skin = run.crisp ? paint.skins_crisp : paint.skins;

					fine = item.coat >= 0 ? coats_fan ( paint.coats, skin, list, camera, run.page, run.first, run.count, run.crisp, paint.coats.uses [ item.coat ], cut, layer ) : fans_draw_span ( skin, list, camera, run.page, run.first, run.count, cut );

				}

				break;

			case canvas_kind::SHEAF:

				for ( int32_t d = item.first; fine && d < item.first + item.count; d++ ) {

					const canvas_sheaf_draw& one = paint.sheaf_draws [ d ];
					float moved [ 16 ] = { };

					if ( layer )
						coarse_camera ( *layer, paint.width, paint.height, one.camera, moved );

					fine = sprites_draw_kept ( one.crisp ? paint.crisp : paint.sprites, list, layer ? moved : one.camera, one.instances, one.page, one.first, one.count, one.cut, cut );

				}

				break;

		}

	}

	gpu::scissor_set ( list, 0, 0, across, down );

	return fine;

}