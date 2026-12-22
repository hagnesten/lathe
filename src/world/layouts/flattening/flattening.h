#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr field_row rows_fields < lathe::flatten_3d > [ ] = {

		ROWS_FIELD ( lathe::flatten_3d, turn, .tip = "The view's angle about the up axis, in degrees" ),
		ROWS_FIELD ( lathe::flatten_3d, step, .tip = "How far one turn goes, in degrees" ),
		ROWS_FIELD ( lathe::flatten_3d, layers, .tip = "A mask of the collider layers that count" ),
		ROWS_FIELD ( lathe::flatten_3d, meshes, .tip = "Whether a mesh with no collider counts as a solid of its shape" ),
		ROWS_FIELD ( lathe::flatten_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::flatten_3d, height, .tip = "Meters shown top to bottom, with no perspective; 0 keeps the camera's own lens" ),
		ROWS_FIELD ( lathe::flatten_3d, ease, .tip = "Seconds the camera takes to swing round" ),
		ROWS_FIELD ( lathe::flatten_3d, follow, .tip = "An entity the camera keeps in the middle of the view" ),
		ROWS_FIELD ( lathe::flatten_3d, distance, .tip = "How far back from what it follows the camera stands, in meters" ),
		ROWS_FIELD ( lathe::flatten_3d, request ),
		ROWS_FIELD ( lathe::flatten_3d, turning ),
		ROWS_FIELD ( lathe::flatten_3d, from ),
		ROWS_FIELD ( lathe::flatten_3d, right ),
		ROWS_FIELD ( lathe::flatten_3d, toward ),
		ROWS_FIELD ( lathe::flatten_3d, contacts )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::plane_3d > [ ] = {

		ROWS_FIELD ( lathe::plane_3d, across ),
		ROWS_FIELD ( lathe::plane_3d, up ),
		ROWS_FIELD ( lathe::plane_3d, spin ),
		ROWS_FIELD ( lathe::plane_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::handover_2d > [ ] = {

		ROWS_FIELD ( lathe::handover_2d, leave, .tip = "Set it to send the body out of its plane, in meters a second" ),
		ROWS_FIELD ( lathe::handover_2d, reach, .tip = "How near the plane counts as back on it, in meters" ),
		ROWS_FIELD ( lathe::handover_2d, back, .tip = "Whether it comes back when it returns to the plane" ),
		ROWS_FIELD ( lathe::handover_2d, free ),
		ROWS_FIELD ( lathe::handover_2d, away ),
		ROWS_FIELD ( lathe::handover_2d, flattened ),
		ROWS_FIELD ( lathe::handover_2d, side ),
		ROWS_FIELD ( lathe::handover_2d, normal ),
		ROWS_FIELD ( lathe::handover_2d, spare, .spare = true ),
		ROWS_FIELD ( lathe::handover_2d, depth )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::flat_3d > [ ] = {

		ROWS_FIELD ( lathe::flat_3d, thickness, .tip = "How thick the art is, in meters; 0 draws thin cards" ),
		ROWS_FIELD ( lathe::flat_3d, layers, .least = 2.0, .most = 32.0, .tip = "How many slices make the thickness or the relief" ),
		ROWS_FIELD ( lathe::flat_3d, relief, .asset = TYPES_ASSET_PICTURE, .tip = "A height map that raises the art toward its front" ),
		ROWS_FIELD ( lathe::flat_3d, cutout, .least = 0.0, .most = 1.0, .tip = "Parts of the picture less opaque than this are cut away" ),
		ROWS_FIELD ( lathe::flat_3d, shadows ),
		ROWS_FIELD ( lathe::flat_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::depth_3d > [ ] = {

		ROWS_FIELD ( lathe::depth_3d, picture, .asset = TYPES_ASSET_PICTURE, .tip = "Laid out like the art: black is nearest, white farthest" ),
		ROWS_FIELD ( lathe::depth_3d, near, .tip = "Where black sits, in meters" ),
		ROWS_FIELD ( lathe::depth_3d, far, .tip = "Where white sits, in meters" ),
		ROWS_FIELD ( lathe::depth_3d, thickness, .tip = "How thick each part of the art is, in meters" ),
		ROWS_FIELD ( lathe::depth_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::pixel_3d > [ ] = {

		ROWS_FIELD ( lathe::pixel_3d, palette, .asset = TYPES_ASSET_PICTURE, .tip = "A picture of the colors every pixel is held to; empty keeps the lit colors" ),
		ROWS_FIELD ( lathe::pixel_3d, pixels, .tip = "Pixels a meter; 0 draws the mesh plain" ),
		ROWS_FIELD ( lathe::pixel_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::pixel_3d, outline, .color = true, .tip = "A line one pixel wide round the mesh; an alpha of 0 is none" )

	};

}