#include "tests/collada_tests/collada_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "models/collada/reading/reading.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text tests::collada_bench ( const char* up, const char* meter ) {

	stock::writer out;

	out.add ( "<?xml version=\"1.0\"?>\n<COLLADA xmlns=\"http://www.collada.org/2005/11/COLLADASchema\" version=\"1.4.1\">\n<asset><unit name=\"any\" meter=\"" ).add ( meter ).add ( "\"/><up_axis>" ).add ( up ).add ( "</up_axis></asset>\n" );
	out.add ( "<library_images><image id=\"wood\"><init_from>file:///C:/gone/wood%20grain.png</init_from></image><image id=\"lumps\"><init_from>lumps.png</init_from></image></library_images>\n" );
	out.add ( "<library_effects><effect id=\"red-fx\"><profile_COMMON><technique sid=\"common\"><phong><emission><color>0 0.25 0 1</color></emission><diffuse><color>1 0 0 1</color></diffuse><transparent opaque=\"A_ONE\"><color>1 1 1 1</color></transparent><transparency><float>0.5</float></transparency><shininess><float>30</float></shininess></phong></technique></profile_COMMON></effect>\n" );
	out.add ( "<effect id=\"wood-fx\"><profile_COMMON><newparam sid=\"wood-surface\"><surface type=\"2D\"><init_from>wood</init_from></surface></newparam><newparam sid=\"wood-sampler\"><sampler2D><source>wood-surface</source></sampler2D></newparam><technique sid=\"common\"><lambert><diffuse><texture texture=\"wood-sampler\" texcoord=\"UVMap\"/></diffuse></lambert><extra><technique profile=\"FCOLLADA\"><bump><texture texture=\"lumps\" texcoord=\"UVMap\"/></bump></technique></extra></technique></profile_COMMON></effect></library_effects>\n" );
	out.add ( "<library_materials><material id=\"red\" name=\"Red\"><instance_effect url=\"#red-fx\"/></material><material id=\"wood-look\" name=\"Wood\"><instance_effect url=\"#wood-fx\"/></material></library_materials>\n" );
	out.add ( "<library_geometries><geometry id=\"tile\" name=\"Tile\"><mesh>\n<source id=\"tile-points\"><float_array id=\"tile-points-array\" count=\"12\">0 0 0 1 0 0 1 1 0 0 1 0</float_array><technique_common><accessor source=\"#tile-points-array\" count=\"4\" stride=\"3\"><param name=\"X\" type=\"float\"/><param name=\"Y\" type=\"float\"/><param name=\"Z\" type=\"float\"/></accessor></technique_common></source>\n" );
	out.add ( "<source id=\"tile-facing\"><float_array id=\"tile-facing-array\" count=\"3\">0 0 1</float_array><technique_common><accessor source=\"#tile-facing-array\" count=\"1\" stride=\"3\"><param name=\"X\" type=\"float\"/><param name=\"Y\" type=\"float\"/><param name=\"Z\" type=\"float\"/></accessor></technique_common></source>\n" );
	out.add ( "<source id=\"tile-map\"><float_array id=\"tile-map-array\" count=\"8\">0 0 1 0 1 1 0 1</float_array><technique_common><accessor source=\"#tile-map-array\" count=\"4\" stride=\"2\"><param name=\"S\" type=\"float\"/><param name=\"T\" type=\"float\"/></accessor></technique_common></source>\n" );
	out.add ( "<vertices id=\"tile-vertices\"><input semantic=\"POSITION\" source=\"#tile-points\"/></vertices>\n" );
	out.add ( "<polylist material=\"front\" count=\"1\"><input semantic=\"VERTEX\" source=\"#tile-vertices\" offset=\"0\"/><input semantic=\"NORMAL\" source=\"#tile-facing\" offset=\"1\"/><input semantic=\"TEXCOORD\" source=\"#tile-map\" offset=\"2\" set=\"0\"/><vcount>4</vcount><p>0 0 0 1 0 1 2 0 2 3 0 3</p></polylist>\n" );
	out.add ( "<triangles material=\"back\" count=\"2\"><input semantic=\"VERTEX\" source=\"#tile-vertices\" offset=\"0\"/><p>0 2 1 0 3 2</p></triangles></mesh></geometry></library_geometries>\n" );
	out.add ( "<library_visual_scenes><visual_scene id=\"scene\"><node id=\"rack\" name=\"Rack\"><translate sid=\"location\">10 20 30</translate><node id=\"tile-one\" name=\"Tile one\"><rotate sid=\"turn\">0 0 1 90</rotate><scale>2 2 2</scale><instance_geometry url=\"#tile\"><bind_material><technique_common><instance_material symbol=\"front\" target=\"#wood-look\"/><instance_material symbol=\"back\" target=\"#red\"/></technique_common></bind_material></instance_geometry></node></node></visual_scene></library_visual_scenes>\n<scene><instance_visual_scene url=\"#scene\"/></scene></COLLADA>\n" );

	return out.take ( );

}

