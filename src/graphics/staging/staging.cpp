#include "graphics/staging/staging.h"
#include "graphics/canvas/canvas.h"
#include "graphics/lensing/lensing.h"
#include "graphics/modeling/modeling.h"
#include "graphics/picturing/picturing.h"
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

int32_t graphics::staging_probed ( canvas& paint ) {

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

bool graphics::staging_light ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* seen ) {

	bool fine = silvers_draw ( paint, list, view, seen, target ) && staging_sift ( paint, list, view, target, seen );

	if ( staging_nearby ( view ) )
		fine = fine && staging_surfaces ( paint, list, view, target, seen, staging_glossy ( paint, view ) );
	else if ( target.creases.width > 0 )
		creases_drop ( paint.creases, target.creases );

	const crease_settings& crease = view.post.crease;
	bool mirrored = view.post.mirror.strength > 0.0f || crease.bounce > 0.0f || view.post.spill.strength * view.post.spill.rays > 0.0f;

	if ( !mirrored && target.mirror.light.mips > 0 )
		mirrors_drop ( paint.behind, target.mirror );

	fine = fine && staging_marks ( paint, list, view, target, seen ) && staging_movers ( paint, list, view, seen, target ) && staging_clouds ( paint, list, view, seen, target ) && staging_rays ( paint, list, view, target, seen );

	for ( int32_t turn = mirrored && ( !target.mirror.known || target.mirror.camera != view.camera ) ? 0 : 1; fine && turn < 2; turn++ ) {

		const mirror_picture* before = target.mirror.known && target.mirror.camera == view.camera ? &target.mirror : nullptr;

		if ( staging_creases ( view ) )
			fine = creases_draw ( list, paint.creases, target.creases, seen, view.eye, crease, before, view.light.origin );

		fine = fine && staging_spread ( paint, list, view, target, seen ) && meshes_samples ( paint.meshes, target.samples ) && staging_draw ( paint, list, view, target, seen, view.light, false ) && ( !mirrored || mirrors_keep ( paint.behind, list, target.light, target.width, target.height, view.view_projection, view.light.origin, view.camera, target.mirror ) );

	}

	fine = fine && staging_held ( paint, list, view, target ) && staging_veil ( paint, list, view, seen, target ) && staging_haze ( paint, list, view, seen, target ) && staging_soften ( paint, list, view, seen, target );
	paint.meshes.eclipsed = nullptr;

	return fine;

}

bool graphics::staging_lensed ( canvas& paint, gpu::commands list, scene_view& view, scene_target& target ) {

	const focus_settings& focus = view.post.focus;
	float whole [ 16 ];
	float eye [ 3 ];
	bool fine = true;

	stock::bytes_copy ( whole, view.view_projection, sizeof ( whole ) );
	stock::bytes_copy ( eye, view.eye, sizeof ( eye ) );

	for ( int32_t i = focus.samples - 1; fine && i >= 0; i-- ) {

		lensing_shift ( focus, lensing_place ( i, focus.samples, focus.blades ), whole, eye, view.view_projection, view.eye );
		fine = staging_light ( paint, list, view, target, view.view_projection ) && lensing_add ( paint.post, list, target.light, target.width, target.height, i == focus.samples - 1, focus.samples, target.lensed );

	}

	stock::bytes_copy ( view.view_projection, whole, sizeof ( whole ) );
	stock::bytes_copy ( view.eye, eye, sizeof ( eye ) );

	return fine;

}

