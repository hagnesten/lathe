#include "tests/guests_tests/guests_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/parcels_tests/parcels_tests.h"
#include "models/glb/glb.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/lines/lines.h"
#include "world/links/transforms/transforms.h"

tests::guests_bench::~guests_bench ( ) {

	if ( !root.empty ( ) )
		os::folder_remove_tree ( root );

}

void tests::guests_file ( const guests_bench& bench, const char* path, const char* id, const char* letters ) {

	build_write ( bench.project, path, letters );
	build_write ( bench.project, stock::writer ( ).add ( path ).add ( ".meta" ).take ( ).get ( ), stock::writer ( ).add ( "fileFormatVersion: 2\nguid: " ).add ( id ).add ( "\n" ).take ( ).get ( ) );

}

bool tests::guests_make ( guests_bench& bench, check& report ) {

	if ( !report.expect ( os::folder_temp_make ( "guests", bench.root ) == os::file_error::NONE, "a folder is made" ) )
		return false;

	bench.project = stock::path_join ( bench.root, "Harbor" );
	bench.game = stock::path_join ( bench.root, "game" );
	os::folder_create ( bench.game );

	build_write ( bench.project, "ProjectSettings/ProjectVersion.txt", "m_EditorVersion: 2022.3.10f1\nm_EditorVersionWithRevision: 2022.3.10f1 (ff3792e53c62)\n" );
	guests_file ( bench, "Assets/Code/Spinner.cs", "c0000000000000000000000000000001", "class Spinner {}\n" );
	guests_file ( bench, "Assets/Code/Unused.cs", "c0000000000000000000000000000002", "class Unused {}\n" );
	guests_file ( bench, "Assets/Sounds/hum.wav", "a0000000000000000000000000000001", "RIFF" );
	guests_file ( bench, "Assets/Art/smoke.shader", "a0000000000000000000000000000002", "Shader {}\n" );
	guests_file ( bench, "Assets/Art/Ground.mat", "b0000000000000000000000000000001", GUESTS_TESTS_HEAD "--- !u!21 &2100000\nMaterial:\n  m_Name: Ground\n  m_SavedProperties:\n    serializedVersion: 3\n    m_TexEnvs:\n    - _MainTex:\n        m_Texture: {fileID: 0}\n        m_Scale: {x: 1, y: 1}\n    m_Floats:\n    - _Glossiness: 0.25\n    - _Metallic: 0.5\n    m_Colors:\n    - _Color: {r: 0.2, g: 0.4, b: 0.6, a: 1}\n" );

	guests_file ( bench, "Assets/Prefabs/Lantern.prefab", "d0000000000000000000000000000001", GUESTS_TESTS_HEAD
		"--- !u!1 &10\nGameObject:\n  m_Component:\n  - component: {fileID: 11}\n  m_Name: Lantern\n  m_IsActive: 1\n"
		"--- !u!4 &11\nTransform:\n  m_GameObject: {fileID: 10}\n  m_LocalRotation: {x: 0, y: 0, z: 0, w: 1}\n  m_LocalPosition: {x: 0, y: 0, z: 0}\n  m_LocalScale: {x: 1, y: 1, z: 1}\n  m_Children:\n  - {fileID: 21}\n  m_Father: {fileID: 0}\n"
		"--- !u!65 &12\nBoxCollider:\n  m_GameObject: {fileID: 10}\n  m_Enabled: 1\n  m_Size: {x: 1, y: 1, z: 1}\n  m_Center: {x: 0, y: 0, z: 0}\n"
		"--- !u!1 &20\nGameObject:\n  m_Name: Flame\n  m_IsActive: 1\n"
		"--- !u!4 &21\nTransform:\n  m_GameObject: {fileID: 20}\n  m_LocalPosition: {x: 0, y: 1, z: 0.5}\n  m_Father: {fileID: 11}\n"
		"--- !u!108 &22\nLight:\n  m_GameObject: {fileID: 20}\n  m_Enabled: 1\n  m_Type: 2\n  m_Color: {r: 1, g: 0.5, b: 0.25, a: 1}\n  m_Intensity: 2\n  m_Range: 6\n" );

	guests_file ( bench, "Assets/Prefabs/Post.prefab", "d0000000000000000000000000000002", GUESTS_TESTS_HEAD
		"--- !u!1 &30\nGameObject:\n  m_Name: Post\n  m_IsActive: 1\n"
		"--- !u!4 &31\nTransform:\n  m_GameObject: {fileID: 30}\n  m_LocalPosition: {x: 0, y: 0, z: 0}\n  m_Father: {fileID: 0}\n"
		"--- !u!1001 &900\nPrefabInstance:\n  m_Modification:\n    m_TransformParent: {fileID: 31}\n    m_Modifications:\n    - target: {fileID: 11, guid: d0000000000000000000000000000001, type: 3}\n      propertyPath: m_LocalPosition.y\n      value: 3\n      objectReference: {fileID: 0}\n    m_RemovedComponents: []\n  m_SourcePrefab: {fileID: 100100000, guid: d0000000000000000000000000000001, type: 3}\n" );

	stock::writer deep;

	deep.add ( GUESTS_TESTS_HEAD
		"--- !u!1 &100\nGameObject:\n  m_Component:\n  - component: {fileID: 101}\n  - component: {fileID: 102}\n  m_Layer: 0\n  m_Name: Ground\n  m_IsActive: 1\n"
		"--- !u!4 &101\nTransform:\n  m_GameObject: {fileID: 100}\n  m_LocalRotation: {x: 0, y: 0, z: 0, w: 1}\n  m_LocalPosition: {x: 0, y: -1, z: 4}\n  m_LocalScale: {x: 1, y: 1, z: 1}\n  m_Father: {fileID: 0}\n  m_RootOrder: 1\n"
		"--- !u!33 &102\nMeshFilter:\n  m_GameObject: {fileID: 100}\n  m_Mesh: {fileID: 10209, guid: 0000000000000000e000000000000000, type: 0}\n"
		"--- !u!23 &103\nMeshRenderer:\n  m_GameObject: {fileID: 100}\n  m_Enabled: 1\n  m_Materials:\n  - {fileID: 2100000, guid: b0000000000000000000000000000001, type: 2}\n"
		"--- !u!64 &104\nMeshCollider:\n  m_GameObject: {fileID: 100}\n  m_Enabled: 1\n  m_Mesh: {fileID: 10209, guid: 0000000000000000e000000000000000, type: 0}\n" );
	deep.add (
		"--- !u!1 &110\nGameObject:\n  m_Name: \"Crate \\u2116 1\"\n  m_IsActive: 1\n"
		"--- !u!4 &111\nTransform:\n  m_GameObject: {fileID: 110}\n  m_LocalRotation: {x: 0, y: 0.7071068, z: 0, w: 0.7071068}\n  m_LocalPosition: {x: 1, y: 2, z: 3}\n  m_LocalScale: {x: 2, y: 2, z: 2}\n  m_Children:\n  - {fileID: 121}\n  m_Father: {fileID: 0}\n  m_RootOrder: 0\n"
		"--- !u!33 &112\nMeshFilter:\n  m_GameObject: {fileID: 110}\n  m_Mesh: {fileID: 10202, guid: 0000000000000000e000000000000000, type: 0}\n"
		"--- !u!23 &113\nMeshRenderer:\n  m_GameObject: {fileID: 110}\n  m_Enabled: 1\n  m_Materials: []\n"
		"--- !u!65 &114\nBoxCollider:\n  m_GameObject: {fileID: 110}\n  m_Enabled: 1\n  m_IsTrigger: 0\n  m_Size: {x: 1, y: 2, z: 3}\n  m_Center: {x: 0, y: 0, z: 0.5}\n"
		"--- !u!54 &115\nRigidbody:\n  m_GameObject: {fileID: 110}\n  m_Mass: 5\n  m_Drag: 0.5\n  m_AngularDrag: 0.05\n  m_UseGravity: 0\n  m_IsKinematic: 0\n  m_Constraints: 112\n"
		"--- !u!114 &116\nMonoBehaviour:\n  m_GameObject: {fileID: 110}\n  m_Enabled: 1\n  m_Script: {fileID: 11500000, guid: c0000000000000000000000000000001, type: 3}\n  m_Name: \n  speed: 3\n  axis: {x: 0, y: 1, z: 0}\n" );
	deep.add (
		"--- !u!1 &120\nGameObject:\n  m_Name: Lamp\n  m_IsActive: 1\n"
		"--- !u!4 &121\nTransform:\n  m_GameObject: {fileID: 120}\n  m_LocalPosition: {x: 0, y: 0, z: 1}\n  m_Father: {fileID: 111}\n"
		"--- !u!108 &122\nLight:\n  m_GameObject: {fileID: 120}\n  m_Enabled: 1\n  m_Type: 0\n  m_Intensity: 3\n  m_Range: 12\n  m_SpotAngle: 40\n  m_InnerSpotAngle: 20\n  m_Shadows:\n    m_Type: 2\n    m_Resolution: -1\n"
		"--- !u!1 &130\nGameObject:\n  m_Name: Eye\n  m_IsActive: 1\n"
		"--- !u!4 &131\nTransform:\n  m_GameObject: {fileID: 130}\n  m_LocalPosition: {x: 0, y: 1, z: -10}\n  m_Father: {fileID: 0}\n  m_RootOrder: 2\n"
		"--- !u!20 &132\nCamera:\n  m_GameObject: {fileID: 130}\n  m_Enabled: 1\n  near clip plane: 0.2\n  far clip plane: 400\n  field of view: 50\n  orthographic: 0\n"
		"--- !u!82 &133\nAudioSource:\n  m_GameObject: {fileID: 130}\n  m_Enabled: 1\n  m_audioClip: {fileID: 8300000, guid: a0000000000000000000000000000001, type: 3}\n  m_PlayOnAwake: 1\n  m_Volume: 0.5\n  m_Pitch: 1\n  Loop: 1\n  MinDistance: 2\n  MaxDistance: 30\n"
		"--- !u!1 &140\nGameObject:\n  m_Name: Off\n  m_IsActive: 0\n"
		"--- !u!4 &141\nTransform:\n  m_GameObject: {fileID: 140}\n  m_LocalPosition: {x: 0, y: 0, z: 0}\n  m_Father: {fileID: 0}\n" );
	deep.add (
		"--- !u!1001 &5000\nPrefabInstance:\n  m_ObjectHideFlags: 0\n  m_Modification:\n    m_TransformParent: {fileID: 0}\n    m_Modifications:\n"
		"    - target: {fileID: 11, guid: d0000000000000000000000000000001, type: 3}\n      propertyPath: m_LocalPosition.x\n      value: 7\n      objectReference: {fileID: 0}\n"
		"    - target: {fileID: 10, guid: d0000000000000000000000000000001, type: 3}\n      propertyPath: m_Name\n      value: Near lantern\n      objectReference: {fileID: 0}\n"
		"    m_RemovedComponents:\n    - {fileID: 12, guid: d0000000000000000000000000000001, type: 3}\n  m_SourcePrefab: {fileID: 100100000, guid: d0000000000000000000000000000001, type: 3}\n"
		"--- !u!4 &5100 stripped\nTransform:\n  m_CorrespondingSourceObject: {fileID: 21, guid: d0000000000000000000000000000001, type: 3}\n  m_PrefabInstance: {fileID: 5000}\n  m_PrefabAsset: {fileID: 0}\n"
		"--- !u!1 &150\nGameObject:\n  m_Name: Tag\n  m_IsActive: 1\n"
		"--- !u!4 &151\nTransform:\n  m_GameObject: {fileID: 150}\n  m_LocalPosition: {x: 0, y: 1, z: 0}\n  m_Father: {fileID: 5100}\n" );
	deep.add ( "--- !u!1001 &6000\nPrefabInstance:\n  m_Modification:\n    m_TransformParent: {fileID: 0}\n    m_Modifications:\n    - target: {fileID: " ).number ( 900 ^ 22 ).add ( ", guid: d0000000000000000000000000000002, type: 3}\n      propertyPath: m_Intensity\n      value: 9\n      objectReference: {fileID: 0}\n    - target: {fileID: " ).number ( 900 ^ 20 ).add ( ", guid: d0000000000000000000000000000002, type: 3}\n      propertyPath: m_Name\n      value: High flame\n      objectReference: {fileID: 0}\n    m_RemovedComponents: []\n  m_SourcePrefab: {fileID: 100100000, guid: d0000000000000000000000000000002, type: 3}\n" );
	guests_file ( bench, "Assets/Scenes/Quay.unity", "e0000000000000000000000000000001", deep.get ( ) );

	return true;

}

