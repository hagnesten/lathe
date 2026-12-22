#include "content/guests/turning/turning.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/utf/utf.h"

bool content::turning_scene ( guest_company& company, int32_t file, const stock::text& prefix, guest_tally& tally, stock::lines_writer& out, stock::text& why ) {

	const guest_cast& cast = casting_of ( company, file, 0 );
	const guest_file& from = company.census.files [ file ];

	if ( !cast.ready ) {

		why = stock::writer ( ).add ( from.relative ).add ( ": " ).add ( cast.wrong ).take ( );
		return false;

	}

	guest_turn turn = { company, cast, prefix, from.relative, tally, out, from.id == guest_id ( ) ? stock::hash_of ( from.relative ) : hash_of ( from.id ) };
	stock::list < int32_t > roots;

	turning_gather ( turn, roots );
	out.out.add ( "lathe scene 1\n" );

	for ( int32_t i = 0; i < roots.count ( ); i++ )
		turning_stand ( turn, roots [ i ], 0, i, false );

	return true;

}

void content::turning_gather ( guest_turn& turn, stock::list < int32_t >& roots ) {

	const stock::list < guest_part >& parts = turn.cast.parts;

	for ( int32_t i = 0; i < parts.count ( ); i++ ) {

		if ( parts [ i ].gone || parts [ i ].type != CASTING_OBJECT || turn.stand_at.has ( parts [ i ].id ) )
			continue;

		turn.stand_at.set ( parts [ i ].id, turn.stands.count ( ) );
		turn.stands.emplace ( ).object = i;

	}

	for ( int32_t i = 0; i < parts.count ( ); i++ ) {

		const guest_part& one = parts [ i ];
		const int32_t* stand = one.gone ? nullptr : turn.stand_at.find ( one.owner );

		if ( stand && ( one.type == CASTING_PLACE || one.type == CASTING_RECTANGLE ) && turn.stands [ *stand ].place < 0 )
			turn.stands [ *stand ].place = i;
		else if ( stand )
			turn.stands [ *stand ].others.push ( i );
		else if ( one.type == CASTING_INSTANCE )
			turning_left ( turn.tally, stock::text ( "copies of a prefab that is not in the project" ) );

	}

	for ( int32_t i = 0; i < turn.stands.count ( ); i++ ) {

		guest_stand& one = turn.stands [ i ];

		if ( one.place < 0 )
			continue;

		const guest_part& place = parts [ one.place ];
		const guest_part* father = place.father == 0 ? nullptr : casting_part ( turn.cast, place.father );
		const int32_t* above = father ? turn.stand_at.find ( father->owner ) : nullptr;

		one.order = turning_order ( turn, place );

		if ( above && *above != i )
			turn.stands [ *above ].kids.push ( i );
		else if ( place.father == 0 )
			roots.push ( i );

	}

	turning_sort ( turn, roots );

	for ( guest_stand& one : turn.stands )
		turning_sort ( turn, one.kids );

}

void content::turning_sort ( guest_turn& turn, stock::list < int32_t >& list ) {

	stock::sort_stable ( list, [ & ] ( int32_t a, int32_t b ) {

		return turn.stands [ a ].order < turn.stands [ b ].order;

	} );

}

int64_t content::turning_order ( const guest_turn& turn, const guest_part& place ) {

	const guest_part* father = place.father == 0 ? nullptr : casting_part ( turn.cast, place.father );
	int32_t list = father && father->from ? sheets_child ( *father->from, father->node, "m_Children" ) : SHEETS_NONE;
	int64_t order = 0;

	for ( int32_t at = list < 0 ? SHEETS_NONE : father->from->nodes [ list ].first; at >= 0; at = father->from->nodes [ at ].next, order++ )
		if ( casting_same ( turn.cast, casting_masked ( casting_link ( *father->from, at ).file, father->mask ) ) == place.id )
			return order;

	return TURNING_ORDER_LATE + casting_whole ( place, "m_RootOrder", nullptr, 0 );

}

