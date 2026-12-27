#pragma once

#include "graphics/canvas/canvas.h"

namespace graphics {

	int32_t staging_probed ( canvas& paint );

	bool staging_light ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* seen );

	bool staging_lensed ( canvas& paint, gpu::commands list, scene_view& view, scene_target& target );

	bool staging_render ( canvas& paint, gpu::commands list );

	bool staging_alone ( const scene_view& view );

	bool staging_shadows ( canvas& paint, gpu::commands list, scene_view& view, const scene_target& target );

	bool staging_traced ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, gpu::texture& light );

	bool staging_movers ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target );

	bool staging_moved ( canvas& paint, gpu::commands list, const scene_view& view, gpu::texture& light, scene_target& target );

	bool staging_rays_given ( const canvas& paint );

	void staging_traced_end ( canvas& paint );

	bool staging_traced_start ( canvas& paint );

	bool staging_rays_fit ( canvas& paint, const scene_target& target, float rays, meeting_picture& met, settling_picture& settled );

	bool staging_lamps_fit ( canvas& paint, bool wanted, scene_target& target );

	bool staging_relit_fit ( canvas& paint, bool wanted, const meeting_picture& met, relighting_picture& relit );

	bool staging_creased_fit ( canvas& paint, bool wanted, scene_target& target );

	bool staging_gloss ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection );

	bool staging_glossy ( const canvas& paint, const scene_view& view );

	bool staging_rays ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection );

	bool staging_crowd_rays ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, meeting_view& from );

	bool staging_shade_rays ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, meeting_view& from, bool sunned, bool lamped );

	bool staging_creases ( const scene_view& view );

	bool staging_nearby ( const scene_view& view );

	bool staging_sift ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* seen );

	bool staging_surfaces ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection, bool glossy );

	bool staging_spread ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection );

	bool staging_marks ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection );

	bool staging_draw ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target, const float* view_projection, const mesh_light& light, bool over );

	bool staging_clouds_start ( canvas& paint );

	bool staging_overcast ( canvas& paint, gpu::commands list, scene_view& view );

	bool staging_clouds ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target );

	bool staging_veil ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target );

	bool staging_haze ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target );

	bool staging_soften ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target );

	bool staging_flares ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, gpu::texture& light, scene_target& target );

	struct staging_solid {

		canvas* paint = nullptr;
		const scene_view* view = nullptr;
		const float* view_projection = nullptr;
		scene_target* target = nullptr;
		behind_scene* behind = nullptr;

	};

	bool staging_solids ( gpu::commands list, void* data );

	bool staging_passes ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, pass_stage stage, gpu::texture from, scene_target& target, gpu::texture into, gpu::texture& out );

	bool staging_shown ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, scene_target& target );

	void staging_filter_run ( const scene_view& view, const scene_target& target, const float* view_projection, filter_run& out );

	bool staging_filter ( canvas& paint, gpu::commands list, const scene_view& view, const float* view_projection, bool light, gpu::texture from, scene_target& target, gpu::texture& out );

	bool staging_held ( canvas& paint, gpu::commands list, const scene_view& view, scene_target& target );

	bool staging_finish ( canvas& paint, gpu::commands list, const scene_view& view, gpu::texture light, scene_target& target, gpu::texture into );

}