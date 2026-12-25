#include "models/wires/kinds/kinds.h"
#include "stock/strings/text/text.h"

constinit const char* const models::wire_group_names [ static_cast < int32_t > ( wire_group::COUNT ) ] = { "Surface", "Values", "Pictures", "Places", "Math", "Shaping", "Vectors", "Patterns", "Parts", "Filter", "Live picture" };

constinit const models::wire_kind models::wire_kinds [ WIRE_KINDS ] = {
	{ "surface", "Surface", wire_group::SURFACE, "What the material is in the end; anything left alone keeps the material's own value", wire_setting::NONE, { { "color", 3 }, { "opacity", 1 }, { "metal", 1 }, { "rough", 1 }, { "bump", 3 }, { "glow", 3 }, { "shade", 1 }, { "coat", 1 }, { "coat_rough", 1 }, { "cloth", 3 }, { "cloth_rough", 1 }, { "through", 3 }, { "soft", 3 }, { "soft_depth", 1 }, { "soft_spread", 1 }, { "stretch", 1 }, { "stretch_turn", 1 }, { "hair", 1 }, { "hair_lift", 1 } }, { }, nullptr, nullptr, wire_use::MATERIAL },
	{ "start", "Start", wire_group::SURFACE, "What the material's own fields and pictures say", wire_setting::NONE, { }, { { "color", 4, "made.color" }, { "metal", 1, "made.metal" }, { "rough", 1, "made.rough" }, { "bump", 3, "made.bump" }, { "glow", 3, "made.glow" }, { "shade", 1, "made.shade" } }, nullptr, nullptr, wire_use::MATERIAL },
	{ "number", "Number", wire_group::VALUES, "One number; with a name, each material can set its own", wire_setting::NUMBER, { }, { { "value", 1, "{value}" } } },
	{ "numbers", "Numbers", wire_group::VALUES, "One to four numbers; with a name, each material can set its own", wire_setting::NUMBERS, { }, { { "value", WIRE_ANY, "{value}" } } },
	{ "color", "Color", wire_group::VALUES, "A color; with a name, each material can set its own", wire_setting::COLOR, { }, { { "color", 4, "{value}" } } },
	{ "picture", "Picture", wire_group::PICTURES, "The colors of a picture", wire_setting::PICTURE, { { "uv", 2, 0.0f, "at.uv" } }, { { "color", 4, "{r}" }, { "red", 1, "{r}.r" }, { "green", 1, "{r}.g" }, { "blue", 1, "{r}.b" }, { "alpha", 1, "{r}.a" } }, "float4 {r} = sample{by} ( {picture}, mesh_picture_filter, {uv}, {steps} );", nullptr, wire_use::MATERIAL },
	{ "data", "Data picture", wire_group::PICTURES, "The numbers of a picture that is not color, such as a mask or a height", wire_setting::DATA, { { "uv", 2, 0.0f, "at.uv" } }, { { "red", 1, "{r}.r" }, { "green", 1, "{r}.g" }, { "blue", 1, "{r}.b" }, { "alpha", 1, "{r}.a" }, { "all", 4, "{r}" } }, "float4 {r} = sample{by} ( {picture}, mesh_picture_filter, {uv}, {steps} );", nullptr, wire_use::MATERIAL },
	{ "bumps", "Bump picture", wire_group::PICTURES, "A normal map, as the direction the surface faces", wire_setting::DATA, { { "uv", 2, 0.0f, "at.uv" }, { "strength", 1, 1.0f } }, { { "bump", 3, "{r}" } }, "float3 {r} = sample{by} ( {picture}, mesh_picture_filter, {uv}, {steps} ).xyz * 2.0 - 1.0;\n\t{r} = normalize ( float3 ( {r}.xy * {strength}, {r}.z ) );", nullptr, wire_use::MATERIAL },
	{ "deepen", "Deepen", wire_group::PICTURES, "Moves the picture's place as if a height picture, white high and black low, were carved this many meters into the surface", wire_setting::DATA, { { "uv", 2, 0.0f, "at.uv" }, { "depth", 1, 0.05f } }, { { "uv", 2, "{r}" }, { "height", 1, "{r}_high" } }, "float2 {r} = {uv};\n\tfloat {r}_high = 1.0;\n\tfloat2 {r}_right = ddx ( {uv} );\n\tfloat2 {r}_down = ddy ( {uv} );\n\t{\n\t\tfloat3 along = ddx ( at.world );\n\t\tfloat3 down = ddy ( at.world );\n\t\tfloat facing = max ( dot ( at.normal, at.toward_eye ), 0.05 );\n\t\tfloat3 lean = ( at.toward_eye - at.normal * dot ( at.normal, at.toward_eye ) ) * ( {depth} / facing );\n\t\tfloat aa = dot ( along, along );\n\t\tfloat ab = dot ( along, down );\n\t\tfloat bb = dot ( down, down );\n\t\tfloat la = dot ( lean, along );\n\t\tfloat lb = dot ( lean, down );\n\t\tfloat under = max ( aa * bb - ab * ab, 0.000000000001 );\n\t\tfloat2 whole = {r}_right * ( ( la * bb - lb * ab ) / under ) + {r}_down * ( ( lb * aa - la * ab ) / under );\n\t\tfloat before = 1.0;\n\t\tfloat before_high = 1.0;\n\t\tfor ( int i = 0; i <= 24; i++ ) {\n\t\t\tfloat level = 1.0 - float ( i ) / 24.0;\n\t\t\tfloat2 there = {uv} - whole * ( 1.0 - level );\n\t\t\tfloat high = sample_grad ( {picture}, mesh_picture_filter, there, {r}_right, {r}_down ).r;\n\t\t\tif ( high >= level ) {\n\t\t\t\tfloat share = i == 0 ? 0.0 : saturate ( ( before - before_high ) / max ( before - before_high + high - level, 0.0001 ) );\n\t\t\t\t{r}_high = lerp ( before, level, share );\n\t\t\t\tbreak;\n\t\t\t}\n\t\t\tbefore = level;\n\t\t\tbefore_high = high;\n\t\t\t{r}_high = level;\n\t\t}\n\t\t{r} = {uv} - whole * ( 1.0 - {r}_high );\n\t}", nullptr, wire_use::MATERIAL },
	{ "place", "Place", wire_group::PLACES, "Where the pixel is and which way it faces", wire_setting::NONE, { }, { { "uv", 2, "at.uv" }, { "world", 3, "at.world" }, { "normal", 3, "at.normal" }, { "toward_eye", 3, "at.toward_eye" } }, nullptr, nullptr, wire_use::MATERIAL },
	{ "time", "Time", wire_group::PLACES, "The seconds the game has run", wire_setting::NONE, { }, { { "seconds", 1, "at.time" } } },
	{ "own", "Own numbers", wire_group::PLACES, "The four numbers of the entity", wire_setting::NONE, { }, { { "x", 1, "at.own.x" }, { "y", 1, "at.own.y" }, { "z", 1, "at.own.z" }, { "w", 1, "at.own.w" }, { "all", 4, "at.own" } } },
	{ "tint", "Point color", wire_group::PLACES, "The color kept in the model's points, white where it has none", wire_setting::NONE, { }, { { "color", 3, "at.tint.rgb" }, { "r", 1, "at.tint.r" }, { "g", 1, "at.tint.g" }, { "b", 1, "at.tint.b" }, { "a", 1, "at.tint.a" } }, nullptr, nullptr, wire_use::MATERIAL },
	{ "move", "Move", wire_group::PLACES, "Repeats and shifts a picture's place", wire_setting::NONE, { { "uv", 2, 0.0f, "at.uv" }, { "repeat", 2, 1.0f }, { "shift", 2 } }, { { "uv", 2, "{uv} * {repeat} + {shift}" } } },
	{ "turn", "Turn", wire_group::PLACES, "Turns a picture's place about its middle, in degrees", wire_setting::NONE, { { "uv", 2, 0.0f, "at.uv" }, { "degrees", 1 } }, { { "uv", 2, "float2 ( {r}.x * {r}_by.x - {r}.y * {r}_by.y, {r}.x * {r}_by.y + {r}.y * {r}_by.x ) + 0.5" } }, "float2 {r} = {uv} - 0.5;\n\tfloat2 {r}_by = float2 ( cos ( {degrees} * 0.0174532925 ), sin ( {degrees} * 0.0174532925 ) );" },
	{ "add", "Add", wire_group::MATH, "a and b together", wire_setting::NONE, { { "a" }, { "b" } }, { { "sum", WIRE_ANY, "{a} + {b}" } } },
	{ "take", "Take away", wire_group::MATH, "a without b", wire_setting::NONE, { { "a" }, { "b" } }, { { "rest", WIRE_ANY, "{a} - {b}" } } },
	{ "times", "Multiply", wire_group::MATH, "a times b", wire_setting::NONE, { { "a", WIRE_ANY, 1.0f }, { "b", WIRE_ANY, 1.0f } }, { { "product", WIRE_ANY, "{a} * {b}" } } },
	{ "over", "Divide", wire_group::MATH, "a by b, and 0 where b is 0", wire_setting::NONE, { { "a", WIRE_ANY, 1.0f }, { "b", WIRE_ANY, 1.0f } }, { { "share", WIRE_ANY, "select ( {b} == {w} ( 0.0 ), {w} ( 0.0 ), {a} / select ( {b} == {w} ( 0.0 ), {w} ( 1.0 ), {b} ) )" } } },
	{ "power", "Power", wire_group::MATH, "a to the power of b, with a held at 0 or more", wire_setting::NONE, { { "a", WIRE_ANY, 1.0f }, { "b", WIRE_ANY, 1.0f } }, { { "power", WIRE_ANY, "pow ( max ( {a}, {w} ( 0.0 ) ), {b} )" } } },
	{ "least", "Smaller", wire_group::MATH, "The smaller of two", wire_setting::NONE, { { "a" }, { "b" } }, { { "least", WIRE_ANY, "min ( {a}, {b} )" } } },
	{ "most", "Larger", wire_group::MATH, "The larger of two", wire_setting::NONE, { { "a" }, { "b" } }, { { "most", WIRE_ANY, "max ( {a}, {b} )" } } },
	{ "whole", "Whole part", wire_group::MATH, "The whole number at or below", wire_setting::NONE, { { "a" } }, { { "whole", WIRE_ANY, "floor ( {a} )" } } },
	{ "left", "Rest of a whole", wire_group::MATH, "What is above the whole number, from 0 to just under 1", wire_setting::NONE, { { "a" } }, { { "left", WIRE_ANY, "fract ( {a} )" } } },
	{ "size", "Without sign", wire_group::MATH, "The size of a number, never below 0", wire_setting::NONE, { { "a" } }, { { "size", WIRE_ANY, "abs ( {a} )" } } },
	{ "root", "Square root", wire_group::MATH, "The square root, and 0 below 0", wire_setting::NONE, { { "a" } }, { { "root", WIRE_ANY, "sqrt ( max ( {a}, {w} ( 0.0 ) ) )" } } },
	{ "sine", "Sine", wire_group::MATH, "A wave from -1 to 1 that repeats every 1", wire_setting::NONE, { { "a" } }, { { "wave", WIRE_ANY, "sin ( {a} * 6.2831853 )" } } },
	{ "cosine", "Cosine", wire_group::MATH, "The same wave a quarter ahead", wire_setting::NONE, { { "a" } }, { { "wave", WIRE_ANY, "cos ( {a} * 6.2831853 )" } } },
	{ "mix", "Mix", wire_group::SHAPING, "From a to b by a share from 0 to 1", wire_setting::NONE, { { "a" }, { "b", WIRE_ANY, 1.0f }, { "share", 1, 0.5f } }, { { "mixed", WIRE_ANY, "lerp ( {a}, {b}, {share} )" } } },
	{ "invert", "Invert", wire_group::SHAPING, "1 without a", wire_setting::NONE, { { "a" } }, { { "inverse", WIRE_ANY, "{w} ( 1.0 ) - {a}" } } },
	{ "hold", "Hold between", wire_group::SHAPING, "Never below least or above most", wire_setting::NONE, { { "a" }, { "least", 1 }, { "most", 1, 1.0f } }, { { "held", WIRE_ANY, "clamp ( {a}, {w} ( {least} ), {w} ( {most} ) )" } } },
	{ "range", "Range", wire_group::SHAPING, "Stretches the numbers from low to high onto 0 to 1, and holds the rest there", wire_setting::NONE, { { "a" }, { "low", 1 }, { "high", 1, 1.0f } }, { { "share", WIRE_ANY, "saturate ( ( {a} - {w} ( {low} ) ) / ( abs ( {high} - {low} ) < 0.000001 ? 0.000001 : {high} - {low} ) )" } } },
	{ "ease", "Ease", wire_group::SHAPING, "As range, with a soft start and end", wire_setting::NONE, { { "a" }, { "low", 1 }, { "high", 1, 1.0f } }, { { "share", WIRE_ANY, "{r} * {r} * ( {w} ( 3.0 ) - {r} * 2.0 )" } }, "{w} {r} = saturate ( ( {a} - {w} ( {low} ) ) / ( abs ( {high} - {low} ) < 0.000001 ? 0.000001 : {high} - {low} ) );" },
	{ "above", "Above", wire_group::SHAPING, "1 where a is at or above the edge and 0 elsewhere", wire_setting::NONE, { { "a" }, { "edge", 1, 0.5f } }, { { "above", WIRE_ANY, "step ( {w} ( {edge} ), {a} )" } } },
	{ "quality", "Quality", wire_group::SHAPING, "Another way of doing it for each quality level, of which only one is worked out; one left alone takes the next better", wire_setting::LEVELS, { { "low" }, { "medium" }, { "high" } }, { { "result" } } },
	{ "gray", "Gray", wire_group::SHAPING, "How bright a color is to the eye", wire_setting::NONE, { { "color", 3 } }, { { "gray", 1, "dot ( {color}, float3 ( 0.2126, 0.7152, 0.0722 ) )" } } },
	{ "vivid", "Vivid", wire_group::SHAPING, "0 makes a color gray, 1 keeps it and more makes it stronger", wire_setting::NONE, { { "color", 3 }, { "amount", 1, 1.0f } }, { { "color", 3, "max ( lerp ( float3 ( dot ( {color}, float3 ( 0.2126, 0.7152, 0.0722 ) ) ), {color}, {amount} ), float3 ( 0.0 ) )" } } },
	{ "split", "Split", wire_group::VECTORS, "The numbers of a color or a place one by one", wire_setting::NONE, { { "all", 4 } }, { { "x", 1, "{r}.x" }, { "y", 1, "{r}.y" }, { "z", 1, "{r}.z" }, { "w", 1, "{r}.w" } }, "float4 {r} = {all};" },
	{ "join", "Join", wire_group::VECTORS, "Up to four numbers as one", wire_setting::NONE, { { "x", 1 }, { "y", 1 }, { "z", 1 }, { "w", 1, 1.0f } }, { { "all", 4, "float4 ( {x}, {y}, {z}, {w} )" }, { "three", 3, "float3 ( {x}, {y}, {z} )" }, { "two", 2, "float2 ( {x}, {y} )" } } },
	{ "dot", "Dot", wire_group::VECTORS, "How far two directions agree, from -1 to 1", wire_setting::NONE, { { "a", 3 }, { "b", 3 } }, { { "agree", 1, "dot ( {a}, {b} )" } } },
	{ "cross", "Cross", wire_group::VECTORS, "The direction square to both", wire_setting::NONE, { { "a", 3 }, { "b", 3 } }, { { "square", 3, "cross ( {a}, {b} )" } } },
	{ "unit", "Unit", wire_group::VECTORS, "The same direction at a length of 1", wire_setting::NONE, { { "a", 3, 0.0f, "float3 ( 0.0, 0.0, 1.0 )" } }, { { "unit", 3, "{a} / max ( length ( {a} ), 0.000001 )" } } },
	{ "length", "Length", wire_group::VECTORS, "How long it is", wire_setting::NONE, { { "a", 3 } }, { { "length", 1, "length ( {a} )" } } },
	{ "apart", "Distance", wire_group::VECTORS, "How far apart two places are", wire_setting::NONE, { { "a", 3 }, { "b", 3 } }, { { "apart", 1, "distance ( {a}, {b} )" } } },
	{ "rim", "Rim", wire_group::VECTORS, "0 where the surface faces the eye and 1 at its edge", wire_setting::NONE, { { "sharpness", 1, 3.0f } }, { { "rim", 1, "pow ( saturate ( 1.0 - dot ( at.normal, at.toward_eye ) ), max ( {sharpness}, 0.01 ) )" } }, nullptr, nullptr, wire_use::MATERIAL },
	{ "noise", "Noise", wire_group::PATTERNS, "Soft random patches in space, from 0 to 1, about this many meters across", wire_setting::NONE, { { "place", 3, 0.0f, "at.world" }, { "size", 1, 1.0f }, { "detail", 1, 1.0f } }, { { "noise", 1, "wires_noise ( {place} / max ( {size}, 0.0001 ), {detail} )" } }, nullptr, "noise" },
	{ "cells", "Cells", wire_group::PATTERNS, "Cells like stones or scales: how far it is to the nearest middle, how far to the edge, and a random number for each", wire_setting::NONE, { { "place", 3, 0.0f, "at.world" }, { "size", 1, 1.0f } }, { { "middle", 1, "{r}.x" }, { "edge", 1, "{r}.y" }, { "each", 1, "{r}.z" } }, "float3 {r} = wires_cells ( {place} / max ( {size}, 0.0001 ) );", "cells" },
	{ "checks", "Checks", wire_group::PATTERNS, "Squares of 0 and 1", wire_setting::NONE, { { "uv", 2, 0.0f, "at.uv" }, { "count", 1, 8.0f } }, { { "check", 1, "fract ( ( floor ( {uv}.x * {count} ) + floor ( {uv}.y * {count} ) ) * 0.5 ) * 2.0" } } },
	{ "bricks", "Bricks", wire_group::PATTERNS, "1 on a brick and 0 in the gap, with a random number for each brick", wire_setting::NONE, { { "uv", 2, 0.0f, "at.uv" }, { "across", 1, 4.0f }, { "down", 1, 8.0f }, { "gap", 1, 0.05f } }, { { "brick", 1, "{r}_in.x > {gap} * {across} / max ( {down}, 0.0001 ) && {r}_in.y > {gap} ? 1.0 : 0.0" }, { "each", 1, "fract ( sin ( dot ( floor ( {r} ), float2 ( 12.9898, 78.233 ) ) ) * 437.5453 )" } }, "float2 {r} = {uv} * float2 ( {across}, {down} );\n\t{r}.x += fract ( floor ( {r}.y ) * 0.5 );\n\tfloat2 {r}_in = fract ( {r} );" },
	{ "band", "Bands", wire_group::PATTERNS, "Soft stripes from 0 to 1 along a number", wire_setting::NONE, { { "a", 1 }, { "count", 1, 8.0f } }, { { "band", 1, "0.5 - 0.5 * cos ( {a} * {count} * 6.2831853 )" } } },
	{ "formula", "Formula", wire_group::PARTS, "A sum you type, such as a * sin ( b ); each name in it is an input", wire_setting::FORMULA },
	{ "function", "Function", wire_group::PARTS, "A function in a .shade file, with what it takes as inputs", wire_setting::FUNCTION },
	{ "part", "Part", wire_group::PARTS, "Another graph used as one node, with its own inputs and outputs", wire_setting::FILE },
	{ "input", "Input", wire_group::PARTS, "What this graph is given when another uses it", wire_setting::SOCKET, { }, { { "value", WIRE_ANY, "{value}" } } },
	{ "output", "Output", wire_group::PARTS, "What this graph gives back when another uses it", wire_setting::SOCKET, { { "value" } } },
	{ "filter", "Filter", wire_group::FILTER, "What the picture becomes; a graph with this node is the file of a filter_3d", wire_setting::NONE, { { "color", 3 } }, { }, nullptr, nullptr, wire_use::FILTER },
	{ "seen", "Picture so far", wire_group::FILTER, "The color of what the camera shows, here or at another place", wire_setting::NONE, { { "uv", 2, 0.0f, "at.uv" } }, { { "color", 3, "color_at ( {uv} )" } }, nullptr, nullptr, wire_use::FILTER },
	{ "screen", "Screen", wire_group::FILTER, "Where the pixel is, from 0 at the top left to 1, and how many pixels the picture has", wire_setting::NONE, { }, { { "uv", 2, "at.uv" }, { "size", 2, "at.size" } }, nullptr, nullptr, wire_use::FILTER },
	{ "ahead", "Distance ahead", wire_group::FILTER, "How many meters in front of the camera the solid surface is", wire_setting::NONE, { { "uv", 2, 0.0f, "at.uv" } }, { { "meters", 1, "distance_at ( {uv} )" } }, nullptr, nullptr, wire_use::FILTER },
	{ "marked", "Marked", wire_group::FILTER, "The number of the nearest thing with a mark_3d, hidden or not, and how far it is", wire_setting::NONE, { { "uv", 2, 0.0f, "at.uv" } }, { { "number", 1, "float ( mark_at ( {uv} ) )" }, { "meters", 1, "mark_distance_at ( {uv} )" } }, nullptr, nullptr, wire_use::FILTER },
	{ "carried", "Filter's picture", wire_group::FILTER, "The picture the filter_3d names", wire_setting::NONE, { { "uv", 2, 0.0f, "at.uv" } }, { { "color", 4, "{r}" }, { "red", 1, "{r}.r" }, { "green", 1, "{r}.g" }, { "blue", 1, "{r}.b" }, { "alpha", 1, "{r}.a" } }, "float4 {r} = picture_at ( {uv} );", nullptr, wire_use::FILTER },
	{ "live", "Live picture", wire_group::LIVE, "What the picture holds next; a graph with this node is the file of a live_picture", wire_setting::NONE, { { "color", 3 }, { "alpha", 1 } }, { }, nullptr, nullptr, wire_use::LIVE },
	{ "before", "What it held", wire_group::LIVE, "What the picture held a step ago, here or this many pixels to the right and down; nothing at the first step", wire_setting::NONE, { { "away", 2 } }, { { "color", 4, "{r}" }, { "red", 1, "{r}.r" }, { "green", 1, "{r}.g" }, { "blue", 1, "{r}.b" }, { "alpha", 1, "{r}.a" } }, "float4 {r} = before_at ( at.cell + int2 ( floor ( {away} + float2 ( 0.5 ) ) ) );", nullptr, wire_use::LIVE },
	{ "spot", "Spot", wire_group::LIVE, "Where in the picture the pixel is, from 0 at the top left to 1, how many pixels it has, and 1 at the first step only", wire_setting::NONE, { }, { { "uv", 2, "at.uv" }, { "size", 2, "float2 ( at.size )" }, { "first", 1, "( at.count == 0u ? 1.0 : 0.0 )" } }, nullptr, nullptr, wire_use::LIVE }
};

