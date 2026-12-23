#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "animation/skeletal/shelf/shelf.h"
#include "workshop/shell/shell.h"

#define OUTFIT_STEP 0.01
#define OUTFIT_FAR 10.0f

namespace workshop {

	void views_outfit ( shell& made, const world::world& in, world::entity one, stock::text& pending );

	int32_t views_outfit_line ( shell& made, const char* key, const char* title, int32_t index, bool under = false );

	void views_outfit_wear ( const shell& made, const stock::text& name, const stock::text& value, stock::text& pending );

	bool views_outfit_names ( shell& made, const char* key, const char* title, const char* hint, const stock::list < stock::text >& names, int32_t index, stock::text& typed );

	void views_outfit_remove ( shell& made, const stock::text& name, const stock::text& choice, const char* words, stock::text& pending );

	void views_outfit_slot ( shell& made, const animation::shelf_model& model, int32_t slot, stock::text& pending );

	bool views_outfit_number ( shell& made, const char* key, float value, float low, float high, int32_t index, double& changed );

	void views_outfit_shape ( shell& made, const animation::shelf_model& model, int32_t shape, stock::text& pending );

	void views_outfit_tint ( shell& made, const animation::shelf_model& model, int32_t tint, stock::text& pending );

	void views_outfit_picker ( shell& made, const stock::text& name, const float* shade, stock::text& pending );

	void views_outfit_new ( shell& made, const char* hint, const char* action, const char* name, int32_t index, stock::text& pending );

}