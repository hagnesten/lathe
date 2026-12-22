#include "models/fbx/writing/writing.h"
#include "models/embedding/embedding.h"
#include "models/fbx/attributes/attributes.h"
#include "models/fbx/curves/curves.h"
#include "models/fbx/layers/layers.h"
#include "models/fbx/objects/objects.h"
#include "models/fixtures/fixtures.h"
#include "os/files/files/files.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::fbx_save ( const model& from, const stock::text& path, stock::text& why ) {

	stock::list < uint8_t > made;

	if ( !fbx_write ( from, made, why ) )
		return false;

	if ( os::file_replace ( path, made ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

	return false;

}

bool models::fbx_write ( const model& from, stock::list < uint8_t >& out, stock::text& why ) {

	fbx_writing to;

	out.clear ( );

	if ( !fbx_write_check ( from, why ) )
		return false;

	to.from = &from;
	fbx_records_start ( to.out );
	fbx_write_plan ( to );
	fbx_write_head ( to );
	fbx_write_definitions ( to );
	fbx_begin ( to.out, "Objects" );
	fbx_write_nodes ( to );
	fbx_write_fixtures ( to );
	fbx_write_materials ( to );
	fbx_write_groups ( to );
	fbx_write_clips ( to );
	fbx_end ( to.out );
	fbx_write_ties ( to );
	fbx_records_finish ( to.out );

	if ( to.out.full ) {

		why = stock::text ( "the model is too large for one FBX file" );

		return false;

	}

	for ( int32_t k = 0; k < FBX_WRITE_KINDS; k++ )
		stock::write_le32 ( to.out.bytes.data ( ) + to.places [ k ], static_cast < uint32_t > ( to.counts [ k ] ) );

	out = stock::move ( to.out.bytes );

	return true;

}

bool models::fbx_write_check ( const model& from, stock::text& why ) {

	for ( const model_part& part : from.parts ) {

		bool inside = part.first_index >= 0 && part.index_count >= 0 && part.index_count <= from.indices.count ( ) - part.first_index;

		for ( int32_t i = 0; inside && i < part.index_count; i++ )
			inside = from.indices [ part.first_index + i ] < static_cast < uint32_t > ( from.vertices.count ( ) );

		if ( inside )
			continue;

		why = stock::text ( "the model names a point it does not have" );

		return false;

	}

	return true;

}

void models::fbx_write_plan ( fbx_writing& to ) {

	const model& from = *to.from;
	stock::list < stock::transform > locals;

	for ( const model_node& node : from.nodes ) {

		locals.push ( node.rest );
		to.nodes.push ( to.next++ );

	}

	model_worlds ( from.nodes, locals, to.worlds );

	for ( const stock::matrix4& world : to.worlds ) {

		stock::matrix4 back;

		if ( !stock::invert ( world, back ) )
			back = stock::matrix4 ( );

		to.backs.push ( back );

	}

	for ( int32_t p = 0; p < from.parts.count ( ); p++ ) {

		const model_part& part = from.parts [ p ];
		int32_t node = part.node >= 0 && part.node < from.nodes.count ( ) ? part.node : -1;
		int32_t skin = fbx_bent ( from, part.skin ) ? part.skin : -1;
		int32_t found = -1;
		int32_t look = -1;
		bool taken = node < 0;

		if ( part.index_count < 3 )
			continue;

		for ( int32_t g = 0; g < to.groups.count ( ); g++ ) {

			taken = taken || to.groups [ g ].node == node;

			if ( to.groups [ g ].node == node && to.groups [ g ].skin == skin )
				found = g;

		}

		for ( int32_t m = 0; m < to.looks.count ( ) && look < 0; m++ )
			if ( embedding_same_look ( from.parts [ to.looks [ m ] ], part ) )
				look = m;

		if ( look < 0 ) {

			look = to.looks.count ( );
			to.looks.push ( p );
			to.materials.push ( to.next++ );

		}

		if ( found < 0 ) {

			fbx_group made;

			found = to.groups.count ( );
			made.node = node;
			made.skin = skin;
			made.object = taken ? to.next++ : to.nodes [ node ];
			to.groups.push ( stock::move ( made ) );

		}

		to.groups [ found ].parts.push ( p );

		if ( to.groups [ found ].looks.find ( look ) < 0 )
			to.groups [ found ].looks.push ( look );

	}

	to.videos.fill ( from.images.count ( ), -1 );

	if ( !from.morphs.empty ( ) )
		to.shapes.fill ( from.vertices.count ( ), 0 );

	for ( const model_morph& morph : from.morphs )
		for ( int32_t i = 0; i < morph.count && morph.first_vertex + i < to.shapes.count ( ); i++ ) {

			float row [ 6 ] = { morph.positions [ i * 3 ], morph.positions [ i * 3 + 1 ], morph.positions [ i * 3 + 2 ], 0.0f, 0.0f, 0.0f };
			uint64_t& shape = to.shapes [ morph.first_vertex + i ];

			for ( int32_t k = 0; k < 3 && !morph.normals.empty ( ); k++ )
				row [ 3 + k ] = morph.normals [ i * 3 + k ];

			shape = stock::hash_bytes ( row, sizeof ( row ), stock::hash_fold ( shape + 1, static_cast < uint64_t > ( morph.target ) + 1 ) );

		}

}

bool models::fbx_bent ( const model& from, int32_t skin ) {

	return skin >= 0 && skin < from.skins.count ( ) && from.binds.count ( ) == from.vertices.count ( );

}

void models::fbx_write_head ( fbx_writing& to ) {

	fbx_records& out = to.out;

	fbx_begin ( out, "FBXHeaderExtension" );
	fbx_say ( out, "FBXHeaderVersion", 1003 );
	fbx_say ( out, "FBXVersion", FBX_RECORDS_VERSION );
	fbx_say ( out, "EncryptionType", 0 );
	fbx_say ( out, "Creator", "Lathe" );
	fbx_begin ( out, "SceneInfo" );
	fbx_put_letters ( out, "GlobalInfo\0\1SceneInfo", 21 );
	fbx_put ( out, "UserData" );
	fbx_say ( out, "Type", "UserData" );
	fbx_say ( out, "Version", 100 );
	fbx_begin ( out, "Properties70" );
	fbx_property_text ( out, "Original|ApplicationName", "KString", "", "Lathe" );
	fbx_property_text ( out, "LastSaved|ApplicationName", "KString", "", "Lathe" );
	fbx_end ( out );
	fbx_end ( out );
	fbx_end ( out );
	fbx_records_mark ( out, "FileId" );
	fbx_say ( out, "CreationTime", FBX_RECORDS_TIME );
	fbx_say ( out, "Creator", "Lathe" );
	fbx_begin ( out, "GlobalSettings" );
	fbx_say ( out, "Version", 1000 );
	fbx_begin ( out, "Properties70" );
	fbx_property_whole ( out, "UpAxis", "int", "Integer", 1 );
	fbx_property_whole ( out, "UpAxisSign", "int", "Integer", 1 );
	fbx_property_whole ( out, "FrontAxis", "int", "Integer", 2 );
	fbx_property_whole ( out, "FrontAxisSign", "int", "Integer", 1 );
	fbx_property_whole ( out, "CoordAxis", "int", "Integer", 0 );
	fbx_property_whole ( out, "CoordAxisSign", "int", "Integer", 1 );
	fbx_property_real ( out, "UnitScaleFactor", "double", "Number", "", 100.0 );
	fbx_property_real ( out, "OriginalUnitScaleFactor", "double", "Number", "", 100.0 );
	fbx_property_whole ( out, "TimeMode", "enum", "", 3 );
	fbx_property_time ( out, "TimeSpanStart", 0 );
	fbx_property_time ( out, "TimeSpanStop", FBX_TICKS_PER_SECOND );
	fbx_property_real ( out, "CustomFrameRate", "double", "Number", "", FBX_WRITE_FRAMES );
	fbx_end ( out );
	fbx_end ( out );
	fbx_begin ( out, "Documents" );
	fbx_say ( out, "Count", 1 );
	fbx_begin ( out, "Document" );
	fbx_put ( out, to.next++ );
	fbx_put ( out, "Scene" );
	fbx_put ( out, "Scene" );
	fbx_begin ( out, "RootNode" );
	fbx_put ( out, int64_t { 0 } );
	fbx_end ( out );
	fbx_end ( out );
	fbx_end ( out );
	fbx_begin ( out, "References" );
	fbx_end ( out );

}

void models::fbx_write_definitions ( fbx_writing& to ) {

	const char* const kinds [ FBX_WRITE_KINDS ] = { "GlobalSettings", "Model", "NodeAttribute", "Geometry", "Material", "Texture", "Video", "Deformer", "Pose", "AnimationStack", "AnimationLayer", "AnimationCurveNode", "AnimationCurve", nullptr };
	fbx_records& out = to.out;

	to.counts [ 0 ] = 1;
	fbx_begin ( out, "Definitions" );
	fbx_say ( out, "Version", 100 );
	fbx_begin ( out, "Count" );
	fbx_put ( out, 0 );
	to.places [ FBX_WRITE_KINDS - 1 ] = out.bytes.count ( ) - 4;
	fbx_end ( out );

	for ( int32_t k = 0; kinds [ k ]; k++ ) {

		fbx_begin ( out, "ObjectType" );
		fbx_put ( out, kinds [ k ] );
		fbx_begin ( out, "Count" );
		fbx_put ( out, 0 );
		to.places [ k ] = out.bytes.count ( ) - 4;
		fbx_end ( out );
		fbx_end ( out );

	}

	to.counts [ FBX_WRITE_KINDS - 1 ] = 1;
	fbx_end ( out );

}

int64_t models::fbx_object_begin ( fbx_writing& to, const char* kind, int64_t id, const stock::text& name, const char* label, const char* sort ) {

	const char* const kinds [ FBX_WRITE_KINDS - 1 ] = { "GlobalSettings", "Model", "NodeAttribute", "Geometry", "Material", "Texture", "Video", "Deformer", "Pose", "AnimationStack", "AnimationLayer", "AnimationCurveNode", "AnimationCurve" };
	stock::writer whole;

	if ( id == 0 )
		id = to.next++;

	for ( int32_t k = 0; k < FBX_WRITE_KINDS - 1; k++ )
		if ( stock::equal ( kinds [ k ], kind ) ) {

			to.counts [ k ]++;
			to.counts [ FBX_WRITE_KINDS - 1 ]++;

		}

	whole.add ( name ).letter ( '\0' ).letter ( '\1' ).add ( label );
	fbx_begin ( to.out, kind );
	fbx_put ( to.out, id );
	fbx_put_letters ( to.out, whole.get ( ), whole.size ( ) );
	fbx_put ( to.out, sort );

	return id;

}

void models::fbx_tie_add ( fbx_writing& to, int64_t child, int64_t parent, const char* property ) {

	fbx_tie made;

	made.child = child;
	made.parent = parent;
	made.property = property;
	to.ties.push ( made );

}

void models::fbx_write_ties ( fbx_writing& to ) {

	fbx_begin ( to.out, "Connections" );

	for ( const fbx_tie& tie : to.ties ) {

		fbx_begin ( to.out, "C" );
		fbx_put ( to.out, tie.property ? "OP" : "OO" );
		fbx_put ( to.out, tie.child );
		fbx_put ( to.out, tie.parent );

		if ( tie.property )
			fbx_put ( to.out, tie.property );

		fbx_end ( to.out );

	}

	fbx_end ( to.out );

}

void models::fbx_write_nodes ( fbx_writing& to ) {

	const model& from = *to.from;
	stock::list < uint8_t > joints;

	joints.fill ( from.nodes.count ( ), 0 );

	for ( const model_skin& skin : from.skins )
		for ( int32_t joint : skin.joints )
			if ( joint >= 0 && joint < joints.count ( ) )
				joints [ joint ] = 1;

	for ( int32_t n = 0; n < from.nodes.count ( ); n++ ) {

		const model_node& node = from.nodes [ n ];
		bool holds = false;

		for ( const fbx_group& group : to.groups )
			holds = holds || group.object == to.nodes [ n ];

		stock::text name = node.name.empty ( ) ? stock::writer ( ).add ( "Node " ).number ( n + 1 ).take ( ) : node.name;
		int64_t parent = node.parent >= 0 && node.parent < from.nodes.count ( ) ? to.nodes [ node.parent ] : 0;

		fbx_write_node ( to, to.nodes [ n ], name, holds ? "Mesh" : joints [ n ] ? "LimbNode" : "Null", node.rest, parent );

		if ( holds )
			continue;

		int64_t attribute = fbx_object_begin ( to, "NodeAttribute", 0, name, "NodeAttribute", joints [ n ] ? "LimbNode" : "Null" );

		fbx_say ( to.out, "TypeFlags", joints [ n ] ? "Skeleton" : "Null" );
		fbx_end ( to.out );
		fbx_tie_add ( to, attribute, to.nodes [ n ], nullptr );

	}

	for ( const fbx_group& group : to.groups ) {

		bool own = group.node < 0 || group.object != to.nodes [ group.node ];
		stock::text name = group.node < 0 ? stock::text ( "Model" ) : stock::writer ( ).add ( from.nodes [ group.node ].name ).add ( " mesh" ).take ( );

		if ( own )
			fbx_write_node ( to, group.object, name, "Mesh", stock::transform ( ), group.node < 0 ? 0 : to.nodes [ group.node ] );

	}

}

void models::fbx_write_node ( fbx_writing& to, int64_t id, const stock::text& name, const char* sort, const stock::transform& place, int64_t parent ) {

	const double none [ 3 ] = { 0.0, 0.0, 0.0 };
	double degrees [ 3 ] = { 0.0, 0.0, 0.0 };
	fbx_records& out = to.out;

	fbx_turn_degrees ( place.rotation, none, degrees );
	fbx_object_begin ( to, "Model", id, name, "Model", sort );
	fbx_say ( out, "Version", 232 );
	fbx_begin ( out, "Properties70" );
	fbx_property_whole ( out, "InheritType", "enum", "", 1 );
	fbx_property_whole ( out, "DefaultAttributeIndex", "int", "Integer", 0 );
	fbx_property_vector ( out, "Lcl Translation", "Lcl Translation", "", "A", place.position.x, place.position.y, place.position.z );
	fbx_property_vector ( out, "Lcl Rotation", "Lcl Rotation", "", "A", degrees [ 0 ], degrees [ 1 ], degrees [ 2 ] );
	fbx_property_vector ( out, "Lcl Scaling", "Lcl Scaling", "", "A", place.scale.x, place.scale.y, place.scale.z );
	fbx_end ( out );
	fbx_say ( out, "Culling", "CullingOff" );
	fbx_end ( out );
	fbx_tie_add ( to, id, parent, nullptr );

}

void models::fbx_write_fixtures ( fbx_writing& to ) {

	const model& from = *to.from;
	const stock::quaternion lamp_turn = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, stock::pi_float * 0.5f );
	const stock::quaternion camera_turn = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f );

	for ( int32_t i = 0; i < from.lamps.count ( ) + from.cameras.count ( ); i++ ) {

		int32_t c = i - from.lamps.count ( );
		int32_t node = c < 0 ? from.lamps [ i ].node : from.cameras [ c ].node;
		stock::vector3 ahead = c < 0 ? from.lamps [ i ].ahead : from.cameras [ c ].ahead;
		stock::vector3 up = c < 0 ? from.lamps [ i ].up : from.cameras [ c ].up;
		bool held = node >= 0 && node < from.nodes.count ( );
		int64_t object = to.next++;
		stock::transform place;
		stock::writer name;

		if ( held )
			name.add ( from.nodes [ node ].name ).letter ( ' ' );

		name.add ( c < 0 ? "light" : "camera" );
		place.rotation = stock::normalize ( stock::look_rotation ( ahead, up ) * ( c < 0 ? lamp_turn : camera_turn ) );
		fbx_write_node ( to, object, name.take ( ), c < 0 ? "Light" : "Camera", place, held ? to.nodes [ node ] : 0 );

		if ( c < 0 )
			fbx_write_light ( to, from.lamps [ i ], object );
		else
			fbx_write_camera ( to, from.cameras [ c ], object );

	}

}