constinit const char* const models::wire_noise_source =
	"float wires_chance ( float3 at ) {\n"
	"\tfloat3 p = fract ( at * float3 ( 0.1031, 0.1030, 0.0973 ) );\n"
	"\tp += dot ( p, p.yzx + 33.33 );\n"
	"\treturn fract ( ( p.x + p.y ) * p.z );\n"
	"}\n"
	"\n"
	"float wires_patch ( float3 at ) {\n"
	"\tfloat3 i = floor ( at );\n"
	"\tfloat3 f = at - i;\n"
	"\tf = f * f * ( float3 ( 3.0 ) - f * 2.0 );\n"
	"\tfloat low = lerp ( lerp ( wires_chance ( i ), wires_chance ( i + float3 ( 1, 0, 0 ) ), f.x ), lerp ( wires_chance ( i + float3 ( 0, 1, 0 ) ), wires_chance ( i + float3 ( 1, 1, 0 ) ), f.x ), f.y );\n"
	"\tfloat high = lerp ( lerp ( wires_chance ( i + float3 ( 0, 0, 1 ) ), wires_chance ( i + float3 ( 1, 0, 1 ) ), f.x ), lerp ( wires_chance ( i + float3 ( 0, 1, 1 ) ), wires_chance ( i + float3 ( 1, 1, 1 ) ), f.x ), f.y );\n"
	"\treturn lerp ( low, high, f.z );\n"
	"}\n"
	"\n"
	"float wires_noise ( float3 at, float detail ) {\n"
	"\tfloat sum = 0;\n"
	"\tfloat whole = 0;\n"
	"\tfloat share = 1;\n"
	"\tint count = int ( clamp ( detail, 1.0, 6.0 ) );\n"
	"\tfor ( int i = 0; i < count; i++ ) {\n"
	"\t\tsum += wires_patch ( at ) * share;\n"
	"\t\twhole += share;\n"
	"\t\tshare *= 0.5;\n"
	"\t\tat = at * 2.0 + float3 ( 17.0, 31.0, 47.0 );\n"
	"\t}\n"
	"\treturn sum / whole;\n"
	"}\n"
	"\n";

