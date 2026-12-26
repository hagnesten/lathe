#include "content/guests/turning/turning.h"
#include "content/guests/acting/acting.h"
#include "content/guests/coating/coating.h"
#include "content/guests/coupling/coupling.h"
#include "content/guests/fitting/fitting.h"
#include "content/guests/gleaming/gleaming.h"
#include "content/guests/landing/landing.h"
#include "content/guests/leveling/leveling.h"
#include "content/guests/molding/molding.h"
#include "content/guests/paving/paving.h"
#include "content/guests/puppeting/puppeting.h"
#include "content/guests/sparking/sparking.h"
#include "content/guests/stamping/stamping.h"
#include "models/picking/picking.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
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

	turn.flat = leveling_flat ( cast );
	turn.shaded = turn.flat && gleaming_shadowed ( cast );
	turning_gather ( turn, roots );
	out.out.add ( "lathe scene 1\n" );

	for ( int32_t i = 0; i < roots.count ( ); i++ )
		turning_stand ( turn, roots [ i ], 0, i, false );

	fitting_scene ( turn, roots.count ( ) );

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

		if ( above && *above != i ) {

			one.above = *above;
			turn.stands [ *above ].kids.push ( i );

		} else if ( place.father == 0 ) {

			roots.push ( i );

		}

	}

	turning_sort ( turn, roots );

	for ( guest_stand& one : turn.stands )
		turning_sort ( turn, one.kids );

	fitting_hide ( turn );
	turning_leads ( turn );

}

void content::turning_leads ( guest_turn& turn ) {

	for ( guest_stand& one : turn.stands ) {

		const guest_part& object = turn.cast.parts [ one.object ];
		const guest_change* change = object.model < 0 ? nullptr : casting_change ( object, CASTING_MACHINE, nullptr );

		if ( change )
			one.machine = change->link;

	}

	stock::list < bool > used;

	used.fill ( turn.stands.count ( ), false );

	for ( int32_t i = 0; i < turn.stands.count ( ); i++ )
		for ( int32_t at : turn.stands [ i ].others )
			if ( turn.cast.parts [ at ].type == TURNING_SKIN && !turn.hidden.has ( turn.cast.parts [ at ].id ) && casting_whole ( turn.cast.parts [ at ], "m_Enabled", nullptr, 1 ) != 0 && turning_skin ( turn, i, turn.cast.parts [ at ] ) && turn.skins.back ( ).led >= 0 )
				used [ turn.skins.back ( ).led ] = true;

	for ( int32_t i = 0; i < turn.stands.count ( ); i++ ) {

		const guest_part* lead = turning_lead ( turn, i );
		guest_link machine = lead ? casting_points ( turn.cast, *lead, CASTING_MACHINE ) : guest_link ( );

		if ( machine.file != 0 && !turning_lend ( turn, i, machine, 0 ) && !used [ i ] )
			turn.stands [ i ].puppet = machine;
		else if ( machine.file != 0 && casting_whole ( *lead, "m_ApplyRootMotion", nullptr, 0 ) != 0 )
			turning_left ( turn.tally, stock::text ( "animators that move their object by the clip's own steps" ) );

	}

}

const content::guest_part* content::turning_lead ( const guest_turn& turn, int32_t stand ) {

	for ( int32_t at : turn.stands [ stand ].others )
		if ( turn.cast.parts [ at ].type == TURNING_LEAD && casting_whole ( turn.cast.parts [ at ], "m_Enabled", nullptr, 1 ) != 0 )
			return &turn.cast.parts [ at ];

	return nullptr;

}

bool content::turning_lend ( guest_turn& turn, int32_t stand, const guest_link& machine, int32_t depth ) {

	guest_stand& one = turn.stands [ stand ];
	bool found = turn.cast.parts [ one.object ].model >= 0;

	if ( found && one.machine.file == 0 )
		one.machine = machine;

	for ( int32_t i = 0; depth < TURNING_DEEPEST && i < one.kids.count ( ); i++ )
		if ( !turning_lead ( turn, one.kids [ i ] ) )
			found = turning_lend ( turn, one.kids [ i ], machine, depth + 1 ) || found;

	return found;

}

