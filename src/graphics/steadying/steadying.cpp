#include "graphics/steadying/steadying.h"
#include "tools/profiler/marks/marks.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::steadying_shader_source =
	"\n"
	"\n"
	"float3 steadying_pressed ( float3 light ) {\n"
	"\tfloat3 seen = clamp ( light, float3 ( 0.0 ), float3 ( 65504.0 ) ) * post_knobs.f.x;\n"
	"\treturn seen / ( 1.0 + max ( max ( seen.r, seen.g ), seen.b ) );\n"
	"}\n"
	"\n"
	"float4 steadying_before ( float2 place ) {\n"
	"\tfloat2 at = place * post_knobs.e.xy - 0.5;\n"
	"\tfloat2 low = floor ( at );\n"
	"\tfloat2 f = at - low;\n"
	"\tfloat2 shares [ 4 ];\n"
	"\tshares [ 0 ] = f * ( f * ( 1.0 - f * 0.5 ) - 0.5 );\n"
	"\tshares [ 1 ] = f * f * ( f * 1.5 - 2.5 ) + 1.0;\n"
	"\tshares [ 2 ] = f * ( f * ( 2.0 - f * 1.5 ) + 0.5 );\n"
	"\tshares [ 3 ] = f * f * ( f - 1.0 ) * 0.5;\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 16; i++ ) {\n"
	"\t\tint2 near = clamp ( int2 ( low ) + int2 ( i % 4 - 1, i / 4 - 1 ), int2 ( 0, 0 ), int2 ( post_knobs.e.xy ) - 1 );\n"
	"\t\tfloat4 one = load ( post_glow, near, 0 );\n"
	"\t\tsum += float4 ( steadying_pressed ( one.rgb ), one.a ) * ( shares [ i % 4 ].x * shares [ i / 4 ].y );\n"
	"\t}\n"
	"\treturn sum;\n"
	"}\n"
	"\n"
	"float steadying_changed ( int2 at, int2 last ) {\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfloat3 both = float3 ( 0.02 );\n"
	"\tfor ( int i = 0; i < 9; i++ ) {\n"
	"\t\tint2 aside = int2 ( i % 3 - 1, i / 3 - 1 );\n"
	"\t\tint2 near = clamp ( at + aside, int2 ( 0, 0 ), last );\n"
	"\t\tfloat2 there = ( float2 ( near ) + 0.5 - post_knobs.g.zw ) * post_knobs.e.zw * post_knobs.e.xy;\n"
	"\t\tfloat3 now = clamp ( load ( post_source, near, 0 ).rgb * post_knobs.f.x, float3 ( 0.0 ), float3 ( 100.0 ) );\n"
	"\t\tfloat3 before = clamp ( load ( post_glow, clamp ( int2 ( floor ( there ) ), int2 ( 0, 0 ), int2 ( post_knobs.e.xy ) - 1 ), 0 ).rgb * post_knobs.f.x, float3 ( 0.0 ), float3 ( 100.0 ) );\n"
	"\t\tfloat share = float ( ( 2 - abs ( aside.x ) ) * ( 2 - abs ( aside.y ) ) ) / 16.0;\n"
	"\t\tsum += ( now - before ) * share;\n"
	"\t\tboth += max ( now, before ) * share;\n"
	"\t}\n"
	"\tfloat3 apart = abs ( sum ) / both;\n"
	"\treturn max ( max ( apart.r, apart.g ), apart.b );\n"
	"}\n"
	"\n"
	"pixel float4 steadying_mix ( post_to_pixel from ) {\n"
	"\tfloat2 spot_at = from.uv * post_knobs.g.xy;\n"
	"\tint2 last = int2 ( post_knobs.g.xy ) - 1;\n"
	"\tint2 at = clamp ( int2 ( floor ( spot_at + post_knobs.g.zw ) ), int2 ( 0, 0 ), last );\n"
	"\tfloat4 own = load ( post_source, at, 0 );\n"
	"\tif ( post_knobs.h.w > 0.5 && load ( post_marks, at, 0 ).r > 0.5 )\n"
	"\t\treturn own;\n"
	"\tfloat3 now = steadying_pressed ( own.rgb );\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfloat3 squares = float3 ( 0.0 );\n"
	"\tfloat4 drawn = float4 ( 0.0 );\n"
	"\tfloat near_by = 1.0;\n"
	"\tfloat closest = -1.0;\n"
	"\tint2 edge = at;\n"
	"\tfor ( int i = 0; i < 9; i++ ) {\n"
	"\t\tint2 near = clamp ( at + int2 ( i % 3 - 1, i / 3 - 1 ), int2 ( 0, 0 ), last );\n"
	"\t\tfloat3 one = steadying_pressed ( load ( post_source, near, 0 ).rgb );\n"
	"\t\tfloat depth = load ( post_eye, near, 0 ).r;\n"
	"\t\tsum += one;\n"
	"\t\tsquares += one * one;\n"
	"\t\tfloat2 away = ( float2 ( near ) + 0.5 - post_knobs.g.zw - spot_at ) * post_knobs.e.xy / post_knobs.g.xy;\n"
	"\t\tfloat share = exp ( -4.6 * dot ( away, away ) );\n"
	"\t\tdrawn += float4 ( one, 1.0 ) * share;\n"
	"\t\tif ( i == 4 && post_knobs.f.w > 0.0 )\n"
	"\t\t\tnear_by = share;\n"
	"\t\tif ( depth > closest ) {\n"
	"\t\t\tclosest = depth;\n"
	"\t\t\tedge = near;\n"
	"\t\t}\n"
	"\t}\n"
	"\tif ( post_knobs.f.w > 0.0 ) {\n"
	"\t\tnow = clamp ( drawn.rgb / drawn.a, float3 ( 0.0 ), float3 ( 0.9999 ) );\n"
	"\t\town = float4 ( now / ( 1.0 - max ( max ( now.r, now.g ), now.b ) ) / post_knobs.f.x, own.a );\n"
	"\t}\n"
	"\tfloat2 there = ( float2 ( edge ) + 0.5 ) * post_knobs.e.zw;\n"
	"\tfloat4 spot = float4 ( there.x * 2.0 - 1.0, 1.0 - there.y * 2.0, closest, 1.0 );\n"
	"\tfloat4 before = post_knobs.a * spot.x + post_knobs.b * spot.y + post_knobs.c * spot.z + post_knobs.d;\n"
	"\tfloat2 moved = float2 ( before.x / before.w * 0.5 + 0.5, 0.5 - before.y / before.w * 0.5 ) - there;\n"
	"\tif ( post_knobs.f.z > 0.0 )\n"
	"\t\tmoved -= load ( post_around, edge, 0 ).xy * post_knobs.f.z * post_knobs.e.zw;\n"
	"\tfloat2 place = from.uv + moved;\n"
	"\tif ( post_knobs.f.y >= 1.0 || before.w <= 0.0 || place.x < 0.0 || place.y < 0.0 || place.x > 1.0 || place.y > 1.0 )\n"
	"\t\treturn own;\n"
	"\tfloat4 held = steadying_before ( place );\n"
	"\tfloat3 mean = sum / 9.0;\n"
	"\tfloat3 spread = sqrt ( max ( squares / 9.0 - mean * mean, float3 ( 0.0 ) ) ) * 1.25 + 0.0005;\n"
	"\tfloat3 off = held.rgb - mean;\n"
	"\tfloat3 past = abs ( off ) / spread;\n"
	"\tfloat travel = length ( moved * post_knobs.e.xy );\n"
	"\tfloat changed = 1.0;\n"
	"\tif ( post_knobs.f.w > 0.0 && travel < 0.05 )\n"
	"\t\tchanged = clamp ( steadying_changed ( at, last ) * 10.0 - 0.5, 0.0, 1.0 );\n"
	"\toff = lerp ( off, off / max ( max ( max ( past.r, past.g ), past.b ), 1.0 ), changed );\n"
	"\tfloat least = ( post_knobs.f.w > 0.0 ? 0.17 * post_knobs.f.w : 0.1 ) * clamp ( travel * 4.0, 0.0, 1.0 );\n"
	"\tfloat fresh = near_by * min ( max ( post_knobs.f.y, least ), 1.0 );\n"
	"\tfloat3 mixed = lerp ( mean + off, now, fresh );\n"
	"\tmixed = clamp ( mixed, float3 ( 0.0 ), float3 ( 0.9999 ) );\n"
	"\tmixed = mixed / ( 1.0 - max ( max ( mixed.r, mixed.g ), mixed.b ) ) / post_knobs.f.x;\n"
	"\treturn float4 ( mixed, lerp ( held.a, own.a, fresh ) );\n"
	"}";