constinit const char* const models::wire_cells_source =
	"float3 wires_cell ( float3 at ) {\n"
	"\tfloat3 p = fract ( at * float3 ( 0.1031, 0.1030, 0.0973 ) );\n"
	"\tp += dot ( p, p.yxz + 33.33 );\n"
	"\treturn fract ( ( p.xxy + p.yxx ) * p.zyx );\n"
	"}\n"
	"\n"
	"float3 wires_cells ( float3 at ) {\n"
	"\tfloat3 i = floor ( at );\n"
	"\tfloat near = 8.0;\n"
	"\tfloat next = 8.0;\n"
	"\tfloat each = 0;\n"
	"\tfor ( int z = -1; z <= 1; z++ ) {\n"
	"\t\tfor ( int y = -1; y <= 1; y++ ) {\n"
	"\t\t\tfor ( int x = -1; x <= 1; x++ ) {\n"
	"\t\t\t\tfloat3 cell = i + float3 ( float ( x ), float ( y ), float ( z ) );\n"
	"\t\t\t\tfloat3 middle = wires_cell ( cell );\n"
	"\t\t\t\tfloat away = distance ( cell + middle, at );\n"
	"\t\t\t\tif ( away < near ) {\n"
	"\t\t\t\t\tnext = near;\n"
	"\t\t\t\t\tnear = away;\n"
	"\t\t\t\t\teach = middle.x;\n"
	"\t\t\t\t} else if ( away < next ) {\n"
	"\t\t\t\t\tnext = away;\n"
	"\t\t\t\t}\n"
	"\t\t\t}\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn float3 ( near, next - near, each );\n"
	"}\n"
	"\n";