void content::turning_stand ( guest_turn& turn, int32_t stand, uint64_t above, int32_t order, bool moved ) {

	const guest_stand& one = turn.stands [ stand ];
	const guest_part& object = turn.cast.parts [ one.object ];
	const guest_part& place = turn.cast.parts [ one.place ];
	uint64_t key = turning_key ( turn, object.id, 0 );
	stock::text name = casting_text ( object, "m_Name" );

	if ( casting_whole ( object, "m_IsActive", nullptr, 1 ) == 0 || place.type == CASTING_RECTANGLE ) {

		turning_left ( turn.tally, stock::text ( place.type == CASTING_RECTANGLE ? "interface objects" : "objects that are switched off" ) );
		return;

	}

	if ( name.empty ( ) && object.model >= 0 )
		name = stock::path_stem ( turn.company.census.files [ object.model ].path );

	turning_entity ( turn, key, name, above, order );
	turning_transform ( turn, key, turning_place ( turn, place ) );

	bool body = turning_body ( turn, one, key );

	turning_shown ( turn, one, key, name );
	turning_solids ( turn, one, key, body, moved );

	if ( turn.depth >= TURNING_DEEPEST ) {

		if ( !one.kids.empty ( ) )
			turning_left ( turn.tally, stock::text ( "objects nested deeper than Lathe follows" ) );

		return;

	}

	turn.depth++;

	for ( int32_t i = 0; i < one.kids.count ( ); i++ )
		turning_stand ( turn, one.kids [ i ], key, i, moved || body );

	turn.depth--;

}

bool content::turning_body ( guest_turn& turn, const guest_stand& stand, uint64_t key ) {

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];

		if ( part.type != 54 )
			continue;

		turning_number ( turn, key, "rigid_body_3d.kind", casting_whole ( part, "m_IsKinematic", nullptr, 0 ) != 0 ? 1.0 : 0.0 );
		turning_number ( turn, key, "rigid_body_3d.mass", casting_real ( part, "m_Mass", nullptr, 1.0 ) );
		turning_number ( turn, key, "rigid_body_3d.linear_damping", casting_real ( part, "m_LinearDamping", nullptr, casting_real ( part, "m_Drag", nullptr, 0.0 ) ) );
		turning_number ( turn, key, "rigid_body_3d.angular_damping", casting_real ( part, "m_AngularDamping", nullptr, casting_real ( part, "m_AngularDrag", nullptr, 0.05 ) ) );
		turning_number ( turn, key, "rigid_body_3d.gravity_scale", casting_whole ( part, "m_UseGravity", nullptr, 1 ) != 0 ? 1.0 : 0.0 );
		turning_truth ( turn, key, "rigid_body_3d.lock_rotation", ( casting_whole ( part, "m_Constraints", nullptr, 0 ) & 112 ) == 112 );
		return true;

	}

	return false;

}

void content::turning_shown ( guest_turn& turn, const guest_stand& stand, uint64_t key, const stock::text& name ) {

	const guest_part& object = turn.cast.parts [ stand.object ];
	const guest_part* filter = nullptr;
	const guest_part* drawn = nullptr;

	if ( object.model >= 0 ) {

		const guest_model& look = casting_model_look ( turn.company, object.model );

		turning_model ( turn, key, name, object.model, look.single ? look.root : stock::transform ( ) );

	}

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];
		bool on = casting_whole ( part, "m_Enabled", nullptr, 1 ) != 0;

		if ( part.type == 33 )
			filter = &part;
		else if ( part.type == 23 )
			drawn = on ? &part : nullptr;
		else if ( part.type == 108 && on )
			turning_light ( turn, part, key );
		else if ( part.type == 20 && on )
			turning_camera ( turn, part, key );
		else if ( part.type == 82 && on )
			turning_sound ( turn, part, key );
		else if ( part.type == 212 && on )
			turning_card ( turn, part, key );
		else if ( part.type == 114 )
			turning_script ( turn, part, name );
		else if ( part.type != 54 && part.type != 64 && part.type != 65 && part.type != 81 && part.type != 135 && part.type != 136 && part.from )
			turning_left ( turn.tally, sheets_key ( *part.from, part.node ) );

	}

	if ( !filter || !drawn )
		return;

	guest_link mesh = casting_points ( turn.cast, *filter, "m_Mesh" );
	const int32_t* file = turn.company.census.known.find ( mesh.id );

	if ( mesh.id == guest_id { 0ull, TURNING_BUILT_IN } )
		turning_solid ( turn, key, name, mesh.file, turning_material ( turn, turning_material_link ( turn, *drawn ) ) );
	else if ( file && turn.company.census.files [ *file ].asset == asset_kind::MODEL )
		turning_mesh ( turn, key, name, *file );
	else
		turning_left ( turn.tally, stock::text ( "meshes kept outside a model file" ) );

}