void models::fbx_write_light ( fbx_writing& to, const model_lamp& lamp, int64_t object ) {

	fbx_records& out = to.out;
	bool sun = lamp.kind == lamp_kind::SUN;
	double strength = sun ? lamp.strength : fixture_lamp_power ( lamp );
	int64_t attribute = fbx_object_begin ( to, "NodeAttribute", 0, stock::text ( "Light" ), "NodeAttribute", "Light" );

	fbx_say ( out, "TypeFlags", "Light" );
	fbx_say ( out, "GeometryVersion", 124 );
	fbx_begin ( out, "Properties70" );
	fbx_property_whole ( out, "LightType", "enum", "", sun ? 1 : lamp.kind == lamp_kind::SPOT ? 2 : 0 );
	fbx_property_whole ( out, "CastLight", "bool", "", 1 );
	fbx_property_vector ( out, "Color", "Color", "", "A", lamp.color [ 0 ], lamp.color [ 1 ], lamp.color [ 2 ] );
	fbx_property_real ( out, "Intensity", "Number", "", "A", strength * 100.0 );
	fbx_property_whole ( out, "DecayType", "enum", "", sun ? 0 : 2 );

	if ( !sun ) {

		fbx_property_whole ( out, "EnableFarAttenuation", "bool", "", 1 );
		fbx_property_real ( out, "FarAttenuationEnd", "double", "Number", "", lamp.range );

	}

	if ( lamp.kind == lamp_kind::SPOT ) {

		fbx_property_real ( out, "InnerAngle", "Number", "", "A", lamp.inner );
		fbx_property_real ( out, "OuterAngle", "Number", "", "A", lamp.cone );

	}

	fbx_end ( out );
	fbx_end ( out );
	fbx_tie_add ( to, attribute, object, nullptr );

}

