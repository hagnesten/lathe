#include "models/mtlx/steps/steps.h"
#include "models/mtlx/arithmetic/arithmetic.h"
#include "models/mtlx/blends/blends.h"
#include "models/mtlx/colors/colors.h"
#include "models/mtlx/patterns/patterns.h"
#include "models/mtlx/picturing/picturing.h"
#include "stock/strings/writer/writer.h"

constinit const models::mtlx_step_row models::mtlx_step_rows [ MTLX_STEPS ] = {
	{ "add", mtlx_twos },
	{ "subtract", mtlx_twos },
	{ "multiply", mtlx_twos },
	{ "divide", mtlx_twos },
	{ "power", mtlx_twos },
	{ "safepower", mtlx_twos },
	{ "min", mtlx_twos },
	{ "max", mtlx_twos },
	{ "floor", mtlx_ones },
	{ "fract", mtlx_ones },
	{ "absval", mtlx_ones },
	{ "sqrt", mtlx_ones },
	{ "sin", mtlx_waves },
	{ "cos", mtlx_waves },
	{ "tan", mtlx_waves },
	{ "ceil", mtlx_rounding },
	{ "round", mtlx_rounding },
	{ "sign", mtlx_rounding },
	{ "modulo", mtlx_rounding },
	{ "exp", mtlx_growing },
	{ "invert", mtlx_inverse },
	{ "clamp", mtlx_clamping },
	{ "trianglewave", mtlx_triangle },
	{ "mincomponent", mtlx_component },
	{ "maxcomponent", mtlx_component },
	{ "dotproduct", mtlx_dots },
	{ "crossproduct", mtlx_crossing },
	{ "normalize", mtlx_lengths },
	{ "magnitude", mtlx_lengths },
	{ "distance", mtlx_lengths },
	{ "rotate2d", mtlx_turning },
	{ "remap", mtlx_remapping },
	{ "range", mtlx_remapping },
	{ "smoothstep", mtlx_easing },
	{ "contrast", mtlx_contrast },
	{ "luminance", mtlx_gray },
	{ "saturate", mtlx_gray },
	{ "rgbtohsv", mtlx_hues },
	{ "hsvtorgb", mtlx_hues },
	{ "hsvadjust", mtlx_hues },
	{ "mix", mtlx_mixing },
	{ "plus", mtlx_blending },
	{ "minus", mtlx_blending },
	{ "difference", mtlx_blending },
	{ "burn", mtlx_blending },
	{ "dodge", mtlx_blending },
	{ "screen", mtlx_blending },
	{ "overlay", mtlx_blending },
	{ "inside", mtlx_masking },
	{ "outside", mtlx_masking },
	{ "premult", mtlx_masking },
	{ "unpremult", mtlx_masking },
	{ "in", mtlx_covering },
	{ "out", mtlx_covering },
	{ "over", mtlx_covering },
	{ "mask", mtlx_covering },
	{ "matte", mtlx_covering },
	{ "disjointover", mtlx_covering },
	{ "ifgreater", mtlx_choosing },
	{ "ifgreatereq", mtlx_choosing },
	{ "ifequal", mtlx_choosing },
	{ "switch", mtlx_picking },
	{ "extract", mtlx_extracting },
	{ "separate2", mtlx_separating },
	{ "separate3", mtlx_separating },
	{ "separate4", mtlx_separating },
	{ "combine2", mtlx_combining },
	{ "combine3", mtlx_combining },
	{ "combine4", mtlx_combining },
	{ "convert", mtlx_converting },
	{ "swizzle", mtlx_swizzling },
	{ "dot", mtlx_passing },
	{ "constant", mtlx_passing },
	{ "image", mtlx_picture },
	{ "tiledimage", mtlx_picture },
	{ "hextiledimage", mtlx_picture },
	{ "gltf_image", mtlx_picture },
	{ "gltf_colorimage", mtlx_picture },
	{ "UsdUVTexture", mtlx_picture },
	{ "gltf_normalmap", mtlx_picture },
	{ "normalmap", mtlx_bumps },
	{ "place2d", mtlx_placing },
	{ "UsdTransform2d", mtlx_placing },
	{ "texcoord", mtlx_places },
	{ "UsdPrimvarReader", mtlx_places },
	{ "position", mtlx_places },
	{ "normal", mtlx_places },
	{ "viewdirection", mtlx_places },
	{ "time", mtlx_places },
	{ "geomcolor", mtlx_places },
	{ "ramplr", mtlx_ramps },
	{ "ramptb", mtlx_ramps },
	{ "splitlr", mtlx_ramps },
	{ "splittb", mtlx_ramps },
	{ "ramp4", mtlx_ramps },
	{ "checkerboard", mtlx_checks },
	{ "noise2d", mtlx_noises },
	{ "noise3d", mtlx_noises },
	{ "fractal2d", mtlx_noises },
	{ "fractal3d", mtlx_noises },
	{ "cellnoise2d", mtlx_noises },
	{ "cellnoise3d", mtlx_noises },
	{ "worleynoise2d", mtlx_noises },
	{ "worleynoise3d", mtlx_noises },
	{ "unifiednoise2d", mtlx_noises },
	{ "unifiednoise3d", mtlx_noises }
};

models::mtlx_value models::mtlx_step_value ( mtlx_weave& weave, int32_t frame, const mtlx_node& of, const stock::text& output ) {

	mtlx_call at = { weave, frame, of, output };

	for ( const mtlx_step_row& one : mtlx_step_rows )
		if ( of.kind == one.kind )
			return one.run ( at );

	return mtlx_missing ( at );

}

models::mtlx_value models::mtlx_in ( const mtlx_call& at, const char* name, float usual ) {

	return mtlx_ask ( at.weave, at.frame, at.of, name, mtlx_number ( usual ) );

}

models::mtlx_value models::mtlx_in ( const mtlx_call& at, const char* name, const mtlx_value& usual ) {

	return mtlx_ask ( at.weave, at.frame, at.of, name, usual );

}

models::mtlx_value models::mtlx_missing ( const mtlx_call& at ) {

	const char* names [ ] = { "in", "in1", "bg", "default", "fallback" };
	int32_t count = mtlx_width ( at.of.type );

	mtlx_note ( at.weave, "a graph has no node like ", at.of.kind, "; what goes into it is used as it is" );

	for ( const char* one : names )
		if ( mtlx_input_find ( at.of.inputs, one ) )
			return mtlx_sized ( at.weave, mtlx_in ( at, one ), count );

	return mtlx_sized ( at.weave, mtlx_number ( 0.0f ), count );

}

bool models::mtlx_kind_is ( const mtlx_call& at, const char* kind ) {

	return at.of.kind == kind;

}