bool graphics::staging_render ( canvas& paint, gpu::commands list ) {

	int32_t probed = staging_probed ( paint );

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
	modeling_follow ( paint.meshes );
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
				modeling_file ( paint.meshes, item.file, item.passing );

			paint.meshes.pours = paint.meshes.pours || item.liquid;
			materials_file ( paint.meshes, item.material );
			givens_take ( paint.meshes, item );
			canvas_sight_item ( paint, item, paint.scenes [ s ].view, paint.targets [ paint.scenes [ s ].target ].width, paint.targets [ paint.scenes [ s ].target ].height );
			picturing_file ( paint.meshes, item.bumps, false );
			picturing_file ( paint.meshes, item.depths, false );

		}

		for ( const decal_item& one : paint.scenes [ s ].view.decals ) {

			materials_file ( paint.meshes, one.material );
			picturing_file ( paint.meshes, one.picture );

		}

		for ( const splat_item& one : paint.scenes [ s ].view.splats )
			stowing_ask ( paint.meshes, one.file );

		paint.scenes [ s ].view.deep_filters = filters_ready ( paint.meshes, paint.post, paint.filters, paint.scenes [ s ].view.filters, paint.scenes [ s ].view.mark_filters );
		passes_ready ( paint.meshes, paint.post, paint.passes, paint.scenes [ s ].view.passes, paint.scenes [ s ].view.deep_filters, paint.scenes [ s ].view.mark_filters );
		picturing_file ( paint.meshes, paint.scenes [ s ].view.post.dirt );
		picturing_file ( paint.meshes, paint.scenes [ s ].view.post.bloom_shape );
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

		picturing_fewer ( paint.meshes, fewer );

	}

	rations_end ( paint.meshes );

	fine = fine && lampshades_load ( paint.meshes, list ) && stowing_upload ( paint.meshes, list ) && modeling_upload ( paint.meshes, list ) && trims_run ( paint.meshes, list ) && showing_upload ( paint.meshes, list ) && picturing_upload ( paint.meshes, list ) && living_run ( paint.meshes, list ) && herding_run ( paint.meshes, list ) && slides_run ( paint.meshes, list ) && finishes_bake ( paint.meshes, list ) && impostors_bake ( paint.meshes, list );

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
		picturing_slant ( paint.meshes, light.slanted );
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

		fine = materials_upload ( paint.meshes, list ) && shifting_run ( paint.meshes, list, request.view.items.data ( ), request.view.items.count ( ), light.time ) && skies_air ( paint.meshes, list, light ) && staging_overcast ( paint, list, request.view ) && ( !request.view.standing || ( standing_send ( paint.meshes.standing, list, *request.view.standing ) && palettes_send ( paint.meshes, list, *request.view.standing ) ) ) && ( paint.still || staging_shadows ( paint, list, request.view, target ) );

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
			fine = staging_traced ( paint, list, request.view, target, traced );
		else if ( lensed )
			fine = staging_lensed ( paint, list, request.view, target );
		else
			fine = staging_light ( paint, list, request.view, target, seen );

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

		fine = fine && staging_moved ( paint, list, request.view, lit, target ) && staging_flares ( paint, list, request.view, seen, lit, target ) && staging_passes ( paint, list, request.view, seen, pass_stage::LIGHT, lit, target, gpu::texture ( ), lit ) && staging_filter ( paint, list, request.view, seen, true, lit, target, lit );

		gpu::texture picture = target.color;

		if ( fine && filters_count ( request.view.filters, false ) > 0 )
			picture = filters_between ( paint.on, target.lit_width, target.lit_height, false, target.filtered.shown [ 0 ] );

		gpu::texture finished = picture;

		if ( passes_last ( request.view.passes, pass_stage::PICTURE, stock::name ( PASSES_PICTURE ) ) >= 0 ) {

			finished = filters_between ( paint.on, target.lit_width, target.lit_height, false, target.before_passes );

		} else {

			gpu::texture_destroy ( paint.on, target.before_passes );
			target.before_passes = gpu::texture ( );

		}

		target.flat = lit;
		fine = fine && ( passes_replace ( request.view.passes, pass_stage::PICTURE ) || staging_finish ( paint, list, request.view, lit, target, finished ) ) && staging_passes ( paint, list, request.view, seen, pass_stage::PICTURE, finished, target, picture, finished );
		fine = fine && staging_filter ( paint, list, request.view, seen, false, picture, target, picture );

		if ( fine && ( !request.view.over_items.empty ( ) || !request.view.over_lines.empty ( ) ) )
			fine = staging_draw ( paint, list, request.view, target, request.view.view_projection, request.view.over_light, true ) && post_over ( paint.post, list, target.light, target.color, target.lit_width, target.lit_height );

		fine = fine && staging_shown ( paint, list, request.view, seen, target );
		passes_turn ( paint.on, target.passed );

		if ( fine && !request.view.into.empty ( ) )
			fine = living_show ( paint.meshes, list, request.view.into, target.shown.value ? target.shown : target.color, request.view.into_size [ 0 ], request.view.into_size [ 1 ] );

	}

	paint.still = still;

	return fine;

}