bool tests::guests_open ( const stock::text& path, world::world& out, check& report ) {

	stock::text whole = guests_read ( path );
	stock::text why;

	world::world_start ( out );

	bool fine = !whole.empty ( ) && world::scene_read ( out, whole.get ( ), whole.size ( ), why );

	world::transforms_update ( out );

	return report.expect ( fine, fine ? "Lathe opens the scene" : why.empty ( ) ? "the scene is there" : why.get ( ) );

}

world::entity tests::guests_named ( const world::world& in, const char* name ) {

	for ( int32_t i = 0; i < in.entities.slots.count ( ); i++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( i ) );
		world::own_name held;

		if ( one.valid ( ) && world::cells_read ( in, one, in.types.name, held ) && stock::equal ( world::cells_text ( in, held.value ), name ) )
			return one;

	}

	return world::entity ( );

}

bool tests::guests_at ( const world::world& in, const char* name, double x, double y, double z ) {

	world::entity one = guests_named ( in, name );

	if ( !one.valid ( ) )
		return false;

	world::placed_transform at = world::transforms_read ( in, one );

	return stock::abs ( at.position.x - x ) < 0.0001 && stock::abs ( at.position.y - y ) < 0.0001 && stock::abs ( at.position.z - z ) < 0.0001;

}