void content::turning_solid ( guest_turn& turn, uint64_t key, const stock::text& name, int64_t mesh, const guest_material& look ) {

	const double color [ 4 ] = { look.color [ 0 ], look.color [ 1 ], look.color [ 2 ], look.color [ 3 ] };
	int32_t shape = mesh == TURNING_CUBE ? 0 : mesh == TURNING_BALL ? 1 : mesh == TURNING_PLANE || mesh == TURNING_CARD ? 2 : 3;
	uint64_t to = key;

	if ( mesh != TURNING_CUBE && mesh != TURNING_BALL && mesh != TURNING_PLANE && mesh != TURNING_CARD && mesh != TURNING_CYLINDER && mesh != TURNING_CAPSULE ) {

		turning_left ( turn.tally, stock::text ( "built-in meshes Lathe has no shape for" ) );
		return;

	}

	if ( shape > 1 ) {

		stock::transform at;

		if ( mesh == TURNING_CARD )
			at.rotation = stock::quaternion { static_cast < float > ( TURNING_QUARTER ), 0.0f, 0.0f, static_cast < float > ( TURNING_QUARTER ) };
		else
			at.scale = mesh == TURNING_PLANE ? stock::vector3 { 10.0f, 1.0f, 10.0f } : stock::vector3 { 1.0f, 2.0f, 1.0f };

		to = turning_key ( turn, static_cast < int64_t > ( key ), 1 );
		turning_entity ( turn, to, stock::writer ( ).add ( name ).add ( " shape" ).take ( ), key, 0 );
		turning_transform ( turn, to, at );

	}

	turning_number ( turn, to, "mesh_3d.shape", shape );
	turning_numbers ( turn, to, "mesh_3d.color", color, 4 );
	turning_number ( turn, to, "mesh_3d.metal", look.metal );
	turning_number ( turn, to, "mesh_3d.rough", look.rough );

	if ( mesh == TURNING_CAPSULE )
		turning_left ( turn.tally, stock::text ( "round ends of capsules, which show as cylinders" ) );

	if ( look.pictured )
		turning_left ( turn.tally, stock::text ( "pictures on built-in shapes, which keep their color" ) );

}

void content::turning_mesh ( guest_turn& turn, uint64_t key, const stock::text& name, int32_t file ) {

	const guest_model& look = casting_model_look ( turn.company, file );

	if ( look.fine && look.meshes == 1 )
		turning_model ( turn, key, name, file, look.mesh );
	else
		turning_left ( turn.tally, stock::text ( look.fine ? "single meshes out of a model with several" : "models Lathe cannot read" ) );

}

void content::turning_model ( guest_turn& turn, uint64_t key, const stock::text& name, int32_t file, const stock::transform& taken ) {

	stock::transform outer;
	stock::transform inner;
	uint64_t first = turning_key ( turn, static_cast < int64_t > ( key ), 2 );
	uint64_t second = turning_key ( turn, static_cast < int64_t > ( key ), 3 );
	bool sized = taken.scale.x != 0.0f && taken.scale.y != 0.0f && taken.scale.z != 0.0f;

	outer.rotation = stock::quaternion { 0.0f, 1.0f, 0.0f, 0.0f };

	if ( sized )
		outer.scale = stock::vector3 { 1.0f / taken.scale.x, 1.0f / taken.scale.y, 1.0f / taken.scale.z };

	inner.rotation = stock::conjugate ( taken.rotation );
	inner.position = stock::rotate ( inner.rotation, taken.position ) * -1.0f;

	turning_entity ( turn, first, stock::writer ( ).add ( name ).add ( " model" ).take ( ), key, 0 );
	turning_transform ( turn, first, outer );

	if ( !stock::near ( inner, stock::transform ( ), 0.000001f ) ) {

		turning_entity ( turn, second, stock::writer ( ).add ( name ).add ( " mesh" ).take ( ), first, 0 );
		turning_transform ( turn, second, inner );
		first = second;

	}

	turning_words ( turn, first, "model_3d.path", stock::writer ( ).add ( turn.prefix ).add ( turn.company.census.files [ file ].relative ).take ( ) );

}

