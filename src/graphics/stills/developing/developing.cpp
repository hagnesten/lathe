#include "graphics/stills/developing/developing.h"

#include "graphics/canvas/canvas.h"
#include "graphics/skies/skies.h"
#include "graphics/stills/paths/paths.h"
#include "graphics/stills/scenes/scenes.h"

bool graphics::developing_trace ( still_order& order, const scene_view& view, const stock::text& root, still_shot& into ) {

	still_scene scene;
	path_settings how;

	how.width = into.width;
	how.height = into.height;
	how.samples = order.samples;
	how.bounces = order.bounces;
	scene.root = root;
	scenes_begin ( scene, view.light, view.view_projection );
	scene.clear = { view.clear [ 0 ], view.clear [ 1 ], view.clear [ 2 ] };

	for ( const mesh_item& item : view.items )
		scenes_item ( scene, item );

	if ( view.standing )
		scenes_batch ( scene, *view.standing );

	bool fine = scenes_end ( scene ) && paths_draw ( scene, how, *order.crew, into.light );

	for ( const stock::text& problem : scene.problems )
		order.problems.push ( problem );

	return fine;

}

bool graphics::developing_take ( still_order& order, gpu::device on, gpu::commands list, const scene_view& view, const stock::text& root, int32_t width, int32_t height, gpu::texture& light ) {

	for ( const still_shot& one : order.shots ) {

		if ( one.camera != view.camera || one.width != width || one.height != height )
			continue;

		light = one.shown;

		return true;

	}

	still_shot& made = order.shots.push ( still_shot ( ) );
	gpu::texture_desc desc;

	made.camera = view.camera;
	made.width = width;
	made.height = height;
	desc.width = width;
	desc.height = height;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET | GPU_TEXTURE_COPY_SOURCE;
	desc.name = "traced light";
	made.shown = gpu::texture_make ( on, desc );
	light = made.shown;

	return made.shown.value && developing_trace ( order, view, root, made ) && skies_upload ( list, made.shown, 0, made.light );

}

void graphics::developing_end ( still_order& order, gpu::device on ) {

	for ( const still_shot& one : order.shots )
		gpu::texture_destroy ( on, one.shown );

	order.shots.clear ( );

}