bool graphics::steadying_eye_ready ( post_drawer& drawer, steady_eye& eye, int32_t width, int32_t height ) {

	if ( eye.width == width && eye.height == height )
		return true;

	steadying_eye_drop ( drawer, eye );

	for ( gpu::texture& one : eye.pictures ) {

		gpu::texture_desc desc;

		desc.width = width;
		desc.height = height;
		desc.pixels = drawer.light;
		desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
		desc.name = "steadied scene";
		one = gpu::texture_make ( drawer.on, desc );

	}

	if ( !eye.pictures [ 0 ].value || !eye.pictures [ 1 ].value ) {

		steadying_eye_drop ( drawer, eye );

		return false;

	}

	eye.width = width;
	eye.height = height;

	return true;

}

void graphics::steadying_eye_drop ( post_drawer& drawer, steady_eye& eye ) {

	gpu::texture_destroy ( drawer.on, eye.pictures [ 0 ] );
	gpu::texture_destroy ( drawer.on, eye.pictures [ 1 ] );
	eye.pictures [ 0 ] = gpu::texture ( );
	eye.pictures [ 1 ] = gpu::texture ( );
	eye.width = 0;
	eye.height = 0;
	eye.gathered = 0;

}

void graphics::steadying_place ( int32_t step, float& x, float& y ) {

	int32_t twos = step + 1;
	int32_t threes = twos;
	float share = 0.5f;

	x = -0.5f;
	y = -0.5f;

	for ( ; twos > 0; twos /= 2, share *= 0.5f )
		x += static_cast < float > ( twos % 2 ) * share;

	share = 1.0f / 3.0f;

	for ( ; threes > 0; threes /= 3, share /= 3.0f )
		y += static_cast < float > ( threes % 3 ) * share;

}