bool content::turning_skin ( guest_turn& turn, int32_t stand, const guest_part& part ) {

	guest_link mesh;
	int32_t file = molding_file ( turn.company, turn.cast, part, mesh );
	int32_t led = stand;
	int32_t under = turn.stands [ stand ].above >= 0 ? turn.stands [ stand ].above : stand;
	stock::list < guest_link > looks;
	stock::list < guest_dress > coats;

	if ( file < 0 || turn.company.census.files [ file ].asset != asset_kind::MODEL ) {

		turning_left ( turn.tally, stock::text ( molding_holds ( turn.company, file, mesh.file ) ? "bones of meshes kept outside a model file; the meshes stand still" : "meshes that are not in the project" ) );
		return false;

	}

	const guest_model& look = casting_model_look ( turn.company, file );
	int32_t shape = casting_shape ( look, mesh.file );

	if ( !look.fine ) {

		turning_left ( turn.tally, stock::text ( "models Lathe cannot read" ) );
		return false;

	}

	for ( int32_t i = 0; i < TURNING_DEEPEST && led >= 0 && !turning_lead ( turn, led ); i++ )
		led = turn.stands [ led ].above;

	if ( led >= 0 && !turning_lead ( turn, led ) )
		led = CENSUS_NONE;

	turning_looks ( turn, part, looks );
	turning_dress ( turn, look, shape, looks, coats );

	for ( guest_skin& one : turn.skins ) {

		if ( one.file != file || one.led != led || ( led < 0 && one.under != under ) )
			continue;

		for ( const guest_dress& coat : coats )
			casting_dress ( one.looks, coat.name, coat.link );

		one.shapes.push ( shape );

		return true;

	}

	guest_skin& made = turn.skins.emplace ( );

	made.file = file;
	made.led = led;
	made.under = under;
	made.machine = led < 0 ? guest_link ( ) : casting_points ( turn.cast, *turning_lead ( turn, led ), CASTING_MACHINE );
	made.looks = stock::move ( coats );
	made.shapes.push ( shape );
	made.next = turn.stands [ under ].skin;
	turn.stands [ under ].skin = turn.skins.count ( ) - 1;

	return true;

}

void content::turning_act ( guest_turn& turn, uint64_t key, int32_t model, const guest_link& machine ) {

	const int32_t* file = turn.company.census.known.find ( machine.id );
	guest_act made;

	if ( machine.file == 0 )
		return;

	if ( !file || turn.company.census.files [ *file ].kind != guest_kind::MACHINE ) {

		turning_left ( turn.tally, stock::text ( "animator controllers that are not in the project" ) );
		return;

	}

	made.model = model;
	made.machine = *file;

	if ( turn.company.acts.find ( made ) < 0 )
		turn.company.acts.push ( made );

	turning_field ( turn, key, "skeleton_3d" );
	turn.out.out.letter ( '\n' );
	turning_words ( turn, key, "animator_3d.machine", stock::writer ( ).add ( turn.prefix ).add ( acting_place ( turn.company, *file ) ).take ( ) );

}