bool graphics::staging_alone ( const scene_view& view ) {

	bool traced = view.post.mirror.rays > 0.0f || view.post.spill.strength * view.post.spill.rays > 0.0f || view.light.sun_traced;

	for ( int32_t i = 0; !traced && i < view.light.lamps.count ( ); i++ )
		traced = view.light.lamps [ i ].traced;

	return !traced && view.surrounds.empty ( ) && view.silvers.empty ( ) && view.looks.empty ( );

}

bool graphics::staging_shadows ( canvas& paint, gpu::commands list, scene_view& view, const scene_target& target ) {

	const mesh_item* items = view.items.data ( );
	int32_t count = view.items.count ( );

	float high = static_cast < float > ( target.lit_height );
	mesh_drawer& meshes = paint.meshes;

	stays_casters ( meshes, view.light, view.items.data ( ), count, view.standing );
	reaching_view ( meshes, view.view_projection, view.light.origin, staging_alone ( view ) );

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

bool graphics::staging_traced ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, gpu::texture& light ) {

	return ( !staging_nearby ( view ) || staging_surfaces ( paint, list, view, target, view.view_projection, false ) ) && staging_movers ( paint, list, view, view.view_projection, target ) && developing_take ( *paint.still, paint.on, list, view, paint.content_root, target.width, target.height, light );

}

bool graphics::staging_movers ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target ) {

	bool wanted = target.creases.width > 0 && ( view.post.motion.shutter > 0.0f || ( view.post.anti_aliasing == POST_TEMPORAL && view.moved_over > 0.0 ) );

	if ( target.motion.width > 0 && !wanted )
		streaks_drop ( paint.on, target.motion );

	if ( target.motion.whole.value && view.post.motion.shutter <= 0.0f )
		streaks_blur_drop ( paint.on, target.motion );

	return !wanted || ( ( target.motion.width > 0 || streaks_make ( paint.streaks, target.width, target.height, target.creases, target.motion ) ) && streaks_boxes ( paint.streaks, paint.meshes, list, view.movers, view_projection, view.eye, target.motion ) );

}