void models::fbx_write_camera ( fbx_writing& to, const model_camera& camera, int64_t object ) {

	fbx_records& out = to.out;
	double slope = stock::tan ( stock::radians ( stock::clamp ( static_cast < double > ( camera.field ), 1.0, 170.0 ) * 0.5 ) );
	double film = FBX_WRITE_SHUTTER / FBX_INCH;
	double shape = FBX_WRITE_WIDE / FBX_WRITE_HIGH;
	int64_t attribute = fbx_object_begin ( to, "NodeAttribute", 0, stock::text ( "Camera" ), "NodeAttribute", "Camera" );

	fbx_say ( out, "TypeFlags", "Camera" );
	fbx_say ( out, "GeometryVersion", 124 );
	fbx_begin ( out, "Properties70" );
	fbx_property_real ( out, "AspectWidth", "double", "Number", "", FBX_WRITE_WIDE );
	fbx_property_real ( out, "AspectHeight", "double", "Number", "", FBX_WRITE_HIGH );
	fbx_property_real ( out, "FilmWidth", "double", "Number", "", film * shape );
	fbx_property_real ( out, "FilmHeight", "double", "Number", "", film );
	fbx_property_real ( out, "FilmAspectRatio", "double", "Number", "", shape );
	fbx_property_whole ( out, "ApertureMode", "enum", "", 2 );
	fbx_property_real ( out, "FieldOfView", "FieldOfView", "", "A", camera.field );
	fbx_property_real ( out, "FocalLength", "Number", "", "A", FBX_WRITE_SHUTTER * 0.5 / slope );
	fbx_property_real ( out, "NearPlane", "double", "Number", "", camera.near );
	fbx_property_real ( out, "FarPlane", "double", "Number", "", camera.far );
	fbx_property_whole ( out, "CameraProjectionType", "enum", "", 0 );
	fbx_end ( out );
	fbx_end ( out );
	fbx_tie_add ( to, attribute, object, nullptr );

}