bool content::turning_stands ( const guest_turn& turn, int64_t object ) {

	const int32_t* found = turn.stand_at.find ( object );
	int32_t at = found ? *found : CENSUS_NONE;

	for ( int32_t i = 0; i < TURNING_DEEPEST && at >= 0; i++ ) {

		const guest_stand& one = turn.stands [ at ];

		if ( one.place < 0 || turn.cast.parts [ one.place ].type == CASTING_RECTANGLE )
			return false;

		if ( one.above < 0 )
			return turn.cast.parts [ one.place ].father == 0;

		at = one.above;

	}

	return false;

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

	if ( place.type == CASTING_RECTANGLE ) {

		turning_left ( turn.tally, stock::text ( "interface objects" ) );
		return;

	}

	if ( name.empty ( ) && object.model >= 0 )
		name = stock::path_stem ( turn.company.census.files [ object.model ].path );

	turning_entity ( turn, key, name, above, order );

	bool mirrored = turn.mirrored;
	int64_t ordered = turn.order;

	if ( casting_whole ( object, "m_IsActive", nullptr, 1 ) == 0 ) {

		turning_field ( turn, key, "switched_off" );
		turn.out.out.letter ( '\n' );

	}

	if ( turn.flat )
		turn.mirrored = turn.mirrored != leveling_place ( turn, place, key );
	else
		turning_transform ( turn, key, turning_place ( turn, place ) );

	stamping_order ( turn, one, key );

	bool body = turning_body ( turn, one, key ) || leveling_body ( turn, one, key );

	turning_shown ( turn, one, key, name );
	turning_solids ( turn, one, key, name, body, moved );
	gleaming_shade ( turn, one, key );
	leveling_solids ( turn, one, key, moved );
	coupling_put ( turn, one, key );
	paving_put ( turn, one, key );
	landing_put ( turn, one, key );

	if ( turn.depth >= TURNING_DEEPEST ) {

		if ( !one.kids.empty ( ) )
			turning_left ( turn.tally, stock::text ( "objects nested deeper than Lathe follows" ) );

		turn.mirrored = mirrored;
		turn.order = ordered;

		return;

	}

	turn.depth++;

	for ( int32_t i = 0; i < one.kids.count ( ); i++ )
		turning_stand ( turn, one.kids [ i ], key, i, moved || body );

	turn.depth--;
	puppeting_put ( turn, stand, key );
	turn.mirrored = mirrored;
	turn.order = ordered;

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

	turn.shown_file = CENSUS_NONE;

	if ( object.model >= 0 ) {

		const guest_model& look = casting_model_look ( turn.company, object.model );
		stock::list < guest_dress > coats = look.coats;
		uint64_t made = turning_model ( turn, key, name, object.model, look.single ? look.root : stock::transform ( ) );

		turning_changed ( turn, look, object, coats );
		turning_coat ( turn, made, coats, look.looks );
		turning_act ( turn, made, object.model, stand.machine );

	}

	for ( int32_t at = stand.skin; at >= 0; at = turn.skins [ at ].next ) {

		const guest_skin& skin = turn.skins [ at ];
		const guest_model& look = casting_model_look ( turn.company, skin.file );
		stock::text held = turn.skins.count ( ) > 1 && ( skin.next >= 0 || at != stand.skin ) ? stock::path_stem ( turn.company.census.files [ skin.file ].path ) : name;
		stock::list < stock::text > worn;
		stock::text path = turning_picked ( turn, skin.file, skin.shapes, worn );
		uint64_t made = turning_model_at ( turn, key, turning_key ( turn, static_cast < int64_t > ( key ), 16 + at ), held, path, look.single ? look.root : stock::transform ( ) );

		turning_coat ( turn, made, skin.looks, worn );
		turning_act ( turn, made, skin.file, skin.machine );

	}

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];
		bool on = casting_whole ( part, "m_Enabled", nullptr, 1 ) != 0 && !turn.hidden.has ( part.id );

		if ( part.type == 33 )
			filter = &part;
		else if ( part.type == 23 )
			drawn = on ? &part : nullptr;
		else if ( part.type == TURNING_SKIN && on )
			turning_still ( turn, key, name, part );
		else if ( part.type == 108 && on )
			turning_light ( turn, part, key );
		else if ( part.type == 20 && on )
			turning_camera ( turn, part, key );
		else if ( part.type == 82 && on )
			turning_sound ( turn, part, key );
		else if ( part.type == TURNING_EAR && on )
			turning_truth ( turn, key, "listener_3d.active", true );
		else if ( part.type == STAMPING_KIND && on )
			stamping_put ( turn, part, key );
		else if ( gleaming_put ( turn, part, key ) )
			continue;
		else if ( part.type == 114 )
			turning_script ( turn, part, name );
		else if ( fitting_put ( turn, part, key, name ) || coupling_kind ( part ) != guest_joint::NONE || paving_known ( part ) || landing_known ( part ) )
			continue;
		else if ( part.type == SPARKING_KIND )
			sparking_put ( turn, stand, part, key, name );
		else if ( part.type != 54 && part.type != TURNING_EAR && part.type != SPARKING_DRAWN && part.type != TURNING_LEAD && part.type != PUPPETING_OLD && part.type != TURNING_SKIN && part.type != STAMPING_KIND && part.type != LEVELING_GROUP && !leveling_known ( part ) && !turning_is_collider ( part ) && part.from )
			turning_left ( turn.tally, sheets_key ( *part.from, part.node ) );

	}

	if ( !filter || !drawn )
		return;

	guest_link mesh;
	int32_t file = molding_file ( turn.company, turn.cast, *filter, mesh );

	if ( mesh.id == guest_id { 0ull, TURNING_BUILT_IN } )
		turning_solid ( turn, key, name, mesh.file, *drawn );
	else if ( molding_holds ( turn.company, file, mesh.file ) )
		turning_mesh ( turn, key, name, file, mesh.file, *drawn );
	else
		turning_left ( turn.tally, stock::text ( "meshes that are not in the project" ) );

}