stock::text tests::guests_read ( const stock::text& path ) {

	stock::list < uint8_t > bytes;

	os::file_load ( path, bytes );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

void tests::guests_text_is_read ( check& report ) {

	const char* letters =
		"%YAML 1.1\r\n%TAG !u! tag:unity3d.com,2011:\r\n--- !u!114 &-42 stripped\r\nThing:\r\n  plain: some words: here\r\n  long: one\r\n    two\r\n  empty: \r\n  quoted: 'it''s'\r\n  marks: \"a\\tb\\u00e9\"\r\n"
		"  list:\r\n  - {fileID: 5, guid: ab, type: 3}\r\n  - first: 1\r\n    second:\r\n      deep: 2.5\r\n  - - 7\r\n    - 8\r\n  none: []\r\n  after: -3\r\n  text: |-\r\n    line one\r\n      line two\r\n--- !u!1 &7\r\nOther:\r\n  a: {b: [1, 2, {c: 3}],\r\n    d: \"x, y\"}\r\n";
	content::sheet made;
	stock::text why;

	if ( !report.expect ( content::sheets_read ( letters, stock::length ( letters ), made, why ), why.empty ( ) ? "it is read" : why.get ( ) ) )
		return;

	report.expect ( made.pages.count ( ) == 2 && made.pages [ 0 ].type == 114 && made.pages [ 0 ].id == -42 && made.pages [ 0 ].stripped && !made.pages [ 1 ].stripped, "each object has its kind and number" );

	int32_t thing = made.nodes [ made.pages [ 0 ].root ].first;
	int32_t list = content::sheets_child ( made, thing, "list" );
	int32_t first = made.nodes [ list ].first;
	int32_t second = made.nodes [ first ].next;

	report.expect ( content::sheets_key ( made, thing ) == "Thing" && content::sheets_text ( made, content::sheets_child ( made, thing, "plain" ) ) == "some words: here", "plain words go to the end of the line" );
	report.expect ( content::sheets_text ( made, content::sheets_child ( made, thing, "long" ) ) == "one two" && content::sheets_text ( made, content::sheets_child ( made, thing, "empty" ) ).empty ( ), "and on over lines set further in" );
	report.expect ( content::sheets_text ( made, content::sheets_child ( made, thing, "quoted" ) ) == "it's" && content::sheets_text ( made, content::sheets_child ( made, thing, "marks" ) ) == "a\tb\xC3\xA9", "quotes keep what is in them" );
	report.expect ( content::sheets_count ( made, list ) == 3 && content::sheets_whole ( made, content::sheets_child ( made, first, "fileID" ), 0 ) == 5, "a list may start under its own name" );
	report.expect ( content::sheets_real ( made, content::sheets_under ( made, second, "second", "deep" ), 0.0 ) == 2.5 && content::sheets_count ( made, made.nodes [ second ].next ) == 2, "and holds names and lists" );
	report.expect ( content::sheets_count ( made, content::sheets_child ( made, thing, "none" ) ) == 0 && content::sheets_whole ( made, content::sheets_child ( made, thing, "after" ), 0 ) == -3, "what follows the list belongs to the object again" );
	report.expect ( content::sheets_text ( made, content::sheets_child ( made, thing, "text" ) ) == "line one\n  line two", "standing text keeps its lines" );

	int32_t flow = content::sheets_child ( made, made.nodes [ made.pages [ 1 ].root ].first, "a" );

	report.expect ( content::sheets_count ( made, content::sheets_child ( made, flow, "b" ) ) == 3 && content::sheets_text ( made, content::sheets_child ( made, flow, "d" ) ) == "x, y", "braces and brackets nest and go over lines" );

}

void tests::guests_text_says_where_it_is_wrong ( check& report ) {

	const char* letters [ 5 ] = { "--- !u!1 &1\nA:\n  b: {c: 1\n", "--- !u!1 &1\nA:\n  b: \"open\n", "--- !u!1 &1\nA:\n  b: 1\n   c: 2\n  words\n", "--- !u!1 &1\nA:\n  b: \"\\q\"\n", "--- !u!1 &1\nA:\n    b:\n      c: 1\n  d: 2\n" };
	const char* wanted [ 5 ] = { "it ends before a bracket is closed", "it ends inside quotes", "line 5: a name with a colon belongs here", "line 3: a backslash", "line 5: " };
	stock::writer deep;
	content::sheet made;
	stock::text why;

	for ( int32_t i = 0; i < 5; i++ )
		report.expect ( !content::sheets_read ( letters [ i ], stock::length ( letters [ i ] ), made, why ) && why.find ( wanted [ i ] ) >= 0, why.empty ( ) ? wanted [ i ] : why.get ( ) );

	deep.add ( "--- !u!1 &1\nA: " ).repeat ( '[', 100000 );
	report.expect ( !content::sheets_read ( deep.get ( ), deep.size ( ), made, why ) && why.find ( "nested deeper" ) >= 0, "a hundred thousand brackets are refused" );

}

void tests::guests_scene_comes_over ( check& report ) {

	guests_bench bench;
	content::import_site site;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;
	world::world game;

	if ( !guests_make ( bench, report ) )
		return;

	site.root = bench.game;
	files.push ( bench.project );
	content::importing_files ( files, bench.game, done, nullptr, &site );

	for ( const content::import_result& one : done )
		report.expect ( one.fine, one.why.empty ( ) ? one.to.get ( ) : one.why.get ( ) );

	if ( !guests_open ( stock::path_join ( bench.game, "Harbor/Scenes/Quay.scene" ), game, report ) )
		return;

	stock::text whole = guests_read ( stock::path_join ( bench.game, "Harbor/Scenes/Quay.scene" ) );

	report.expect ( guests_at ( game, "Crate \xE2\x84\x96 1", 1.0, 2.0, -3.0 ) && guests_at ( game, "Ground", 0.0, -1.0, -4.0 ) && guests_at ( game, "Eye", 0.0, 1.0, 10.0 ), "everything stands where it stood, with z the other way" );
	report.expect ( guests_at ( game, "Lamp", 3.0, 2.0, -3.0 ), "a child follows its parent's turn and size" );
	report.expect ( whole.find ( "Off" ) < 0 && whole.find ( "Crate" ) < whole.find ( "\"Ground\"" ), "what was switched off stays behind, and the order is kept" );
	report.expect ( whole.find ( "mesh_3d.shape 2" ) > 0 && whole.find ( "mesh_3d.color 0.2 0.4 0.6 1" ) > 0 && whole.find ( "mesh_3d.metal 0.5" ) > 0 && whole.find ( "mesh_3d.rough 0.75" ) > 0, "a plane keeps its material's color, metal and roughness" );
	report.expect ( whole.find ( "collider_3d.size 1 2 3" ) > 0 && whole.find ( "collider_3d.center 0 0 -0.5" ) > 0 && whole.find ( "collider_3d.size 10 0.02 10" ) > 0, "colliders keep their size, a plane's too" );
	report.expect ( whole.find ( "rigid_body_3d.mass 5" ) > 0 && whole.find ( "rigid_body_3d.gravity_scale 0" ) > 0 && whole.find ( "rigid_body_3d.linear_damping 0.5" ) > 0 && whole.find ( "rigid_body_3d.lock_rotation true" ) > 0, "a body keeps its mass and what holds it" );
	report.expect ( whole.find ( "light_3d.kind 2" ) > 0 && whole.find ( "light_3d.cone 40" ) > 0 && whole.find ( "light_3d.inner 20" ) > 0 && whole.find ( "camera_3d.field_y 50" ) > 0 && whole.find ( "camera_3d.far 400" ) > 0, "lights and cameras keep their numbers" );
	report.expect ( whole.find ( "sound_3d.clip \"Harbor/Sounds/hum.wav\"" ) > 0 && whole.find ( "sound_3d.far 30" ) > 0, "a sound is named from the game's folder" );

}

void tests::guests_prefabs_keep_their_changes ( check& report ) {

	guests_bench bench;
	content::import_site site;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;
	world::world game;
	world::world post;

	if ( !guests_make ( bench, report ) )
		return;

	site.root = bench.game;
	files.push ( bench.project );
	content::importing_files ( files, bench.game, done, nullptr, &site );

	if ( !guests_open ( stock::path_join ( bench.game, "Harbor/Scenes/Quay.scene" ), game, report ) || !guests_open ( stock::path_join ( bench.game, "Harbor/Prefabs/Post.scene" ), post, report ) )
		return;

	stock::text whole = guests_read ( stock::path_join ( bench.game, "Harbor/Scenes/Quay.scene" ) );
	world::entity lantern = guests_named ( game, "Near lantern" );

	report.expect ( guests_at ( game, "Near lantern", 7.0, 0.0, 0.0 ) && guests_at ( game, "Flame", 7.0, 1.0, -0.5 ), "a placed prefab has the place and name it was given" );
	report.expect ( lantern.valid ( ) && !world::world_has ( game, lantern, world::types_find ( game.types, "collider_3d" ) ), "a component taken off the copy is gone" );
	report.expect ( guests_at ( game, "Tag", 7.0, 2.0, -0.5 ), "an object hung under a part of the copy hangs there" );
	report.expect ( guests_at ( game, "High flame", 0.0, 4.0, -0.5 ) && whole.find ( "light_3d.intensity 9" ) > 0 && whole.find ( "light_3d.intensity 2" ) > 0, "a change reaches a prefab inside a prefab, and only that copy" );
	report.expect ( guests_at ( post, "Lantern", 0.0, 3.0, 0.0 ) && guests_at ( post, "Flame", 0.0, 4.0, -0.5 ), "each prefab is a scene of its own" );

}

void tests::guests_models_stand_where_they_stood ( check& report ) {

	guests_bench bench;
	content::import_site site;
	models::model shape;
	models::model_part part;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > beside;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;
	stock::text why;
	world::world game;
	const stock::vector3 local [ 3 ] = { { 0.5f, 0.0f, 0.25f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, -2.0f } };

	if ( !guests_make ( bench, report ) )
		return;

	models::model_node& node = shape.nodes.emplace ( );

	node.name = stock::text ( "hull" );
	node.rest.position = stock::vector3 { 1.0f, 2.0f, 3.0f };
	node.rest.rotation = stock::axis_angle ( stock::vector3 { 1.0f, 0.0f, 0.0f }, -1.5707963f );
	node.rest.scale = stock::vector3 { 2.0f, 2.0f, 2.0f };
	node.rest_world = stock::transform_matrix ( node.rest );
	node.rest_inverse = stock::transform_matrix ( stock::transform_inverse ( node.rest ) );
	part.node = 0;
	part.index_count = 3;
	shape.parts.push ( part );

	for ( int32_t i = 0; i < 3; i++ ) {

		models::model_vertex& one = shape.vertices.emplace ( );
		stock::vector3 at = stock::transform_point ( node.rest, local [ i ] );

		one.position [ 0 ] = at.x;
		one.position [ 1 ] = at.y;
		one.position [ 2 ] = at.z;
		shape.indices.push ( static_cast < uint32_t > ( i ) );

	}

	if ( !report.expect ( models::glb_write ( shape, nullptr, bytes, beside, why ), why.empty ( ) ? "a model is written" : why.get ( ) ) )
		return;

	guests_file ( bench, "Assets/Models/hull.glb", "f0000000000000000000000000000001", "" );
	os::file_save ( stock::path_join ( bench.project, "Assets/Models/hull.glb" ), bytes );
	guests_file ( bench, "Assets/Scenes/Dock.unity", "e0000000000000000000000000000002", GUESTS_TESTS_HEAD
		"--- !u!1 &1\nGameObject:\n  m_Name: Boat\n  m_IsActive: 1\n"
		"--- !u!4 &2\nTransform:\n  m_GameObject: {fileID: 1}\n  m_LocalRotation: {x: 0, y: 0.7071068, z: 0, w: 0.7071068}\n  m_LocalPosition: {x: 4, y: 5, z: 6}\n  m_LocalScale: {x: 3, y: 3, z: 3}\n  m_Father: {fileID: 0}\n"
		"--- !u!33 &3\nMeshFilter:\n  m_GameObject: {fileID: 1}\n  m_Mesh: {fileID: 4300000, guid: f0000000000000000000000000000001, type: 3}\n"
		"--- !u!23 &4\nMeshRenderer:\n  m_GameObject: {fileID: 1}\n  m_Enabled: 1\n"
		"--- !u!1001 &50\nPrefabInstance:\n  m_Modification:\n    m_TransformParent: {fileID: 0}\n    m_Modifications:\n"
		"    - target: {fileID: -8679921383154817045, guid: f0000000000000000000000000000001, type: 3}\n      propertyPath: m_LocalPosition.x\n      value: -2\n      objectReference: {fileID: 0}\n"
		"    - target: {fileID: 919132149155446097, guid: f0000000000000000000000000000001, type: 3}\n      propertyPath: m_Name\n      value: Skiff\n      objectReference: {fileID: 0}\n"
		"  m_SourcePrefab: {fileID: 100100000, guid: f0000000000000000000000000000001, type: 3}\n" );
	site.root = bench.game;
	files.push ( bench.project );
	content::importing_files ( files, bench.game, done, nullptr, &site );

	if ( !guests_open ( stock::path_join ( bench.game, "Harbor/Scenes/Dock.scene" ), game, report ) )
		return;

	stock::transform boat;
	stock::transform skiff = node.rest;
	const char* names [ 2 ] = { "Boat mesh", "Skiff mesh" };
	float worst = 0.0f;

	boat.position = stock::vector3 { 4.0f, 5.0f, 6.0f };
	boat.rotation = stock::quaternion { 0.0f, 0.7071068f, 0.0f, 0.7071068f };
	boat.scale = stock::vector3 { 3.0f, 3.0f, 3.0f };

	for ( int32_t w = 0; w < 2; w++ ) {

		world::entity one = guests_named ( game, names [ w ] );

		if ( !report.expect ( one.valid ( ), names [ w ] ) )
			return;

		world::placed_transform at = world::transforms_read ( game, one );
		stock::transform now;

		now.position = stock::vector3 { static_cast < float > ( at.position.x ), static_cast < float > ( at.position.y ), static_cast < float > ( at.position.z ) };
		now.rotation = at.rotation;
		now.scale = at.scale;

		for ( int32_t i = 0; i < 3; i++ ) {

			stock::vector3 wanted = stock::transform_point ( boat, stock::vector3 { -local [ i ].x, local [ i ].y, local [ i ].z } );
			stock::vector3 is = stock::transform_point ( now, stock::vector3 { shape.vertices [ i ].position [ 0 ], shape.vertices [ i ].position [ 1 ], shape.vertices [ i ].position [ 2 ] } );

			if ( w == 1 ) {

				stock::vector3 plain = stock::transform_point ( skiff, local [ i ] );

				wanted = stock::vector3 { -plain.x - 1.0f, plain.y, plain.z };

			}

			worst = stock::max ( worst, stock::length ( is - stock::vector3 { wanted.x, wanted.y, -wanted.z } ) );

		}

	}

	report.expect ( worst < 0.00002f, stock::writer ( ).add ( "a model's corners are where Unity puts them, off by " ).fixed ( worst, 7 ).take ( ).get ( ) );

}

void tests::guests_scripts_are_listed ( check& report ) {

	guests_bench bench;
	content::import_site site;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;

	if ( !guests_make ( bench, report ) )
		return;

	site.root = bench.game;
	files.push ( bench.project );
	content::importing_files ( files, bench.game, done, nullptr, &site );

	stock::text list = guests_read ( stock::path_join ( bench.game, "Harbor/" BRINGING_LIST ) );

	report.expect ( list.starts ( "Harbor, from Unity 2022.3.10f1\n" ), "the list says what came from where" );
	report.expect ( list.find ( "Code/Spinner.cs, used 1 time\n    values: speed, axis\n    Scenes/Quay.unity: Crate" ) > 0, "each script with its values and the objects it is on" );
	report.expect ( list.find ( "Code/Unused.cs, in no scene" ) > 0 && list.find ( "1 x objects that are switched off" ) > 0 && list.find ( "1 file of a kind" ) > 0, "and what stayed behind" );
	report.expect ( !os::file_exists ( stock::path_join ( bench.game, "Harbor/Code/Spinner.cs" ) ), "scripts themselves are not copied" );

}

void tests::guests_come_twice_without_harm ( check& report ) {

	guests_bench bench;
	content::import_site site;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;

	if ( !guests_make ( bench, report ) )
		return;

	site.root = bench.game;
	files.push ( bench.project );

	int32_t first = content::importing_files ( files, bench.game, done, nullptr, &site );
	int32_t again = content::importing_files ( files, bench.game, done, nullptr, &site );

	report.expect ( first == 5 && again == 0 && parcels_left ( done, content::import_left::SAME ) == done.count ( ), "a second time everything is there already" );
	build_write ( bench.game, "Harbor/Scenes/Quay.scene", "lathe scene 1\n" );
	again = content::importing_files ( files, bench.game, done, nullptr, &site );
	report.expect ( again == 0 && parcels_left ( done, content::import_left::CLASH ) == 1 && guests_read ( stock::path_join ( bench.game, "Harbor/Scenes/Quay.scene" ) ) == "lathe scene 1\n", "a scene changed since is not written over" );
	site.clash = content::import_clash::TAKE;
	again = content::importing_files ( files, bench.game, done, nullptr, &site );
	report.expect ( again == 1 && guests_read ( stock::path_join ( bench.game, PARCELS_REPLACED "/Harbor/Scenes/Quay.scene" ) ) == "lathe scene 1\n", "unless asked, and then the old one is kept" );

}

void tests::guests_survive_damage ( check& report ) {

	guests_bench bench;
	stock::random_state dice = stock::random_seeded ( 0x6E57ull );
	stock::text why;
	int32_t refused = 0;
	int32_t opened = 0;
	bool fine = true;

	if ( !guests_make ( bench, report ) )
		return;

	stock::text scene = stock::path_join ( bench.project, "Assets/Scenes/Quay.unity" );
	stock::list < uint8_t > whole;

	os::file_load ( scene, whole );

	for ( int32_t round = 0; round < GUESTS_TESTS_DAMAGED; round++ ) {

		stock::list < uint8_t > bytes = whole;
		const char marks [ 13 ] = "{}[]:-\" \n&'0";
		content::sheet made;

		for ( uint32_t k = 0, count = 1 + stock::random_below ( dice, 8 ); k < count; k++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = round % 3 == 0 ? static_cast < uint8_t > ( stock::random_next ( dice ) ) : static_cast < uint8_t > ( marks [ stock::random_below ( dice, 12 ) ] );

		if ( round % 7 == 0 )
			bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) );

		bool read = content::sheets_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), made, why );

		refused += read ? 0 : 1;
		fine = fine && ( read || !why.empty ( ) );

		if ( !read || round % 5 != 0 )
			continue;

		content::guest_company company;
		content::guest_tally tally;
		stock::lines_writer letters;
		world::world game;

		os::file_save ( scene, bytes );
		content::census_take ( bench.project, company.census, why );

		const int32_t* file = company.census.known.find ( content::guest_id { 0xE000000000000000ull, 1ull } );

		if ( !file || !content::turning_scene ( company, *file, stock::text ( ), tally, letters, why ) )
			continue;

		world::world_start ( game );
		opened++;

		bool sound = world::scene_read ( game, letters.out.get ( ), letters.out.size ( ), why );

		fine = report.expect ( sound, sound ? "a damaged scene that is read still makes a sound one" : why.get ( ) ) && fine;

	}

	report.expect ( fine && refused > 100 && opened > 20, stock::writer ( ).add ( "damaged scenes are refused with a reason or read: " ).number ( refused ).add ( " refused, " ).number ( opened ).add ( " opened" ).take ( ).get ( ) );

}