int32_t graphics::steadying_steps ( const steady_eye& eye, int32_t width ) {

	float larger = static_cast < float > ( eye.width ) / static_cast < float > ( width );

	return STEADYING_STEPS * stock::max ( static_cast < int32_t > ( stock::ceil ( larger * larger - 0.01f ) ), 1 );

}

float graphics::steadying_share ( float larger ) {

	float sum = 0.0f;

	for ( int32_t i = 0; i < 64; i++ ) {

		float x = ( static_cast < float > ( i % 8 ) - 3.5f ) * 0.125f * larger;
		float y = ( static_cast < float > ( i / 8 ) - 3.5f ) * 0.125f * larger;

		sum += stock::exp ( -STEADYING_NEAR * ( x * x + y * y ) );

	}

	return sum / 64.0f;

}

void graphics::steadying_shift ( const steady_eye& eye, int32_t width, int32_t height, const float* view_projection, float* out ) {

	float x = 0.0f;
	float y = 0.0f;

	steadying_place ( eye.step % steadying_steps ( eye, width ), x, y );
	x *= 2.0f / static_cast < float > ( width );
	y *= 2.0f / static_cast < float > ( height );

	for ( int32_t c = 0; c < 16; c += 4 ) {

		out [ c ] = view_projection [ c ] + x * view_projection [ c + 3 ];
		out [ c + 1 ] = view_projection [ c + 1 ] + y * view_projection [ c + 3 ];
		out [ c + 2 ] = view_projection [ c + 2 ];
		out [ c + 3 ] = view_projection [ c + 3 ];

	}

}

