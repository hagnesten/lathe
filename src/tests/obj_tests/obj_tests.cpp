#include "tests/obj_tests/obj_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "models/obj/obj.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::obj_bench ( stock::text& root ) {

	if ( os::folder_temp_make ( "lathe-obj", root ) != os::file_error::NONE )
		return false;

	os::folder_create ( stock::path_join ( root, "maps" ) );
	build_write ( root, "box.obj", "# two quads\nmtllib box.mtl\no Box\nv 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nv 0 0 -1\nv 1 0 -1\nvt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\nvn 0 0 1\nvn 0 1 0\nusemtl Red\nf 1/1/1 2/2/1 3/3/1 4/4/1\nusemtl Stone\nf -6/1/2 -5/2/2 -1/3/2 -2/4/2 # floor\nusemtl Red\nf 1/1/1 3/3/1 4/4/1\n" );
	build_write ( root, "box.mtl", "newmtl Red\nKd 1 0 0\nd 0.5\nNs 0\nnewmtl Stone\nKd 0.5 0.5 0.5\nPr 0.25\nPm 1\nKe 0 0.5 0\nmap_Kd -s 1 1 1 -bm 2 maps/stone face.png\nnorm -bm 0.5 maps/stone bumps.png\n" );
	assets_png ( stock::path_join ( root, "maps/stone face.png" ), 2, 2, 120 );
	assets_png ( stock::path_join ( root, "maps/stone bumps.png" ), 2, 2, 128 );

	return true;

}