void models::fbx_write_materials ( fbx_writing& to ) {

	const model& from = *to.from;
	fbx_records& out = to.out;

	for ( int32_t m = 0; m < to.looks.count ( ); m++ ) {

		const model_part& part = from.parts [ to.looks [ m ] ];
		double rough = 1.0 - stock::clamp ( static_cast < double > ( part.rough ), 0.0, 1.0 );
		double lit = stock::max ( stock::max ( part.color [ 0 ], part.color [ 1 ] ), part.color [ 2 ] );
		double glow = stock::max ( stock::max ( part.glow [ 0 ], part.glow [ 1 ] ), part.glow [ 2 ] );
		double full = part.image >= 0 && lit > 0.0 ? lit : 1.0;
		double bright = glow > 0.0 ? glow : 1.0;

		fbx_object_begin ( to, "Material", to.materials [ m ], part.material.empty ( ) ? stock::text ( "Material" ) : part.material, "Material", "" );
		fbx_say ( out, "Version", 102 );
		fbx_say ( out, "ShadingModel", "phong" );
		fbx_say ( out, "MultiLayer", 0 );
		fbx_begin ( out, "Properties70" );
		fbx_property_vector ( out, "DiffuseColor", "Color", "", "A", part.color [ 0 ] / full, part.color [ 1 ] / full, part.color [ 2 ] / full );
		fbx_property_real ( out, "DiffuseFactor", "Number", "", "A", full );
		fbx_property_vector ( out, "EmissiveColor", "Color", "", "A", part.glow [ 0 ] / bright, part.glow [ 1 ] / bright, part.glow [ 2 ] / bright );
		fbx_property_real ( out, "EmissiveFactor", "Number", "", "A", glow );
		fbx_property_vector ( out, "TransparentColor", "Color", "", "A", 1.0, 1.0, 1.0 );
		fbx_property_real ( out, "TransparencyFactor", "Number", "", "A", 1.0 - part.color [ 3 ] );
		fbx_property_real ( out, "Opacity", "double", "Number", "", part.color [ 3 ] );
		fbx_property_vector ( out, "SpecularColor", "Color", "", "A", 1.0, 1.0, 1.0 );
		fbx_property_real ( out, "SpecularFactor", "Number", "", "A", 0.25 );
		fbx_property_real ( out, "Shininess", "Number", "", "A", rough * rough * 100.0 );
		fbx_property_real ( out, "ShininessExponent", "Number", "", "A", rough * rough * 100.0 );
		fbx_property_vector ( out, "ReflectionColor", "Color", "", "A", 1.0, 1.0, 1.0 );
		fbx_property_real ( out, "ReflectionFactor", "Number", "", "A", part.metal );
		fbx_property_real ( out, "BumpFactor", "double", "Number", "", part.bump_scale );
		fbx_end ( out );
		fbx_end ( out );
		fbx_write_texture ( to, to.materials [ m ], part.image, "DiffuseColor" );
		fbx_write_texture ( to, to.materials [ m ], part.bumps, "NormalMap" );
		fbx_write_texture ( to, to.materials [ m ], part.glow_image, "EmissiveColor" );

	}

}

int64_t models::fbx_write_video ( fbx_writing& to, int32_t image ) {

	const model& from = *to.from;
	stock::list < uint8_t > bytes;
	bool jpeg = false;

	if ( image < 0 || image >= from.images.count ( ) )
		return 0;

	if ( to.videos [ image ] >= 0 )
		return to.videos [ image ];

	if ( !embedding_picture ( from.images [ image ], bytes, jpeg ) ) {

		to.videos [ image ] = 0;

		return 0;

	}

	stock::text stem = stock::path_stem ( from.images [ image ].name );
	stock::writer file;

	if ( stem.empty ( ) )
		file.add ( "Picture " ).number ( image + 1 );
	else
		file.add ( stem );

	file.add ( jpeg ? ".jpg" : ".png" );
	to.videos [ image ] = fbx_object_begin ( to, "Video", 0, file.get ( ), "Video", "Clip" );
	fbx_say ( to.out, "Type", "Clip" );
	fbx_begin ( to.out, "Properties70" );
	fbx_property_text ( to.out, "Path", "KString", "XRefUrl", file.get ( ) );
	fbx_end ( to.out );
	fbx_say ( to.out, "UseMipMap", 0 );
	fbx_say ( to.out, "Filename", file.get ( ) );
	fbx_say ( to.out, "RelativeFilename", file.get ( ) );
	fbx_begin ( to.out, "Content" );
	fbx_put_raw ( to.out, bytes );
	fbx_end ( to.out );
	fbx_end ( to.out );

	return to.videos [ image ];

}

void models::fbx_write_texture ( fbx_writing& to, int64_t material, int32_t image, const char* slot ) {

	int64_t video = fbx_write_video ( to, image );

	if ( video == 0 )
		return;

	stock::text name = stock::path_stem ( to.from->images [ image ].name );
	int64_t texture = fbx_object_begin ( to, "Texture", 0, name, "Texture", "" );
	stock::writer whole;

	whole.add ( name ).letter ( '\0' ).letter ( '\1' ).add ( "Texture" );
	fbx_say ( to.out, "Type", "TextureVideoClip" );
	fbx_say ( to.out, "Version", 202 );
	fbx_begin ( to.out, "TextureName" );
	fbx_put_letters ( to.out, whole.get ( ), whole.size ( ) );
	fbx_end ( to.out );
	fbx_begin ( to.out, "Properties70" );
	fbx_property_text ( to.out, "UVSet", "KString", "", "UVMap" );
	fbx_property_whole ( to.out, "UseMaterial", "bool", "", 1 );
	fbx_end ( to.out );
	fbx_end ( to.out );
	fbx_tie_add ( to, texture, material, slot );
	fbx_tie_add ( to, video, texture, nullptr );

}