void tests::guests_crate_file ( stock::list < uint8_t >& to, const char* key, const char* name, const uint8_t* bytes, int32_t size ) {

	const char* digits = "01234567";
	stock::text path = stock::writer ( ).add ( "./" ).add ( key ).letter ( '/' ).add ( name ).take ( );
	uint8_t block [ CRATES_BLOCK ];
	uint32_t sum = 0;

	stock::bytes_fill ( block, 0, CRATES_BLOCK );
	stock::bytes_copy ( block, path.get ( ), path.size ( ) );
	stock::bytes_copy ( block + 257, "ustar", 5 );
	stock::bytes_fill ( block + 148, ' ', 8 );
	block [ 156 ] = '0';

	for ( int32_t i = 0; i < 11; i++ )
		block [ 124 + i ] = static_cast < uint8_t > ( digits [ ( static_cast < int64_t > ( size ) >> ( 3 * ( 10 - i ) ) ) & 7 ] );

	for ( uint8_t one : block )
		sum += one;

	for ( int32_t i = 0; i < 6; i++ )
		block [ 148 + i ] = static_cast < uint8_t > ( digits [ ( sum >> ( 3 * ( 5 - i ) ) ) & 7 ] );

	block [ 154 ] = 0;
	to.add ( block, CRATES_BLOCK );
	to.add ( bytes, size );

	while ( to.count ( ) % CRATES_BLOCK != 0 )
		to.push ( 0 );

}