void tests::obj_reads_faces_materials_and_maps ( check& report ) {

	stock::text root;
	stock::text why;

	if ( !report.expect ( obj_bench ( root ), "a folder with an OBJ file is made" ) )
		return;

	models::model shape;

	if ( !report.expect ( models::model_load ( stock::path_join ( root, "box.obj" ), shape, why ), why.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	report.same ( shape.parts.count ( ), 2, "faces are kept together by material, one part each" );
	report.same ( shape.indices.count ( ), 15, "quads are split into two triangles each, and the triangle after the second usemtl joins Red" );
	report.same ( shape.vertices.count ( ), 8, "a corner used twice with the same point, place and normal is one vertex" );

	const models::model_part& red = shape.parts [ 0 ];
	const models::model_part& stone = shape.parts [ 1 ];

	report.expect ( red.material == "Red" && red.index_count == 9 && red.color [ 0 ] == 1.0f && red.color [ 1 ] == 0.0f && red.color [ 3 ] == 0.5f && red.rough == 1.0f && red.image < 0, "Kd and d give the color, Ns 0 is fully rough" );
	report.expect ( stone.material == "Stone" && stone.index_count == 6 && stone.rough == 0.25f && stone.metal == 1.0f && stone.glow [ 1 ] == 0.5f, "Pr, Pm and Ke give roughness, metal and glow" );
	report.expect ( stone.image >= 0 && stone.bumps >= 0 && stone.image != stone.bumps && shape.images.count ( ) == 2 && shape.images [ stone.image ].name == "maps/stone face.png" && !shape.images [ stone.image ].bytes.empty ( ) && stone.bump_scale == 0.5f, "maps are read from beside the file, options skipped, names with spaces kept" );

	const models::model_vertex& first = shape.vertices [ 0 ];

	report.expect ( first.position [ 0 ] == 0.0f && first.uv [ 1 ] == 1.0f && first.normal [ 2 ] == 1.0f, "texture places are flipped to Lathe's top-down v, and normals come from the file" );
	report.expect ( shape.low [ 2 ] == -1.0f && shape.high [ 0 ] == 1.0f && shape.high [ 1 ] == 1.0f, "the bounds cover every point" );
	os::folder_remove_tree ( root );

}

void tests::obj_makes_normals_when_the_file_has_none ( check& report ) {

	const char* flat = "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n";
	models::model shape;
	stock::text why;

	report.expect ( models::obj_read ( flat, stock::length ( flat ), stock::text ( ), shape, why ), why.get ( ) );
	report.expect ( shape.vertices.count ( ) == 3 && shape.parts.count ( ) == 1 && shape.parts [ 0 ].material.empty ( ) && stock::abs ( shape.vertices [ 0 ].normal [ 2 ] - 1.0f ) < 0.0001f, "a face with no normals gets one from its winding, and faces with no material share a white part" );

	const char* folded = "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 1 0 -1\nf 1 2 3\nf 2 4 3\n";
	const char* rounded = "s 1\nv 0 0 0\nv 1 0 0\nv 1 1 0\nv 1 0 -1\nf 1 2 3\nf 2 4 3\n";

	report.expect ( models::obj_read ( folded, stock::length ( folded ), stock::text ( ), shape, why ) && shape.vertices.count ( ) == 6 && stock::abs ( shape.vertices [ 1 ].normal [ 2 ] - 1.0f ) < 0.0001f && stock::abs ( shape.vertices [ 3 ].normal [ 0 ] - 1.0f ) < 0.0001f, "with no smoothing group, faces with no normals are flat and keep their own corners" );
	report.expect ( models::obj_read ( rounded, stock::length ( rounded ), stock::text ( ), shape, why ) && shape.vertices.count ( ) == 4 && stock::abs ( shape.vertices [ 1 ].normal [ 0 ] - shape.vertices [ 1 ].normal [ 2 ] ) < 0.0001f && shape.vertices [ 1 ].normal [ 0 ] > 0.5f, "in a smoothing group they share corners and their normals are averaged" );

	const char* missing = "mtllib gone.mtl\nusemtl Nowhere\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n";

	report.expect ( models::obj_read ( missing, stock::length ( missing ), stock::text ( "C:/nowhere" ), shape, why ) && shape.parts.count ( ) == 1 && shape.parts [ 0 ].material == "Nowhere" && shape.parts [ 0 ].color [ 0 ] == 1.0f, "a missing material file leaves the parts white" );

}

void tests::obj_refuses_broken_files ( check& report ) {

	const char* broken [ 6 ] = { "", "v 0 0 0\nv 1 0 0\nf 1 2\n", "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 4\n", "v 0 0\n", "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1/9 2 3\n", "v 0 0 0\nvn 0 0 x\n" };
	const char* said [ 6 ] = { "empty", "three corners", "not read yet", "three numbers", "not read yet", "three numbers" };
	bool fine = true;

	for ( int32_t i = 0; i < 6; i++ ) {

		models::model shape;
		stock::text why;

		fine = fine && !models::obj_read ( broken [ i ], stock::length ( broken [ i ] ), stock::text ( ), shape, why ) && why.find ( said [ i ] ) >= 0;

	}

	report.expect ( fine, "empty files, short faces, corners past the points read so far and bad numbers are refused with the line" );

	const char* lines = "v 0 0 0\nv 1 0 0\nv 0 1 0\np 1\nl 1 2\ng side\ns off\n";
	models::model shape;
	stock::text why;

	report.expect ( !models::obj_read ( lines, stock::length ( lines ), stock::text ( ), shape, why ) && why == "the file has no faces", "points and lines alone make no model" );
	report.expect ( !models::model_load ( stock::text ( "C:/thing.blend" ), shape, why ) && why.find ( "not thing.blend" ) >= 0, "a model in a format Lathe does not read is refused by name" );
	report.expect ( models::loading_known ( stock::text ( "a.OBJ" ) ) && models::loading_known ( stock::text ( "b.glb" ) ) && !models::loading_known ( stock::text ( "c.blend" ) ), "the loader knows its endings in any case" );

}

void tests::obj_lists_the_files_it_needs ( check& report ) {

	stock::text root;

	if ( !report.expect ( obj_bench ( root ), "a folder with an OBJ file is made" ) )
		return;

	stock::list < stock::text > beside;

	models::loading_side_files ( stock::path_join ( root, "box.obj" ), beside );
	report.expect ( beside.count ( ) == 3 && beside [ 0 ] == "box.mtl" && beside [ 1 ] == "maps/stone face.png" && beside [ 2 ] == "maps/stone bumps.png", "an OBJ needs its material file and the maps it names, for shipping" );
	os::folder_remove_tree ( root );

}

void tests::obj_tests ( suite& into ) {

	into.add ( "obj_reads_faces_materials_and_maps", obj_reads_faces_materials_and_maps );
	into.add ( "obj_makes_normals_when_the_file_has_none", obj_makes_normals_when_the_file_has_none );
	into.add ( "obj_refuses_broken_files", obj_refuses_broken_files );
	into.add ( "obj_lists_the_files_it_needs", obj_lists_the_files_it_needs );

}