void models::fbx_write_groups ( fbx_writing& to ) {

	for ( fbx_group& group : to.groups ) {

		fbx_write_mesh ( to, group );

		for ( int32_t look : group.looks )
			fbx_tie_add ( to, to.materials [ look ], group.object, nullptr );

	}

}

void models::fbx_shell_make ( fbx_writing& to, const fbx_group& group, fbx_shell& shell ) {

	const model& from = *to.from;
	stock::matrix4 back = group.node < 0 ? stock::matrix4 ( ) : to.backs [ group.node ];
	bool mirrored = stock::determinant ( back ) < 0.0f;
	stock::lookup seen;
	stock::list < int32_t > chain;

	shell.point_of.fill ( from.vertices.count ( ), -1 );

	for ( int32_t p : group.parts ) {

		const model_part& part = from.parts [ p ];

		for ( int32_t i = 0; i + 2 < part.index_count; i += 3 ) {

			int32_t slot = 0;

			while ( slot < group.looks.count ( ) - 1 && !embedding_same_look ( from.parts [ to.looks [ group.looks [ slot ] ] ], part ) )
				slot++;

			shell.slots.push ( slot );

			for ( int32_t k = 0; k < 3; k++ )
				shell.corners.push ( static_cast < int32_t > ( from.indices [ part.first_index + i + ( mirrored && k > 0 ? 3 - k : k ) ] ) );

		}

	}

	for ( int32_t v : shell.corners ) {

		fbx_point made;

		if ( shell.point_of [ v ] >= 0 )
			continue;

		const float* place = group.skin >= 0 ? from.binds [ v ].position : from.vertices [ v ].position;

		for ( int32_t k = 0; k < 3; k++ )
			made.place [ k ] = place [ k ];

		for ( int32_t k = 0; group.skin >= 0 && k < MODEL_INFLUENCES; k++ ) {

			made.weights [ k ] = from.binds [ v ].weights [ k ];
			made.joints [ k ] = made.weights [ k ] > 0.0f ? from.binds [ v ].joints [ k ] : 0;

		}

		if ( !to.shapes.empty ( ) ) {

			made.shape_low = static_cast < uint32_t > ( to.shapes [ v ] );
			made.shape_high = static_cast < uint32_t > ( to.shapes [ v ] >> 32 );

		}

		uint64_t key = stock::hash_bytes ( &made, sizeof ( made ) );
		int32_t head = stock::lookup_find ( seen, key );
		int32_t found = head;

		while ( found >= 0 && !stock::bytes_equal ( &shell.points [ found ], &made, sizeof ( made ) ) )
			found = chain [ found ];

		if ( found < 0 ) {

			found = shell.points.count ( );
			shell.points.push ( made );
			chain.push ( head );
			stock::lookup_set ( seen, key, found );

		}

		shell.point_of [ v ] = found;
		shell.used.push ( v );

	}

	for ( fbx_point& point : shell.points ) {

		stock::vector3 local = stock::transform_point ( back, { point.place [ 0 ], point.place [ 1 ], point.place [ 2 ] } );

		point.place [ 0 ] = local.x;
		point.place [ 1 ] = local.y;
		point.place [ 2 ] = local.z;

	}

}

void models::fbx_write_mesh ( fbx_writing& to, fbx_group& group ) {

	fbx_shell shell;
	fbx_records& out = to.out;
	stock::list < double > places;
	stock::list < int32_t > polygons;
	stock::text name = group.node < 0 ? stock::text ( "Model" ) : to.from->nodes [ group.node ].name;

	fbx_shell_make ( to, group, shell );

	for ( const fbx_point& point : shell.points )
		for ( float part : point.place )
			places.push ( stock::is_finite ( part ) ? part : 0.0 );

	for ( int32_t i = 0; i < shell.corners.count ( ); i++ ) {

		int32_t point = shell.point_of [ shell.corners [ i ] ];

		polygons.push ( i % 3 == 2 ? ~point : point );

	}

	group.geometry = fbx_object_begin ( to, "Geometry", 0, name, "Geometry", "Mesh" );
	fbx_say ( out, "GeometryVersion", 124 );
	fbx_say_list ( out, "Vertices", places );
	fbx_say_list ( out, "PolygonVertexIndex", polygons );
	fbx_write_corners ( to, group, shell );
	fbx_end ( out );
	fbx_tie_add ( to, group.geometry, group.object, nullptr );

	if ( group.skin >= 0 )
		fbx_write_skin ( to, group, shell );

	if ( group.node >= 0 )
		fbx_write_shapes ( to, group, shell );

}

void models::fbx_write_layer ( fbx_writing& to, const char* layer, const char* data, const stock::list < double >& values ) {

	fbx_begin ( to.out, layer );
	fbx_put ( to.out, 0 );
	fbx_say ( to.out, "Version", 101 );
	fbx_say ( to.out, "Name", "" );
	fbx_say ( to.out, "MappingInformationType", "ByPolygonVertex" );
	fbx_say ( to.out, "ReferenceInformationType", "Direct" );
	fbx_say_list ( to.out, data, values );
	fbx_end ( to.out );

}