void tests::guests_crate ( const guests_bench& bench, stock::list < uint8_t >& out ) {

	content::guest_census census;
	stock::text why;

	out.clear ( );
	content::census_take ( bench.project, census, why );

	for ( const content::guest_file& one : census.files ) {

		stock::text key = stock::writer ( ).hex ( one.id.high, 16 ).hex ( one.id.low, 16 ).take ( );
		stock::text place = stock::writer ( ).add ( "Assets/" ).add ( one.relative ).add ( "\n00" ).take ( );
		stock::text mark = guests_read ( stock::writer ( ).add ( one.path ).add ( ".meta" ).take ( ) );
		stock::text whole = guests_read ( one.path );

		guests_crate_file ( out, key.get ( ), "asset.meta", reinterpret_cast < const uint8_t* > ( mark.get ( ) ), mark.size ( ) );
		guests_crate_file ( out, key.get ( ), "asset", reinterpret_cast < const uint8_t* > ( whole.get ( ) ), whole.size ( ) );
		guests_crate_file ( out, key.get ( ), "pathname", reinterpret_cast < const uint8_t* > ( place.get ( ) ), place.size ( ) );

	}

	for ( int32_t i = 0; i < CRATES_BLOCK * 2; i++ )
		out.push ( 0 );

}

bool tests::guests_crate_save ( const guests_bench& bench, const char* name, const stock::list < uint8_t >& whole ) {

	stock::list < uint8_t > packed;

	return stock::deflate_gzip ( whole.data ( ), whole.count ( ), packed ) && os::file_save ( stock::path_join ( bench.root, name ), packed ) == os::file_error::NONE;

}