void content::turning_still ( guest_turn& turn, uint64_t key, const stock::text& name, const guest_part& part ) {

	guest_link mesh;
	int32_t file = molding_file ( turn.company, turn.cast, part, mesh );

	if ( file >= 0 && turn.company.census.files [ file ].asset != asset_kind::MODEL && molding_holds ( turn.company, file, mesh.file ) )
		turning_mesh ( turn, key, name, file, mesh.file, part );

}

void content::turning_solid ( guest_turn& turn, uint64_t key, const stock::text& name, int64_t mesh, const guest_part& drawn ) {

	int32_t shape = mesh == TURNING_CUBE ? 0 : mesh == TURNING_BALL ? 1 : mesh == TURNING_PLANE ? 2 : mesh == TURNING_CARD ? 7 : mesh == TURNING_CAPSULE ? 5 : 3;
	stock::list < guest_link > looks;
	uint64_t to = key;

	if ( mesh != TURNING_CUBE && mesh != TURNING_BALL && mesh != TURNING_PLANE && mesh != TURNING_CARD && mesh != TURNING_CYLINDER && mesh != TURNING_CAPSULE ) {

		turning_left ( turn.tally, stock::text ( "built-in meshes Lathe has no shape for" ) );
		return;

	}

	if ( shape > 1 && shape != 7 ) {

		stock::transform at;

		at.scale = mesh == TURNING_PLANE ? stock::vector3 { 10.0f, 1.0f, 10.0f } : mesh == TURNING_CAPSULE ? stock::vector3 { 2.0f, 2.0f, 2.0f } : stock::vector3 { 1.0f, 2.0f, 1.0f };
		to = turning_key ( turn, static_cast < int64_t > ( key ), 1 );
		turning_entity ( turn, to, stock::writer ( ).add ( name ).add ( " shape" ).take ( ), key, 0 );
		turning_transform ( turn, to, at );

	}

	turning_number ( turn, to, "mesh_3d.shape", shape );
	turning_looks ( turn, drawn, looks );

	stock::text path = looks.empty ( ) ? stock::text ( ) : coating_path ( turn.company, looks [ 0 ], turn.prefix );

	if ( !path.empty ( ) )
		turning_words ( turn, to, "material_3d.file", path );

}