void content::turning_solids ( guest_turn& turn, const guest_stand& stand, uint64_t key, bool body, bool moved ) {

	int32_t made = 0;

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];
		bool turned = false;

		if ( part.type != 64 && part.type != 65 && part.type != 135 && part.type != 136 )
			continue;

		if ( casting_whole ( part, "m_Enabled", nullptr, 1 ) == 0 )
			continue;

		if ( ( moved && !body ) || ( body && made > 0 ) ) {

			turning_left ( turn.tally, stock::text ( "further colliders of a moving body, which holds one" ) );
			continue;

		}

		bool sideways = part.type == 136 && casting_whole ( part, "m_Direction", nullptr, 1 ) != 1;
		uint64_t to = key;

		if ( made > 0 || ( sideways && !body ) ) {

			to = turning_key ( turn, part.id, 4 );
			turning_entity ( turn, to, stock::text ( "Collider" ), key, 0 );
			turned = true;

		}

		if ( turning_collider ( turn, stand, part, to, turned ) )
			made++;

	}

}

bool content::turning_collider ( guest_turn& turn, const guest_stand& stand, const guest_part& part, uint64_t key, bool& turned ) {

	const char* axes [ 3 ] = { "x", "y", "z" };
	double center [ 3 ] = { };
	double size [ 3 ] = { 1.0, 1.0, 1.0 };
	int64_t along = casting_whole ( part, "m_Direction", nullptr, 1 );
	int32_t shape = part.type == 135 ? 1 : part.type == 136 ? 2 : 0;

	for ( int32_t k = 0; k < 3; k++ ) {

		center [ k ] = casting_real ( part, "m_Center", axes [ k ], 0.0 ) * ( k == 2 ? -1.0 : 1.0 );
		size [ k ] = casting_real ( part, "m_Size", axes [ k ], 1.0 );

	}

	if ( part.type == 64 ) {

		guest_link mesh = casting_points ( turn.cast, part, "m_Mesh" );

		for ( int32_t at : stand.others )
			if ( mesh.file == 0 && turn.cast.parts [ at ].type == 33 )
				mesh = casting_points ( turn.cast, turn.cast.parts [ at ], "m_Mesh" );

		bool flat = mesh.file == TURNING_PLANE || mesh.file == TURNING_CARD;

		if ( !( mesh.id == guest_id { 0ull, TURNING_BUILT_IN } ) || ( !flat && mesh.file != TURNING_CUBE && mesh.file != TURNING_BALL && mesh.file != TURNING_CYLINDER && mesh.file != TURNING_CAPSULE ) ) {

			turning_left ( turn.tally, stock::text ( "colliders in the shape of a mesh" ) );
			return false;

		}

		shape = mesh.file == TURNING_BALL ? 1 : mesh.file == TURNING_CAPSULE ? 2 : mesh.file == TURNING_CYLINDER ? 3 : 0;

		if ( mesh.file == TURNING_PLANE ) {

			size [ 0 ] = 10.0;
			size [ 1 ] = TURNING_FLAT;
			size [ 2 ] = 10.0;
			center [ 1 ] = -TURNING_FLAT * 0.5;

		} else if ( mesh.file == TURNING_CARD ) {

			size [ 2 ] = TURNING_FLAT;

		}

	}

	if ( shape == 2 && part.type == 136 && along != 1 ) {

		if ( !turned ) {

			turning_left ( turn.tally, stock::text ( "capsule colliders lying on their side on a moving body" ) );
			return false;

		}

		stock::transform at;

		at.position = stock::vector3 { static_cast < float > ( center [ 0 ] ), static_cast < float > ( center [ 1 ] ), static_cast < float > ( center [ 2 ] ) };
		at.rotation = along == 0 ? stock::quaternion { 0.0f, 0.0f, static_cast < float > ( TURNING_QUARTER ), static_cast < float > ( TURNING_QUARTER ) } : stock::quaternion { static_cast < float > ( TURNING_QUARTER ), 0.0f, 0.0f, static_cast < float > ( TURNING_QUARTER ) };
		turning_transform ( turn, key, at );
		center [ 0 ] = center [ 1 ] = center [ 2 ] = 0.0;

	}

	turning_number ( turn, key, "collider_3d.shape", shape );
	turning_numbers ( turn, key, "collider_3d.size", size, 3 );
	turning_number ( turn, key, "collider_3d.radius", casting_real ( part, "m_Radius", nullptr, 0.5 ) );
	turning_number ( turn, key, "collider_3d.height", casting_real ( part, "m_Height", nullptr, part.type == 64 ? 2.0 : 1.0 ) );
	turning_numbers ( turn, key, "collider_3d.center", center, 3 );
	turning_truth ( turn, key, "collider_3d.sensor", casting_whole ( part, "m_IsTrigger", nullptr, 0 ) != 0 );

	const int32_t* surface = turn.company.census.known.find ( casting_points ( turn.cast, part, "m_Material" ).id );
	sheet* held = nullptr;
	stock::text why;

	if ( surface && turn.company.census.files [ *surface ].kind == guest_kind::SURFACE && casting_sheet ( turn.company, turn.company.census.files [ *surface ], held, why ) && !held->pages.empty ( ) ) {

		int32_t body = held->nodes [ held->pages [ 0 ].root ].first;

		turning_number ( turn, key, "collider_3d.friction", sheets_real ( *held, sheets_child ( *held, body, "m_DynamicFriction" ), sheets_real ( *held, sheets_child ( *held, body, "dynamicFriction" ), 0.6 ) ) );
		turning_number ( turn, key, "collider_3d.bounce", sheets_real ( *held, sheets_child ( *held, body, "m_Bounciness" ), sheets_real ( *held, sheets_child ( *held, body, "bounciness" ), 0.0 ) ) );

	}

	return true;

}