bool graphics::staging_moved ( canvas& paint, gpu::commands list, const scene_view& view, gpu::texture& light, scene_target& target ) {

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

bool graphics::staging_rays_given ( const canvas& paint ) {

	return gpu::device_features ( paint.on ).ray_tracing && paint.meshes.rules.wants ( cull_rule::CARD_RAYS );

}

void graphics::staging_traced_end ( canvas& paint ) {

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

bool graphics::staging_traced_start ( canvas& paint ) {

	bool own = !staging_rays_given ( paint );

	if ( gpu::device_valid ( paint.meeting.on ) && paint.meshes.walks == own )
		return paint.meshes.met != nullptr;

	if ( gpu::device_valid ( paint.meeting.on ) ) {

		paints_unmet ( paint.meshes );
		staging_traced_end ( paint );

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

bool graphics::staging_rays_fit ( canvas& paint, const scene_target& target, float rays, meeting_picture& met, settling_picture& settled ) {

	int32_t step = rays < 0.75f ? 2 : 1;

	if ( met.width > 0 && ( rays <= 0.0f || met.step != step ) ) {

		meeting_drop ( paint.meeting, met );
		settling_drop ( paint.settling, settled );

	}

	return rays <= 0.0f || met.width > 0 || ( meeting_make ( paint.meeting, target.width, target.height, step, met ) && settling_make ( paint.settling, met.width, met.height, settled ) );

}

bool graphics::staging_lamps_fit ( canvas& paint, bool wanted, scene_target& target ) {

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

bool graphics::staging_relit_fit ( canvas& paint, bool wanted, const meeting_picture& met, relighting_picture& relit ) {

	if ( relit.width > 0 && ( !wanted || relit.width != relighting_size ( met.width ) || relit.height != relighting_size ( met.height ) ) )
		relighting_drop ( paint.relighting, relit );

	return !wanted || relit.width > 0 || relighting_make ( paint.relighting, met.width, met.height, relit );

}

bool graphics::staging_creased_fit ( canvas& paint, bool wanted, scene_target& target ) {

	if ( !wanted && target.creasing.width > 0 )
		meeting_drop ( paint.meeting, target.creasing );

	bool fine = !wanted || target.creasing.width > 0 || creasing_make ( paint.creasing, target.width, target.height, target.creasing );

	target.creases.rayed = target.creasing.light;

	return fine;

}

bool graphics::staging_gloss ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection ) {

	meshes_blended_order ( paint.meshes, view.eye, view.light.origin, view.standing, view.items.data ( ), view.items.count ( ) );

	if ( paint.meshes.blended.empty ( ) )
		return true;

	if ( !meshes_samples ( paint.meshes, 1 ) || !meeting_gloss_begin ( list, paint.meeting, target.creases, target.gloss ) )
		return false;

	paint.meshes.glossing = true;

	bool fine = meshes_clear_draw ( paint.meshes, list, view_projection, view.eye, view.light, view.standing, view.items.data ( ), view.items.count ( ) );

	paint.meshes.glossing = false;
	gpu::pass_end ( list );

	return fine;

}

bool graphics::staging_glossy ( const canvas& paint, const scene_view& view ) {

	bool given = staging_rays_given ( paint );
	bool own = !given && paint.meshes.rules.wants ( cull_rule::OWN_RAYS );
	bool able = given || ( own && paint.meshes.rules.wants ( cull_rule::OWN_RAYS_ALL ) );

	if ( view.light.output != MESH_OUTPUT_LIT || !( given || own ) )
		return false;

	bool glossy = ( able && view.post.mirror.strength > 0.0f && view.post.mirror.rays > 0.0f ) || ( view.post.spill.strength > 0.0f && view.post.spill.rays > 0.0f ) || ( able && view.light.sun_traced && view.light.sun_shadows );

	for ( int32_t i = 0; able && !glossy && i < view.light.lamps.count ( ); i++ )
		glossy = view.light.lamps [ i ].traced && view.light.lamps [ i ].shadows;

	return glossy;

}

bool graphics::staging_rays ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection ) {

	const mirror_settings& mirror = view.post.mirror;
	const spill_settings& spill = view.post.spill;
	bool lit = view.light.output == MESH_OUTPUT_LIT;
	bool given = staging_rays_given ( paint );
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
	bool glossy = staging_glossy ( paint, view );
	bool wanted = glossy || creased;

	if ( !staging_creased_fit ( paint, creased && staging_traced_start ( paint ), target ) )
		return false;

	if ( !staging_lamps_fit ( paint, lamped && staging_traced_start ( paint ), target ) || !staging_rays_fit ( paint, target, sunned && staging_traced_start ( paint ) ? 1.0f : 0.0f, target.sunning, target.sunned ) )
		return false;

	if ( ( wanted && !staging_traced_start ( paint ) ) || !staging_rays_fit ( paint, target, mirrored, target.met, target.settled ) || !staging_rays_fit ( paint, target, spilled, target.spilling, target.spilled ) || !staging_relit_fit ( paint, mirrored > 0.0f && spilled > 0.0f, target.met, target.relit ) )
		return false;

	if ( !glossy ) {

		gpu::texture_destroy ( paint.on, target.gloss );
		target.gloss = gpu::texture ( );

	}

	if ( !wanted )
		return true;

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

	return fine && ( !( sunned || lamped ) || staging_shade_rays ( paint, list, view, target, from, sunned, lamped ) );

}

bool graphics::staging_crowd_rays ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, meeting_view& from ) {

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

bool graphics::staging_shade_rays ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, meeting_view& from, bool sunned, bool lamped ) {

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
		fine = lamping_draw ( paint.lamping, paint.shading, list, from, target.lamps, target.lamping ) && settling_draw ( paint.settling, list, from, target.lamping, view.camera, target.lamped ) && staging_crowd_rays ( paint, list, view, target, from );

	}

	return fine;

}

bool graphics::staging_creases ( const scene_view& view ) {

	return view.light.output == MESH_OUTPUT_LIT && ( view.post.crease.strength > 0.0f || view.post.crease.bounce > 0.0f );

}

bool graphics::staging_nearby ( const scene_view& view ) {

	bool wanted = staging_creases ( view ) || view.post.focus.scale > 0.0f || view.post.motion.shutter > 0.0f || ( view.post.anti_aliasing == POST_TEMPORAL && view.moved_over > 0.0 ) || view.post.mirror.strength > 0.0f || view.post.spill.strength * view.post.spill.rays > 0.0f || view.light.sun_contact > 0.0f || view.light.sun_traced;

	for ( int32_t i = 0; !wanted && i < view.light.lamps.count ( ); i++ )
		wanted = view.light.lamps [ i ].contact > 0.0f || view.light.lamps [ i ].traced;

	return ( wanted && view.light.output == MESH_OUTPUT_LIT ) || !view.decals.empty ( ) || !view.waters.empty ( ) || view.deep_filters || !view.flares.empty ( ) || hazes_wanted ( view ) || ( view.clouds.over && clouds_wanted ( view ) ) || fogs_soften ( view.light, view.view_projection );

}

bool graphics::staging_sift ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* seen ) {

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
	order.nearby = staging_nearby ( view ) || spreading_wanted ( paint.meshes, view );
	paint.meshes.eclipsed = &target.sifted;

	return eclipses_draw ( paint.meshes, list, order, target.sifted );

}