void content::turning_mesh ( guest_turn& turn, uint64_t key, const stock::text& name, int32_t file, int64_t mesh, const guest_part& drawn ) {

	const guest_model& look = casting_model_look ( turn.company, file );
	int32_t shape = casting_shape ( look, mesh );
	stock::list < guest_link > looks;
	stock::list < guest_dress > coats;
	stock::list < int32_t > shapes;
	stock::list < stock::text > worn;

	if ( !look.fine || shape < 0 ) {

		turning_left ( turn.tally, stock::text ( look.fine ? "meshes that the model they are taken from does not have" : "models Lathe cannot read" ) );
		return;

	}

	shapes.push ( shape );

	stock::text path = turning_picked ( turn, file, shapes, worn );

	turn.shown_key = turning_model_at ( turn, key, key, name, path, look.shapes [ shape ].place );
	turn.shown_file = file;
	turn.shown_shape = shape;
	turning_looks ( turn, drawn, looks );
	turning_dress ( turn, look, shape, looks, coats );
	turning_coat ( turn, turn.shown_key, coats, worn );

}

stock::text content::turning_picked ( guest_turn& turn, int32_t file, const stock::list < int32_t >& shapes, stock::list < stock::text >& worn ) {

	const guest_model& look = casting_model_look ( turn.company, file );
	models::model_pick pick;
	bool all = true;

	worn.clear ( );

	for ( int32_t i = 0; i < look.shapes.count ( ); i++ ) {

		if ( shapes.find ( i ) < 0 && shapes.find ( CENSUS_NONE ) < 0 ) {

			all = false;
			continue;

		}

		if ( pick.meshes.find ( look.shapes [ i ].name ) < 0 )
			pick.meshes.push ( look.shapes [ i ].name );

		for ( const stock::text& one : look.shapes [ i ].looks )
			if ( worn.find ( one ) < 0 )
				worn.push ( one );

	}

	if ( all || pick.meshes.count ( ) > PICKING_NAMES_MOST )
		pick.meshes.clear ( );

	return models::picking_write ( stock::writer ( ).add ( turn.prefix ).add ( look.file ).take ( ), pick );

}

void content::turning_dress ( guest_turn& turn, const guest_model& look, int32_t shape, const stock::list < guest_link >& links, stock::list < guest_dress >& out ) {

	if ( shape < 0 )
		return;

	const stock::list < stock::text >& names = look.shapes [ shape ].looks;

	for ( int32_t i = 0; i < links.count ( ) && i < names.count ( ); i++ )
		casting_dress ( out, names [ i ], links [ i ] );

	if ( links.count ( ) > names.count ( ) )
		turning_left ( turn.tally, stock::text ( "materials laid over a mesh a second time" ) );

}

void content::turning_changed ( guest_turn& turn, const guest_model& look, const guest_part& object, stock::list < guest_dress >& out ) {

	const guest_change* first = nullptr;
	int32_t count = 0;
	int32_t lost = 0;
	bool same = true;

	for ( const guest_change& one : object.changes ) {

		if ( !one.path.starts ( CASTING_COATS ) )
			continue;

		int32_t shape = casting_shape_of ( look, one.target );
		int32_t start = stock::length ( CASTING_COATS );
		int32_t at = 0;

		first = first ? first : &one;
		same = same && one.link == first->link;
		count++;

		if ( shape >= 0 && stock::scan_number ( one.path.get ( ) + start, one.path.size ( ) - start, at ).fine && at >= 0 && at < look.shapes [ shape ].looks.count ( ) )
			casting_dress ( out, look.shapes [ shape ].looks [ at ], one.link );
		else
			lost++;

	}

	if ( lost > 0 && same && count >= look.looks.count ( ) )
		for ( const stock::text& name : look.looks )
			casting_dress ( out, name, first->link );
	else if ( lost > 0 )
		turning_left ( turn.tally, stock::text ( "materials of single meshes in a model, which keep the model's" ) );

}