void content::turning_light ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	int64_t kind = casting_whole ( part, "m_Type", nullptr, 2 );
	const double color [ 4 ] = { casting_real ( part, "m_Color", "r", 1.0 ), casting_real ( part, "m_Color", "g", 1.0 ), casting_real ( part, "m_Color", "b", 1.0 ), 1.0 };
	double cone = casting_real ( part, "m_SpotAngle", nullptr, 30.0 );

	if ( kind < 0 || kind > 3 ) {

		turning_left ( turn.tally, stock::text ( "round area lights" ) );
		return;

	}

	const int32_t kinds [ 4 ] = { 2, 0, 1, 3 };

	turning_number ( turn, key, "light_3d.kind", kinds [ kind ] );
	turning_numbers ( turn, key, "light_3d.color", color, 4 );
	turning_number ( turn, key, "light_3d.intensity", casting_real ( part, "m_Intensity", nullptr, 1.0 ) );
	turning_number ( turn, key, "light_3d.range", casting_real ( part, "m_Range", nullptr, 10.0 ) );
	turning_truth ( turn, key, "light_3d.shadows", casting_whole ( part, "m_Shadows", "m_Type", 0 ) != 0 );

	if ( kind == 0 ) {

		turning_number ( turn, key, "light_3d.cone", cone );
		turning_number ( turn, key, "light_3d.inner", stock::min ( casting_real ( part, "m_InnerSpotAngle", nullptr, cone * 0.7 ), cone ) );

	} else if ( kind == 3 ) {

		const double size [ 2 ] = { casting_real ( part, "m_AreaSize", "x", 1.0 ), casting_real ( part, "m_AreaSize", "y", 1.0 ) };

		turning_numbers ( turn, key, "light_3d.size", size, 2 );

	}

}