bool graphics::staging_surfaces ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection, bool glossy ) {

	tools::mark_scope marked ( "surfaces", tools::mark_group::PASS );
	crease_picture& into = target.creases;

	bool lit = view.post.crease.bounce > 0.0f;

	into.traced = false;

	if ( into.width > 0 && into.lit != lit )
		creases_drop ( paint.creases, into );

	if ( ( into.width == 0 && !creases_make ( paint.creases, target.width, target.height, lit, into ) ) || ( glossy && !staging_traced_start ( paint ) ) || ( glossy && !meeting_gloss_make ( paint.meeting, target.width, target.height, target.gloss ) ) || !meshes_samples ( paint.meshes, glossy ? SAMPLING_PAIR : 1 ) || !creases_surface ( list, paint.creases, into, glossy ? target.gloss : gpu::texture ( ) ) )
		return false;

	paint.meshes.surfacing = true;
	paint.meshes.pairing = glossy;

	bool fine = meshes_draw ( paint.meshes, list, view_projection, view.eye, static_cast < float > ( target.lit_height ), view.light, view.standing, view.items.data ( ), view.items.count ( ) );

	paint.meshes.surfacing = false;
	paint.meshes.pairing = false;
	gpu::pass_end ( list );

	return fine && ( !glossy || staging_gloss ( paint, list, view, target, view_projection ) );

}