void graphics::steadying_back ( const float* now, const double* now_origin, const float* before, const double* before_origin, float* out ) {

	stock::matrix4 current;
	stock::matrix4 last;
	stock::matrix4 undone;
	stock::matrix4 both = stock::scaling ( { 1.0f, 1.0f, 1.0f } );

	stock::bytes_copy ( &current, now, 64 );
	stock::bytes_copy ( &last, before, 64 );
	bool still = stock::bytes_equal ( now, before, 64 ) && stock::bytes_equal ( now_origin, before_origin, 24 );

	last = last * stock::translation ( { static_cast < float > ( now_origin [ 0 ] - before_origin [ 0 ] ), static_cast < float > ( now_origin [ 1 ] - before_origin [ 1 ] ), static_cast < float > ( now_origin [ 2 ] - before_origin [ 2 ] ) } );

	if ( !still && stock::invert ( current, undone ) )
		both = last * undone;

	stock::bytes_copy ( out, &both, 64 );

}

bool graphics::steadying_mix ( post_drawer& drawer, gpu::commands list, const steady_frame& from, steady_eye& eye ) {

	tools::mark_scope marked ( "steady", tools::mark_group::PASS );
	int32_t next = 1 - eye.now;
	gpu::texture seen [ POST_PICTURES ] = { from.light, eye.pictures [ eye.now ], from.depth, from.own };
	const gpu::texture_desc* drawn = gpu::texture_about ( drawer.on, from.light );
	int32_t steps = steadying_steps ( eye, drawn->width );
	bool grown = eye.width != drawn->width || eye.height != drawn->height;
	float share = grown ? steadying_share ( static_cast < float > ( eye.width ) / static_cast < float > ( drawn->width ) ) : 1.0f;
	float x = 0.0f;
	float y = 0.0f;
	float knobs [ POST_KNOBS ] = { };
	double step = from.time - eye.time;

	seen [ POST_MARKS ] = from.marks;
	knobs [ POST_KNOBS - 1 ] = from.marks.value ? 1.0f : 0.0f;

	if ( step < 0.0 )
		eye.gathered = 0;

	steadying_back ( from.view_projection, from.origin, eye.view_projection, eye.origin, knobs );
	knobs [ 16 ] = static_cast < float > ( eye.width );
	knobs [ 17 ] = static_cast < float > ( eye.height );
	knobs [ 18 ] = 1.0f / static_cast < float > ( drawn->width );
	knobs [ 19 ] = 1.0f / static_cast < float > ( drawn->height );
	knobs [ 20 ] = stock::max ( from.gain, 0.0001f );
	knobs [ 21 ] = 1.0f / ( static_cast < float > ( eye.gathered ) * share + 1.0f );
	knobs [ 22 ] = from.own.value && from.moved_over > 0.0 ? static_cast < float > ( step / from.moved_over ) : 0.0f;
	knobs [ 23 ] = grown ? 1.0f / share : 0.0f;
	steadying_place ( eye.step % steps, x, y );
	knobs [ 24 ] = static_cast < float > ( drawn->width );
	knobs [ 25 ] = static_cast < float > ( drawn->height );
	knobs [ 26 ] = x;
	knobs [ 27 ] = -y;

	if ( !post_pass ( drawer, list, drawer.steady_pipeline, eye.pictures [ next ], eye.width, eye.height, false, seen, knobs, "steady" ) )
		return false;

	eye.now = next;
	eye.step = ( eye.step + 1 ) % steps;
	eye.places = steps;
	eye.gathered = stock::min ( eye.gathered + 1, steps * STEADYING_ROUNDS - 1 );
	eye.time = from.time;
	stock::bytes_copy ( eye.origin, from.origin, 24 );
	stock::bytes_copy ( eye.view_projection, from.view_projection, 64 );

	return true;

}