stock::text tests::collada_arm ( const char* interpolation ) {

	stock::writer out;
	const char* accessor = "\" count=\"";

	out.add ( "<COLLADA version=\"1.4.1\"><asset><up_axis>Y_UP</up_axis></asset><library_geometries>" );

	const char* shapes [ 2 ] [ 2 ] = { { "arm", "0 0 0 1 0 0 0 2 0 1 2 0" }, { "bulge", "0 0 0 1 0 0 0 2 1 1 2 1" } };

	for ( const auto& shape : shapes )
		out.add ( "<geometry id=\"" ).add ( shape [ 0 ] ).add ( "\" name=\"" ).add ( shape [ 0 ] ).add ( "\"><mesh><source id=\"" ).add ( shape [ 0 ] ).add ( "-p\"><float_array id=\"" ).add ( shape [ 0 ] ).add ( "-a\" count=\"12\">" ).add ( shape [ 1 ] ).add ( "</float_array><technique_common><accessor source=\"#" ).add ( shape [ 0 ] ).add ( "-a" ).add ( accessor ).add ( "4\" stride=\"3\"/></technique_common></source><vertices id=\"" ).add ( shape [ 0 ] ).add ( "-v\"><input semantic=\"POSITION\" source=\"#" ).add ( shape [ 0 ] ).add ( "-p\"/></vertices><triangles count=\"2\"><input semantic=\"VERTEX\" source=\"#" ).add ( shape [ 0 ] ).add ( "-v\" offset=\"0\"/><p>0 1 2 1 3 2</p></triangles></mesh></geometry>" );

	out.add ( "</library_geometries><library_controllers><controller id=\"arm-morph\"><morph source=\"#arm\" method=\"NORMALIZED\"><source id=\"arm-targets\"><IDREF_array id=\"arm-targets-a\" count=\"1\">bulge</IDREF_array></source><source id=\"arm-weights\"><float_array id=\"arm-weights-a\" count=\"1\">0.25</float_array><technique_common><accessor source=\"#arm-weights-a\" count=\"1\" stride=\"1\"><param name=\"MORPH_WEIGHT\" type=\"float\"/></accessor></technique_common></source><targets><input semantic=\"MORPH_TARGET\" source=\"#arm-targets\"/><input semantic=\"MORPH_WEIGHT\" source=\"#arm-weights\"/></targets></morph></controller>" );
	out.add ( "<controller id=\"arm-skin\"><skin source=\"#arm\"><bind_shape_matrix>1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1</bind_shape_matrix><source id=\"bones\"><Name_array id=\"bones-a\" count=\"2\">low high</Name_array></source><source id=\"inverses\"><float_array id=\"inverses-a\" count=\"32\">1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1 1 0 0 0 0 1 0 -1 0 0 1 0 0 0 0 1</float_array><technique_common><accessor source=\"#inverses-a\" count=\"2\" stride=\"16\"><param name=\"TRANSFORM\" type=\"float4x4\"/></accessor></technique_common></source><source id=\"amounts\"><float_array id=\"amounts-a\" count=\"1\">1</float_array><technique_common><accessor source=\"#amounts-a\" count=\"1\" stride=\"1\"><param name=\"WEIGHT\" type=\"float\"/></accessor></technique_common></source>" );
	out.add ( "<joints><input semantic=\"JOINT\" source=\"#bones\"/><input semantic=\"INV_BIND_MATRIX\" source=\"#inverses\"/></joints><vertex_weights count=\"4\"><input semantic=\"JOINT\" source=\"#bones\" offset=\"0\"/><input semantic=\"WEIGHT\" source=\"#amounts\" offset=\"1\"/><vcount>1 1 1 1</vcount><v>0 0 0 0 1 0 1 0</v></vertex_weights></skin></controller></library_controllers>" );
	out.add ( "<library_animations><animation id=\"lift\"><source id=\"times\"><float_array id=\"times-a\" count=\"3\">1 2 3</float_array><technique_common><accessor source=\"#times-a\" count=\"3\" stride=\"1\"><param name=\"TIME\" type=\"float\"/></accessor></technique_common></source><source id=\"angles\"><float_array id=\"angles-a\" count=\"3\">0 90 90</float_array><technique_common><accessor source=\"#angles-a\" count=\"3\" stride=\"1\"><param name=\"ANGLE\" type=\"float\"/></accessor></technique_common></source><source id=\"kinds\"><Name_array id=\"kinds-a\" count=\"3\">" );
	out.add ( interpolation ).letter ( ' ' ).add ( interpolation ).letter ( ' ' ).add ( interpolation ).add ( "</Name_array></source>" );
	out.add ( "<source id=\"ins\"><float_array id=\"ins-a\" count=\"6\">0.6 0 1.6 90 2.6 90</float_array><technique_common><accessor source=\"#ins-a\" count=\"3\" stride=\"2\"><param name=\"X\" type=\"float\"/><param name=\"Y\" type=\"float\"/></accessor></technique_common></source><source id=\"outs\"><float_array id=\"outs-a\" count=\"6\">1.4 0 2.4 90 3.4 90</float_array><technique_common><accessor source=\"#outs-a\" count=\"3\" stride=\"2\"><param name=\"X\" type=\"float\"/><param name=\"Y\" type=\"float\"/></accessor></technique_common></source>" );
	out.add ( "<sampler id=\"turning\"><input semantic=\"INPUT\" source=\"#times\"/><input semantic=\"OUTPUT\" source=\"#angles\"/><input semantic=\"INTERPOLATION\" source=\"#kinds\"/><input semantic=\"IN_TANGENT\" source=\"#ins\"/><input semantic=\"OUT_TANGENT\" source=\"#outs\"/></sampler><channel source=\"#turning\" target=\"high-bone/bend.ANGLE\"/></animation>" );
	out.add ( "<animation id=\"swell\"><source id=\"sizes\"><float_array id=\"sizes-a\" count=\"3\">0 1 0</float_array><technique_common><accessor source=\"#sizes-a\" count=\"3\" stride=\"1\"><param type=\"float\"/></accessor></technique_common></source><sampler id=\"swelling\"><input semantic=\"INPUT\" source=\"#times\"/><input semantic=\"OUTPUT\" source=\"#sizes\"/></sampler><channel source=\"#swelling\" target=\"arm-weights(0)\"/></animation></library_animations>" );
	out.add ( "<library_animation_clips><animation_clip id=\"c1\" name=\"Lift\" start=\"1\" end=\"3\"><instance_animation url=\"#lift\"/></animation_clip><animation_clip id=\"c2\" name=\"Swell\" start=\"1\" end=\"2\"><instance_animation url=\"#swell\"/></animation_clip></library_animation_clips>" );
	out.add ( "<library_visual_scenes><visual_scene id=\"s\"><node id=\"low-bone\" sid=\"low\" type=\"JOINT\"><node id=\"high-bone\" sid=\"high\" type=\"JOINT\"><translate>0 1 0</translate><rotate sid=\"bend\">0 0 1 0</rotate></node></node><node id=\"body\"><instance_controller url=\"#arm-skin\"><skeleton>#low-bone</skeleton></instance_controller></node><node id=\"twin\"><translate>5 0 0</translate><instance_controller url=\"#arm-morph\"/></node></visual_scene></library_visual_scenes><scene><instance_visual_scene url=\"#s\"/></scene></COLLADA>" );

	return out.take ( );

}