void content::turning_camera ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	const double back [ 4 ] = { casting_real ( part, "m_BackGroundColor", "r", 0.19 ), casting_real ( part, "m_BackGroundColor", "g", 0.3 ), casting_real ( part, "m_BackGroundColor", "b", 0.47 ), 1.0 };

	if ( casting_whole ( part, "orthographic", nullptr, 0 ) != 0 ) {

		turning_left ( turn.tally, stock::text ( "cameras without perspective" ) );
		return;

	}

	turning_number ( turn, key, "camera_3d.field_y", casting_real ( part, "field of view", nullptr, 60.0 ) );
	turning_number ( turn, key, "camera_3d.near", casting_real ( part, "near clip plane", nullptr, 0.3 ) );
	turning_number ( turn, key, "camera_3d.far", casting_real ( part, "far clip plane", nullptr, 1000.0 ) );
	turning_numbers ( turn, key, "camera_3d.background", back, 4 );

}

void content::turning_sound ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	const guest_file* clip = census_find ( turn.company.census, casting_points ( turn.cast, part, "m_audioClip" ).id );

	if ( !clip || clip->asset != asset_kind::SOUND ) {

		turning_left ( turn.tally, stock::text ( "sound sources without a sound" ) );
		return;

	}

	turning_words ( turn, key, "sound_3d.clip", stock::writer ( ).add ( turn.prefix ).add ( clip->relative ).take ( ) );
	turning_number ( turn, key, "sound_3d.volume", casting_real ( part, "m_Volume", nullptr, 1.0 ) );
	turning_number ( turn, key, "sound_3d.pitch", casting_real ( part, "m_Pitch", nullptr, 1.0 ) );
	turning_number ( turn, key, "sound_3d.near", casting_real ( part, "MinDistance", nullptr, 1.0 ) );
	turning_number ( turn, key, "sound_3d.far", casting_real ( part, "MaxDistance", nullptr, 500.0 ) );
	turning_truth ( turn, key, "sound_3d.loop", casting_whole ( part, "Loop", nullptr, 0 ) != 0 );
	turning_truth ( turn, key, "sound_3d.playing", casting_whole ( part, "m_PlayOnAwake", nullptr, 1 ) != 0 );

}

void content::turning_card ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	const guest_file* picture = census_find ( turn.company.census, casting_points ( turn.cast, part, "m_Sprite" ).id );
	const double color [ 4 ] = { casting_real ( part, "m_Color", "r", 1.0 ), casting_real ( part, "m_Color", "g", 1.0 ), casting_real ( part, "m_Color", "b", 1.0 ), casting_real ( part, "m_Color", "a", 1.0 ) };
	const double size [ 2 ] = { casting_real ( part, "m_Size", "x", 1.0 ), casting_real ( part, "m_Size", "y", 1.0 ) };
	const double pivot [ 2 ] = { 0.5, 0.5 };

	if ( !picture || picture->asset != asset_kind::PICTURE ) {

		turning_left ( turn.tally, stock::text ( "sprites without a picture" ) );
		return;

	}

	turning_words ( turn, key, "sprite_3d.picture", stock::writer ( ).add ( turn.prefix ).add ( picture->relative ).take ( ) );
	turning_numbers ( turn, key, "sprite_3d.color", color, 4 );
	turning_numbers ( turn, key, "sprite_3d.size", size, 2 );
	turning_numbers ( turn, key, "sprite_3d.pivot", pivot, 2 );

}

void content::turning_script ( guest_turn& turn, const guest_part& part, const stock::text& name ) {

	const int32_t* file = turn.company.census.known.find ( casting_points ( turn.cast, part, "m_Script" ).id );

	if ( !file || turn.company.census.files [ *file ].kind != guest_kind::SCRIPT ) {

		turning_left ( turn.tally, stock::text ( "scripts that are not in the project" ) );
		return;

	}

	if ( !turn.tally.script_at.has ( *file ) ) {

		turn.tally.script_at.set ( *file, turn.tally.scripts.count ( ) );
		turn.tally.scripts.emplace ( ).file = *file;

	}

	guest_script& one = turn.tally.scripts [ *turn.tally.script_at.find ( *file ) ];
	stock::text place = stock::writer ( ).add ( turn.source ).add ( ": " ).add ( name ).take ( );

	one.uses++;

	if ( one.places.count ( ) < 20 )
		one.places.push ( place );

	for ( int32_t at = part.from->nodes [ part.node ].first; at >= 0; at = part.from->nodes [ at ].next ) {

		stock::text field = sheets_key ( *part.from, at );

		if ( !field.starts ( "m_" ) && field != "serializedVersion" && !one.values.has ( field ) )
			one.values.push ( field );

	}

}