void models::fbx_write_corners ( fbx_writing& to, const fbx_group& group, const fbx_shell& shell ) {

	const model& from = *to.from;
	const char* const layers [ 5 ] = { "LayerElementNormal", "LayerElementBinormal", "LayerElementTangent", "LayerElementUV", "LayerElementMaterial" };
	fbx_records& out = to.out;
	stock::matrix3 straight = group.node < 0 ? stock::matrix3 ( ) : stock::upper ( to.backs [ group.node ] );
	stock::matrix3 turning = group.node < 0 ? stock::matrix3 ( ) : stock::transpose ( stock::upper ( to.worlds [ group.node ] ) );
	float hand = stock::determinant ( straight ) < 0.0f ? -1.0f : 1.0f;
	stock::list < double > normals;
	stock::list < double > tangents;
	stock::list < double > binormals;
	stock::list < double > uvs;
	stock::list < int32_t > places;
	stock::list < int32_t > row_of;

	row_of.fill ( from.vertices.count ( ), -1 );

	for ( int32_t i = 0; i < shell.used.count ( ); i++ ) {

		const float* uv = from.vertices [ shell.used [ i ] ].uv;

		row_of [ shell.used [ i ] ] = i;
		uvs.push ( stock::is_finite ( uv [ 0 ] ) ? uv [ 0 ] : 0.0 );
		uvs.push ( stock::is_finite ( uv [ 1 ] ) ? 1.0 - uv [ 1 ] : 0.0 );

	}

	for ( int32_t v : shell.corners ) {

		const float* facing = group.skin >= 0 ? from.binds [ v ].normal : from.vertices [ v ].normal;
		const float* along = group.skin >= 0 ? from.binds [ v ].tangent : from.vertices [ v ].tangent;
		stock::vector3 normal = stock::normalize ( turning * stock::vector3 { facing [ 0 ], facing [ 1 ], facing [ 2 ] } );
		stock::vector3 tangent = stock::normalize ( straight * stock::vector3 { along [ 0 ], along [ 1 ], along [ 2 ] } );

		if ( !( stock::length_squared ( normal ) > 0.0f ) )
			normal = { 0.0f, 1.0f, 0.0f };

		if ( !( stock::length_squared ( tangent ) > 0.0f ) )
			tangent = stock::any_perpendicular ( normal );

		stock::vector3 across = stock::cross ( normal, tangent ) * ( along [ 3 ] * hand < 0.0f ? 1.0f : -1.0f );
		const float rows [ 9 ] = { normal.x, normal.y, normal.z, tangent.x, tangent.y, tangent.z, across.x, across.y, across.z };

		for ( int32_t k = 0; k < 3; k++ ) {

			normals.push ( rows [ k ] );
			tangents.push ( rows [ 3 + k ] );
			binormals.push ( rows [ 6 + k ] );

		}

		places.push ( row_of [ v ] );

	}

	fbx_write_layer ( to, layers [ 0 ], "Normals", normals );
	fbx_write_layer ( to, layers [ 1 ], "Binormals", binormals );
	fbx_write_layer ( to, layers [ 2 ], "Tangents", tangents );
	fbx_begin ( out, layers [ 3 ] );
	fbx_put ( out, 0 );
	fbx_say ( out, "Version", 101 );
	fbx_say ( out, "Name", "UVMap" );
	fbx_say ( out, "MappingInformationType", "ByPolygonVertex" );
	fbx_say ( out, "ReferenceInformationType", "IndexToDirect" );
	fbx_say_list ( out, "UV", uvs );
	fbx_say_list ( out, "UVIndex", places );
	fbx_end ( out );
	fbx_begin ( out, layers [ 4 ] );
	fbx_put ( out, 0 );
	fbx_say ( out, "Version", 101 );
	fbx_say ( out, "Name", "" );
	fbx_say ( out, "MappingInformationType", "ByPolygon" );
	fbx_say ( out, "ReferenceInformationType", "IndexToDirect" );
	fbx_say_list ( out, "Materials", shell.slots );
	fbx_end ( out );
	fbx_begin ( out, "Layer" );
	fbx_put ( out, 0 );
	fbx_say ( out, "Version", 100 );

	for ( const char* layer : layers ) {

		fbx_begin ( out, "LayerElement" );
		fbx_say ( out, "Type", layer );
		fbx_say ( out, "TypedIndex", 0 );
		fbx_end ( out );

	}

	fbx_end ( out );

}

void models::fbx_write_matrix ( fbx_writing& to, const char* name, const stock::matrix4& matrix ) {

	stock::list < double > cells;

	for ( const stock::vector4& column : matrix.columns ) {

		cells.push ( column.x );
		cells.push ( column.y );
		cells.push ( column.z );
		cells.push ( column.w );

	}

	fbx_say_list ( to.out, name, cells );

}

void models::fbx_write_skin ( fbx_writing& to, const fbx_group& group, const fbx_shell& shell ) {

	const model_skin& skin = to.from->skins [ group.skin ];
	fbx_records& out = to.out;
	int32_t count = skin.joints.count ( );
	stock::matrix4 world = group.node < 0 ? stock::matrix4 ( ) : to.worlds [ group.node ];
	stock::matrix4 back;
	stock::list < stock::matrix4 > binds;
	stock::list < stock::list < int32_t > > points;
	stock::list < stock::list < double > > weights;
	int64_t deformer = fbx_object_begin ( to, "Deformer", 0, skin.name, "Deformer", "Skin" );

	if ( !stock::invert ( world, back ) )
		world = stock::matrix4 ( );

	fbx_say ( out, "Version", 101 );
	fbx_say ( out, "Link_DeformAcuracy", 50.0 );
	fbx_end ( out );
	fbx_tie_add ( to, deformer, group.geometry, nullptr );
	points.fill ( count, stock::list < int32_t > ( ) );
	weights.fill ( count, stock::list < double > ( ) );

	for ( int32_t p = 0; p < shell.points.count ( ); p++ )
		for ( int32_t k = 0; k < MODEL_INFLUENCES; k++ ) {

			int32_t joint = shell.points [ p ].joints [ k ];

			if ( !( shell.points [ p ].weights [ k ] > 0.0f ) || joint < 0 || joint >= count )
				continue;

			points [ joint ].push ( p );
			weights [ joint ].push ( shell.points [ p ].weights [ k ] );

		}

	for ( int32_t j = 0; j < count; j++ ) {

		int32_t node = skin.joints [ j ];
		stock::matrix4 bind = j < skin.inverse_binds.count ( ) ? skin.inverse_binds [ j ] : stock::matrix4 ( );
		stock::matrix4 link;

		if ( node < 0 || node >= to.nodes.count ( ) ) {

			binds.push ( link );

			continue;

		}

		if ( !stock::invert ( bind, link ) )
			link = to.worlds [ node ];

		int64_t cluster = fbx_object_begin ( to, "Deformer", 0, to.from->nodes [ node ].name, "SubDeformer", "Cluster" );

		binds.push ( link );
		fbx_say ( out, "Version", 100 );
		fbx_begin ( out, "UserData" );
		fbx_put ( out, "" );
		fbx_put ( out, "" );
		fbx_end ( out );

		if ( !points [ j ].empty ( ) ) {

			fbx_say_list ( out, "Indexes", points [ j ] );
			fbx_say_list ( out, "Weights", weights [ j ] );

		}

		fbx_write_matrix ( to, "Transform", bind * world );
		fbx_write_matrix ( to, "TransformLink", link );
		fbx_end ( out );
		fbx_tie_add ( to, cluster, deformer, nullptr );
		fbx_tie_add ( to, to.nodes [ node ], cluster, nullptr );

	}

	fbx_object_begin ( to, "Pose", 0, skin.name, "Pose", "BindPose" );
	fbx_say ( out, "Type", "BindPose" );
	fbx_say ( out, "Version", 100 );
	fbx_say ( out, "NbPoseNodes", count + 1 );

	for ( int32_t j = -1; j < count; j++ ) {

		int32_t node = j < 0 ? 0 : skin.joints [ j ];

		if ( node < 0 || node >= to.nodes.count ( ) )
			continue;

		fbx_begin ( out, "PoseNode" );
		fbx_begin ( out, "Node" );
		fbx_put ( out, j < 0 ? group.object : to.nodes [ node ] );
		fbx_end ( out );
		fbx_write_matrix ( to, "Matrix", j < 0 ? world : binds [ j ] );
		fbx_end ( out );

	}

	fbx_end ( out );

}