void tests::guests_packages_are_opened ( check& report ) {

	guests_bench bench;
	content::import_site site;
	stock::list < uint8_t > whole;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;
	world::world game;

	if ( !guests_make ( bench, report ) )
		return;

	guests_crate ( bench, whole );

	if ( !report.expect ( guests_crate_save ( bench, "Harbor Pack.unitypackage", whole ), "a package is written" ) )
		return;

	site.root = bench.game;
	files.push ( stock::path_join ( bench.root, "Harbor Pack.unitypackage" ) );

	int32_t first = content::importing_files ( files, bench.game, done, nullptr, &site );

	report.expect ( first == 5 && done [ 0 ].from == files [ 0 ], stock::writer ( ).number ( first ).add ( " files came: " ).add ( done [ 0 ].why ).take ( ).get ( ) );

	if ( guests_open ( stock::path_join ( bench.game, "Harbor Pack/Scenes/Quay.scene" ), game, report ) )
		report.expect ( guests_named ( game, "Near lantern" ).valid ( ) && guests_named ( game, "High flame" ).valid ( ), "its scene has what the prefabs of the package hold" );

	report.expect ( guests_read ( stock::path_join ( bench.game, "Harbor Pack/" BRINGING_LIST ) ).find ( "Code/Spinner.cs, used 1 time" ) > 0, "and its scripts are listed" );

	int32_t again = content::importing_files ( files, bench.game, done, nullptr, &site );

	report.expect ( again == 0 && parcels_left ( done, content::import_left::SAME ) == done.count ( ), "a second time everything is there already" );

}