void content::turning_coat ( guest_turn& turn, uint64_t key, const stock::list < guest_dress >& coats, const stock::list < stock::text >& worn ) {

	stock::list < stock::text > names;
	stock::list < stock::text > paths;
	bool same = true;

	for ( const guest_dress& one : coats ) {

		stock::text path = worn.find ( one.name ) < 0 ? stock::text ( ) : coating_path ( turn.company, one.link, turn.prefix );

		if ( path.empty ( ) )
			continue;

		names.push ( one.name );
		paths.push ( path );
		same = same && path == paths [ 0 ];

	}

	if ( paths.empty ( ) )
		return;

	if ( same && paths.count ( ) == worn.count ( ) ) {

		turning_words ( turn, key, "material_3d.file", paths [ 0 ] );
		return;

	}

	int32_t slot = 0;

	for ( int32_t i = 0; i < paths.count ( ); i++ ) {

		if ( names [ i ].empty ( ) || slot >= TURNING_SLOTS ) {

			turning_left ( turn.tally, stock::text ( names [ i ].empty ( ) ? "materials for surfaces without a name in the model" : "materials past the eighth of one model, which keep the model's" ) );
			continue;

		}

		slot++;
		turning_words ( turn, key, stock::writer ( ).add ( "materials_3d.name_" ).number ( slot ).take ( ).get ( ), names [ i ] );
		turning_words ( turn, key, stock::writer ( ).add ( "materials_3d.file_" ).number ( slot ).take ( ).get ( ), paths [ i ] );

	}

}

void content::turning_looks ( const guest_turn& turn, const guest_part& part, stock::list < guest_link >& out ) {

	int32_t list = part.from ? sheets_child ( *part.from, part.node, "m_Materials" ) : SHEETS_NONE;

	for ( int32_t at = list < 0 ? SHEETS_NONE : part.from->nodes [ list ].first; at >= 0; at = part.from->nodes [ at ].next )
		out.push ( casting_link ( *part.from, at ) );

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		const guest_change* change = casting_change ( part, stock::writer ( ).add ( CASTING_COATS ).number ( i ).letter ( ']' ).take ( ).get ( ), nullptr );

		if ( change )
			out [ i ] = change->link;

	}

}

uint64_t content::turning_model ( guest_turn& turn, uint64_t key, const stock::text& name, int32_t file, const stock::transform& taken ) {

	return turning_model_at ( turn, key, key, name, stock::writer ( ).add ( turn.prefix ).add ( turn.company.census.files [ file ].relative ).take ( ), taken );

}

uint64_t content::turning_model_at ( guest_turn& turn, uint64_t key, uint64_t seed, const stock::text& name, const stock::text& path, const stock::transform& taken ) {

	uint64_t made = turning_frame ( turn, key, seed, stock::writer ( ).add ( name ).add ( " model" ).take ( ), stock::writer ( ).add ( name ).add ( " mesh" ).take ( ), taken );

	turning_words ( turn, made, "model_3d.path", path );

	return made;

}

uint64_t content::turning_frame ( guest_turn& turn, uint64_t key, uint64_t seed, const stock::text& outside, const stock::text& inside, const stock::transform& taken ) {

	stock::transform outer;
	stock::transform inner;
	uint64_t first = turning_key ( turn, static_cast < int64_t > ( seed ), 2 );
	uint64_t second = turning_key ( turn, static_cast < int64_t > ( seed ), 3 );
	bool sized = taken.scale.x != 0.0f && taken.scale.y != 0.0f && taken.scale.z != 0.0f;

	outer.rotation = stock::quaternion { 0.0f, 1.0f, 0.0f, 0.0f };

	if ( sized )
		outer.scale = stock::vector3 { 1.0f / taken.scale.x, 1.0f / taken.scale.y, 1.0f / taken.scale.z };

	inner.rotation = stock::conjugate ( taken.rotation );
	inner.position = stock::rotate ( inner.rotation, taken.position ) * -1.0f;

	turning_entity ( turn, first, outside, key, 0 );
	turning_transform ( turn, first, outer );

	if ( !stock::near ( inner, stock::transform ( ), 0.000001f ) ) {

		turning_entity ( turn, second, inside, first, 0 );
		turning_transform ( turn, second, inner );
		first = second;

	}

	return first;

}