void models::fbx_write_shapes ( fbx_writing& to, fbx_group& group, const fbx_shell& shell ) {

	const model& from = *to.from;
	const model_node& node = from.nodes [ group.node ];
	fbx_records& out = to.out;
	stock::matrix3 straight = stock::upper ( to.backs [ group.node ] );
	stock::matrix3 turning = stock::transpose ( stock::upper ( to.worlds [ group.node ] ) );
	stock::list < double > whole;
	int64_t blend = 0;

	whole.push ( 100.0 );

	for ( int32_t t = 0; t < node.weights.count ( ); t++ ) {

		stock::text name = t < node.morph_names.count ( ) && !node.morph_names [ t ].empty ( ) ? node.morph_names [ t ] : stock::writer ( ).add ( "Shape " ).number ( t + 1 ).take ( );
		stock::list < uint8_t > given;
		stock::list < int32_t > indexes;
		stock::list < double > moves;
		stock::list < double > bends;

		given.fill ( shell.points.count ( ), 0 );

		for ( const model_morph& morph : from.morphs )
			for ( int32_t i = 0; morph.node == group.node && morph.target == t && i < morph.count; i++ ) {

				int32_t v = morph.first_vertex + i;
				int32_t point = v < shell.point_of.count ( ) ? shell.point_of [ v ] : -1;

				if ( point < 0 || given [ point ] )
					continue;

				stock::vector3 move = straight * stock::vector3 { morph.positions [ i * 3 ], morph.positions [ i * 3 + 1 ], morph.positions [ i * 3 + 2 ] };
				stock::vector3 bend;

				if ( !morph.normals.empty ( ) )
					bend = turning * stock::vector3 { morph.normals [ i * 3 ], morph.normals [ i * 3 + 1 ], morph.normals [ i * 3 + 2 ] };

				if ( stock::length_squared ( move ) == 0.0f && stock::length_squared ( bend ) == 0.0f )
					continue;

				const float row [ 6 ] = { move.x, move.y, move.z, bend.x, bend.y, bend.z };

				given [ point ] = 1;
				indexes.push ( point );

				for ( int32_t k = 0; k < 3; k++ ) {

					moves.push ( row [ k ] );
					bends.push ( row [ 3 + k ] );

				}

			}

		if ( blend == 0 ) {

			blend = fbx_object_begin ( to, "Deformer", 0, node.name, "Deformer", "BlendShape" );
			fbx_say ( out, "Version", 100 );
			fbx_end ( out );
			fbx_tie_add ( to, blend, group.geometry, nullptr );

		}

		int64_t channel = fbx_object_begin ( to, "Deformer", 0, name, "SubDeformer", "BlendShapeChannel" );

		fbx_say ( out, "Version", 100 );
		fbx_say ( out, "DeformPercent", node.weights [ t ] * 100.0 );
		fbx_begin ( out, "Properties70" );
		fbx_property_real ( out, "DeformPercent", "Number", "", "A", node.weights [ t ] * 100.0 );
		fbx_end ( out );
		fbx_say_list ( out, "FullWeights", whole );
		fbx_end ( out );
		fbx_tie_add ( to, channel, blend, nullptr );
		group.channels.push ( channel );

		int64_t shape = fbx_object_begin ( to, "Geometry", 0, name, "Geometry", "Shape" );

		fbx_say ( out, "Version", 100 );
		fbx_say_list ( out, "Indexes", indexes );
		fbx_say_list ( out, "Vertices", moves );
		fbx_say_list ( out, "Normals", bends );
		fbx_end ( out );
		fbx_tie_add ( to, shape, channel, nullptr );

	}

}

void models::fbx_write_clips ( fbx_writing& to ) {

	fbx_records& out = to.out;

	for ( const model_clip& clip : to.from->clips ) {

		int64_t stop = fbx_ticks ( clip.length );
		int64_t stack = fbx_object_begin ( to, "AnimationStack", 0, clip.name, "AnimStack", "" );

		fbx_begin ( out, "Properties70" );
		fbx_property_time ( out, "LocalStart", 0 );
		fbx_property_time ( out, "LocalStop", stop );
		fbx_property_time ( out, "ReferenceStart", 0 );
		fbx_property_time ( out, "ReferenceStop", stop );
		fbx_end ( out );
		fbx_end ( out );

		int64_t layer = fbx_object_begin ( to, "AnimationLayer", 0, clip.name, "AnimLayer", "" );

		fbx_end ( out );
		fbx_tie_add ( to, layer, stack, nullptr );

		for ( const model_channel& channel : clip.channels )
			if ( channel.node >= 0 && channel.node < to.nodes.count ( ) )
				fbx_write_channel ( to, layer, clip, channel );

	}

}