bool graphics::staging_spread ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection ) {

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

bool graphics::staging_marks ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection ) {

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

bool graphics::staging_draw ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection, const mesh_light& light, bool over ) {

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

	solid_break broken;
	staging_solid solid;

	solid.paint = &paint;
	solid.view = &view;
	solid.view_projection = view_projection;
	solid.target = &target;
	solid.behind = &behind;
	broken.work = staging_solids;
	broken.data = &solid;

	if ( !over && passes_count ( view.passes, pass_stage::SOLID ) > 0 )
		paint.meshes.broken = &broken;

	if ( !over )
		paint.meshes.laid = { &view.splats, &target.veil, static_cast < float > ( target.width ), static_cast < float > ( target.height ) };

	fine = fine && meshes_bodies_draw ( paint.meshes, list, view_projection, view.eye, high, light, over ? nullptr : view.standing, items.data ( ), items.count ( ) ) && meshes_draw_lines ( paint.meshes, list, view_projection, lines.data ( ), lines.count ( ) );

	if ( !over && view.outlined )
		fine = fine && outlines_draw ( paint.outlines, paint.meshes, list, target.sifted, target.samples );

	paint.meshes.carding = false;
	paint.meshes.broken = nullptr;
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

bool graphics::staging_clouds_start ( canvas& paint ) {

	if ( !gpu::device_valid ( paint.clouds.on ) && !clouds_begin ( paint.clouds, paint.meshes ) )
		paint.problem = paint.clouds.problem;

	return paint.clouds.problem.empty ( );

}

bool graphics::staging_overcast ( canvas& paint, gpu::commands list, scene_view& view ) {

	paint.meshes.overcasts = false;
	paint.meshes.airy = view.light.air.on;

	if ( !overcast_wanted ( view ) )
		return true;

	if ( !staging_clouds_start ( paint ) )
		return false;

	if ( !overcast_paint ( paint.meshes.overcast, paint.clouds, paint.meshes, list, view ) ) {

		paint.problem = paint.meshes.overcast.problem;

		return false;

	}

	paint.meshes.overcasts = true;

	return true;

}

bool graphics::staging_clouds ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target ) {

	if ( !clouds_wanted ( view ) ) {

		if ( target.clouded.width > 0 )
			clouds_drop ( paint.on, target.clouded );

		return true;

	}

	if ( !staging_clouds_start ( paint ) || ( target.clouded.width == 0 && !clouds_make ( paint.clouds, target.width, target.height, target.clouded ) ) )
		return false;

	paint.meshes.nearby = view.clouds.over ? &target.creases : nullptr;

	bool fine = clouds_draw ( paint.clouds, paint.meshes, list, view, view_projection, target.width, target.height, target.clouded );

	paint.meshes.nearby = nullptr;

	return fine;

}

bool graphics::staging_veil ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target ) {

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

bool graphics::staging_haze ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target ) {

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

bool graphics::staging_soften ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target ) {

	if ( fogs_soften ( view.light, view.view_projection ) )
		return softening_draw ( paint.post, list, view.light, view_projection, view.eye, target.creases, target.light, target.width, target.height, target.softer );

	if ( target.softer.count > 0 )
		post_chain_drop ( paint.post, target.softer );

	return true;

}

bool graphics::staging_flares ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, gpu::texture& light, scene_target& target ) {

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

bool graphics::staging_shown ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target ) {

	gpu::texture into = target.shown.value ? target.shown : target.color;
	bool changed = passes_last ( view.passes, pass_stage::SHOWN, stock::name ( PASSES_PICTURE ) ) >= 0;
	gpu::texture from = into;

	if ( changed ) {

		const gpu::texture_desc* about = gpu::texture_about ( paint.on, into );

		from = filters_between ( paint.on, about->width, about->height, false, target.before_shown );

	} else {

		gpu::texture_destroy ( paint.on, target.before_shown );
		target.before_shown = gpu::texture ( );

	}

	bool fine = !changed || from.value;

	if ( target.shown.value )
		fine = fine && enlarging_draw ( paint.post, list, target.color, from, view.scaling.sharp );
	else if ( changed )
		fine = fine && passes_copy ( paint.post, paint.passes, list, into, from );

	return fine && staging_passes ( paint, list, view, view_projection, pass_stage::SHOWN, from, target, into, from );

}