const models::wire_kind* models::kinds_find ( const char* name ) {

	stock::text wanted ( name );

	for ( const wire_kind& one : wire_kinds )
		if ( wanted == one.name )
			return &one;

	return nullptr;

}

bool models::kinds_ends ( const char* name ) {

	return kinds_use ( name ) != wire_use::ANY;

}

const char* models::kinds_end ( wire_use use ) {

	if ( use == wire_use::FILTER )
		return "filter";

	return use == wire_use::LIVE ? "live" : "surface";

}

models::wire_use models::kinds_use ( const char* end ) {

	const wire_use uses [ ] = { wire_use::MATERIAL, wire_use::FILTER, wire_use::LIVE };
	stock::text name ( end );

	for ( wire_use one : uses )
		if ( name == kinds_end ( one ) )
			return one;

	return wire_use::ANY;

}

const models::wire_input* models::kinds_input ( const wire_kind& of, const char* name ) {

	stock::text wanted ( name );

	for ( int32_t i = 0; i < kinds_inputs ( of ); i++ )
		if ( wanted == of.inputs [ i ].name )
			return &of.inputs [ i ];

	return nullptr;

}

int32_t models::kinds_inputs ( const wire_kind& of ) {

	int32_t count = 0;

	while ( count < WIRE_INPUTS && of.inputs [ count ].name )
		count++;

	return count;

}

int32_t models::kinds_outputs ( const wire_kind& of ) {

	int32_t count = 0;

	while ( count < WIRE_OUTPUTS && of.outputs [ count ].name )
		count++;

	return count;

}