void content::turning_solids ( guest_turn& turn, const guest_stand& stand, uint64_t key, const stock::text& name, bool body, bool moved ) {

	bool taken = false;
	bool solid = false;

	for ( int32_t at : stand.others )
		solid = solid || ( turning_is_collider ( turn.cast.parts [ at ] ) && casting_whole ( turn.cast.parts [ at ], "m_Enabled", nullptr, 1 ) != 0 && casting_whole ( turn.cast.parts [ at ], "m_IsTrigger", nullptr, 0 ) == 0 );

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];

		if ( !turning_is_collider ( part ) || casting_whole ( part, "m_Enabled", nullptr, 1 ) == 0 )
			continue;

		if ( ( body ? solid : moved ) && casting_whole ( part, "m_IsTrigger", nullptr, 0 ) != 0 ) {

			turning_left ( turn.tally, stock::text ( "triggers that move with a solid body" ) );
			continue;

		}

		guest_link mesh;
		int32_t file = turning_collider_mesh ( turn, stand, part, mesh );

		if ( part.type == 64 && !( mesh.id == guest_id { 0ull, TURNING_BUILT_IN } ) ) {

			turning_collider_model ( turn, file, mesh, part, key, name, body || moved );
			continue;

		}

		bool apart = taken || ( part.type == 136 && casting_whole ( part, "m_Direction", nullptr, 1 ) != 1 );
		uint64_t to = apart ? turning_key ( turn, part.id, 4 ) : key;

		if ( apart )
			turning_entity ( turn, to, stock::text ( "Collider" ), key, 0 );

		taken = turning_collider ( turn, stand, part, to, apart ? body || moved : moved && !body ) || taken;

	}

}

bool content::turning_is_collider ( const guest_part& part ) {

	return part.type == 64 || part.type == 65 || part.type == 135 || part.type == 136;

}

int32_t content::turning_collider_mesh ( const guest_turn& turn, const guest_stand& stand, const guest_part& part, guest_link& mesh ) {

	int32_t file = molding_file ( turn.company, turn.cast, part, mesh );

	for ( int32_t at : stand.others )
		if ( mesh.file == 0 && turn.cast.parts [ at ].type == 33 )
			file = molding_file ( turn.company, turn.cast, turn.cast.parts [ at ], mesh );

	return file;

}

bool content::turning_collider_model ( guest_turn& turn, int32_t file, const guest_link& mesh, const guest_part& part, uint64_t key, const stock::text& name, bool part_of ) {

	if ( !molding_holds ( turn.company, file, mesh.file ) ) {

		turning_left ( turn.tally, stock::text ( "colliders in the shape of a mesh that is not in the project" ) );
		return false;

	}

	const guest_model& look = casting_model_look ( turn.company, file );
	uint64_t to = turn.shown_key;
	int32_t shape = casting_shape ( look, mesh.file );
	stock::list < int32_t > shapes;
	stock::list < stock::text > worn;

	if ( !look.fine || shape < 0 ) {

		turning_left ( turn.tally, stock::text ( look.fine ? "colliders in the shape of a mesh the model does not have" : "models Lathe cannot read" ) );
		return false;

	}

	if ( turn.shown_file == file && turn.shown_shape == shape )
		turn.shown_file = CENSUS_NONE;
	else
		to = turning_frame ( turn, key, turning_key ( turn, part.id, 4 ), stock::writer ( ).add ( name ).add ( " collider" ).take ( ), stock::writer ( ).add ( name ).add ( " collider mesh" ).take ( ), look.shapes [ shape ].place );

	shapes.push ( shape );

	turning_number ( turn, to, "collider_3d.shape", casting_whole ( part, "m_Convex", nullptr, 0 ) != 0 ? 6.0 : 5.0 );
	turning_words ( turn, to, "collider_3d.model", turning_picked ( turn, file, shapes, worn ) );
	turning_collider_ends ( turn, part, to, part_of );

	return true;

}