content::guest_material content::turning_material ( guest_turn& turn, const guest_link& link ) {

	const guest_file* file = census_find ( turn.company.census, link.id );
	guest_material made;
	sheet* held = nullptr;
	stock::text why;

	if ( !file || file->kind != guest_kind::MATERIAL || !casting_sheet ( turn.company, *file, held, why ) )
		return made;

	for ( const sheet_page& page : held->pages ) {

		if ( page.type != 21 )
			continue;

		int32_t saved = sheets_child ( *held, held->nodes [ page.root ].first, "m_SavedProperties" );
		const char* channels [ 4 ] = { "r", "g", "b", "a" };
		const char* lists [ 3 ] = { "m_Colors", "m_Floats", "m_TexEnvs" };
		bool based = false;

		for ( int32_t l = 0; l < 3; l++ ) {

			int32_t list = sheets_child ( *held, saved, lists [ l ] );

			for ( int32_t at = list < 0 ? SHEETS_NONE : held->nodes [ list ].first; at >= 0; at = held->nodes [ at ].next ) {

				int32_t value = held->nodes [ at ].first;

				if ( value < 0 )
					continue;

				bool base = sheets_named ( *held, value, "_BaseColor" );

				if ( l == 0 && ( base || ( !based && sheets_named ( *held, value, "_Color" ) ) ) ) {

					based = based || base;

					for ( int32_t k = 0; k < 4; k++ )
						made.color [ k ] = static_cast < float > ( sheets_real ( *held, sheets_child ( *held, value, channels [ k ] ), 1.0 ) );

				} else if ( l == 1 && sheets_named ( *held, value, "_Metallic" ) ) {

					made.metal = static_cast < float > ( stock::clamp ( sheets_real ( *held, value, 0.0 ), 0.0, 1.0 ) );

				} else if ( l == 1 && ( sheets_named ( *held, value, "_Glossiness" ) || sheets_named ( *held, value, "_Smoothness" ) ) ) {

					made.rough = static_cast < float > ( 1.0 - stock::clamp ( sheets_real ( *held, value, 0.5 ), 0.0, 1.0 ) );

				} else if ( l == 2 && ( sheets_named ( *held, value, "_MainTex" ) || sheets_named ( *held, value, "_BaseMap" ) ) ) {

					made.pictured = made.pictured || casting_link ( *held, sheets_child ( *held, value, "m_Texture" ) ).file != 0;

				}

			}

		}

	}

	return made;

}

content::guest_link content::turning_material_link ( const guest_turn& turn, const guest_part& part ) {

	const guest_change* change = casting_change ( part, "m_Materials.Array.data[0]", nullptr );
	int32_t list = part.from ? sheets_child ( *part.from, part.node, "m_Materials" ) : SHEETS_NONE;

	if ( change )
		return change->link;

	return list < 0 ? guest_link ( ) : casting_link ( *part.from, part.from->nodes [ list ].first );

}

stock::transform content::turning_place ( const guest_turn& turn, const guest_part& place ) {

	stock::vector3 position;
	stock::quaternion rotation;
	stock::vector3 scale = { 1.0f, 1.0f, 1.0f };
	stock::transform made;

	if ( place.model >= 0 ) {

		const guest_model* look = turn.company.models.find ( place.model );

		if ( look && look->single ) {

			position = stock::vector3 { -look->root.position.x, look->root.position.y, look->root.position.z };
			rotation = stock::quaternion { look->root.rotation.x, -look->root.rotation.y, -look->root.rotation.z, look->root.rotation.w };
			scale = look->root.scale;

		}

	}

	made.position.x = static_cast < float > ( casting_real ( place, "m_LocalPosition", "x", position.x ) );
	made.position.y = static_cast < float > ( casting_real ( place, "m_LocalPosition", "y", position.y ) );
	made.position.z = static_cast < float > ( -casting_real ( place, "m_LocalPosition", "z", position.z ) );
	made.rotation.x = static_cast < float > ( -casting_real ( place, "m_LocalRotation", "x", rotation.x ) );
	made.rotation.y = static_cast < float > ( -casting_real ( place, "m_LocalRotation", "y", rotation.y ) );
	made.rotation.z = static_cast < float > ( casting_real ( place, "m_LocalRotation", "z", rotation.z ) );
	made.rotation.w = static_cast < float > ( casting_real ( place, "m_LocalRotation", "w", rotation.w ) );
	made.rotation = stock::normalize ( made.rotation );
	made.scale.x = static_cast < float > ( casting_real ( place, "m_LocalScale", "x", scale.x ) );
	made.scale.y = static_cast < float > ( casting_real ( place, "m_LocalScale", "y", scale.y ) );
	made.scale.z = static_cast < float > ( casting_real ( place, "m_LocalScale", "z", scale.z ) );

	return made;

}