bool graphics::staging_solids ( gpu::commands list, void* data ) {

	staging_solid& solid = *static_cast < staging_solid* > ( data );
	gpu::texture lit = solid.target->light;
	bool fine = behind_stop ( list, *solid.behind ) && staging_passes ( *solid.paint, list, *solid.view, solid.view_projection, pass_stage::SOLID, lit, *solid.target, gpu::texture ( ), lit );

	fine = behind_go ( list, *solid.behind ) && fine;

	return fine && ( lit.value == solid.target->light.value || passes_lay ( solid.paint->post, solid.paint->passes, list, lit, solid.target->width, solid.target->height, solid.target->samples ) );

}

void graphics::staging_filter_run ( const scene_view& view, const scene_target& target, const float* view_projection, filter_run& out ) {

	out.items = &view.filters;
	out.surfaces = view.deep_filters ? &target.creases : nullptr;
	out.marks = target.marks.width > 0 ? &target.marks : nullptr;
	out.view_projection = view_projection;
	out.eye = view.eye;
	out.time = view.time;
	out.quality = view.light.quality;
	out.width = target.lit_width;
	out.height = target.lit_height;

}

bool graphics::staging_passes ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, pass_stage stage, gpu::texture from, scene_target& target, gpu::texture into, gpu::texture& out ) {

	pass_order order;

	if ( passes_count ( view.passes, stage ) == 0 )
		return true;

	const gpu::texture_desc* about = gpu::texture_about ( paint.on, from );

	staging_filter_run ( view, target, view_projection, order.run );
	order.items = &view.passes;
	order.from = from;
	order.into = into;
	order.kept = &target.passed;
	order.stage = stage;
	order.run.width = about->width;
	order.run.height = about->height;

	if ( stage == pass_stage::PICTURE )
		order.light = target.flat;

	return passes_draw ( paint.meshes, paint.post, paint.passes, list, order, out );

}

bool graphics::staging_filter ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, bool light, gpu::texture from, scene_target& target, gpu::texture& out ) {

	gpu::texture* kept = light ? target.filtered.light : target.filtered.shown;
	filter_run run;

	out = from;

	if ( filters_count ( view.filters, light ) == 0 ) {

		filters_drop ( paint.on, kept );

		return true;

	}

	staging_filter_run ( view, target, view_projection, run );

	return filters_draw ( paint.meshes, paint.post, paint.filters, list, run, light, from, light ? gpu::texture ( ) : target.color, kept, out );

}

bool graphics::staging_held ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target ) {

	held_view of;

	of.depth = target.depth;
	of.width = target.width;
	of.height = target.height;
	of.samples = target.samples;
	of.view_projection = view.view_projection;
	of.eye = view.eye;

	return holding_draw ( paint.texels, paint.meshes, paint.resolving, list, of, view.items, view.looks, target.held );

}

bool graphics::staging_finish ( canvas& paint, gpu::commands list, const scene_view& view, gpu::texture light, scene_target& target, gpu::texture into ) {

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

		gpu::texture shape = picturing_found ( paint.meshes, view.post.bloom_shape );

		from.shaped = shape.value != 0;

		if ( !from.shaped )
			glows_drop ( paint.post, target.glow );

		if ( from.shaped ? !glows_draw ( paint.post, list, from, shape, target.lit_width, target.lit_height, view.post, target.chain, target.glow ) : !post_bloom ( paint.post, list, light, from.eye, target.lit_width, target.lit_height, target.chain, view.post ) )
			return false;

		from.glow = target.chain.levels [ 0 ];
		from.dirt = picturing_found ( paint.meshes, view.post.dirt );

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