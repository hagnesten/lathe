#include "workshop/blanks/blanks.h"
#include "workshop/mixing/mixing.h"
#include "models/materials/materials.h"
#include "models/wires/files/files.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::material_blank workshop::material_blanks [ BLANKS ] = {
	{
		"paint", "Car paint",
		"lathe material 1\n"
		"color 0.5 0.02 0.03 1.0\n"
		"metal 0.6\n"
		"rough 0.35\n"
		"coat 1.0\n"
		"coat_rough 0.02\n",
		nullptr,
		nullptr
	},
	{
		"metal", "Brushed metal",
		"lathe material 1\n"
		"color 0.78 0.77 0.75 1.0\n"
		"metal 1.0\n"
		"rough 0.35\n"
		"stretch 0.8\n",
		nullptr,
		nullptr
	},
	{
		"cloth", "Cloth",
		"lathe material 1\n"
		"color 0.2 0.26 0.5 1.0\n"
		"rough 1.0\n"
		"cloth 0.35 0.4 0.6 1.0\n"
		"set threads 60.0\n",
		"lathe wires 1\n"
		"@1 surface 680.0 0.0\n"
		"@1 color from @6\n"
		"@1 bump from @7\n"
		"@2 start 0.0 0.0\n"
		"@3 place 0.0 200.0\n"
		"@4 number 0.0 380.0\n"
		"@4 name \"threads\"\n"
		"@4 value 60.0\n"
		"@5 formula 240.0 260.0\n"
		"@5 formula \"saturate ( 1.0 - fwidth ( uv.x * threads ) * 2.0 )\"\n"
		"@5 uv from @3\n"
		"@5 threads from @4\n"
		"@6 formula 460.0 0.0\n"
		"@6 formula \"color.rgb * ( 1.0 + 0.25 * near * sin ( uv.x * threads * 6.2831853 ) * sin ( uv.y * threads * 6.2831853 ) )\"\n"
		"@6 color from @2\n"
		"@6 near from @5\n"
		"@6 uv from @3\n"
		"@6 threads from @4\n"
		"@7 formula 460.0 260.0\n"
		"@7 formula \"float3 ( cos ( uv * threads * 6.2831853 ) * near * 0.5, 1.0 )\"\n"
		"@7 uv from @3\n"
		"@7 threads from @4\n"
		"@7 near from @5\n",
		nullptr
	},
	{
		"skin", "Skin",
		"lathe material 1\n"
		"color 0.85 0.62 0.5 1.0\n"
		"rough 0.45\n"
		"soft 0.8 0.3 0.2 1.0\n"
		"soft_depth 0.01\n"
		"soft_spread 0.003\n",
		nullptr,
		nullptr
	},
	{
		"glass", "Glass",
		"lathe material 1\n"
		"color 0.92 0.98 0.96 1.0\n"
		"rough 0.0\n"
		"glass 1.0\n",
		nullptr,
		nullptr
	},
	{
		"water", "Water",
		"lathe material 1\n"
		"color 0.62 0.85 0.88 1.0\n"
		"rough 0.02\n"
		"glass 1.0\n"
		"bend 1.33\n"
		"thick 0.5\n"
		"set height 1.0\n",
		"lathe wires 1\n"
		"@1 surface 520.0 0.0\n"
		"@1 bump from @5\n"
		"@2 place 0.0 0.0\n"
		"@3 time 0.0 180.0\n"
		"@4 number 0.0 280.0\n"
		"@4 name \"height\"\n"
		"@4 value 1.0\n"
		"@5 formula 240.0 0.0\n"
		"@5 formula \"float3 ( height * ( 0.05 * cos ( dot ( place.xz, float2 ( 2.1, 1.3 ) ) + seconds * 1.7 ) + 0.03 * cos ( dot ( place.xz, float2 ( 5.3, -3.1 ) ) + seconds * 2.9 ) ), height * ( 0.05 * cos ( dot ( place.xz, float2 ( -1.4, 3.7 ) ) + seconds * 2.3 ) + 0.03 * cos ( dot ( place.xz, float2 ( 2.7, 6.1 ) ) + seconds * 3.3 ) ), 1.0 )\"\n"
		"@5 place from @2 world\n"
		"@5 seconds from @3\n"
		"@5 height from @4\n",
		nullptr
	},
	{
		"screen", "Screen",
		"lathe material 1\n"
		"color 0.25 0.6 1.0 1.0\n"
		"rough 0.15\n"
		"set brightness 3.0\n"
		"set rows 90.0\n",
		"lathe wires 1\n"
		"@1 surface 520.0 0.0\n"
		"@1 color 0.01\n"
		"@1 glow from @6\n"
		"@2 start 0.0 0.0\n"
		"@3 place 0.0 200.0\n"
		"@4 number 0.0 380.0\n"
		"@4 name \"rows\"\n"
		"@4 value 90.0\n"
		"@5 number 0.0 480.0\n"
		"@5 name \"brightness\"\n"
		"@5 value 3.0\n"
		"@6 formula 240.0 80.0\n"
		"@6 formula \"picture.rgb * brightness * lerp ( 1.0, 0.65 - 0.35 * cos ( uv.y * rows * 6.2831853 ), saturate ( 1.0 - fwidth ( uv.y * rows ) * 2.0 ) )\"\n"
		"@6 picture from @2\n"
		"@6 uv from @3\n"
		"@6 rows from @4\n"
		"@6 brightness from @5\n",
		nullptr
	},
	{
		"stone", "Mossy stone",
		"lathe material 1\n"
		"rough 0.95\n"
		"set stone_color 0.52 0.5 0.47 1.0\n"
		"set moss_color 0.24 0.34 0.12 1.0\n",
		"lathe wires 1\n"
		"@1 surface 740.0 0.0\n"
		"@1 color from @8\n"
		"@2 noise 0.0 0.0\n"
		"@2 size 0.3\n"
		"@2 detail 5.0\n"
		"@3 cells 0.0 180.0\n"
		"@3 size 0.35\n"
		"@4 place 0.0 340.0\n"
		"@5 color 0.0 520.0\n"
		"@5 name \"stone\"\n"
		"@5 value 0.52 0.5 0.47 1.0\n"
		"@6 color 0.0 620.0\n"
		"@6 name \"moss\"\n"
		"@6 value 0.24 0.34 0.12 1.0\n"
		"@7 formula 260.0 60.0\n"
		"@7 formula \"stone.rgb * lerp ( 0.45, 1.15, patches ) * lerp ( 0.4, 1.0, smoothstep ( 0.0, 0.1, crack ) )\"\n"
		"@7 stone from @5\n"
		"@7 patches from @2\n"
		"@7 crack from @3 edge\n"
		"@8 formula 500.0 200.0\n"
		"@8 formula \"lerp ( bare, moss.rgb * ( 0.6 + patches ), smoothstep ( 0.5, 0.7, up.y * 0.45 + patches * 0.55 ) )\"\n"
		"@8 bare from @7\n"
		"@8 moss from @6\n"
		"@8 patches from @2\n"
		"@8 up from @4 normal\n",
		nullptr
	},
	{
		"bricks", "Bricks",
		"lathe material 1\n"
		"rough 0.9\n"
		"set clay_color 0.6 0.27 0.18 1.0\n"
		"set mortar_color 0.62 0.6 0.56 1.0\n",
		"lathe wires 1\n"
		"@1 surface 540.0 0.0\n"
		"@1 color from @6\n"
		"@2 bricks 0.0 0.0\n"
		"@2 across 4.0\n"
		"@2 down 10.0\n"
		"@2 gap 0.08\n"
		"@3 noise 0.0 220.0\n"
		"@3 size 0.06\n"
		"@3 detail 4.0\n"
		"@4 color 0.0 400.0\n"
		"@4 name \"clay\"\n"
		"@4 value 0.6 0.27 0.18 1.0\n"
		"@5 color 0.0 500.0\n"
		"@5 name \"mortar\"\n"
		"@5 value 0.62 0.6 0.56 1.0\n"
		"@6 formula 260.0 120.0\n"
		"@6 formula \"lerp ( mortar, clay * ( 0.65 + each * 0.7 ), brick ) * ( 0.75 + grain * 0.5 )\"\n"
		"@6 mortar from @5\n"
		"@6 clay from @4\n"
		"@6 each from @2 each\n"
		"@6 brick from @2 brick\n"
		"@6 grain from @3\n",
		nullptr
	},
	{
		"marble", "Marble",
		"lathe material 1\n"
		"rough 0.35\n"
		"coat 0.6\n"
		"coat_rough 0.05\n"
		"soft 0.3 0.28 0.25 1.0\n"
		"soft_depth 0.02\n"
		"set stone_color 0.93 0.92 0.89 1.0\n"
		"set vein_color 0.35 0.36 0.4 1.0\n",
		"lathe wires 1\n"
		"@1 surface 540.0 0.0\n"
		"@1 color from @6\n"
		"@2 place 0.0 0.0\n"
		"@3 noise 0.0 180.0\n"
		"@3 size 0.5\n"
		"@3 detail 6.0\n"
		"@4 color 0.0 360.0\n"
		"@4 name \"stone\"\n"
		"@4 value 0.93 0.92 0.89 1.0\n"
		"@5 color 0.0 460.0\n"
		"@5 name \"vein\"\n"
		"@5 value 0.35 0.36 0.4 1.0\n"
		"@6 formula 260.0 80.0\n"
		"@6 formula \"lerp ( vein, stone, pow ( abs ( sin ( dot ( place, float3 ( 1.9, 2.6, 1.3 ) ) + bent * 11.0 ) ) + 0.0001, 0.35 ) )\"\n"
		"@6 vein from @5\n"
		"@6 stone from @4\n"
		"@6 place from @2 world\n"
		"@6 bent from @3\n",
		nullptr
	},
	{
		"lava", "Lava",
		"lathe material 1\n"
		"color 0.05 0.04 0.04 1.0\n"
		"rough 0.9\n"
		"set heat 8.0\n",
		"lathe wires 1\n"
		"@1 surface 740.0 0.0\n"
		"@1 glow from @7\n"
		"@2 place 0.0 0.0\n"
		"@3 noise 0.0 180.0\n"
		"@3 size 0.5\n"
		"@3 detail 3.0\n"
		"@4 formula 240.0 0.0\n"
		"@4 formula \"place + float3 ( bent, bent * 0.7, -bent ) * 0.3\"\n"
		"@4 place from @2 world\n"
		"@4 bent from @3\n"
		"@5 cells 460.0 0.0\n"
		"@5 place from @4\n"
		"@5 size 0.4\n"
		"@6 time 240.0 200.0\n"
		"@7 formula 460.0 200.0\n"
		"@7 formula \"float3 ( 1.0, 0.22, 0.03 ) * heat * pow ( 1.0 - smoothstep ( 0.0, 0.16, crack ), 2.0 ) * ( 0.8 + 0.2 * sin ( seconds * 1.3 + each * 6.0 ) )\"\n"
		"@7 crack from @5 edge\n"
		"@7 each from @5 each\n"
		"@7 seconds from @6\n"
		"@7 heat from @8\n"
		"@8 number 240.0 300.0\n"
		"@8 name \"heat\"\n"
		"@8 value 8.0\n",
		nullptr
	},
	{
		"drawn", "Drawn in two tones",
		"lathe material 1\n"
		"color 0.95 0.45 0.25 1.0\n"
		"rough 1.0\n"
		"set shadow_color 0.3 0.25 0.45\n"
		"set edge 0.05\n",
		nullptr,
		"[material] uniform tones {\n"
		"\tfloat3 shadow_color;\n"
		"\tfloat edge;\n"
		"}\n"
		"\n"
		"float3 respond ( surface made, surface_place at, light_ray ray ) {\n"
		"\tfloat lit = max ( dot ( ray.normal, ray.toward_light ), 0.0 ) * ray.open;\n"
		"\treturn made.color.rgb * ray.color * lerp ( tones.shadow_color, float3 ( 1.0 ), smoothstep ( tones.edge, tones.edge + 0.02, lit ) );\n"
		"}\n"
	}
};

const workshop::material_blank* workshop::blanks_find ( const stock::text& name ) {

	for ( const material_blank& one : material_blanks )
		if ( name == one.name )
			return &one;

	return nullptr;

}

bool workshop::blanks_write ( const material_blank& from, const stock::text& folder, const stock::text& path, stock::text& why ) {

	const char* source = from.graph ? from.graph : from.shading;
	stock::writer whole;

	whole.add ( from.material );

	if ( source ) {

		stock::text beside = stock::writer ( ).add ( path.part ( 0, path.size ( ) - stock::length ( MATERIAL_ENDING ) ) ).add ( from.graph ? WIRES_ENDING : ".shade" ).take ( );
		stock::text file = stock::path_under ( folder, beside );

		if ( os::file_exists ( file ) ) {

			why = stock::writer ( ).add ( "there is already a " ).add ( beside ).take ( );

			return false;

		}

		if ( !mixing_write ( file, stock::text ( source ), why ) )
			return false;

		whole.add ( from.graph ? "code \"" : "shading \"" ).add ( beside ).add ( "\"\n" );

	}

	return mixing_write ( stock::path_under ( folder, path ), whole.take ( ), why );

}