void content::turning_entity ( guest_turn& turn, uint64_t key, const stock::text& name, uint64_t above, int32_t order ) {

	turn.out.out.letter ( '@' ).natural ( key ).add ( " entity\n" );
	turn.tally.entities++;

	if ( !name.empty ( ) )
		turning_words ( turn, key, "name.value", name );

	if ( above == 0 )
		return;

	turning_field ( turn, key, "parent.entity" );
	turn.out.out.add ( " @" ).natural ( above ).letter ( '\n' );
	turning_number ( turn, key, "parent.order", order );

}

void content::turning_transform ( guest_turn& turn, uint64_t key, const stock::transform& at ) {

	const double position [ 3 ] = { at.position.x, at.position.y, at.position.z };
	const double rotation [ 4 ] = { at.rotation.x, at.rotation.y, at.rotation.z, at.rotation.w };
	const double scale [ 3 ] = { at.scale.x, at.scale.y, at.scale.z };

	turning_numbers ( turn, key, "position.value", position, 3 );
	turning_numbers ( turn, key, "rotation.value", rotation, 4 );
	turning_numbers ( turn, key, "scale.value", scale, 3 );

}

void content::turning_field ( guest_turn& turn, uint64_t key, const char* field ) {

	turn.out.out.letter ( '@' ).natural ( key ).letter ( ' ' ).add ( field );

}

void content::turning_numbers ( guest_turn& turn, uint64_t key, const char* field, const double* values, int32_t count ) {

	turning_field ( turn, key, field );

	for ( int32_t i = 0; i < count; i++ )
		turning_value ( turn.out.out.letter ( ' ' ), values [ i ] );

	turn.out.out.letter ( '\n' );

}

void content::turning_value ( stock::writer& to, double value ) {

	float near = static_cast < float > ( stock::is_finite ( value ) ? value + 0.0 : 0.0 );

	if ( stock::abs ( near ) <= TURNING_WHOLE_MOST && near == stock::floor ( near ) )
		to.number ( static_cast < int64_t > ( near ) );
	else
		to.real ( near );

}

void content::turning_number ( guest_turn& turn, uint64_t key, const char* field, double value ) {

	turning_numbers ( turn, key, field, &value, 1 );

}

void content::turning_truth ( guest_turn& turn, uint64_t key, const char* field, bool value ) {

	turning_field ( turn, key, field );
	turn.out.out.add ( value ? " true\n" : " false\n" );

}

void content::turning_words ( guest_turn& turn, uint64_t key, const char* field, const stock::text& value ) {

	stock::text whole = stock::utf8_mended ( value.get ( ), value.size ( ) );

	turning_field ( turn, key, field );
	turn.out.started = true;
	stock::lines_text ( turn.out, whole.get ( ), whole.size ( ) );
	turn.out.out.letter ( '\n' );
	turn.out.started = false;

}

void content::turning_left ( guest_tally& tally, const stock::text& what ) {

	int32_t* found = tally.left.find ( what );

	if ( found )
		( *found )++;
	else
		tally.left.set ( what, 1 );

}

uint64_t content::turning_key ( const guest_turn& turn, int64_t id, int32_t salt ) {

	uint64_t made = stock::hash_of ( turn.salt ^ stock::hash_of ( id + salt * 0x100000001B3ll ) );

	return made == 0 ? 1 : made;

}