bool content::turning_collider ( guest_turn& turn, const guest_stand& stand, const guest_part& part, uint64_t key, bool part_of ) {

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

		guest_link mesh;

		turning_collider_mesh ( turn, stand, part, mesh );

		bool flat = mesh.file == TURNING_PLANE || mesh.file == TURNING_CARD;

		if ( !flat && mesh.file != TURNING_CUBE && mesh.file != TURNING_BALL && mesh.file != TURNING_CYLINDER && mesh.file != TURNING_CAPSULE ) {

			turning_left ( turn.tally, stock::text ( "colliders in the shape of a built-in mesh Lathe has no shape for" ) );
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
	turning_collider_ends ( turn, part, key, part_of );

	return true;

}

void content::turning_collider_ends ( guest_turn& turn, const guest_part& part, uint64_t key, bool part_of ) {

	turning_truth ( turn, key, "collider_3d.sensor", casting_whole ( part, "m_IsTrigger", nullptr, 0 ) != 0 );

	if ( part_of )
		turning_truth ( turn, key, "collider_3d.part", true );

	const int32_t* surface = turn.company.census.known.find ( casting_points ( turn.cast, part, "m_Material" ).id );
	sheet* held = nullptr;
	stock::text why;

	if ( surface && turn.company.census.files [ *surface ].kind == guest_kind::SURFACE && casting_sheet ( turn.company, turn.company.census.files [ *surface ], held, why ) && !held->pages.empty ( ) ) {

		int32_t body = held->nodes [ held->pages [ 0 ].root ].first;

		turning_number ( turn, key, "collider_3d.friction", sheets_real ( *held, sheets_child ( *held, body, "m_DynamicFriction" ), sheets_real ( *held, sheets_child ( *held, body, "dynamicFriction" ), 0.6 ) ) );
		turning_number ( turn, key, "collider_3d.bounce", sheets_real ( *held, sheets_child ( *held, body, "m_Bounciness" ), sheets_real ( *held, sheets_child ( *held, body, "bounciness" ), 0.0 ) ) );

	}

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

	if ( turn.flat ) {

		leveling_camera ( turn, part, key );

		return;

	}

	if ( casting_whole ( part, "orthographic", nullptr, 0 ) != 0 )
		turning_number ( turn, key, "camera_3d.height", casting_real ( part, "orthographic size", nullptr, 5.0 ) * 2.0 );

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

	turn.out.out.letter ( '@' ).natural ( key ).add ( " entity" );

	if ( above == 0 )
		turn.out.out.letter ( ' ' ).number ( order + 1 );

	turn.out.out.letter ( '\n' );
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

stock::text content::turning_name ( const char* kind, const char* field ) {

	return stock::writer ( ).add ( kind ).letter ( '.' ).add ( field ).take ( );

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

	turning_count ( tally.left, what );

}

void content::turning_count ( stock::table < stock::text, int32_t >& into, const stock::text& what ) {

	int32_t* found = into.find ( what );

	if ( found )
		( *found )++;
	else
		into.set ( what, 1 );

}

uint64_t content::turning_key ( const guest_turn& turn, int64_t id, int32_t salt ) {

	uint64_t made = stock::hash_of ( turn.salt ^ stock::hash_of ( id + salt * 0x100000001B3ll ) );

	return made == 0 ? 1 : made;

}