void tests::guests_packages_keep_to_their_folder ( check& report ) {

	const char* places [ 6 ] = { "Assets/../../out.png", "Assets/a//b.png", "Assets/C:/out.png", "Assets/con.png", "Assets/a\\..\\..\\out.png", "Assets/a/./b.png" };
	const uint8_t held [ 4 ] = { 1, 2, 3, 4 };
	guests_bench bench;
	content::import_site site;
	stock::list < content::import_result > done;
	stock::list < stock::text > files;

	if ( !guests_make ( bench, report ) )
		return;

	site.root = bench.game;
	files.push ( stock::path_join ( bench.root, "bad.unitypackage" ) );

	for ( const char* one : places ) {

		stock::list < uint8_t > whole;

		guests_crate_file ( whole, "a0000000000000000000000000000001", "asset", held, 4 );
		guests_crate_file ( whole, "a0000000000000000000000000000001", "pathname", reinterpret_cast < const uint8_t* > ( one ), stock::length ( one ) );
		guests_crate_save ( bench, "bad.unitypackage", whole );
		report.expect ( content::importing_files ( files, bench.game, done, nullptr, &site ) == 0 && done.count ( ) == 1 && done [ 0 ].why.starts ( "bad.unitypackage cannot be imported: it holds a file with a name that cannot be used: Assets/" ), done.empty ( ) ? one : done [ 0 ].why.get ( ) );

	}

	report.expect ( !os::file_exists ( stock::path_join ( bench.root, "out.png" ) ) && !os::file_exists ( stock::path_join ( bench.game, "bad" ) ), "and nothing is written" );
	build_write ( bench.root, "bad.unitypackage", "no package at all" );
	content::importing_files ( files, bench.game, done, nullptr, &site );
	report.expect ( done.count ( ) == 1 && done [ 0 ].why == "bad.unitypackage cannot be imported: it is damaged", done [ 0 ].why.get ( ) );

}

