#pragma once

#include "world/layouts/rows/rows.h"
#include "world/layouts/own/own.h"
#include "world/links/transforms/transforms.h"

namespace world {

	template < >
	inline constexpr row_shape rows_shape < entity > = { field_kind::ENTITY };

	template < >
	inline constexpr row_shape rows_shape < stock::vector3 > = { field_kind::RECORD, &type_registry::vector3 };

	template < >
	inline constexpr row_shape rows_shape < stock::vector3d > = { field_kind::RECORD, &type_registry::vector3d };

	template < >
	inline constexpr row_shape rows_shape < stock::quaternion > = { field_kind::RECORD, &type_registry::quaternion };

	template < >
	inline constexpr field_row rows_fields < own_parent > [ ] = {

		ROWS_FIELD ( own_parent, entity ),
		ROWS_FIELD ( own_parent, order ),
		ROWS_FIELD ( own_parent, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < own_children > [ ] = {

		ROWS_FIELD ( own_children, list )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::position > [ ] = {

		ROWS_FIELD ( lathe::position, value, .step = 0.001f )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::rotation > [ ] = {

		ROWS_FIELD ( lathe::rotation, value )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::scale > [ ] = {

		ROWS_FIELD ( lathe::scale, value )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::position_2d > [ ] = {

		ROWS_FIELD ( lathe::position_2d, value, .step = 0.001f )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::rotation_2d > [ ] = {

		ROWS_FIELD ( lathe::rotation_2d, angle, .step = 0.0001f )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::scale_2d > [ ] = {

		ROWS_FIELD ( lathe::scale_2d, value )

	};

	template < >
	inline constexpr field_row rows_fields < placed_transform > [ ] = {

		ROWS_FIELD ( placed_transform, position ),
		ROWS_FIELD ( placed_transform, rotation ),
		ROWS_FIELD ( placed_transform, scale ),
		ROWS_FIELD ( placed_transform, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::built > [ ] = {

		ROWS_FIELD ( lathe::built, by, .tip = "The entity whose components this was built from; it is made anew when they change" ),
		ROWS_FIELD ( lathe::built, touched, .tip = "The components changed by hand, which stay as they are when it is made anew; the editor keeps it" ),
		ROWS_FIELD ( lathe::built, key, .tip = "Which of the built objects it is; the editor keeps it" ),
		ROWS_FIELD ( lathe::built, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::built_gone > [ ] = {

		ROWS_FIELD ( lathe::built_gone, keys, .tip = "The built objects deleted by hand, which are not made again; the editor keeps it" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nested_scene > [ ] = {

		ROWS_FIELD ( lathe::nested_scene, file, .asset = TYPES_ASSET_SCENE, .tip = "The scene whose entities stand below this one; they follow the changes made in its file" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::earth_place > [ ] = {

		ROWS_FIELD ( lathe::earth_place, latitude, .least = -90.0, .most = 90.0, .tip = "Degrees north of the equator where this entity stands; south is below 0" ),
		ROWS_FIELD ( lathe::earth_place, longitude, .least = -180.0, .most = 180.0, .tip = "Degrees east of Greenwich where this entity stands; west is below 0" ),
		ROWS_FIELD ( lathe::earth_place, height, .tip = "How high this entity stands above the WGS 84 ellipsoid that GPS uses, in units" ),
		ROWS_FIELD ( lathe::earth_place, north, .least = -180.0, .most = 180.0, .tip = "Degrees north lies to the left of the scene's far side, negative z; 0 is straight ahead" ),
		ROWS_FIELD ( lathe::earth_place, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::unseen > [ ] = {

		ROWS_FIELD ( lathe::unseen, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::still > [ ] = {

		ROWS_FIELD ( lathe::still, light, .tip = "Bake light gives its mesh or model baked light" ),
		ROWS_FIELD ( lathe::still, paths, .tip = "Navigation meshes count it" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::scene_region > [ ] = {

		ROWS_FIELD ( lathe::scene_region, scene, .asset = TYPES_ASSET_SCENE, .tip = "The scene that opens beside this one when a visitor comes near" ),
		ROWS_FIELD ( lathe::scene_region, size, .least = 0.0, .tip = "The size of the box, in units; it stands straight in the world with this entity in its middle" ),
		ROWS_FIELD ( lathe::scene_region, ahead, .least = 0.0, .tip = "The scene opens when a visitor is this many units from the box" ),
		ROWS_FIELD ( lathe::scene_region, slack, .least = 0.0, .tip = "The scene closes when every visitor is this many units farther away than that" ),
		ROWS_FIELD ( lathe::scene_region, pace, .least = 0.0, .tip = "Entities placed each tick while it opens; 0 places all of them at once" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::scene_note > [ ] = {

		ROWS_FIELD ( lathe::scene_note, words, .tip = "What the note says, for the people who make the game; it stays out of the shipped game" ),
		ROWS_FIELD ( lathe::scene_note, color, .color = true, .tip = "The color of its mark in the scene view and in the list of notes" ),
		ROWS_FIELD ( lathe::scene_note, author, .tip = "Who wrote it" ),
		ROWS_FIELD ( lathe::scene_note, done, .tip = "What it says is taken care of; its mark is hidden in the scene view" ),
		ROWS_FIELD ( lathe::scene_note, spare, .spare = true )

	};

	template < >
	inline constexpr const char* rows_words < lathe::follow_turn > [ ] = { "keep", "copy", "face" };

	template < >
	inline constexpr field_row rows_fields < lathe::follow > [ ] = {

		ROWS_FIELD ( lathe::follow, targets, .tip = "What this follows; with more than one it goes between them by their weights" ),
		ROWS_FIELD ( lathe::follow, weights, .least = 0.0, .tip = "How much each target counts beside the others" ),
		ROWS_FIELD ( lathe::follow, amount, .least = 0.0, .most = 1.0, .tip = "1 follows all the way, 0 stays at rest, and between is a mix of both" ),
		ROWS_FIELD ( lathe::follow, turn, .names = rows_names < lathe::follow_turn > ( ), .tip = "Keep its own turn, copy the targets' turn, or face them" ),
		ROWS_FIELD ( lathe::follow, place, .tip = "Follow where the targets are" ),
		ROWS_FIELD ( lathe::follow, size, .tip = "Follow how large the targets are" ),
		ROWS_FIELD ( lathe::follow, carried, .tip = "The offset turns with the target, as if this were attached to it" ),
		ROWS_FIELD ( lathe::follow, along_x, .tip = "Follow along the world's x axis" ),
		ROWS_FIELD ( lathe::follow, along_y, .tip = "Follow along the world's y axis" ),
		ROWS_FIELD ( lathe::follow, along_z, .tip = "Follow along the world's z axis" ),
		ROWS_FIELD ( lathe::follow, spare, .spare = true ),
		ROWS_FIELD ( lathe::follow, offsets, .tip = "How far from each target it stays" ),
		ROWS_FIELD ( lathe::follow, twists, .tip = "How it is turned from each target; the first is also added when it faces them" ),
		ROWS_FIELD ( lathe::follow, sizing, .tip = "Its size as a share of the targets'" ),
		ROWS_FIELD ( lathe::follow, front, .tip = "The side of its own that faces the targets" ),
		ROWS_FIELD ( lathe::follow, up, .tip = "Which way its top points while it faces them" ),
		ROWS_FIELD ( lathe::follow, rest_place, .tip = "Where it is under its parent when the amount is 0" ),
		ROWS_FIELD ( lathe::follow, rest_turn, .tip = "How it is turned when the amount is 0" ),
		ROWS_FIELD ( lathe::follow, rest_size, .tip = "How large it is when the amount is 0" )

	};

	template < >
	inline constexpr field_row rows_fields < own_scene_entry > [ ] = {

		ROWS_FIELD ( own_scene_entry, id ),
		ROWS_FIELD ( own_scene_entry, scene ),
		ROWS_FIELD ( own_scene_entry, order, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < own_scene_made > [ ] = {

		ROWS_FIELD ( own_scene_made, scene )

	};

	template < >
	inline constexpr field_row rows_fields < own_pattern_member > [ ] = {

		ROWS_FIELD ( own_pattern_member, pattern ),
		ROWS_FIELD ( own_pattern_member, source ),
		ROWS_FIELD ( own_pattern_member, instance ),
		ROWS_FIELD ( own_pattern_member, overrides )

	};

	template < >
	inline constexpr field_row rows_fields < own_name > [ ] = {

		ROWS_FIELD ( own_name, value )

	};

}