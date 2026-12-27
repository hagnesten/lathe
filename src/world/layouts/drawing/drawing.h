#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::mesh_3d_shape > [ ] = { "cube", "sphere", "plane", "cylinder", "cone", "capsule", "torus", "card" };

	template < >
	inline constexpr const char* rows_words < lathe::light_3d_kind > [ ] = { "sun", "point", "spot", "area" };

	template < >
	inline constexpr const char* rows_words < lathe::light_3d_shape > [ ] = { "rectangle", "disc", "tube", "ball" };

	template < >
	inline constexpr const char* rows_words < lathe::light_3d_unit > [ ] = { "plain", "lumens", "candelas", "lux", "nits" };

	template < >
	inline constexpr const char* rows_words < lathe::post_3d_tone > [ ] = { "none", "neutral", "filmic", "true_hue" };

	template < >
	inline constexpr const char* rows_words < lathe::filter_3d_stage > [ ] = { "picture", "light" };

	template < >
	inline constexpr const char* rows_words < lathe::pass_3d_stage > [ ] = { "picture", "light", "solid", "shown" };

	template < >
	inline constexpr const char* rows_words < lathe::post_3d_see_through > [ ] = { "sorted", "mixed" };

	template < >
	inline constexpr const char* rows_words < lathe::post_3d_anti_aliasing > [ ] = { "aliased", "samples_2", "samples_4", "samples_8", "supersample", "temporal" };

	template < >
	inline constexpr const char* rows_words < lathe::quality_3d_level > [ ] = { "low", "medium", "high", "own", "device" };

	template < >
	inline constexpr const char* rows_words < lathe::quality_for_card > [ ] = { "any", "shared", "own" };

	template < >
	inline constexpr const char* rows_words < lathe::quality_for_system > [ ] = { "every", "windows", "linux", "mac" };

	template < >
	inline constexpr const char* rows_words < lathe::quality_3d_materials > [ ] = { "low", "medium", "high" };

	template < >
	inline constexpr const char* rows_words < lathe::zone_3d_shape > [ ] = { "box", "ball", "everywhere" };

	template < >
	inline constexpr const char* rows_words < lathe::mist_3d_shape > [ ] = { "box", "ball" };

	template < >
	inline constexpr const char* rows_words < lathe::sprite_3d_facing > [ ] = { "flat", "camera", "upright" };

	template < >
	inline constexpr const char* rows_words < lathe::particles_3d_blend > [ ] = { "alpha", "add" };

	template < >
	inline constexpr field_row rows_fields < lathe::mesh_3d > [ ] = {

		ROWS_FIELD ( lathe::mesh_3d, shape, .names = rows_names < lathe::mesh_3d_shape > ( ) ),
		ROWS_FIELD ( lathe::mesh_3d, color, .color = true ),
		ROWS_FIELD ( lathe::mesh_3d, metal, .least = 0.0, .most = 1.0, .tip = "0 for paint, wood or stone, 1 for bare metal" ),
		ROWS_FIELD ( lathe::mesh_3d, rough, .least = 0.0, .most = 1.0, .tip = "0 for a mirror finish, 1 for chalk" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::camera_3d > [ ] = {

		ROWS_FIELD ( lathe::camera_3d, field_y, .tip = "The lens's height, in degrees" ),
		ROWS_FIELD ( lathe::camera_3d, near, .tip = "The nearest distance drawn, in meters" ),
		ROWS_FIELD ( lathe::camera_3d, far, .tip = "The farthest distance drawn, in meters" ),
		ROWS_FIELD ( lathe::camera_3d, background, .color = true, .tip = "The color behind everything" ),
		ROWS_FIELD ( lathe::camera_3d, height, .least = 0.0, .most = 100000.0, .tip = "How many meters the view is tall when it has no perspective; 0 uses the lens" ),
		ROWS_FIELD ( lathe::camera_3d, shift, .tip = "Slides the view sideways and up without turning it; 1 is a whole view" ),
		ROWS_FIELD ( lathe::camera_3d, view, .tip = "The part of the window it fills: left, top, width and height, each from 0 to 1" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::light_3d > [ ] = {

		ROWS_FIELD ( lathe::light_3d, kind, .names = rows_names < lathe::light_3d_kind > ( ) ),
		ROWS_FIELD ( lathe::light_3d, color, .color = true ),
		ROWS_FIELD ( lathe::light_3d, intensity, .tip = "How strong it is, counted in the unit below" ),
		ROWS_FIELD ( lathe::light_3d, unit, .names = rows_names < lathe::light_3d_unit > ( ), .tip = "Plain is a share of full white and does not depend on the camera; the real units do, and a sun counts any of them as lux" ),
		ROWS_FIELD ( lathe::light_3d, kelvin, .least = 0.0, .most = 25000.0, .tip = "The temperature of its white, multiplied by the color: a candle is 1900, a bulb 2700, daylight 6500; 0 leaves the color alone" ),
		ROWS_FIELD ( lathe::light_3d, range, .tip = "How far a point, spot or area light reaches, in meters", .shown_for = 1u << lathe::LIGHT_3D_POINT | 1u << lathe::LIGHT_3D_SPOT | 1u << lathe::LIGHT_3D_AREA ),
		ROWS_FIELD ( lathe::light_3d, cone, .least = 1.0, .most = 179.0, .tip = "A spot light's full angle, in degrees", .shown_for = 1u << lathe::LIGHT_3D_SPOT ),
		ROWS_FIELD ( lathe::light_3d, inner, .least = 0.0, .most = 179.0, .tip = "The angle inside the cone at full strength, in degrees", .shown_for = 1u << lathe::LIGHT_3D_SPOT ),
		ROWS_FIELD ( lathe::light_3d, shadows, .tip = "Whether the light casts shadows" ),
		ROWS_FIELD ( lathe::light_3d, traced, .tip = "Whether rays find what stands between a surface and the light, for shadows sharp where they start and soft far away. Needs a graphics card that traces rays; others draw shadow pictures. The three nearest traced lamps in view get a ray each in every pixel, the others share three" ),
		ROWS_FIELD ( lathe::light_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::light_3d, shadow_reach, .least = 1.0, .most = 10000.0, .tip = "How far from the camera the sun casts shadows, in meters", .shown_for = 1u << lathe::LIGHT_3D_SUN ),
		ROWS_FIELD ( lathe::light_3d, rings, .least = 1.0, .most = 12.0, .tip = "How many shadow pictures lie around the camera, each reaching farther", .shown_for = 1u << lathe::LIGHT_3D_SUN ),
		ROWS_FIELD ( lathe::light_3d, ring_step, .least = 1.1, .most = 16.0, .tip = "How many times farther each ring reaches than the one inside it", .shown_for = 1u << lathe::LIGHT_3D_SUN ),
		ROWS_FIELD ( lathe::light_3d, ring_blend, .least = 0.0, .most = 1.0, .tip = "The share of a ring over which it fades into the next", .shown_for = 1u << lathe::LIGHT_3D_SUN ),
		ROWS_FIELD ( lathe::light_3d, ring_size, .least = 256.0, .most = 4096.0, .tip = "How many texels each shadow picture is across; twice as many are twice as sharp and take four times the memory", .shown_for = 1u << lathe::LIGHT_3D_SUN ),
		ROWS_FIELD ( lathe::light_3d, contact, .least = 0.0, .most = 10.0, .tip = "How far to look for things so near that shadow pictures miss them, in meters; 0 is off" ),
		ROWS_FIELD ( lathe::light_3d, size, .tip = "The width and height of an area light, times the entity's scale, or of the picture a sun repeats over the ground, in meters", .shown_for = 1u << lathe::LIGHT_3D_SUN | 1u << lathe::LIGHT_3D_AREA ),
		ROWS_FIELD ( lathe::light_3d, layers, .least = 0.0, .most = 65535.0, .tip = "The light layers it lights; in a file a mask, 1, 2, 4 and so on, added up", .boxes = 16 ),
		ROWS_FIELD ( lathe::light_3d, shape, .names = rows_names < lathe::light_3d_shape > ( ), .tip = "What glows: a flat rectangle or disc lights what it faces, a tube along X and a ball light all around", .shown_for = 1u << lathe::LIGHT_3D_AREA ),
		ROWS_FIELD ( lathe::light_3d, wide, .least = 0.0, .most = 90.0, .tip = "How wide the light is, so its shadows soften away from what casts them: meters across a lamp, degrees across the sun, which is really 0.53 wide; 0 keeps them sharp", .shown_for = 1u << lathe::LIGHT_3D_SUN | 1u << lathe::LIGHT_3D_POINT | 1u << lathe::LIGHT_3D_SPOT ),
		ROWS_FIELD ( lathe::light_3d, casters, .least = 0.0, .most = 65535.0, .tip = "The light layers whose things cast shadows in this light; in a file a mask, 1, 2, 4 and so on, added up", .boxes = 16 ),
		ROWS_FIELD ( lathe::light_3d, shade, .asset = TYPES_ASSET_SHADE, .tip = "A picture the light shines through or an area light shows, live:NAME for one a live_picture or camera_picture makes, or the .ies light profile of a real lamp" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::model_3d > [ ] = {

		ROWS_FIELD ( lathe::model_3d, path, .asset = TYPES_ASSET_MODEL )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::animation_3d > [ ] = {

		ROWS_FIELD ( lathe::animation_3d, clip ),
		ROWS_FIELD ( lathe::animation_3d, time, .tip = "Where the clip is, in seconds" ),
		ROWS_FIELD ( lathe::animation_3d, speed, .tip = "2 plays twice as fast" ),
		ROWS_FIELD ( lathe::animation_3d, start ),
		ROWS_FIELD ( lathe::animation_3d, loop ),
		ROWS_FIELD ( lathe::animation_3d, playing ),
		ROWS_FIELD ( lathe::animation_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::post_3d > [ ] = {

		ROWS_FIELD ( lathe::post_3d, exposure, .least = -16.0, .most = 16.0, .tip = "Stops of light added first: 1 doubles, -1 halves" ),
		ROWS_FIELD ( lathe::post_3d, tone, .names = rows_names < lathe::post_3d_tone > ( ), .tip = "The curve from light to screen" ),
		ROWS_FIELD ( lathe::post_3d, bloom, .least = 0.0, .most = 16.0, .tip = "How strongly light above the threshold glows; 0 is off" ),
		ROWS_FIELD ( lathe::post_3d, bloom_threshold, .tip = "The brightness, after exposure, where glowing starts" ),
		ROWS_FIELD ( lathe::post_3d, vignette, .least = 0.0, .most = 1.0, .tip = "How much the corners darken" ),
		ROWS_FIELD ( lathe::post_3d, saturation, .least = 0.0, .most = 4.0, .tip = "0 is gray, above 1 more colorful" ),
		ROWS_FIELD ( lathe::post_3d, contrast, .least = 0.0, .most = 4.0, .tip = "How far light and dark spread around middle gray" ),
		ROWS_FIELD ( lathe::post_3d, anti_aliasing, .names = rows_names < lathe::post_3d_anti_aliasing > ( ), .tip = "How many points of a pixel tell what covers it; supersample shades four times the pixels, and temporal gathers them over several frames" ),
		ROWS_FIELD ( lathe::post_3d, smoothing, .least = 0.0, .most = 1.0, .tip = "How much stair-stepped edges are smoothed" ),
		ROWS_FIELD ( lathe::post_3d, sharpness, .least = 0.0, .most = 1.0, .tip = "How much fine detail is brought out" ),
		ROWS_FIELD ( lathe::post_3d, bloom_spread, .least = 0.0, .most = 1.0, .tip = "Where the glow goes: near 0 tight around the light, near 1 far" ),
		ROWS_FIELD ( lathe::post_3d, bloom_color, .color = true, .tip = "Tints the glow" ),
		ROWS_FIELD ( lathe::post_3d, dirt_strength, .tip = "How strongly the dirt lights up" ),
		ROWS_FIELD ( lathe::post_3d, dirt, .asset = TYPES_ASSET_PICTURE, .tip = "A picture of smudges on the glass, lit where glow falls on it" ),
		ROWS_FIELD ( lathe::post_3d, grain, .least = 0.0, .most = 1.0, .tip = "How strongly film grain lies over the picture; 0 is off" ),
		ROWS_FIELD ( lathe::post_3d, grain_size, .least = 0.1, .most = 100.0, .tip = "How wide its specks are, in pixels of a picture 1080 high" ),
		ROWS_FIELD ( lathe::post_3d, see_through, .names = rows_names < lathe::post_3d_see_through > ( ), .tip = "Sorted draws see-through things one by one, farthest first; mixed weighs them at each pixel, so crossing ones never jump" ),
		ROWS_FIELD ( lathe::post_3d, bloom_shape_size, .least = 0.01, .most = 2.0, .tip = "How much of the picture's height the shape spans around each light" ),
		ROWS_FIELD ( lathe::post_3d, bloom_shape, .asset = TYPES_ASSET_PICTURE, .tip = "A picture of the glow around one point of light, such as a star; empty gives a round one" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::filter_3d > [ ] = {

		ROWS_FIELD ( lathe::filter_3d, file, .asset = TYPES_ASSET_CODE, .tip = "The .shade file or .wires graph that changes the picture" ),
		ROWS_FIELD ( lathe::filter_3d, picture, .asset = TYPES_ASSET_PICTURE, .tip = "A picture the code may read with picture_at" ),
		ROWS_FIELD ( lathe::filter_3d, own, .tip = "Four numbers the code reads as at.own" ),
		ROWS_FIELD ( lathe::filter_3d, share, .least = 0.0, .most = 1.0, .tip = "How much of the filtered picture is shown over the one before it" ),
		ROWS_FIELD ( lathe::filter_3d, order, .tip = "Filters with a lower number come first" ),
		ROWS_FIELD ( lathe::filter_3d, stage, .names = rows_names < lathe::filter_3d_stage > ( ), .tip = "Picture changes what is shown; light changes the scene's light, before glow, exposure and tone" ),
		ROWS_FIELD ( lathe::filter_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::pass_3d > [ ] = {

		ROWS_FIELD ( lathe::pass_3d, file, .asset = TYPES_ASSET_CODE, .tip = "The .shade file whose pass function says what is written" ),
		ROWS_FIELD ( lathe::pass_3d, picture, .asset = TYPES_ASSET_PICTURE, .tip = "A picture the code may read with picture_at" ),
		ROWS_FIELD ( lathe::pass_3d, first, .tip = "What first_at reads: light, picture, or a name another pass writes" ),
		ROWS_FIELD ( lathe::pass_3d, second, .tip = "What second_at reads" ),
		ROWS_FIELD ( lathe::pass_3d, third, .tip = "What third_at reads" ),
		ROWS_FIELD ( lathe::pass_3d, writes, .tip = "The name of what it makes, for later passes; empty changes the frame itself" ),
		ROWS_FIELD ( lathe::pass_3d, own, .tip = "Four numbers the code reads as at.own" ),
		ROWS_FIELD ( lathe::pass_3d, size, .least = 0.0625, .most = 1.0, .tip = "How large what it makes is, beside the frame" ),
		ROWS_FIELD ( lathe::pass_3d, order, .tip = "Passes with a lower number come first" ),
		ROWS_FIELD ( lathe::pass_3d, stage, .names = rows_names < lathe::pass_3d_stage > ( ), .tip = "Solid runs before see-through things, light before glow and exposure, picture once the frame is finished, shown last at the size of the screen" ),
		ROWS_FIELD ( lathe::pass_3d, keep, .tip = "Keeps what it makes for the next frame, where it can read it" ),
		ROWS_FIELD ( lathe::pass_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::flare_3d > [ ] = {

		ROWS_FIELD ( lathe::flare_3d, strength, .least = 0.0, .tip = "How bright the whole flare is" ),
		ROWS_FIELD ( lathe::flare_3d, size, .least = 0.0, .most = 8.0, .tip = "How large its parts are; only beside a light" ),
		ROWS_FIELD ( lathe::flare_3d, color, .color = true, .tip = "Multiplies its colors" ),
		ROWS_FIELD ( lathe::flare_3d, ghosts, .most = 8.0, .tip = "How many discs lie along the line through the middle of the picture" ),
		ROWS_FIELD ( lathe::flare_3d, spread, .least = 0.0, .most = 4.0, .tip = "How far apart the discs lie" ),
		ROWS_FIELD ( lathe::flare_3d, halo, .least = 0.0, .tip = "How bright its ring is" ),
		ROWS_FIELD ( lathe::flare_3d, streak, .least = 0.0, .tip = "How bright the line through the light is; only beside a light" ),
		ROWS_FIELD ( lathe::flare_3d, turn, .tip = "Degrees the line is turned; only beside a light" ),
		ROWS_FIELD ( lathe::flare_3d, fringe, .least = 0.0, .most = 2.0, .tip = "How far red and blue part in the discs and the ring" ),
		ROWS_FIELD ( lathe::flare_3d, near, .least = 0.0, .tip = "Meters around the light in which nothing hides it, such as its own globe; only beside a light" ),
		ROWS_FIELD ( lathe::flare_3d, threshold, .least = 0.0, .tip = "How bright a part of the picture must be to flare, white being 1; only on a camera" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::mark_3d > [ ] = {

		ROWS_FIELD ( lathe::mark_3d, number, .least = 0.0, .most = 63.0, .tip = "The number a camera's filter finds where this mesh, model or sprite is, even behind other things; 0 is none" ),
		ROWS_FIELD ( lathe::mark_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::order_3d > [ ] = {

		ROWS_FIELD ( lathe::order_3d, order, .least = -1000.0, .most = 1000.0, .tip = "See-through things with a higher number are drawn over those with a lower one, however far they are" ),
		ROWS_FIELD ( lathe::order_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::photo_3d > [ ] = {

		ROWS_FIELD ( lathe::photo_3d, aperture, .least = 0.5, .most = 64.0, .tip = "The f-number of the lens; a larger one lets in less light" ),
		ROWS_FIELD ( lathe::photo_3d, shutter, .least = 0.01, .most = 100000.0, .tip = "The shutter is open for 1 over this many seconds; 60 is 1/60 of a second" ),
		ROWS_FIELD ( lathe::photo_3d, iso, .least = 1.0, .most = 1000000.0, .tip = "How sensitive the film is; twice as much shows twice the light" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::exposure_3d > [ ] = {

		ROWS_FIELD ( lathe::exposure_3d, automatic, .tip = "Whether the camera sets its own exposure from what it sees" ),
		ROWS_FIELD ( lathe::exposure_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::exposure_3d, least, .least = -16.0, .most = 16.0, .tip = "The fewest stops of light it may add", .shown_for = 1u << 1 ),
		ROWS_FIELD ( lathe::exposure_3d, most, .least = -16.0, .most = 16.0, .tip = "The most stops of light it may add", .shown_for = 1u << 1 ),
		ROWS_FIELD ( lathe::exposure_3d, low_share, .least = 0.0, .most = 1.0, .tip = "The share of the darkest pixels it ignores", .shown_for = 1u << 1 ),
		ROWS_FIELD ( lathe::exposure_3d, high_share, .least = 0.0, .most = 1.0, .tip = "Pixels brighter than this share of the picture are ignored", .shown_for = 1u << 1 ),
		ROWS_FIELD ( lathe::exposure_3d, brighten, .tip = "How fast the view opens up in the dark: at 1 it covers 63% of the way in a second", .shown_for = 1u << 1 ),
		ROWS_FIELD ( lathe::exposure_3d, darken, .tip = "How fast the view closes in the light: at 1 it covers 63% of the way in a second", .shown_for = 1u << 1 ),
		ROWS_FIELD ( lathe::exposure_3d, shadows, .least = 0.0, .most = 1.0, .tip = "How much dark areas are lifted on their own" ),
		ROWS_FIELD ( lathe::exposure_3d, highlights, .least = 0.0, .most = 1.0, .tip = "How much bright areas are held back on their own" ),
		ROWS_FIELD ( lathe::exposure_3d, dim, .least = -16.0, .most = 16.0, .tip = "Stops added to a scene that is span stops darker than middle gray or more; below 0 a night stays a night", .shown_for = 1u << 1 ),
		ROWS_FIELD ( lathe::exposure_3d, bright, .least = -16.0, .most = 16.0, .tip = "Stops added to a scene that is span stops brighter than middle gray or more; above 0 a desert still glares", .shown_for = 1u << 1 ),
		ROWS_FIELD ( lathe::exposure_3d, span, .least = 0.0, .most = 16.0, .tip = "How many stops from middle gray dim and bright count in full; nearer, they count by their share of the way", .shown_for = 1u << 1 )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::grading_3d > [ ] = {

		ROWS_FIELD ( lathe::grading_3d, temperature, .least = 1700.0, .most = 25000.0, .tip = "The color of the light that should look white, in kelvin: lower turns the picture bluer, higher warmer" ),
		ROWS_FIELD ( lathe::grading_3d, tint, .least = -1.0, .most = 1.0, .tip = "Takes green out above 0 and adds it below" ),
		ROWS_FIELD ( lathe::grading_3d, red, .tip = "How much of the lit red, green and blue goes into red" ),
		ROWS_FIELD ( lathe::grading_3d, green, .tip = "How much of the lit red, green and blue goes into green" ),
		ROWS_FIELD ( lathe::grading_3d, blue, .tip = "How much of the lit red, green and blue goes into blue" ),
		ROWS_FIELD ( lathe::grading_3d, lift, .tip = "Raises the dark end of red, green and blue" ),
		ROWS_FIELD ( lathe::grading_3d, gamma, .tip = "Bends the middle of red, green and blue, brighter above 1" ),
		ROWS_FIELD ( lathe::grading_3d, gain, .tip = "Multiplies the red, green and blue that are shown" ),
		ROWS_FIELD ( lathe::grading_3d, dark, .color = true, .tip = "A tone over the dark parts; middle gray changes nothing, alpha is its strength" ),
		ROWS_FIELD ( lathe::grading_3d, bright, .color = true, .tip = "A tone over the bright parts; middle gray changes nothing, alpha is its strength" ),
		ROWS_FIELD ( lathe::grading_3d, balance, .least = -1.0, .most = 1.0, .tip = "Above 0 more of the picture counts as bright, below 0 less" ),
		ROWS_FIELD ( lathe::grading_3d, table_share, .least = 0.0, .most = 1.0, .tip = "How much of the table's look is used" ),
		ROWS_FIELD ( lathe::grading_3d, table, .asset = TYPES_ASSET_GRADE, .tip = "A color table, an Adobe .cube file" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::hues_3d > [ ] = {

		ROWS_FIELD ( lathe::hues_3d, red, .tip = "What becomes of reds: degrees around the color circle, strength of the color and brightness" ),
		ROWS_FIELD ( lathe::hues_3d, yellow, .tip = "What becomes of yellows: degrees around the color circle, strength of the color and brightness" ),
		ROWS_FIELD ( lathe::hues_3d, green, .tip = "What becomes of greens: degrees around the color circle, strength of the color and brightness" ),
		ROWS_FIELD ( lathe::hues_3d, cyan, .tip = "What becomes of cyans: degrees around the color circle, strength of the color and brightness" ),
		ROWS_FIELD ( lathe::hues_3d, blue, .tip = "What becomes of blues: degrees around the color circle, strength of the color and brightness" ),
		ROWS_FIELD ( lathe::hues_3d, magenta, .tip = "What becomes of magentas: degrees around the color circle, strength of the color and brightness" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::material_3d > [ ] = {

		ROWS_FIELD ( lathe::material_3d, file, .asset = TYPES_ASSET_MATERIAL, .tip = "The .material file that says how the mesh or model looks" ),
		ROWS_FIELD ( lathe::material_3d, own, .tip = "Four numbers of this entity alone, for the code of its material to read" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::materials_3d > [ ] = {

		ROWS_FIELD ( lathe::materials_3d, name_1, .tip = "The name a material has in the model's file" ),
		ROWS_FIELD ( lathe::materials_3d, file_1, .asset = TYPES_ASSET_MATERIAL, .tip = "What its surfaces wear; empty keeps the model's own" ),
		ROWS_FIELD ( lathe::materials_3d, name_2, .tip = "The name a material has in the model's file" ),
		ROWS_FIELD ( lathe::materials_3d, file_2, .asset = TYPES_ASSET_MATERIAL, .tip = "What its surfaces wear; empty keeps the model's own" ),
		ROWS_FIELD ( lathe::materials_3d, name_3, .tip = "The name a material has in the model's file" ),
		ROWS_FIELD ( lathe::materials_3d, file_3, .asset = TYPES_ASSET_MATERIAL, .tip = "What its surfaces wear; empty keeps the model's own" ),
		ROWS_FIELD ( lathe::materials_3d, name_4, .tip = "The name a material has in the model's file" ),
		ROWS_FIELD ( lathe::materials_3d, file_4, .asset = TYPES_ASSET_MATERIAL, .tip = "What its surfaces wear; empty keeps the model's own" ),
		ROWS_FIELD ( lathe::materials_3d, name_5, .tip = "The name a material has in the model's file" ),
		ROWS_FIELD ( lathe::materials_3d, file_5, .asset = TYPES_ASSET_MATERIAL, .tip = "What its surfaces wear; empty keeps the model's own" ),
		ROWS_FIELD ( lathe::materials_3d, name_6, .tip = "The name a material has in the model's file" ),
		ROWS_FIELD ( lathe::materials_3d, file_6, .asset = TYPES_ASSET_MATERIAL, .tip = "What its surfaces wear; empty keeps the model's own" ),
		ROWS_FIELD ( lathe::materials_3d, name_7, .tip = "The name a material has in the model's file" ),
		ROWS_FIELD ( lathe::materials_3d, file_7, .asset = TYPES_ASSET_MATERIAL, .tip = "What its surfaces wear; empty keeps the model's own" ),
		ROWS_FIELD ( lathe::materials_3d, name_8, .tip = "The name a material has in the model's file" ),
		ROWS_FIELD ( lathe::materials_3d, file_8, .asset = TYPES_ASSET_MATERIAL, .tip = "What its surfaces wear; empty keeps the model's own" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::liquid_3d > [ ] = {

		ROWS_FIELD ( lathe::liquid_3d, fill, .least = 0.0, .most = 1.0, .tip = "How much of the shape's height the liquid reaches" ),
		ROWS_FIELD ( lathe::liquid_3d, sway, .least = 0.0, .most = 4.0, .tip = "How far it leans when it is moved; 0 keeps it level" ),
		ROWS_FIELD ( lathe::liquid_3d, pace, .least = 0.1, .most = 20.0, .tip = "How many times a second it swings; a wide tank is slower than a glass" ),
		ROWS_FIELD ( lathe::liquid_3d, damping, .least = 0.0, .most = 1.0, .tip = "How fast it calms down; honey is near 1" ),
		ROWS_FIELD ( lathe::liquid_3d, top, .color = true, .tip = "The color of its surface seen from above; the opacity says how much of it shows" ),
		ROWS_FIELD ( lathe::liquid_3d, state )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::lit_3d > [ ] = {

		ROWS_FIELD ( lathe::lit_3d, layers, .least = 0.0, .most = 65535.0, .tip = "The light layers this mesh, model, sprite, tile map or particle effect is on; only lights with one of them light it", .boxes = 16 )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::view_layer > [ ] = {

		ROWS_FIELD ( lathe::view_layer, layer, .layers = field_layers::ONE, .least = 0.0, .most = 31.0, .tip = "The layer it is drawn on, 0 to 31; a camera whose camera_layers leaves the layer out does not draw it or its shadow" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::camera_layers > [ ] = {

		ROWS_FIELD ( lathe::camera_layers, draws, .layers = field_layers::MANY, .tip = "The layers this camera draws; anything without a view_layer is on layer 0" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::wind_3d > [ ] = {

		ROWS_FIELD ( lathe::wind_3d, strength, .least = 0.0, .most = 10.0, .tip = "Multiplies how far materials with sway lean; it blows where the entity faces" ),
		ROWS_FIELD ( lathe::wind_3d, gusts, .least = 0.0, .most = 1.0, .tip = "How much the wind rises and falls as gusts pass over" ),
		ROWS_FIELD ( lathe::wind_3d, pace, .least = 0.0, .most = 10.0, .tip = "How many gusts pass in a second" ),
		ROWS_FIELD ( lathe::wind_3d, reach, .least = 0.0, .most = 100000.0, .tip = "How far from its entity it blows, in meters, strongest in the middle; 0 blows everywhere" ),
		ROWS_FIELD ( lathe::wind_3d, outward, .least = 0.0, .most = 1.0, .tip = "With a reach: 1 blows away from the entity on every side, as under a helicopter, and 0 where it faces" ),
		ROWS_FIELD ( lathe::wind_3d, speed, .least = 0.0, .most = 100.0, .tip = "How fast air of strength 1 blows on cloth, hair and particles, in meters a second; 0 leaves them alone" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::decal_3d > [ ] = {

		ROWS_FIELD ( lathe::decal_3d, picture, .asset = TYPES_ASSET_PICTURE, .tip = "What is laid over the surfaces; a material_3d on the entity takes its place" ),
		ROWS_FIELD ( lathe::decal_3d, color, .color = true, .tip = "Multiplies the picture; the fourth number is how opaque" ),
		ROWS_FIELD ( lathe::decal_3d, size, .least = 0.0, .tip = "Width, height and how deep it reaches, in meters" ),
		ROWS_FIELD ( lathe::decal_3d, metal, .least = 0.0, .most = 1.0, .tip = "How metallic it is without a material" ),
		ROWS_FIELD ( lathe::decal_3d, rough, .least = 0.0, .most = 1.0, .tip = "How rough it is without a material" ),
		ROWS_FIELD ( lathe::decal_3d, turn, .least = 0.0, .most = 89.0, .tip = "Surfaces turned further from it than this many degrees stay bare" ),
		ROWS_FIELD ( lathe::decal_3d, soft, .least = 0.0, .most = 1.0, .tip = "How gently it fades toward that angle and toward the ends of its depth" ),
		ROWS_FIELD ( lathe::decal_3d, order, .tip = "Where decals overlap, the higher is on top" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::splats_3d > [ ] = {

		ROWS_FIELD ( lathe::splats_3d, file, .asset = TYPES_ASSET_SPLATS, .tip = "The scan it shows: Gaussian splats or a cloud of points" ),
		ROWS_FIELD ( lathe::splats_3d, color, .color = true, .tip = "Multiplies the colors of the file; the fourth number fades splats, points stay solid" ),
		ROWS_FIELD ( lathe::splats_3d, size, .least = 0.0, .most = 10.0, .tip = "Times the size of every splat or point, without moving them apart" ),
		ROWS_FIELD ( lathe::splats_3d, dot, .least = 0.0, .tip = "How wide one point is, in meters; 0 fits the gaps between the points of the file. Splats have their own sizes" ),
		ROWS_FIELD ( lathe::splats_3d, brightness, .least = 0.0, .most = 10.0, .tip = "Times how bright it is; a scan already holds its light, so lamps do not change it" ),
		ROWS_FIELD ( lathe::splats_3d, bands, .least = 0.0, .most = 3.0, .tip = "How finely the colors of splats change as you walk around them; 0 keeps them the same from everywhere" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::fog_3d > [ ] = {

		ROWS_FIELD ( lathe::fog_3d, color, .color = true, .tip = "What far things fade into" ),
		ROWS_FIELD ( lathe::fog_3d, density, .least = 0.0, .most = 10.0, .tip = "How much of the view a meter of fog takes at the entity's height" ),
		ROWS_FIELD ( lathe::fog_3d, halves, .least = 0.0, .most = 10000.0, .tip = "Meters up until the fog is half as thick; 0 is the same at every height" ),
		ROWS_FIELD ( lathe::fog_3d, start, .least = 0.0, .tip = "Meters from the camera that stay clear" ),
		ROWS_FIELD ( lathe::fog_3d, most, .least = 0.0, .most = 1.0, .tip = "How much of a far thing the fog may hide" ),
		ROWS_FIELD ( lathe::fog_3d, sun, .least = 0.0, .most = 10.0, .tip = "How brightly the fog glows toward the sun" ),
		ROWS_FIELD ( lathe::fog_3d, focus, .least = 1.0, .most = 1000.0, .tip = "How close to the sun that glow stays; higher is narrower" ),
		ROWS_FIELD ( lathe::fog_3d, haze, .least = 0.0, .most = 1.0, .tip = "How much lights and far shapes go soft inside it, not only pale; 0 keeps them sharp" ),
		ROWS_FIELD ( lathe::fog_3d, haze_spread, .least = 0.05, .most = 0.95, .tip = "Where that softness goes: near 0 tight, near 1 far" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::light_layers > [ ] = {

		ROWS_FIELD ( lathe::light_layers, layer_1, .tip = "What light layer 1 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_2, .tip = "What light layer 2 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_3, .tip = "What light layer 3 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_4, .tip = "What light layer 4 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_5, .tip = "What light layer 5 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_6, .tip = "What light layer 6 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_7, .tip = "What light layer 7 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_8, .tip = "What light layer 8 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_9, .tip = "What light layer 9 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_10, .tip = "What light layer 10 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_11, .tip = "What light layer 11 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_12, .tip = "What light layer 12 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_13, .tip = "What light layer 13 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_14, .tip = "What light layer 14 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_15, .tip = "What light layer 15 is called in the inspector" ),
		ROWS_FIELD ( lathe::light_layers, layer_16, .tip = "What light layer 16 is called in the inspector" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::camera_picture > [ ] = {

		ROWS_FIELD ( lathe::camera_picture, name, .tip = "What materials call what this camera sees: a picture field holding live:NAME shows it" ),
		ROWS_FIELD ( lathe::camera_picture, width, .least = 8.0, .most = 4096.0, .tip = "How many pixels it is wide" ),
		ROWS_FIELD ( lathe::camera_picture, height, .least = 8.0, .most = 4096.0, .tip = "How many pixels it is high" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::live_picture > [ ] = {

		ROWS_FIELD ( lathe::live_picture, name, .tip = "What materials and lights call it: a picture field holding live:NAME shows it" ),
		ROWS_FIELD ( lathe::live_picture, file, .asset = TYPES_ASSET_CODE, .tip = "The .shade file or .wires graph that makes the next picture out of the last" ),
		ROWS_FIELD ( lathe::live_picture, own, .tip = "Four numbers the code reads as at.own" ),
		ROWS_FIELD ( lathe::live_picture, width, .least = 8.0, .most = 4096.0, .tip = "How many pixels it is wide; a new size starts it over" ),
		ROWS_FIELD ( lathe::live_picture, height, .least = 8.0, .most = 4096.0, .tip = "How many pixels it is high" ),
		ROWS_FIELD ( lathe::live_picture, rate, .least = 0.0, .most = 1000.0, .tip = "Steps a second; at 0 it is made once and kept" ),
		ROWS_FIELD ( lathe::live_picture, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::live_buffer > [ ] = {

		ROWS_FIELD ( lathe::live_buffer, name, .tip = "What materials call it: a buffer their code reads shows live:NAME" ),
		ROWS_FIELD ( lathe::live_buffer, file, .asset = TYPES_ASSET_CODE, .tip = "The .shade file with its live_row and the live function that makes the next row out of the last" ),
		ROWS_FIELD ( lathe::live_buffer, own, .tip = "Four numbers the code reads as at.own" ),
		ROWS_FIELD ( lathe::live_buffer, rows, .least = 1.0, .most = 1048576.0, .tip = "How many rows it has; a new count starts it over" ),
		ROWS_FIELD ( lathe::live_buffer, rate, .least = 0.0, .most = 1000.0, .tip = "Steps a second; at 0 it is made once and kept" ),
		ROWS_FIELD ( lathe::live_buffer, given, .tip = "What the game hands to the code, read with given_at" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::cloud_3d > [ ] = {

		ROWS_FIELD ( lathe::cloud_3d, color, .color = true, .tip = "What light becomes in the clouds" ),
		ROWS_FIELD ( lathe::cloud_3d, cover, .least = 0.0, .most = 1.0, .tip = "How much of the sky they fill: 0 is clear, 1 is overcast" ),
		ROWS_FIELD ( lathe::cloud_3d, uneven, .least = 0.0, .most = 1.0, .tip = "How far cover differs from place to place, which leaves banks and gaps" ),
		ROWS_FIELD ( lathe::cloud_3d, density, .least = 0.0, .most = 1.0, .tip = "How much of the view a meter of cloud takes" ),
		ROWS_FIELD ( lathe::cloud_3d, ragged, .least = 0.0, .most = 1.0, .tip = "How torn their edges are" ),
		ROWS_FIELD ( lathe::cloud_3d, height, .tip = "Meters above the world's zero height at which they begin" ),
		ROWS_FIELD ( lathe::cloud_3d, thick, .least = 1.0, .most = 20000.0, .tip = "Meters from their flat bottoms to the highest tops" ),
		ROWS_FIELD ( lathe::cloud_3d, size, .least = 10.0, .most = 100000.0, .tip = "Meters from one large cloud to the next" ),
		ROWS_FIELD ( lathe::cloud_3d, reach, .least = 100.0, .most = 400000.0, .tip = "Meters from the camera by which they have faded into the sky" ),
		ROWS_FIELD ( lathe::cloud_3d, wind, .tip = "Meters a second they move toward +X and +Z" ),
		ROWS_FIELD ( lathe::cloud_3d, shadow, .least = 0.0, .most = 1.0, .tip = "How far they keep the sun from what is below them" ),
		ROWS_FIELD ( lathe::cloud_3d, steps, .least = 8.0, .most = 256.0, .tip = "In how many steps each line of sight is looked through; more is smoother and slower" ),
		ROWS_FIELD ( lathe::cloud_3d, over, .tip = "Clouds also hide solid things inside and behind them, for mountains and flying; off is faster" ),
		ROWS_FIELD ( lathe::cloud_3d, mirrored, .tip = "Shiny things mirror the clouds, and the sky lights the scene through them" ),
		ROWS_FIELD ( lathe::cloud_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::water_3d > [ ] = {

		ROWS_FIELD ( lathe::water_3d, color, .color = true, .tip = "What deep water looks like where light falls on it" ),
		ROWS_FIELD ( lathe::water_3d, clear, .least = 0.05, .most = 1000.0, .tip = "How many meters down it can be seen into" ),
		ROWS_FIELD ( lathe::water_3d, size, .tip = "Meters across along X and Z about the entity; 0 0 goes on to the horizon" ),
		ROWS_FIELD ( lathe::water_3d, height, .least = 0.0, .most = 60.0, .tip = "Meters from the bottom to the top of its larger waves; 0 is a still surface" ),
		ROWS_FIELD ( lathe::water_3d, length, .least = 0.5, .most = 600.0, .tip = "Meters from one large wave to the next" ),
		ROWS_FIELD ( lathe::water_3d, direction, .tip = "Where the waves go, in degrees: 0 along +X, 90 along +Z" ),
		ROWS_FIELD ( lathe::water_3d, spread, .least = 0.0, .most = 1.0, .tip = "How far waves stray from that direction: 0 all go one way, 1 every way" ),
		ROWS_FIELD ( lathe::water_3d, steep, .least = 0.0, .most = 1.0, .tip = "How sharp the tops of waves are" ),
		ROWS_FIELD ( lathe::water_3d, ripples, .least = 0.0, .most = 1.0, .tip = "How strong the small ripples are that only turn the light" ),
		ROWS_FIELD ( lathe::water_3d, foam, .least = 0.0, .most = 1.0, .tip = "How much foam steep waves leave" ),
		ROWS_FIELD ( lathe::water_3d, shore, .least = 0.0, .most = 20.0, .tip = "Up to what depth foam lies where water meets something, in meters; 0 lays none" ),
		ROWS_FIELD ( lathe::water_3d, speed, .least = 0.0, .most = 4.0, .tip = "How fast waves go; 1 is as fast as real ones" ),
		ROWS_FIELD ( lathe::water_3d, seed, .tip = "Another number gives other waves of the same kind" ),
		ROWS_FIELD ( lathe::water_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::beam_3d > [ ] = {

		ROWS_FIELD ( lathe::beam_3d, sun, .least = 0.0, .most = 10.0, .tip = "How brightly the sun shows in the fog" ),
		ROWS_FIELD ( lathe::beam_3d, lamps, .least = 0.0, .most = 10.0, .tip = "How brightly the other lights show in it" ),
		ROWS_FIELD ( lathe::beam_3d, forward, .least = -0.9, .most = 0.9, .tip = "How much of the light goes on the way it came: above 0 fog is brightest toward a light, 0 is the same all around" ),
		ROWS_FIELD ( lathe::beam_3d, reach, .least = 1.0, .most = 1000.0, .tip = "Meters from the camera within which the light shows" ),
		ROWS_FIELD ( lathe::beam_3d, steps, .least = 4.0, .most = 128.0, .tip = "In how many steps the way is looked through; more is smoother and slower" ),
		ROWS_FIELD ( lathe::beam_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::light_grid_3d > [ ] = {

		ROWS_FIELD ( lathe::light_grid_3d, size, .least = 0.0, .tip = "Width, height and depth in meters of the box whose baked light is kept for what moves; make it fit the room" ),
		ROWS_FIELD ( lathe::light_grid_3d, apart, .least = 0.1, .most = 100.0, .tip = "Meters from one point to the next; half as many take eight times the time and memory" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::surround_3d > [ ] = {

		ROWS_FIELD ( lathe::surround_3d, size, .least = 0.0, .tip = "Width, height and depth in meters of the room it mirrors and lights; make it fit the walls" ),
		ROWS_FIELD ( lathe::surround_3d, soft, .least = 0.0, .tip = "Meters past its edge over which it gives way to what is outside; keep it thinner than the walls" ),
		ROWS_FIELD ( lathe::surround_3d, strength, .least = 0.0, .most = 1.0, .tip = "How far mirrors inside show the room in place of the sky" ),
		ROWS_FIELD ( lathe::surround_3d, light, .least = 0.0, .most = 1.0, .tip = "How far the room lights what is inside in place of the sky" ),
		ROWS_FIELD ( lathe::surround_3d, bounces, .least = 0.0, .most = 8.0, .tip = "How often light goes on from wall to wall" ),
		ROWS_FIELD ( lathe::surround_3d, live, .tip = "Looks around again all the time, a sixth each frame, so moving things show; otherwise only when lights change" ),
		ROWS_FIELD ( lathe::surround_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::surround_3d, picture, .asset = TYPES_ASSET_PICTURE, .tip = "A panorama to light and mirror with in place of a look around; its middle faces along the arrow" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::flat_mirror_3d > [ ] = {

		ROWS_FIELD ( lathe::flat_mirror_3d, size, .least = 0.0, .tip = "Width and height in meters, times the entity's scale; it faces along its arrow" ),
		ROWS_FIELD ( lathe::flat_mirror_3d, strength, .least = 0.0, .most = 1.0, .tip = "How far smooth surfaces on it show its picture in place of the sky and other reflections" ),
		ROWS_FIELD ( lathe::flat_mirror_3d, away, .least = 0.01, .tip = "Meters to what it mostly mirrors; ripples and bumps bend the picture as for things this far" ),
		ROWS_FIELD ( lathe::flat_mirror_3d, thick, .least = 0.0001, .tip = "Surfaces this many meters before or behind it still take its picture, and the picture leaves out what is this near; make it as high as waves" ),
		ROWS_FIELD ( lathe::flat_mirror_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::mist_3d > [ ] = {

		ROWS_FIELD ( lathe::mist_3d, shape, .names = rows_names < lathe::mist_3d_shape > ( ), .tip = "What the mist fills" ),
		ROWS_FIELD ( lathe::mist_3d, size, .least = 0.0, .tip = "Width, height and depth in meters" ),
		ROWS_FIELD ( lathe::mist_3d, color, .color = true, .tip = "What light becomes in it" ),
		ROWS_FIELD ( lathe::mist_3d, density, .least = 0.0, .most = 100.0, .tip = "How much of the view a meter of it takes" ),
		ROWS_FIELD ( lathe::mist_3d, soft, .least = 0.0, .tip = "Meters inside its edge over which it thickens" ),
		ROWS_FIELD ( lathe::mist_3d, uneven, .least = 0.0, .most = 1.0, .tip = "How far it breaks into puffs; 0 is even" ),
		ROWS_FIELD ( lathe::mist_3d, puffs, .least = 0.05, .most = 1000.0, .tip = "Meters from one puff to the next" ),
		ROWS_FIELD ( lathe::mist_3d, drift, .tip = "Meters a second the puffs move through it" ),
		ROWS_FIELD ( lathe::mist_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::bake_3d > [ ] = {

		ROWS_FIELD ( lathe::bake_3d, file, .asset = TYPES_ASSET_BAKED, .tip = "Where the light is kept, in the game's folder; Bake light names it" ),
		ROWS_FIELD ( lathe::bake_3d, texels, .least = 0.25, .most = 128.0, .tip = "Texels a meter of wall gets; twice as many take four times the memory and the time" ),
		ROWS_FIELD ( lathe::bake_3d, samples, .least = 1.0, .most = 16384.0, .tip = "Rays each texel looks along; more leave less grain" ),
		ROWS_FIELD ( lathe::bake_3d, bounces, .least = 1.0, .most = 32.0, .tip = "How often light goes on from thing to thing" ),
		ROWS_FIELD ( lathe::bake_3d, widest, .least = 64.0, .most = 8192.0, .tip = "The most texels a picture of the light may be across" ),
		ROWS_FIELD ( lathe::bake_3d, strength, .least = 0.0, .most = 8.0, .tip = "How bright the baked light is shown, 1 as it was worked out" ),
		ROWS_FIELD ( lathe::bake_3d, pages, .least = 1.0, .most = 16.0, .tip = "The most pictures the light may take; a scene that needs more gets fewer texels a meter" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::baked_3d > [ ] = {

		ROWS_FIELD ( lathe::baked_3d, finer, .least = 0.0625, .most = 16.0, .tip = "Texels it gets beside the rest, 2 for twice as many a meter" ),
		ROWS_FIELD ( lathe::baked_3d, slot, .least = -1.0, .tip = "Its place in the baked file, set by Bake light; -1 before" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::finish_3d > [ ] = {

		ROWS_FIELD ( lathe::finish_3d, paint, .asset = TYPES_ASSET_MATERIAL, .tip = "The material painted over the one the mesh or model has" ),
		ROWS_FIELD ( lathe::finish_3d, wear, .least = 0.0, .most = 1.0, .tip = "How much of the paint is gone, from 0 new to 1 bare" ),
		ROWS_FIELD ( lathe::finish_3d, seed, .tip = "Any number; another one places the paint and its specks another way" ),
		ROWS_FIELD ( lathe::finish_3d, detail, .least = 64.0, .most = 4096.0, .tip = "How many texels the finished pictures are across; twice as many take four times the memory" ),
		ROWS_FIELD ( lathe::finish_3d, sticker_rough, .least = 0.0, .most = 1.0, .tip = "0 for glossy stickers, 1 for paper ones" ),
		ROWS_FIELD ( lathe::finish_3d, sticker_1, .asset = TYPES_ASSET_PICTURE, .tip = "A picture stuck over the paint" ),
		ROWS_FIELD ( lathe::finish_3d, place_1, .tip = "Its middle across and down the item's picture, its size and its turn in degrees" ),
		ROWS_FIELD ( lathe::finish_3d, sticker_2, .asset = TYPES_ASSET_PICTURE, .tip = "A picture stuck over the paint" ),
		ROWS_FIELD ( lathe::finish_3d, place_2, .tip = "Its middle across and down the item's picture, its size and its turn in degrees" ),
		ROWS_FIELD ( lathe::finish_3d, sticker_3, .asset = TYPES_ASSET_PICTURE, .tip = "A picture stuck over the paint" ),
		ROWS_FIELD ( lathe::finish_3d, place_3, .tip = "Its middle across and down the item's picture, its size and its turn in degrees" ),
		ROWS_FIELD ( lathe::finish_3d, sticker_4, .asset = TYPES_ASSET_PICTURE, .tip = "A picture stuck over the paint" ),
		ROWS_FIELD ( lathe::finish_3d, place_4, .tip = "Its middle across and down the item's picture, its size and its turn in degrees" ),
		ROWS_FIELD ( lathe::finish_3d, scrape, .tip = "How much of each of the four stickers is scraped off, from 0 to 1" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::values_3d > [ ] = {

		ROWS_FIELD ( lathe::values_3d, name_1, .tip = "A number or color of the entity's material, such as rough, or one its code or graph names" ),
		ROWS_FIELD ( lathe::values_3d, value_1, .tip = "The number in x, or a color's red, green, blue and opacity" ),
		ROWS_FIELD ( lathe::values_3d, name_2, .tip = "A number or color of the entity's material, such as rough, or one its code or graph names" ),
		ROWS_FIELD ( lathe::values_3d, value_2, .tip = "The number in x, or a color's red, green, blue and opacity" ),
		ROWS_FIELD ( lathe::values_3d, name_3, .tip = "A number or color of the entity's material, such as rough, or one its code or graph names" ),
		ROWS_FIELD ( lathe::values_3d, value_3, .tip = "The number in x, or a color's red, green, blue and opacity" ),
		ROWS_FIELD ( lathe::values_3d, name_4, .tip = "A number or color of the entity's material, such as rough, or one its code or graph names" ),
		ROWS_FIELD ( lathe::values_3d, value_4, .tip = "The number in x, or a color's red, green, blue and opacity" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::shared_value > [ ] = {

		ROWS_FIELD ( lathe::shared_value, name, .tip = "The one word materials ask for it by" ),
		ROWS_FIELD ( lathe::shared_value, value, .tip = "The number in x, or a color's red, green, blue and opacity" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::focus_3d > [ ] = {

		ROWS_FIELD ( lathe::focus_3d, target, .tip = "An entity to keep in focus; with none, distance counts" ),
		ROWS_FIELD ( lathe::focus_3d, distance, .least = 0.05, .most = 100000.0, .tip = "Meters ahead of the camera where things are sharp" ),
		ROWS_FIELD ( lathe::focus_3d, blur, .least = 0.0, .most = 100.0, .tip = "Multiplies the blur a real lens would give; 0 is off" ),
		ROWS_FIELD ( lathe::focus_3d, most, .least = 0.0, .most = 0.1, .tip = "The widest a point may spread to each side, as a share of the picture's height" ),
		ROWS_FIELD ( lathe::focus_3d, blades, .least = 0.0, .most = 16.0, .tip = "Sides of the shape bright points spread into; below 3 it is round" ),
		ROWS_FIELD ( lathe::focus_3d, lens_samples, .least = 0.0, .most = 128.0, .tip = "Points of the lens the view is drawn from and averaged over, for films; below 2 the blur is worked out from one picture" ),
		ROWS_FIELD ( lathe::focus_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::motion_3d > [ ] = {

		ROWS_FIELD ( lathe::motion_3d, blur, .least = 0.0, .most = 16.0, .tip = "Multiplies how long the shutter of photo_3d is open; 0 is off" ),
		ROWS_FIELD ( lathe::motion_3d, camera, .least = 0.0, .most = 1.0, .tip = "How much of the camera's own motion blurs the view" ),
		ROWS_FIELD ( lathe::motion_3d, most, .least = 0.0, .most = 0.05, .tip = "The longest blur, as a share of the picture's height" ),
		ROWS_FIELD ( lathe::motion_3d, steps, .least = 4.0, .most = 64.0, .tip = "Places looked at along a blur; more is smoother and slower" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::detail_3d > [ ] = {

		ROWS_FIELD ( lathe::detail_3d, error, .least = 0.0, .most = 64.0, .tip = "Pixels the surface of a far model may be off before a finer level of it is drawn; 0 always draws every triangle" ),
		ROWS_FIELD ( lathe::detail_3d, fade, .least = 0.0, .most = 1.0, .tip = "How long one level fades into the next, as a share of the distance; 0 switches at once" ),
		ROWS_FIELD ( lathe::detail_3d, hide, .tip = "Leaves out what stands wholly behind solid boxes, which looks the same and takes less work" ),
		ROWS_FIELD ( lathe::detail_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::zone_3d > [ ] = {

		ROWS_FIELD ( lathe::zone_3d, shape, .names = rows_names < lathe::zone_3d_shape > ( ), .tip = "Where a camera must be to take on the looks of this entity's other components" ),
		ROWS_FIELD ( lathe::zone_3d, size, .least = 0.0, .tip = "Width, height and depth in meters; a ball is as wide as the first" ),
		ROWS_FIELD ( lathe::zone_3d, soft, .least = 0.0, .tip = "Meters outside the shape over which the look comes in" ),
		ROWS_FIELD ( lathe::zone_3d, share, .least = 0.0, .most = 1.0, .tip = "How much of the look is taken inside" ),
		ROWS_FIELD ( lathe::zone_3d, order, .tip = "Where zones overlap, the higher is laid over the lower" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::quality_3d > [ ] = {

		ROWS_FIELD ( lathe::quality_3d, level, .names = rows_names < lathe::quality_3d_level > ( ), .tip = "How much every camera spends; high draws all that is asked for, own follows the fields below, and device picks low, medium or high by the graphics card" ),
		ROWS_FIELD ( lathe::quality_3d, scale, .least = 0.25, .most = 1.0, .tip = "Own: multiplies the size each camera draws 3D at" ),
		ROWS_FIELD ( lathe::quality_3d, samples, .names = rows_names < lathe::post_3d_anti_aliasing > ( ), .tip = "Own: the most samples a pixel takes; temporal is left as it is" ),
		ROWS_FIELD ( lathe::quality_3d, shadows, .least = 0.0, .most = 1.0, .tip = "Own: share of the size of the sun's shadow pictures; 0 draws none" ),
		ROWS_FIELD ( lathe::quality_3d, detail, .least = 1.0, .most = 64.0, .tip = "Own: how many times further off the surface of a far model may be" ),
		ROWS_FIELD ( lathe::quality_3d, materials, .names = rows_names < lathe::quality_3d_materials > ( ), .tip = "Own: what a material's quality node and at.quality choose by" ),
		ROWS_FIELD ( lathe::quality_3d, creases, .tip = "Own: whether cameras darken creases" ),
		ROWS_FIELD ( lathe::quality_3d, mirrors, .tip = "Own: whether surfaces mirror what the camera sees" ),
		ROWS_FIELD ( lathe::quality_3d, focus, .tip = "Own: whether what is out of focus blurs" ),
		ROWS_FIELD ( lathe::quality_3d, motion, .tip = "Own: whether what moves blurs" ),
		ROWS_FIELD ( lathe::quality_3d, rays, .least = 0.0, .most = 1.0, .tip = "Own: the finest that mirrors and spilled light send rays; 0 sends none" ),
		ROWS_FIELD ( lathe::quality_3d, slanted, .least = 1.0, .most = 16.0, .tip = "Own: how many times a picture is read along a surface seen at a slant, in powers of two; 1 lets floors blur in the distance" ),
		ROWS_FIELD ( lathe::quality_3d, halve_world, .least = 0.0, .most = 4.0, .tip = "Own: how many times the pictures of the world, and those inside model files, are halved in size" ),
		ROWS_FIELD ( lathe::quality_3d, halve_character, .least = 0.0, .most = 4.0, .tip = "Own: how many times the pictures of characters are halved in size" ),
		ROWS_FIELD ( lathe::quality_3d, halve_weapon, .least = 0.0, .most = 4.0, .tip = "Own: how many times the pictures of weapons are halved in size" ),
		ROWS_FIELD ( lathe::quality_3d, halve_effect, .least = 0.0, .most = 4.0, .tip = "Own: how many times the pictures of effects are halved in size" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::quality_for > [ ] = {

		ROWS_FIELD ( lathe::quality_for, card, .names = rows_names < lathe::quality_for_card > ( ), .tip = "The kind of graphics card the quality level beside this is for: shared is part of the processor, own has its own memory" ),
		ROWS_FIELD ( lathe::quality_for, system, .names = rows_names < lathe::quality_for_system > ( ), .tip = "The system it is for" ),
		ROWS_FIELD ( lathe::quality_for, name, .tip = "Part of the name of the graphics cards it is for, in any case; empty is for all" ),
		ROWS_FIELD ( lathe::quality_for, memory_least, .least = 0.0, .most = 1024.0, .tip = "The least memory the graphics card has, in gigabytes; 0 asks for none" ),
		ROWS_FIELD ( lathe::quality_for, memory_most, .least = 0.0, .most = 1024.0, .tip = "The most memory the graphics card has, in gigabytes; 0 sets no limit" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::resolution_3d > [ ] = {

		ROWS_FIELD ( lathe::resolution_3d, scale, .least = 0.25, .most = 1.0, .tip = "Share of the picture's width and height that 3D is drawn at before it is enlarged; with a rate, the most of it" ),
		ROWS_FIELD ( lathe::resolution_3d, least, .least = 0.25, .most = 1.0, .tip = "The smallest share a rate may bring it down to" ),
		ROWS_FIELD ( lathe::resolution_3d, rate, .least = 0.0, .most = 1000.0, .tip = "Frames a second the graphics card should keep up with; the scale moves to hold it. 0 keeps the scale" ),
		ROWS_FIELD ( lathe::resolution_3d, sharp, .least = 0.0, .most = 1.0, .tip = "How much edges are sharpened when the picture is enlarged" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::crease_3d > [ ] = {

		ROWS_FIELD ( lathe::crease_3d, strength, .least = 0.0, .most = 4.0, .tip = "How much corners and creases darken in the light of the sky; 1 is what they really lose, 0 is off" ),
		ROWS_FIELD ( lathe::crease_3d, reach, .least = 0.01, .most = 100.0, .tip = "How far away things still take light from a point, or throw it there, in meters" ),
		ROWS_FIELD ( lathe::crease_3d, bounce, .least = 0.0, .most = 4.0, .tip = "How much light lit and glowing things throw on what is near them; 1 is what they really throw, 0 is off" ),
		ROWS_FIELD ( lathe::crease_3d, rays_reach, .least = 0.0, .most = 1000.0, .tip = "How far from the camera rays find what darkens a crease, also things it does not see, in meters; 0 sends none. Needs a graphics card that traces rays" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::mirror_3d > [ ] = {

		ROWS_FIELD ( lathe::mirror_3d, strength, .least = 0.0, .most = 1.0, .tip = "How much of the light of nearby things smooth surfaces mirror in place of the sky; 0 is off" ),
		ROWS_FIELD ( lathe::mirror_3d, reach, .least = 0.1, .most = 1000.0, .tip = "How far a surface looks for what it mirrors, in meters" ),
		ROWS_FIELD ( lathe::mirror_3d, thick, .least = 0.001, .most = 100.0, .tip = "How thick things are taken to be, in meters; the camera sees only their front" ),
		ROWS_FIELD ( lathe::mirror_3d, rough, .least = 0.05, .most = 1.0, .tip = "Surfaces rougher than this mirror only the sky" ),
		ROWS_FIELD ( lathe::mirror_3d, rays, .least = 0.0, .most = 1.0, .tip = "How finely rays look for what is mirrored, also behind the camera and around corners: 1 from every pixel, 0.5 from every other, 0 sends none. Needs a graphics card that traces rays" ),
		ROWS_FIELD ( lathe::mirror_3d, rays_reach, .least = 1.0, .most = 100000.0, .tip = "Things farther from the camera than this are left out of what rays meet, in meters" ),
		ROWS_FIELD ( lathe::mirror_3d, rays_rough, .least = 0.05, .most = 1.0, .tip = "Surfaces rougher than this send no rays" ),
		ROWS_FIELD ( lathe::mirror_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::spill_3d > [ ] = {

		ROWS_FIELD ( lathe::spill_3d, strength, .least = 0.0, .most = 4.0, .tip = "How much of the light that lit things and the open sky throw on a surface it takes; 1 is what they really throw, 0 is off" ),
		ROWS_FIELD ( lathe::spill_3d, rays, .least = 0.0, .most = 1.0, .tip = "How finely rays look for that light: 1 from every pixel, 0.5 from every other, 0 sends none. Works on every graphics card that runs compute steps" ),
		ROWS_FIELD ( lathe::spill_3d, reach, .least = 1.0, .most = 100000.0, .tip = "Things farther from the camera than this are left out of what rays meet, in meters" ),
		ROWS_FIELD ( lathe::spill_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::lens_3d > [ ] = {

		ROWS_FIELD ( lathe::lens_3d, bend, .least = -1.0, .most = 1.0, .tip = "Above 0 bulges the picture out, below pinches it in" ),
		ROWS_FIELD ( lathe::lens_3d, wide, .least = 0.0, .most = 1.0, .tip = "Keeps things near the sides of a wide view from stretching" ),
		ROWS_FIELD ( lathe::lens_3d, fringe, .least = 0.0, .most = 10.0, .tip = "Parts red and blue toward the edges" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::atmosphere_3d > [ ] = {

		ROWS_FIELD ( lathe::atmosphere_3d, blue, .least = 0.0, .most = 10.0, .tip = "How much clear air there is to scatter blue light; 1 is Earth's" ),
		ROWS_FIELD ( lathe::atmosphere_3d, haze, .least = 0.0, .most = 100.0, .tip = "How much dust and moisture hangs low in the air; 1 is a clear day" ),
		ROWS_FIELD ( lathe::atmosphere_3d, ozone, .least = 0.0, .most = 10.0, .tip = "How much ozone keeps the sky blue at dusk; 1 is Earth's" ),
		ROWS_FIELD ( lathe::atmosphere_3d, height, .tip = "Meters above the sea at which the world's zero height lies" ),
		ROWS_FIELD ( lathe::atmosphere_3d, tint, .tip = "Whether the sun light is dimmed and reddened by the air it comes through" ),
		ROWS_FIELD ( lathe::atmosphere_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::day_3d > [ ] = {

		ROWS_FIELD ( lathe::day_3d, year, .least = 1901.0, .most = 2099.0, .tip = "The year of the date" ),
		ROWS_FIELD ( lathe::day_3d, month, .least = 1.0, .most = 12.0, .tip = "The month of the date, from 1" ),
		ROWS_FIELD ( lathe::day_3d, day, .least = 1.0, .most = 31.0, .tip = "The day of the month" ),
		ROWS_FIELD ( lathe::day_3d, hour, .tip = "Hours on the clock when play starts; 13.5 is half past one" ),
		ROWS_FIELD ( lathe::day_3d, zone, .least = -14.0, .most = 14.0, .tip = "Hours the clock is ahead of UTC" ),
		ROWS_FIELD ( lathe::day_3d, latitude, .least = -90.0, .most = 90.0, .tip = "Degrees north of the equator" ),
		ROWS_FIELD ( lathe::day_3d, longitude, .least = -180.0, .most = 180.0, .tip = "Degrees east of Greenwich" ),
		ROWS_FIELD ( lathe::day_3d, north, .tip = "Degrees north is turned from -Z toward +X" ),
		ROWS_FIELD ( lathe::day_3d, pace, .tip = "Seconds on the clock in each second of play; 60 makes a day last 24 minutes" ),
		ROWS_FIELD ( lathe::day_3d, moonlight, .least = 0.0, .tip = "How strongly the full moon lights things, as a share of the sun" ),
		ROWS_FIELD ( lathe::day_3d, moon_size, .least = 0.0, .most = 20.0, .tip = "The moon's disc across, in degrees; 0 hides it" ),
		ROWS_FIELD ( lathe::day_3d, stars, .least = 0.0, .most = 100.0, .tip = "How bright the stars are" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::shaped_3d > [ ] = {

		ROWS_FIELD ( lathe::shaped_3d, color, .color = true, .tip = "The color of its surface, unless it has a material" ),
		ROWS_FIELD ( lathe::shaped_3d, metal, .least = 0.0, .most = 1.0, .tip = "How metallic it is" ),
		ROWS_FIELD ( lathe::shaped_3d, rough, .least = 0.0, .most = 1.0, .tip = "How rough it is" ),
		ROWS_FIELD ( lathe::shaped_3d, shadows, .tip = "Whether it casts shadows" ),
		ROWS_FIELD ( lathe::shaped_3d, smooth, .tip = "Whether triangles that share points are shaded as one bent surface when no normals are given" ),
		ROWS_FIELD ( lathe::shaped_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::shaped_3d, points ),
		ROWS_FIELD ( lathe::shaped_3d, normals ),
		ROWS_FIELD ( lathe::shaped_3d, across ),
		ROWS_FIELD ( lathe::shaped_3d, corners )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::line_3d > [ ] = {

		ROWS_FIELD ( lathe::line_3d, color, .color = true, .tip = "The color of its surface, unless it has a material" ),
		ROWS_FIELD ( lathe::line_3d, radius, .least = 0.0, .tip = "Meters from its middle to its surface" ),
		ROWS_FIELD ( lathe::line_3d, sag, .tip = "Meters the middle of each stretch hangs below a straight line, as a cable does" ),
		ROWS_FIELD ( lathe::line_3d, repeat, .least = 0.0, .tip = "Meters along it before a material's picture starts over; 0 keeps the picture square" ),
		ROWS_FIELD ( lathe::line_3d, metal, .least = 0.0, .most = 1.0, .tip = "How metallic it is" ),
		ROWS_FIELD ( lathe::line_3d, rough, .least = 0.0, .most = 1.0, .tip = "How rough it is" ),
		ROWS_FIELD ( lathe::line_3d, sides, .least = 3.0, .most = 64.0, .tip = "Flat sides around it; more look rounder up close" ),
		ROWS_FIELD ( lathe::line_3d, closed, .tip = "Whether it runs from its last point back to its first" ),
		ROWS_FIELD ( lathe::line_3d, smooth, .tip = "Whether it bends in a curve through its points instead of turning at each" ),
		ROWS_FIELD ( lathe::line_3d, shadows, .tip = "Whether it casts shadows" ),
		ROWS_FIELD ( lathe::line_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::line_3d, points )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::trail_3d > [ ] = {

		ROWS_FIELD ( lathe::trail_3d, color, .color = true, .tip = "The color where it is laid" ),
		ROWS_FIELD ( lathe::trail_3d, end_color, .color = true, .tip = "The color it fades to over its seconds" ),
		ROWS_FIELD ( lathe::trail_3d, width, .least = 0.0, .tip = "Meters across where it is laid" ),
		ROWS_FIELD ( lathe::trail_3d, end_width, .least = 0.0, .tip = "Meters across at its end" ),
		ROWS_FIELD ( lathe::trail_3d, seconds, .least = 0.0, .tip = "How long each part of it stays" ),
		ROWS_FIELD ( lathe::trail_3d, step, .least = 0.01, .tip = "Meters the entity moves between two of its corners" ),
		ROWS_FIELD ( lathe::trail_3d, bright, .least = 0.0, .tip = "Times its colors; above 1 it blooms" ),
		ROWS_FIELD ( lathe::trail_3d, on, .tip = "Whether it is being laid; what is laid already stays its seconds" ),
		ROWS_FIELD ( lathe::trail_3d, add, .tip = "Whether it adds its light to what is behind it, as fire does" ),
		ROWS_FIELD ( lathe::trail_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::trail_3d, picture, .asset = TYPES_ASSET_PICTURE, .tip = "A picture along it, its left side where it is laid" ),
		ROWS_FIELD ( lathe::trail_3d, state )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::sky_3d > [ ] = {

		ROWS_FIELD ( lathe::sky_3d, top, .color = true, .tip = "The color straight up" ),
		ROWS_FIELD ( lathe::sky_3d, horizon, .color = true, .tip = "The color at the horizon" ),
		ROWS_FIELD ( lathe::sky_3d, ground, .color = true, .tip = "The color straight down" ),
		ROWS_FIELD ( lathe::sky_3d, intensity, .tip = "How bright the three colors are" ),
		ROWS_FIELD ( lathe::sky_3d, sun_size, .least = 0.0, .most = 20.0, .tip = "The sun's disc across, in degrees; 0 hides it" ),
		ROWS_FIELD ( lathe::sky_3d, light, .tip = "How much of the sky lights surfaces" ),
		ROWS_FIELD ( lathe::sky_3d, turn, .tip = "Degrees the picture turns about the up axis" ),
		ROWS_FIELD ( lathe::sky_3d, nits, .tip = "Whether its intensity is the sky's brightness in nits, shown through the camera's photo_3d" ),
		ROWS_FIELD ( lathe::sky_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::sky_3d, picture, .asset = TYPES_ASSET_PICTURE, .tip = "A panorama to use in place of the three colors" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::sprite_3d > [ ] = {

		ROWS_FIELD ( lathe::sprite_3d, picture, .asset = TYPES_ASSET_PICTURE ),
		ROWS_FIELD ( lathe::sprite_3d, color, .color = true ),
		ROWS_FIELD ( lathe::sprite_3d, size, .tip = "The card's width and height, in meters" ),
		ROWS_FIELD ( lathe::sprite_3d, pivot, .tip = "The point of the picture on the entity's place: 0, 0 is the bottom left, 1, 1 the top right" ),
		ROWS_FIELD ( lathe::sprite_3d, facing, .names = rows_names < lathe::sprite_3d_facing > ( ), .tip = "Flat turns with the entity, camera faces the camera, upright turns only about the up axis" ),
		ROWS_FIELD ( lathe::sprite_3d, cutout, .least = 0.0, .most = 1.0, .tip = "Parts of the picture less opaque than this are cut away" ),
		ROWS_FIELD ( lathe::sprite_3d, shadows, .tip = "Whether the card casts shadows" ),
		ROWS_FIELD ( lathe::sprite_3d, smooth, .tip = "Off keeps the edges of pixel art hard" ),
		ROWS_FIELD ( lathe::sprite_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::particles_3d > [ ] = {

		ROWS_FIELD ( lathe::particles_3d, picture, .asset = TYPES_ASSET_PICTURE, .tip = "Each particle's picture; empty draws a soft round dot" ),
		ROWS_FIELD ( lathe::particles_3d, start, .color = true, .tip = "The color at birth" ),
		ROWS_FIELD ( lathe::particles_3d, end, .color = true, .tip = "The color at death" ),
		ROWS_FIELD ( lathe::particles_3d, size_start, .tip = "The size at birth, in meters" ),
		ROWS_FIELD ( lathe::particles_3d, size_end, .tip = "The size at death, in meters" ),
		ROWS_FIELD ( lathe::particles_3d, rate, .tip = "Particles born each second" ),
		ROWS_FIELD ( lathe::particles_3d, life, .tip = "Seconds each particle lives" ),
		ROWS_FIELD ( lathe::particles_3d, speed, .tip = "Meters a second they leave at" ),
		ROWS_FIELD ( lathe::particles_3d, spread, .tip = "Degrees around the entity's up side they leave within" ),
		ROWS_FIELD ( lathe::particles_3d, gravity, .tip = "How hard they are pulled down; below zero they rise" ),
		ROWS_FIELD ( lathe::particles_3d, blend, .names = rows_names < lathe::particles_3d_blend > ( ), .tip = "Add glows over what is behind, alpha covers it" ),
		ROWS_FIELD ( lathe::particles_3d, most, .least = 0.0, .most = 4096.0, .tip = "The most alive at once; the oldest go first" ),
		ROWS_FIELD ( lathe::particles_3d, playing ),
		ROWS_FIELD ( lathe::particles_3d, padding, .spare = true ),
		ROWS_FIELD ( lathe::particles_3d, color_over_life, .tip = "Multiplies the color from birth, at the left, to death, at the right" ),
		ROWS_FIELD ( lathe::particles_3d, wind, .least = 0.0, .most = 4.0, .tip = "How much of the scene's wind carries them: 1 for smoke and dust, 0 for none" )

	};

}