bool tests::collada_open ( const stock::text& file, const stock::text& folder, models::model& out, stock::text& why ) {

	return models::collada_read ( reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ), folder, out, why );

}

bool tests::collada_opens ( check& report, const stock::text& file, models::model& out ) {

	stock::text why;
	bool opened = collada_open ( file, stock::text ( ), out, why );

	return report.expect ( opened, opened ? "the file opens" : why.get ( ) );

}

bool tests::collada_near ( const models::model_vertex& vertex, float x, float y, float z ) {

	return stock::abs ( vertex.position [ 0 ] - x ) + stock::abs ( vertex.position [ 1 ] - y ) + stock::abs ( vertex.position [ 2 ] - z ) < 0.0001f;

}

int32_t tests::collada_corner ( const models::model& made, float x, float y, float z ) {

	for ( int32_t i = 0; i < made.vertices.count ( ); i++ )
		if ( collada_near ( made.vertices [ i ], x, y, z ) )
			return i;

	return -1;

}

void tests::collada_reads_nodes_materials_and_maps ( check& report ) {

	stock::text root;
	stock::text why;
	stock::text file = collada_bench ( "Y_UP", "1" );
	models::model shape;
	stock::list < stock::text > beside;

	if ( !report.expect ( os::folder_temp_make ( "lathe-dae", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	stock::text path = stock::path_join ( root, "rack.dae" );

	assets_png ( stock::path_join ( root, "wood grain.png" ), 2, 2, 120 );
	assets_png ( stock::path_join ( root, "lumps.png" ), 2, 2, 128 );
	os::file_save ( path, file.get ( ), file.size ( ) );
	models::loading_side_files ( path, beside );
	report.expect ( beside.count ( ) == 2 && beside.find ( stock::text ( "wood grain.png" ) ) >= 0 && beside.find ( stock::text ( "lumps.png" ) ) >= 0, "the pictures it names are shipped with it" );

	bool opened = models::model_load ( path, shape, why );

	if ( report.expect ( opened, why.get ( ) ) ) {

		const models::model_part& red = shape.parts [ 0 ].material == "Red" ? shape.parts [ 0 ] : shape.parts [ 1 ];
		const models::model_part& wood = shape.parts [ 0 ].material == "Red" ? shape.parts [ 1 ] : shape.parts [ 0 ];

		report.expect ( shape.nodes.count ( ) == 2 && shape.nodes [ 1 ].name == "Tile one" && shape.nodes [ 1 ].parent == 0 && shape.parts.count ( ) == 2 && shape.indices.count ( ) == 12, "the tree of nodes and a part for each material" );
		report.expect ( red.material == "Red" && red.color [ 0 ] == 1.0f && red.color [ 1 ] == 0.0f && red.color [ 3 ] == 0.5f && red.glow [ 1 ] == 0.25f && stock::abs ( red.rough - 0.25f ) < 0.0001f, "color, glow, clearness and shine come from the effect" );
		report.expect ( wood.image >= 0 && wood.bumps >= 0 && shape.images [ wood.image ].name == "wood grain.png" && !shape.images [ wood.image ].bytes.empty ( ), "a picture named by another PC's path is found beside the file" );

		int32_t corner = collada_corner ( shape, 10.0f, 22.0f, 30.0f );

		report.expect ( corner >= 0 && collada_corner ( shape, 8.0f, 20.0f, 30.0f ) >= 0, "nodes move, turn and size what they hold" );
		report.expect ( corner >= 0 && shape.vertices [ corner ].uv [ 0 ] == 1.0f && shape.vertices [ corner ].uv [ 1 ] == 1.0f && stock::abs ( shape.vertices [ corner ].normal [ 2 ] - 1.0f ) < 0.0001f, "with normals, and texture places turned top down" );

	}

	os::folder_remove_tree ( root );

}

void tests::collada_turns_axes_and_units ( check& report ) {

	models::model shape;

	collada_opens ( report, collada_bench ( "Z_UP", "0.01" ), shape );
	report.expect ( collada_corner ( shape, 0.1f, 0.3f, -0.22f ) >= 0 && stock::abs ( shape.vertices [ 0 ].normal [ 1 ] - 1.0f ) < 0.0001f, "Z up in centimeters becomes Y up in meters" );
	report.expect ( stock::abs ( shape.nodes [ 0 ].rest.position.y - 0.3f ) < 0.0001f && stock::abs ( shape.nodes [ 1 ].rest.scale.x - 2.0f ) < 0.0001f, "in the nodes too" );
	report.expect ( collada_opens ( report, collada_bench ( "X_UP", "1" ), shape ) && collada_corner ( shape, -22.0f, 10.0f, 30.0f ) >= 0, "and X up as well" );

}

void tests::collada_reads_every_kind_of_faces ( check& report ) {

	const char* shapes [ 4 ] = { "<polygons count=\"2\"><input semantic=\"VERTEX\" source=\"#v\" offset=\"0\"/><p>0 1 2 3</p><ph><p>0 1 2</p><h>1 2 3</h></ph></polygons>", "<trifans count=\"1\"><input semantic=\"VERTEX\" source=\"#v\" offset=\"0\"/><p>0 1 2 3</p></trifans>", "<tristrips count=\"1\"><input semantic=\"VERTEX\" source=\"#v\" offset=\"0\"/><p>0 1 3 2</p></tristrips>", "<polylist count=\"2\"><input semantic=\"VERTEX\" source=\"#v\" offset=\"1\"/><vcount>3 3</vcount><p>9 0 9 1 9 2 9 0 9 2 9 3</p></polylist>" };
	const int32_t wanted [ 4 ] = { 9, 6, 6, 6 };

	for ( int32_t i = 0; i < 4; i++ ) {

		stock::writer file;
		models::model shape;
		bool up = true;

		file.add ( "<COLLADA><library_geometries><geometry id=\"g\"><mesh><source id=\"p\"><float_array id=\"a\" count=\"12\">0 0 0 1 0 0 1 1 0 0 1 0</float_array><technique_common><accessor source=\"#a\" count=\"4\" stride=\"3\"/></technique_common></source><vertices id=\"v\"><input semantic=\"POSITION\" source=\"#p\"/></vertices>" ).add ( shapes [ i ] ).add ( "</mesh></geometry></library_geometries></COLLADA>" );

		if ( !collada_opens ( report, file.take ( ), shape ) )
			continue;

		for ( const models::model_vertex& one : shape.vertices )
			up = up && one.normal [ 2 ] > 0.99f;

		report.expect ( shape.indices.count ( ) == wanted [ i ] && up, "polygons, fans, strips and lists all face the same way" );

	}

}

void tests::collada_bends_a_skin_with_its_motion ( check& report ) {

	const char* kinds [ 3 ] = { "LINEAR", "STEP", "BEZIER" };
	const float halfway [ 3 ] = { 45.0f, 0.0f, 45.0f };

	for ( int32_t i = 0; i < 3; i++ ) {

		models::model shape;
		stock::list < stock::matrix4 > deltas;
		stock::list < stock::matrix4 > joints;

		if ( !collada_opens ( report, collada_arm ( kinds [ i ] ), shape ) )
			continue;

		if ( !report.expect ( shape.skins.count ( ) == 1 && shape.skins [ 0 ].joints.count ( ) == 2 && shape.clips.count ( ) == 2 && shape.clips [ 0 ].name == "Lift" && shape.clips [ 0 ].length == 2.0f, "a skin and two named clips are read" ) )
			continue;

		int32_t top = -1;

		for ( int32_t v = 0; v < shape.binds.count ( ); v++ )
			if ( shape.binds [ v ].skin == 0 && shape.binds [ v ].position [ 0 ] == 1.0f && shape.binds [ v ].position [ 1 ] == 2.0f )
				top = v;

		report.expect ( top >= 0 && collada_near ( shape.vertices [ top ], 1.0f, 2.0f, 0.0f ), "at rest it stands where it was drawn" );

		for ( int32_t step = 0; step < 2 && top >= 0; step++ ) {

			float angle = ( step == 0 ? halfway [ i ] : 90.0f ) * stock::pi_float / 180.0f;
			models::model_vertex moved;

			models::model_pose ( shape.nodes, &shape.clips [ 0 ], step == 0 ? 0.5f : 1.5f, deltas );
			models::model_skin_matrices ( shape.skins [ 0 ], shape.nodes, deltas, joints );
			models::model_skin_vertex ( shape.binds [ top ], joints, moved );
			report.expect ( collada_near ( moved, stock::cos ( angle ) - stock::sin ( angle ), 1.0f + stock::sin ( angle ) + stock::cos ( angle ), 0.0f ), "its upper half turns with the bone" );

		}

		if ( i != 2 )
			continue;

		models::model_vertex early;

		models::model_pose ( shape.nodes, &shape.clips [ 0 ], 0.2f, deltas );
		models::model_skin_matrices ( shape.skins [ 0 ], shape.nodes, deltas, joints );
		models::model_skin_vertex ( shape.binds [ top ], joints, early );
		report.expect ( early.position [ 0 ] > stock::cos ( 0.3141f ) - stock::sin ( 0.3141f ) + 0.05f, "a curved key starts slower than a straight one" );

	}

}

void tests::collada_names_a_lone_motion ( check& report ) {

	stock::text file = collada_arm ( "LINEAR" );
	int32_t clips = file.find ( "<library_animation_clips>" );
	int32_t scenes = file.find ( "<library_visual_scenes>" );
	int32_t start = file.find ( "<library_animations>" ) + stock::length ( "<library_animations>" );
	int32_t end = file.find ( "</library_animations>" );

	for ( int32_t named = 0; named < 2; named++ ) {

		models::model shape;
		stock::writer out;

		out.add ( file.part ( 0, start ) ).add ( named == 1 ? "<animation name=\"Wave\">" : "" ).add ( file.part ( start, end - start ) ).add ( named == 1 ? "</animation>" : "" );
		out.add ( file.part ( end, clips - end ) ).add ( file.part ( scenes, file.size ( ) - scenes ) );

		if ( collada_opens ( report, out.take ( ), shape ) )
			report.expect ( shape.clips.count ( ) == 1 && shape.clips [ 0 ].name == ( named == 1 ? "Wave" : "Motion" ), named == 1 ? "all under one named animation is a clip of its name" : "animations of several kinds are one clip named Motion" );

	}

}

void tests::collada_moves_blend_shapes ( check& report ) {

	models::model shape;
	stock::list < float > weights;

	if ( !collada_opens ( report, collada_arm ( "LINEAR" ), shape ) || !report.expect ( shape.morphs.count ( ) == 1 && shape.nodes [ 3 ].weights.count ( ) == 1, "a blend shape is read" ) )
		return;

	const models::model_morph& morph = shape.morphs [ 0 ];
	float reach = 0.0f;

	for ( int32_t i = 0; i < morph.count; i++ )
		reach = stock::max ( reach, morph.positions [ i * 3 + 2 ] );

	report.expect ( reach == 1.0f && shape.nodes [ 3 ].morph_names [ 0 ] == "bulge" && shape.nodes [ 3 ].weights [ 0 ] == 0.25f, "with its name, how far it moves and its weight at rest" );
	models::model_weights ( shape.nodes, &shape.clips [ 1 ], 0.5f, weights );
	report.expect ( weights.count ( ) == 1 && stock::abs ( weights [ 0 ] - 0.5f ) < 0.0001f, "and its weight moves with a clip" );

}

void tests::collada_brings_cameras_and_lights ( check& report ) {

	models::model shape;
	stock::text file = collada_bench ( "Y_UP", "1" );
	int32_t at = file.find ( "<library_visual_scenes>" );
	int32_t end = file.find ( "</visual_scene>" );
	stock::writer more;

	more.add ( file.get ( ), at ).add ( "<library_cameras><camera id=\"eye\"><optics><technique_common><perspective><xfov>90</xfov><aspect_ratio>1</aspect_ratio><znear>0.5</znear><zfar>50</zfar></perspective></technique_common></optics></camera></library_cameras><library_lights><light id=\"sun\"><technique_common><directional><color>2 1 1</color></directional></technique_common></light><light id=\"cone\"><technique_common><spot><color>1 1 1</color><quadratic_attenuation>1</quadratic_attenuation><falloff_angle>40</falloff_angle></spot></technique_common></light></library_lights>" );
	more.add ( file.get ( ) + at, end - at ).add ( "<node id=\"view\"><instance_camera url=\"#eye\"/></node><node id=\"day\"><instance_light url=\"#sun\"/></node><node id=\"lamp\"><instance_light url=\"#cone\"/></node>" ).add ( file.get ( ) + end, file.size ( ) - end );
	collada_opens ( report, more.take ( ), shape );

	if ( !report.expect ( shape.cameras.count ( ) == 1 && shape.lamps.count ( ) == 2, "a camera and two lights are read" ) )
		return;

	report.expect ( stock::abs ( shape.cameras [ 0 ].field - 90.0f ) < 0.01f && shape.cameras [ 0 ].near == 0.5f && shape.cameras [ 0 ].far == 50.0f && shape.nodes [ shape.cameras [ 0 ].node ].name == "view", "the camera sees as wide and as far as it says" );
	report.expect ( shape.lamps [ 0 ].kind == models::lamp_kind::SUN && shape.lamps [ 0 ].strength == 2.0f && shape.lamps [ 0 ].color [ 1 ] == 0.5f && shape.lamps [ 1 ].kind == models::lamp_kind::SPOT && shape.lamps [ 1 ].cone == 40.0f, "the lights keep their color, strength and cone" );

}

void tests::collada_refuses_broken_files ( check& report ) {

	const char* broken [ 5 ] = { "", "<COLLADA", "<svg/>", "<COLLADA></COLLADA>", "<COLLADA><library_geometries><geometry id=\"g\" name=\"Bad\"><mesh><source id=\"p\"><float_array id=\"a\">0 0 0 1 0 0 1 1 0</float_array><technique_common><accessor source=\"#a\" count=\"3\" stride=\"3\"/></technique_common></source><vertices id=\"v\"><input semantic=\"POSITION\" source=\"#p\"/></vertices><triangles><input semantic=\"VERTEX\" source=\"#v\" offset=\"0\"/><p>0 1 7</p></triangles></mesh></geometry></library_geometries></COLLADA>" };
	const char* said [ 5 ] = { "empty", "line 1", "not a COLLADA file", "no faces", "Bad" };

	for ( int32_t i = 0; i < 5; i++ ) {

		models::model shape;
		stock::text why;
		bool refused = !collada_open ( stock::text ( broken [ i ] ), stock::text ( ), shape, why ) && why.find ( said [ i ] ) >= 0 && shape.vertices.empty ( );

		report.expect ( refused, why.get ( ) );

	}

	stock::writer loop;
	models::model shape;
	stock::text why;

	loop.add ( "<COLLADA><library_nodes><node id=\"a\"><instance_node url=\"#a\"/><instance_node url=\"#a\"/></node></library_nodes><library_visual_scenes><visual_scene id=\"s\"><node><instance_node url=\"#a\"/></node></visual_scene></library_visual_scenes></COLLADA>" );

	bool refused = !collada_open ( loop.take ( ), stock::text ( ), shape, why );

	report.expect ( refused && why.find ( "loop" ) >= 0, why.get ( ) );

}

void tests::collada_survives_damage ( check& report ) {

	stock::random_state random = stock::random_seeded ( 33 );
	const stock::text files [ 2 ] = { collada_bench ( "Z_UP", "0.01" ), collada_arm ( "BEZIER" ) };
	const char* spoils [ 6 ] = { "-1", "99999999999", "1e39", "#", "nan", "0" };
	int32_t opened = 0;
	bool sane = true;

	for ( int32_t round = 0; round < COLLADA_ROUNDS; round++ ) {

		const stock::text& whole = files [ round & 1 ];
		stock::list < char > broken;
		models::model shape;
		stock::text why;

		broken.add ( whole.get ( ), whole.size ( ) );

		for ( int32_t i = 0; i < 1 + round % 4; i++ ) {

			int32_t at = static_cast < int32_t > ( stock::random_range ( random, 0, broken.count ( ) - 16 ) );

			if ( round % 3 == 0 ) {

				broken [ at ] = static_cast < char > ( stock::random_range ( random, 0, 255 ) );

				continue;

			}

			while ( at < broken.count ( ) - 16 && !( broken [ at ] >= '0' && broken [ at ] <= '9' ) )
				at++;

			const char* spoil = spoils [ stock::random_range ( random, 0, 5 ) ];

			for ( int32_t k = 0; spoil [ k ]; k++ )
				broken [ at + k ] = spoil [ k ];

		}

		if ( !collada_open ( stock::text ( broken.data ( ), broken.count ( ) ), stock::text ( ), shape, why ) ) {

			sane = sane && !why.empty ( ) && shape.vertices.empty ( );

			continue;

		}

		opened++;
		sane = sane && models::model_valid ( shape, why );

	}

	report.expect ( sane && opened > 0 && opened < COLLADA_ROUNDS, stock::writer ( ).number ( opened ).add ( " of " ).number ( COLLADA_ROUNDS ).add ( " damaged files still open, the rest are refused with a reason" ).get ( ) );

}

void tests::collada_tests ( suite& into ) {

	into.add ( "collada_reads_nodes_materials_and_maps", collada_reads_nodes_materials_and_maps );
	into.add ( "collada_turns_axes_and_units", collada_turns_axes_and_units );
	into.add ( "collada_reads_every_kind_of_faces", collada_reads_every_kind_of_faces );
	into.add ( "collada_bends_a_skin_with_its_motion", collada_bends_a_skin_with_its_motion );
	into.add ( "collada_names_a_lone_motion", collada_names_a_lone_motion );
	into.add ( "collada_moves_blend_shapes", collada_moves_blend_shapes );
	into.add ( "collada_brings_cameras_and_lights", collada_brings_cameras_and_lights );
	into.add ( "collada_refuses_broken_files", collada_refuses_broken_files );
	into.add ( "collada_survives_damage", collada_survives_damage );

}