void models::fbx_write_channel ( fbx_writing& to, int64_t layer, const model_clip& clip, const model_channel& channel ) {

	const char* const axes [ 3 ] = { "d|X", "d|Y", "d|Z" };
	const char* const weight [ 1 ] = { "d|DeformPercent" };
	const char* const names [ 3 ] = { "T", "R", "S" };
	const char* const properties [ 3 ] = { "Lcl Translation", "Lcl Rotation", "Lcl Scaling" };
	int32_t parts = model_channel_parts ( channel );
	int32_t flags = channel.blend == MODEL_STEP ? FBX_KEY_CONSTANT : FBX_KEY_LINEAR;
	stock::list < float > times;
	stock::list < float > values;
	stock::list < float > row;
	double degrees [ 3 ] = { 0.0, 0.0, 0.0 };

	if ( parts <= 0 || channel.times.empty ( ) )
		return;

	fbx_channel_times ( channel, times );
	row.fill ( parts, 0.0f );
	values.reserve ( times.count ( ) * parts );

	for ( float time : times ) {

		model_sample ( channel, time, row.data ( ) );

		if ( channel.path == MODEL_TURN ) {

			double turned [ 3 ] = { };

			fbx_turn_degrees ( { row [ 0 ], row [ 1 ], row [ 2 ], row [ 3 ] }, degrees, turned );

			for ( int32_t k = 0; k < 3; k++ ) {

				degrees [ k ] = turned [ k ];
				values.push ( static_cast < float > ( turned [ k ] ) );

			}

			continue;

		}

		for ( float one : row )
			values.push ( channel.path == MODEL_WEIGHTS ? one * 100.0f : one );

	}

	if ( channel.path != MODEL_WEIGHTS ) {

		fbx_write_curves ( to, layer, to.nodes [ channel.node ], names [ channel.path ], properties [ channel.path ], axes, 3, times, values, flags );

		return;

	}

	for ( const fbx_group& group : to.groups )
		for ( int32_t t = 0; group.node == channel.node && t < group.channels.count ( ) && t < parts; t++ ) {

			stock::list < float > one;

			for ( int32_t i = 0; i < times.count ( ); i++ )
				one.push ( values [ i * parts + t ] );

			fbx_write_curves ( to, layer, group.channels [ t ], "DeformPercent", "DeformPercent", weight, 1, times, one, flags );

		}

}

void models::fbx_write_curves ( fbx_writing& to, int64_t layer, int64_t object, const char* name, const char* property, const char* const* parts, int32_t count, const stock::list < float >& times, const stock::list < float >& values, int32_t flags ) {

	fbx_records& out = to.out;
	int64_t holder = fbx_object_begin ( to, "AnimationCurveNode", 0, stock::text ( name ), "AnimCurveNode", "" );

	fbx_begin ( out, "Properties70" );

	for ( int32_t k = 0; k < count; k++ )
		fbx_property_real ( out, parts [ k ], "Number", "", "A", values [ k ] );

	fbx_end ( out );
	fbx_end ( out );
	fbx_tie_add ( to, holder, layer, nullptr );
	fbx_tie_add ( to, holder, object, property );

	for ( int32_t k = 0; k < count; k++ ) {

		stock::list < int64_t > ticks;
		stock::list < float > keys;
		stock::list < float > data;
		stock::list < int32_t > sorts;
		stock::list < int32_t > uses;

		for ( int32_t i = 0; i < times.count ( ); i++ ) {

			int64_t tick = fbx_ticks ( times [ i ] );

			if ( !ticks.empty ( ) && tick <= ticks.back ( ) )
				continue;

			ticks.push ( tick );
			keys.push ( values [ i * count + k ] );

		}

		sorts.push ( flags );
		uses.push ( ticks.count ( ) );
		data.fill ( 4, 0.0f );

		int64_t curve = fbx_object_begin ( to, "AnimationCurve", 0, stock::text ( ), "AnimCurve", "" );

		fbx_say ( out, "Default", static_cast < double > ( keys [ 0 ] ) );
		fbx_say ( out, "KeyVer", 4008 );
		fbx_say_list ( out, "KeyTime", ticks );
		fbx_say_list ( out, "KeyValueFloat", keys );
		fbx_say_list ( out, "KeyAttrFlags", sorts );
		fbx_say_list ( out, "KeyAttrDataFloat", data );
		fbx_say_list ( out, "KeyAttrRefCount", uses );
		fbx_end ( out );
		fbx_tie_add ( to, curve, holder, parts [ k ] );

	}

}

void models::fbx_channel_times ( const model_channel& channel, stock::list < float >& out ) {

	int32_t parts = model_channel_parts ( channel );
	bool bent = channel.blend == MODEL_CUBIC || ( channel.blend == MODEL_LINEAR && channel.path == MODEL_TURN );

	for ( int32_t i = 0; i < channel.times.count ( ); i++ ) {

		out.push ( channel.times [ i ] );

		if ( !bent || i + 1 >= channel.times.count ( ) )
			continue;

		float gap = channel.times [ i + 1 ] - channel.times [ i ];
		bool still = channel.blend == MODEL_LINEAR && channel.values.count ( ) >= ( i + 2 ) * parts && stock::bytes_equal ( channel.values.data ( ) + i * parts, channel.values.data ( ) + ( i + 1 ) * parts, static_cast < int64_t > ( parts ) * 4 );
		float pieces = still ? 1.0f : stock::ceil ( gap * FBX_WRITE_FRAMES - 0.001f );

		for ( int32_t p = 1; static_cast < float > ( p ) < pieces && out.count ( ) < FBX_WRITE_KEYS_MOST; p++ )
			out.push ( channel.times [ i ] + gap * static_cast < float > ( p ) / pieces );

	}

}

void models::fbx_turn_degrees ( stock::quaternion turn, const double* before, double* out ) {

	stock::matrix4 matrix = stock::rotation ( stock::normalize ( turn ) );
	double found [ 3 ] = { };

	fbx_degrees ( matrix, 0, found );

	double flat = stock::sqrt ( static_cast < double > ( matrix.columns [ 0 ].x ) * matrix.columns [ 0 ].x + static_cast < double > ( matrix.columns [ 0 ].y ) * matrix.columns [ 0 ].y );

	if ( flat <= FBX_WRITE_POLE ) {

		found [ 2 ] = before [ 2 ];
		found [ 0 ] += found [ 1 ] > 0.0 ? before [ 2 ] : -before [ 2 ];

	}

	double ways [ 2 ] [ 3 ] = { { found [ 0 ], found [ 1 ], found [ 2 ] }, { found [ 0 ] + 180.0, 180.0 - found [ 1 ], found [ 2 ] + 180.0 } };
	double far [ 2 ] = { 0.0, 0.0 };

	for ( int32_t w = 0; w < 2; w++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			ways [ w ] [ k ] -= 360.0 * stock::floor ( ( ways [ w ] [ k ] - before [ k ] ) / 360.0 + 0.5 );
			far [ w ] += stock::abs ( ways [ w ] [ k ] - before [ k ] );

		}

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = ways [ far [ 1 ] < far [ 0 ] ? 1 : 0 ] [ k ];

}

int64_t models::fbx_ticks ( double seconds ) {

	return static_cast < int64_t > ( stock::floor ( stock::clamp ( seconds, -1000000.0, 1000000.0 ) * static_cast < double > ( FBX_TICKS_PER_SECOND ) + 0.5 ) );

}