void tests::guests_packages_survive_damage ( check& report ) {

	guests_bench bench;
	stock::random_state dice = stock::random_seeded ( 0xC4A7Eull );
	stock::list < uint8_t > whole;
	stock::text why;
	int32_t refused = 0;
	int32_t opened = 0;
	bool fine = true;

	if ( !guests_make ( bench, report ) )
		return;

	guests_crate ( bench, whole );

	for ( int32_t round = 0; round < GUESTS_TESTS_DAMAGED; round++ ) {

		stock::list < uint8_t > bytes = whole;
		stock::list < content::crate_item > items;

		for ( uint32_t k = 0, count = stock::random_below ( dice, 6 ); k < count; k++ ) {

			int32_t block = static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) / CRATES_BLOCK ) ) ) * CRATES_BLOCK;

			bytes [ block + static_cast < int32_t > ( stock::random_below ( dice, k % 2 == 0 ? 160 : CRATES_BLOCK ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

		}

		if ( round % 3 == 0 )
			bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( bytes.count ( ) ) ) ) );

		bool read = content::crates_read ( bytes.data ( ), bytes.count ( ), items, why );
		const uint8_t* last = bytes.data ( ) + bytes.count ( );

		for ( const content::crate_item& one : items )
			fine = fine && ( !one.bytes || ( one.bytes >= bytes.data ( ) && one.bytes + one.size <= last ) ) && ( !one.mark || ( one.mark >= bytes.data ( ) && one.mark + one.mark_size <= last ) );

		refused += read ? 0 : 1;
		opened += read ? 1 : 0;
		fine = fine && ( read || !why.empty ( ) );

	}

	report.expect ( fine && refused > 100 && opened > 100, stock::writer ( ).add ( "damaged packages are refused with a reason or read inside their bytes: " ).number ( refused ).add ( " refused, " ).number ( opened ).add ( " read" ).take ( ).get ( ) );

}

void tests::guests_tests ( suite& into ) {

	into.add ( "guests_text_is_read", guests_text_is_read );
	into.add ( "guests_text_says_where_it_is_wrong", guests_text_says_where_it_is_wrong );
	into.add ( "guests_scene_comes_over", guests_scene_comes_over );
	into.add ( "guests_prefabs_keep_their_changes", guests_prefabs_keep_their_changes );
	into.add ( "guests_models_stand_where_they_stood", guests_models_stand_where_they_stood );
	into.add ( "guests_scripts_are_listed", guests_scripts_are_listed );
	into.add ( "guests_come_twice_without_harm", guests_come_twice_without_harm );
	into.add ( "guests_survive_damage", guests_survive_damage );
	into.add ( "guests_packages_are_opened", guests_packages_are_opened );
	into.add ( "guests_packages_keep_to_their_folder", guests_packages_keep_to_their_folder );
	into.add ( "guests_packages_survive_damage", guests_packages_survive_damage );

}