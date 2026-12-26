#include "content/guests/directing/directing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void content::directing_gather ( guest_troupe& troupe, int32_t file ) {

	stock::list < int32_t > clips;

	directing_clips ( troupe, file, clips );

}

void content::directing_clips ( guest_troupe& troupe, int32_t file, stock::list < int32_t >& out ) {

	sheet* read = nullptr;
	stock::text why;
	stock::list < guest_link > links;

	if ( file < 0 || !casting_sheet ( troupe.company, troupe.company.census.files [ file ], read, why ) )
		return;

	for ( const sheet_page& page : read->pages ) {

		int32_t body = read->nodes [ page.root ].first;
		int32_t list = SHEETS_NONE;

		if ( page.type == DIRECTING_STATE )
			links.push ( casting_link ( *read, sheets_child ( *read, body, "m_Motion" ) ) );

		if ( page.type == DIRECTING_TREE )
			list = sheets_child ( *read, body, "m_Childs" );

		for ( int32_t at = list < 0 ? SHEETS_NONE : read->nodes [ list ].first; at >= 0; at = read->nodes [ at ].next )
			links.push ( casting_link ( *read, sheets_child ( *read, at, "m_Motion" ) ) );

		list = page.type == DIRECTING_SWAPPED ? sheets_child ( *read, body, "m_Clips" ) : SHEETS_NONE;

		for ( int32_t at = list < 0 ? SHEETS_NONE : read->nodes [ list ].first; at >= 0; at = read->nodes [ at ].next )
			links.push ( casting_link ( *read, sheets_child ( *read, at, "m_OverrideClip" ) ) );

		list = page.type == DIRECTING_WHOLE ? sheets_child ( *read, body, "m_AnimatorLayers" ) : SHEETS_NONE;

		for ( int32_t layer = list < 0 ? SHEETS_NONE : read->nodes [ list ].first; layer >= 0; layer = read->nodes [ layer ].next ) {

			int32_t motions = sheets_child ( *read, layer, "m_Motions" );

			for ( int32_t at = motions < 0 ? SHEETS_NONE : read->nodes [ motions ].first; at >= 0; at = read->nodes [ at ].next )
				links.push ( casting_link ( *read, sheets_child ( *read, at, "m_Motion" ) ) );

		}

	}

	for ( guest_link& one : links ) {

		bool inside = one.id == guest_id ( );

		for ( const sheet_page& page : read->pages )
			if ( inside && one.file != 0 && page.id == one.file && page.type == ACTING_CLIP_KIND )
				one.id = troupe.company.census.files [ file ].id;

		if ( one.file == 0 || one.id == guest_id ( ) )
			continue;

		int32_t clip = acting_clip ( troupe, one );

		if ( out.find ( clip ) < 0 )
			out.push ( clip );

	}

	int32_t source = directing_source ( troupe, file );

	if ( source >= 0 && source != file )
		directing_clips ( troupe, source, out );

}

int32_t content::directing_source ( guest_troupe& troupe, int32_t file ) {

	for ( int32_t i = 0; i < DIRECTING_DEEPEST; i++ ) {

		sheet* read = nullptr;
		stock::text why;
		const int32_t* next = nullptr;

		if ( !casting_sheet ( troupe.company, troupe.company.census.files [ file ], read, why ) )
			return CENSUS_NONE;

		for ( const sheet_page& page : read->pages ) {

			if ( page.type == DIRECTING_WHOLE )
				return file;

			if ( page.type == DIRECTING_SWAPPED )
				next = troupe.company.census.known.find ( casting_link ( *read, sheets_child ( *read, read->nodes [ page.root ].first, "m_Controller" ) ).id );

		}

		if ( !next || troupe.company.census.files [ *next ].kind != guest_kind::MACHINE )
			return CENSUS_NONE;

		file = *next;

	}

	return CENSUS_NONE;

}

void content::directing_machine ( guest_troupe& troupe, int32_t file, guest_play& out ) {

	const guest_file& from = troupe.company.census.files [ file ];
	animation::machine made;
	sheet* read = nullptr;
	bool fine = casting_sheet ( troupe.company, from, read, out.why );

	out.file = file;
	out.to = acting_place ( troupe.company, file );

	if ( !fine )
		return;

	guest_scene scene = { troupe, *read, file, made };
	int32_t source = directing_source ( troupe, file );

	if ( source == file )
		fine = directing_whole ( scene, out.why );
	else
		fine = directing_swapped ( troupe, *read, made, out.why );

	if ( fine && animation::machines_check ( made, out.why ) )
		animation::machines_write ( made, out.letters );

}

bool content::directing_swapped ( guest_troupe& troupe, const sheet& from, animation::machine& out, stock::text& why ) {

	for ( const sheet_page& page : from.pages ) {

		int32_t body = from.nodes [ page.root ].first;
		int32_t list = sheets_child ( from, body, "m_Clips" );
		const int32_t* source = page.type == DIRECTING_SWAPPED ? troupe.company.census.known.find ( casting_link ( from, sheets_child ( from, body, "m_Controller" ) ).id ) : nullptr;

		if ( !source || troupe.company.census.files [ *source ].kind != guest_kind::MACHINE )
			continue;

		out.from = stock::writer ( ).add ( troupe.prefix ).add ( acting_place ( troupe.company, *source ) ).take ( );

		for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

			guest_link first = casting_link ( from, sheets_child ( from, at, "m_OriginalClip" ) );
			guest_link second = casting_link ( from, sheets_child ( from, at, "m_OverrideClip" ) );

			if ( first.file == 0 || second.file == 0 || !troupe.clip_at.has ( first ) || !troupe.clip_at.has ( second ) )
				continue;

			const guest_clip& clip = troupe.clips [ *troupe.clip_at.find ( first ) ];
			const guest_clip& to = troupe.clips [ *troupe.clip_at.find ( second ) ];
			bool twice = !clip.fine || !to.fine;

			for ( const animation::machine_swap& one : out.swaps )
				twice = twice || one.clip == clip.name;

			if ( twice )
				continue;

			animation::machine_swap& swap = out.swaps.emplace ( );

			swap.clip = clip.name;
			swap.to = to.name;

			for ( const guest_cue& cue : to.cues ) {

				if ( cue.name.empty ( ) || out.events.count ( ) >= MACHINES_EVENTS_MOST )
					continue;

				animation::machine_event& made = out.events.emplace ( );

				made.clip = to.name;
				made.time = cue.time;
				animation::machines_event_name ( made, cue.name.get ( ) );

			}

		}

		return true;

	}

	why = stock::text ( "the animator controller it changes is not in the project" );

	return false;

}

bool content::directing_whole ( guest_scene& scene, stock::text& why ) {

	const sheet& from = scene.from;
	int32_t whole = SHEETS_NONE;

	for ( int32_t i = 0; i < from.pages.count ( ); i++ ) {

		scene.page_at.set ( from.pages [ i ].id, i );

		if ( from.pages [ i ].type == DIRECTING_WHOLE && whole < 0 )
			whole = from.nodes [ from.pages [ i ].root ].first;

	}

	int32_t layers = sheets_child ( from, whole, "m_AnimatorLayers" );

	directing_used ( scene );
	directing_parameters ( scene, sheets_child ( from, whole, "m_AnimatorParameters" ) );

	for ( int32_t at = layers < 0 ? SHEETS_NONE : from.nodes [ layers ].first; at >= 0; at = from.nodes [ at ].next ) {

		if ( scene.made.layers.count ( ) >= MACHINES_LAYERS_MOST ) {

			directing_note ( scene, "layers past the 8 a state machine takes" );
			break;

		}

		scene.made.layers.emplace ( );
		directing_layer ( scene, at, layers );

	}

	if ( scene.made.layers.empty ( ) ) {

		why = stock::text ( "the animator controller has no layers" );
		return false;

	}

	directing_cues ( scene );

	return true;

}

void content::directing_used ( guest_scene& scene ) {

	const sheet& from = scene.from;

	for ( const sheet_page& page : from.pages ) {

		int32_t body = from.nodes [ page.root ].first;
		int32_t list = sheets_child ( from, body, "m_Conditions" );

		for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next )
			scene.used.set ( sheets_text ( from, sheets_child ( from, at, "m_ConditionEvent" ) ), true );

		if ( page.type == DIRECTING_TREE ) {

			scene.used.set ( sheets_text ( from, sheets_child ( from, body, "m_BlendParameter" ) ), true );
			scene.used.set ( sheets_text ( from, sheets_child ( from, body, "m_BlendParameterY" ) ), true );

		}

		if ( page.type == DIRECTING_STATE && sheets_whole ( from, sheets_child ( from, body, "m_SpeedParameterActive" ), 0 ) != 0 )
			scene.used.set ( sheets_text ( from, sheets_child ( from, body, "m_SpeedParameter" ) ), true );

	}

}

void content::directing_parameters ( guest_scene& scene, int32_t node ) {

	const sheet& from = scene.from;

	for ( int32_t round = 0; round < 2; round++ ) {

		for ( int32_t at = node < 0 ? SHEETS_NONE : from.nodes [ node ].first; at >= 0; at = from.nodes [ at ].next ) {

			stock::text name = sheets_text ( from, sheets_child ( from, at, "m_Name" ) );
			int64_t kind = sheets_whole ( from, sheets_child ( from, at, "m_Type" ), 1 );

			if ( name.empty ( ) || scene.used.has ( name ) != ( round == 0 ) || animation::machines_parameter_find ( scene.made, name.get ( ) ) >= 0 )
				continue;

			if ( scene.made.parameters.count ( ) >= MACHINES_PARAMETERS_MOST ) {

				directing_note ( scene, "parameters past the 16 a state machine takes" );
				continue;

			}

			animation::machine_parameter& made = scene.made.parameters.emplace ( );
			const char* start = kind == 3 ? "m_DefaultInt" : kind == 1 ? "m_DefaultFloat" : "m_DefaultBool";

			made.name = name;
			made.key = animation::machines_key ( name.get ( ) );
			made.kind = kind == 9 ? animation::machine_value::TRIGGER : animation::machine_value::NUMBER;
			made.value = kind == 9 ? 0.0f : static_cast < float > ( sheets_real ( from, sheets_child ( from, at, start ), 0.0 ) );

		}

	}

}

void content::directing_layer ( guest_scene& scene, int32_t node, int32_t layers ) {

	const sheet& from = scene.from;
	int32_t index = scene.made.layers.count ( ) - 1;
	int32_t motions = sheets_child ( from, node, "m_Motions" );
	int64_t like = sheets_whole ( from, sheets_child ( from, node, "m_SyncedLayerIndex" ), -1 );
	int32_t source = node;

	scene.layer = &scene.made.layers [ index ];
	scene.state_at = { };
	scene.above = { };
	scene.home = { };
	scene.motions = { };
	scene.layer->name = sheets_text ( from, sheets_child ( from, node, "m_Name" ) );
	scene.layer->weight = index == 0 ? 1.0f : static_cast < float > ( sheets_real ( from, sheets_child ( from, node, "m_DefaultWeight" ), 0.0 ) );
	scene.layer->additive = index > 0 && sheets_whole ( from, sheets_child ( from, node, "m_BlendingMode" ), 0 ) == 1;

	if ( scene.layer->name.empty ( ) )
		scene.layer->name = stock::writer ( ).add ( "Layer " ).number ( index + 1 ).take ( );

	if ( like >= 0 ) {

		int64_t place = 0;

		for ( int32_t at = from.nodes [ layers ].first; at >= 0; at = from.nodes [ at ].next )
			source = place++ == like ? at : source;

		for ( int32_t at = motions < 0 ? SHEETS_NONE : from.nodes [ motions ].first; at >= 0; at = from.nodes [ at ].next )
			scene.motions.set ( casting_link ( from, sheets_child ( from, at, "m_State" ) ).file, casting_link ( from, sheets_child ( from, at, "m_Motion" ) ) );

	}

	int64_t machine = casting_link ( from, sheets_child ( from, source, "m_StateMachine" ) ).file;

	directing_states ( scene, machine, 0, stock::text ( ), 0.0f, 0.0f, 0 );

	if ( scene.layer->states.empty ( ) )
		scene.layer->states.emplace ( ).name = stock::text ( "Empty" );

	stock::list < guest_aim > aims;

	directing_enter ( scene, machine, { }, 0, aims );
	scene.layer->start = aims.empty ( ) ? 0 : aims.back ( ).state;

	for ( int32_t i = 0; i < scene.above.count ( ); i++ )
		directing_moves ( scene, scene.above.keys [ i ] );

	if ( index > 0 )
		directing_mask ( scene, casting_link ( from, sheets_child ( from, node, "m_Mask" ) ) );

}

void content::directing_states ( guest_scene& scene, int64_t machine, int64_t above, const stock::text& head, float x, float y, int32_t depth ) {

	const sheet& from = scene.from;
	int32_t node = directing_node ( scene, machine, DIRECTING_STATES );
	int32_t states = sheets_child ( from, node, "m_ChildStates" );
	int32_t inside = sheets_child ( from, node, "m_ChildStateMachines" );

	if ( node < 0 || scene.above.has ( machine ) || depth > DIRECTING_DEEPEST )
		return;

	scene.above.set ( machine, above );

	if ( sheets_count ( from, sheets_child ( from, node, "m_StateMachineBehaviours" ) ) > 0 )
		directing_note ( scene, "scripts on states" );

	for ( int32_t at = states < 0 ? SHEETS_NONE : from.nodes [ states ].first; at >= 0; at = from.nodes [ at ].next ) {

		int32_t place = sheets_child ( from, at, "m_Position" );

		directing_state ( scene, casting_link ( from, sheets_child ( from, at, "m_State" ) ).file, machine, head, x + static_cast < float > ( sheets_real ( from, sheets_child ( from, place, "x" ), 0.0 ) ), y + static_cast < float > ( sheets_real ( from, sheets_child ( from, place, "y" ), 0.0 ) ) );

	}

	for ( int32_t at = inside < 0 ? SHEETS_NONE : from.nodes [ inside ].first; at >= 0; at = from.nodes [ at ].next ) {

		int64_t next = casting_link ( from, sheets_child ( from, at, "m_StateMachine" ) ).file;
		int32_t place = sheets_child ( from, at, "m_Position" );
		stock::text name = sheets_text ( from, sheets_child ( from, directing_node ( scene, next, DIRECTING_STATES ), "m_Name" ) );

		directing_states ( scene, next, machine, stock::writer ( ).add ( head ).add ( name ).letter ( ' ' ).take ( ), x + static_cast < float > ( sheets_real ( from, sheets_child ( from, place, "x" ), 0.0 ) ), y + static_cast < float > ( sheets_real ( from, sheets_child ( from, place, "y" ), 0.0 ) ), depth + 1 );

	}

}

void content::directing_state ( guest_scene& scene, int64_t id, int64_t machine, const stock::text& head, float x, float y ) {

	const sheet& from = scene.from;
	int32_t node = directing_node ( scene, id, DIRECTING_STATE );
	const guest_link* other = scene.motions.find ( id );
	animation::machine_state made;

	if ( node < 0 || scene.state_at.has ( id ) )
		return;

	if ( scene.layer->states.count ( ) >= MACHINES_STATES_MOST ) {

		directing_note ( scene, "states past the 64 a layer takes" );
		return;

	}

	stock::text name = stock::writer ( ).add ( head ).add ( sheets_text ( from, sheets_child ( from, node, "m_Name" ) ) ).take ( );

	made.name = name;

	for ( int32_t k = 2; made.name.empty ( ) || animation::machines_state_find ( *scene.layer, made.name.get ( ) ) >= 0; k++ )
		made.name = stock::writer ( ).add ( name.empty ( ) ? stock::text ( "State" ) : name ).letter ( ' ' ).number ( k ).take ( );

	made.place [ 0 ] = x;
	made.place [ 1 ] = y;
	made.speed = static_cast < float > ( sheets_real ( from, sheets_child ( from, node, "m_Speed" ), 1.0 ) );

	if ( sheets_whole ( from, sheets_child ( from, node, "m_SpeedParameterActive" ), 0 ) != 0 )
		made.speed_parameter = animation::machines_parameter_find ( scene.made, sheets_text ( from, sheets_child ( from, node, "m_SpeedParameter" ) ).get ( ) );

	if ( sheets_count ( from, sheets_child ( from, node, "m_StateMachineBehaviours" ) ) > 0 )
		directing_note ( scene, "scripts on states" );

	if ( sheets_whole ( from, sheets_child ( from, node, "m_TimeParameterActive" ), 0 ) != 0 )
		directing_note ( scene, "states whose place in the clip a parameter sets" );

	directing_play ( scene, other ? *other : casting_link ( from, sheets_child ( from, node, "m_Motion" ) ), sheets_whole ( from, sheets_child ( from, node, "m_Mirror" ), 0 ) != 0, made );
	scene.state_at.set ( id, scene.layer->states.count ( ) );
	scene.home.set ( id, machine );
	scene.layer->states.push ( stock::move ( made ) );

}

void content::directing_play ( guest_scene& scene, const guest_link& link, bool mirror, animation::machine_state& out ) {

	int32_t tree = link.id == guest_id ( ) ? directing_node ( scene, link.file, DIRECTING_TREE ) : SHEETS_NONE;

	if ( tree >= 0 ) {

		directing_tree ( scene, tree, mirror, out );
		return;

	}

	int32_t clip = directing_first ( scene, link, 0 );

	if ( clip < 0 )
		return;

	animation::machine_point& point = out.points.emplace ( );

	point.clip = scene.troupe.clips [ clip ].name;
	point.mirror = mirror;
	out.loop = scene.troupe.clips [ clip ].loop;

}

void content::directing_tree ( guest_scene& scene, int32_t node, bool mirror, animation::machine_state& out ) {

	const sheet& from = scene.from;
	int64_t kind = sheets_whole ( from, sheets_child ( from, node, "m_BlendType" ), 0 );
	int32_t across = animation::machines_parameter_find ( scene.made, sheets_text ( from, sheets_child ( from, node, "m_BlendParameter" ) ).get ( ) );
	int32_t ahead = animation::machines_parameter_find ( scene.made, sheets_text ( from, sheets_child ( from, node, "m_BlendParameterY" ) ).get ( ) );
	int32_t list = sheets_child ( from, node, "m_Childs" );
	bool plain = kind < 0 || kind > 3 || across < 0 || ( kind > 0 && ahead < 0 );

	if ( plain )
		directing_note ( scene, "blend trees that mix every clip by a weight of its own, which play their first" );

	out.loop = true;

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

		guest_link link = casting_link ( from, sheets_child ( from, at, "m_Motion" ) );
		int32_t clip = directing_first ( scene, link, 0 );
		int32_t place = sheets_child ( from, at, "m_Position" );
		animation::machine_point made;

		if ( clip < 0 )
			continue;

		if ( out.points.count ( ) >= ( plain ? 1 : MACHINES_POINTS_MOST ) ) {

			if ( !plain )
				directing_note ( scene, "clips past the 16 a state blends" );

			break;

		}

		if ( link.id == guest_id ( ) && directing_node ( scene, link.file, DIRECTING_TREE ) >= 0 )
			directing_note ( scene, "blend trees inside blend trees, which play their first clip" );

		made.clip = scene.troupe.clips [ clip ].name;
		made.mirror = mirror != ( sheets_whole ( from, sheets_child ( from, at, "m_Mirror" ), 0 ) != 0 );
		made.speed = static_cast < float > ( sheets_real ( from, sheets_child ( from, at, "m_TimeScale" ), 1.0 ) );
		made.x = plain ? 0.0f : static_cast < float > ( kind == 0 ? sheets_real ( from, sheets_child ( from, at, "m_Threshold" ), 0.0 ) : sheets_real ( from, sheets_child ( from, place, "x" ), 0.0 ) );
		made.y = plain || kind == 0 ? 0.0f : static_cast < float > ( sheets_real ( from, sheets_child ( from, place, "y" ), 0.0 ) );
		out.loop = out.loop && scene.troupe.clips [ clip ].loop;

		int32_t before = out.points.count ( );

		while ( !plain && kind == 0 && before > 0 && out.points [ before - 1 ].x > made.x )
			before--;

		out.points.insert ( before, stock::move ( made ) );

	}

	if ( plain || out.points.empty ( ) )
		return;

	out.x = across;
	out.y = kind > 0 ? ahead : MACHINES_NONE;

}

int32_t content::directing_first ( guest_scene& scene, const guest_link& link, int32_t depth ) {

	const sheet& from = scene.from;
	guest_link whole = link;

	if ( link.file == 0 || depth > DIRECTING_DEEPEST )
		return -1;

	if ( link.id == guest_id ( ) ) {

		int32_t tree = directing_node ( scene, link.file, DIRECTING_TREE );
		int32_t list = sheets_child ( from, tree, "m_Childs" );

		for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

			int32_t clip = directing_first ( scene, casting_link ( from, sheets_child ( from, at, "m_Motion" ) ), depth + 1 );

			if ( clip >= 0 )
				return clip;

		}

		if ( tree >= 0 )
			return -1;

		whole.id = scene.troupe.company.census.files [ scene.file ].id;

	}

	const int32_t* found = scene.troupe.clip_at.find ( whole );

	return found && scene.troupe.clips [ *found ].fine ? *found : -1;

}

void content::directing_moves ( guest_scene& scene, int64_t machine ) {

	const sheet& from = scene.from;
	int32_t any = sheets_child ( from, directing_node ( scene, machine, DIRECTING_STATES ), "m_AnyStateTransitions" );

	for ( int32_t at = any < 0 ? SHEETS_NONE : from.nodes [ any ].first; at >= 0; at = from.nodes [ at ].next )
		directing_move ( scene, MACHINES_ANY, machine, directing_node ( scene, casting_link ( from, at ).file, DIRECTING_MOVE ) );

	for ( int32_t i = 0; i < scene.state_at.count ( ); i++ ) {

		int64_t id = scene.state_at.keys [ i ];
		int32_t list = sheets_child ( from, directing_node ( scene, id, DIRECTING_STATE ), "m_Transitions" );
		bool alone = false;

		if ( *scene.home.find ( id ) != machine )
			continue;

		for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next )
			alone = alone || sheets_whole ( from, sheets_child ( from, directing_node ( scene, casting_link ( from, at ).file, DIRECTING_MOVE ), "m_Solo" ), 0 ) != 0;

		for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

			int32_t node = directing_node ( scene, casting_link ( from, at ).file, DIRECTING_MOVE );

			if ( !alone || sheets_whole ( from, sheets_child ( from, node, "m_Solo" ), 0 ) != 0 )
				directing_move ( scene, scene.state_at.values [ i ], machine, node );

		}

	}

}

void content::directing_move ( guest_scene& scene, int32_t from_state, int64_t machine, int32_t node ) {

	const sheet& from = scene.from;
	stock::list < guest_aim > aims;

	if ( node < 0 || directing_dropped ( scene, node ) )
		return;

	directing_targets ( scene, node, machine, { }, 0, aims );

	const animation::machine_state* state = from_state >= 0 ? &scene.layer->states [ from_state ] : nullptr;
	const int32_t* clip = nullptr;
	float length = 1.0f;

	for ( int32_t i = 0; state && !state->points.empty ( ) && i < scene.troupe.clips.count ( ); i++ )
		if ( scene.troupe.clips [ i ].name == state->points [ 0 ].clip )
			length = scene.troupe.clips [ i ].length / stock::max ( stock::abs ( state->speed * state->points [ 0 ].speed ), 0.01f );

	bool waits = sheets_whole ( from, sheets_child ( from, node, "m_HasExitTime" ), 0 ) != 0;
	float exit = static_cast < float > ( sheets_real ( from, sheets_child ( from, node, "m_ExitTime" ), 0.0 ) );
	float blend = static_cast < float > ( sheets_real ( from, sheets_child ( from, node, "m_TransitionDuration" ), 0.0 ) );

	if ( waits && exit > 1.0f )
		exit = state && state->loop ? exit - stock::floor ( exit ) : 1.0f;

	if ( waits && state && state->loop && ( exit > DIRECTING_LATEST || exit <= 0.0f ) )
		exit = exit <= 0.0f ? 0.0f : DIRECTING_LATEST;

	if ( sheets_whole ( from, sheets_child ( from, node, "m_HasFixedDuration" ), 1 ) == 0 )
		blend *= length;

	for ( guest_aim& one : aims ) {

		if ( scene.layer->transitions.count ( ) >= MACHINES_TRANSITIONS_MOST ) {

			directing_note ( scene, "transitions past the 256 a layer takes" );
			return;

		}

		animation::machine_transition& made = scene.layer->transitions.emplace ( );

		made.from = from_state;
		made.to = one.state;
		made.exit = waits ? stock::max ( exit, 0.0f ) : -1.0f;
		made.blend = stock::max ( blend, 0.0f );
		made.conditions = stock::move ( one.conditions );

	}

}

bool content::directing_targets ( guest_scene& scene, int32_t node, int64_t machine, const stock::list < animation::machine_condition >& before, int32_t depth, stock::list < guest_aim >& out ) {

	const sheet& from = scene.from;
	stock::list < animation::machine_condition > conditions = before;
	int64_t state = casting_link ( from, sheets_child ( from, node, "m_DstState" ) ).file;
	int64_t inside = casting_link ( from, sheets_child ( from, node, "m_DstStateMachine" ) ).file;
	const int32_t* found = scene.state_at.find ( state );

	if ( node < 0 || depth > DIRECTING_DEEPEST || directing_dropped ( scene, node ) || !directing_conditions ( scene, node, conditions ) )
		return false;

	bool plain = conditions.count ( ) == before.count ( );

	if ( sheets_whole ( from, sheets_child ( from, node, "m_IsExit" ), 0 ) != 0 )
		return directing_leave ( scene, machine, conditions, depth + 1, out ) && plain;

	if ( inside != 0 )
		return directing_enter ( scene, inside, conditions, depth + 1, out ) && plain;

	if ( !found || out.count ( ) >= DIRECTING_AIMS_MOST )
		return false;

	guest_aim& made = out.emplace ( );

	made.state = *found;
	made.conditions = stock::move ( conditions );

	return plain;

}

bool content::directing_enter ( guest_scene& scene, int64_t machine, const stock::list < animation::machine_condition >& before, int32_t depth, stock::list < guest_aim >& out ) {

	const sheet& from = scene.from;
	int32_t node = directing_node ( scene, machine, DIRECTING_STATES );
	int32_t list = sheets_child ( from, node, "m_EntryTransitions" );
	const int32_t* found = scene.state_at.find ( casting_link ( from, sheets_child ( from, node, "m_DefaultState" ) ).file );

	if ( depth > DIRECTING_DEEPEST )
		return false;

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next )
		if ( directing_targets ( scene, directing_node ( scene, casting_link ( from, at ).file, 0 ), machine, before, depth + 1, out ) )
			return true;

	if ( !found || out.count ( ) >= DIRECTING_AIMS_MOST )
		return false;

	guest_aim& made = out.emplace ( );

	made.state = *found;
	made.conditions = before;

	return true;

}

bool content::directing_leave ( guest_scene& scene, int64_t machine, const stock::list < animation::machine_condition >& before, int32_t depth, stock::list < guest_aim >& out ) {

	const sheet& from = scene.from;
	const int64_t* above = scene.above.find ( machine );

	if ( !above || depth > DIRECTING_DEEPEST )
		return false;

	if ( *above == 0 )
		return directing_enter ( scene, machine, before, depth + 1, out );

	int32_t map = sheets_child ( from, directing_node ( scene, *above, DIRECTING_STATES ), "m_StateMachineTransitions" );

	for ( int32_t one = map < 0 ? SHEETS_NONE : from.nodes [ map ].first; one >= 0; one = from.nodes [ one ].next ) {

		int32_t list = sheets_child ( from, one, "second" );

		if ( casting_link ( from, sheets_child ( from, one, "first" ) ).file != machine )
			continue;

		for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next )
			if ( directing_targets ( scene, directing_node ( scene, casting_link ( from, at ).file, 0 ), *above, before, depth + 1, out ) )
				return true;

	}

	return directing_enter ( scene, *above, before, depth + 1, out );

}

bool content::directing_conditions ( guest_scene& scene, int32_t node, stock::list < animation::machine_condition >& out ) {

	const sheet& from = scene.from;
	const animation::machine_test tests [ 8 ] = { animation::machine_test::SET, animation::machine_test::SET, animation::machine_test::UNSET, animation::machine_test::ABOVE, animation::machine_test::BELOW, animation::machine_test::SET, animation::machine_test::EQUAL, animation::machine_test::NOT_EQUAL };
	int32_t list = sheets_child ( from, node, "m_Conditions" );

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

		int64_t mode = sheets_whole ( from, sheets_child ( from, at, "m_ConditionMode" ), 0 );
		animation::machine_condition made;

		made.parameter = animation::machines_parameter_find ( scene.made, sheets_text ( from, sheets_child ( from, at, "m_ConditionEvent" ) ).get ( ) );
		made.value = static_cast < float > ( sheets_real ( from, sheets_child ( from, at, "m_EventTreshold" ), 0.0 ) );

		if ( mode < 1 || mode > 7 || mode == 5 || made.parameter < 0 || out.count ( ) >= MACHINES_CONDITIONS_MOST ) {

			directing_note ( scene, "transitions with a condition Lathe cannot follow" );
			return false;

		}

		made.test = tests [ mode ];
		out.push ( made );

	}

	return true;

}

void content::directing_mask ( guest_scene& scene, const guest_link& link ) {

	const int32_t* file = scene.troupe.company.census.known.find ( link.id );
	const guest_player* player = directing_player ( scene );
	sheet* read = nullptr;
	stock::text why;

	if ( link.file == 0 )
		return;

	if ( !file || !casting_sheet ( scene.troupe.company, scene.troupe.company.census.files [ *file ], read, why ) || read->pages.empty ( ) || read->pages [ 0 ].type != DIRECTING_MASK ) {

		directing_note ( scene, "masks that cannot be read" );
		return;

	}

	int32_t body = read->nodes [ read->pages [ 0 ].root ].first;
	int32_t list = sheets_child ( *read, body, "m_Elements" );
	stock::table < stock::text, bool > on;
	bool whole = false;

	if ( player && player->human && directing_mask_body ( *player, sheets_text ( *read, sheets_child ( *read, body, "m_Mask" ) ), scene.layer->mask, whole ) ) {

		if ( !whole && scene.layer->mask.empty ( ) )
			scene.layer->weight = 0.0f;

		return;

	}

	for ( int32_t at = list < 0 ? SHEETS_NONE : read->nodes [ list ].first; at >= 0; at = read->nodes [ at ].next )
		on.set ( sheets_text ( *read, sheets_child ( *read, at, "m_Path" ) ), sheets_real ( *read, sheets_child ( *read, at, "m_Weight" ), 0.0 ) > 0.0 );

	bool holes = false;

	for ( int32_t i = 0; i < on.count ( ); i++ ) {

		const stock::text& path = on.keys [ i ];
		const bool* above = path.empty ( ) ? nullptr : on.find ( stock::path_parent ( path ) );
		bool covered = above && *above && !stock::path_parent ( path ).empty ( );

		holes = holes || ( covered && !on.values [ i ] );

		if ( on.values [ i ] && !covered && !path.empty ( ) )
			scene.layer->mask.push ( stock::path_name ( path ) );

	}

	if ( holes )
		directing_note ( scene, "masks that leave out a joint below one they take, which take both" );

	if ( scene.layer->mask.empty ( ) && on.count ( ) > 0 )
		scene.layer->weight = 0.0f;

}

bool content::directing_mask_body ( const guest_player& player, const stock::text& letters, stock::list < stock::text >& out, bool& whole ) {

	const animation::anatomy& body = player.body;
	bool on [ DIRECTING_SHAPES ] = { };
	stock::list < int32_t > joints;

	if ( letters.size ( ) < DIRECTING_SHAPES * 8 || body.spine.empty ( ) )
		return false;

	whole = true;

	for ( int32_t i = 0; i < DIRECTING_SHAPES; i++ ) {

		for ( int32_t k = 0; k < 8; k++ )
			on [ i ] = on [ i ] || letters [ i * 8 + k ] != '0';

		whole = whole && ( on [ i ] || i == 0 || i > 8 );

	}

	if ( whole )
		return true;

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t shoulder = body.parts [ animation::anatomy_part ( side, 0 ) ];

		if ( on [ 3 + side ] )
			joints.push ( body.parts [ animation::anatomy_part ( side, ANATOMY_THIGH ) ] );

		if ( on [ 5 + side ] && !on [ 1 ] )
			joints.push ( shoulder >= 0 ? shoulder : body.parts [ animation::anatomy_part ( side, 1 ) ] );

		for ( int32_t f = 0; f < 5 && on [ 7 + side ] && !on [ 5 + side ] && !on [ 1 ]; f++ )
			joints.push ( body.parts [ animation::anatomy_part ( side, ANATOMY_FINGERS + f * ANATOMY_FINGER_JOINTS ) ] );

	}

	if ( on [ 1 ] )
		joints.push ( body.spine [ 0 ] );
	else if ( on [ 2 ] )
		joints.push ( body.parts [ 1 ] >= 0 ? body.parts [ 1 ] : body.parts [ 2 ] );

	for ( int32_t joint : joints )
		if ( joint >= 0 )
			out.push ( player.bones.joints [ joint ].name );

	return true;

}

const content::guest_player* content::directing_player ( const guest_scene& scene ) {

	for ( const guest_act& one : scene.troupe.company.acts )
		if ( directing_source ( scene.troupe, one.machine ) == scene.file )
			return &acting_player ( scene.troupe, one.model );

	return nullptr;

}

void content::directing_cues ( guest_scene& scene ) {

	stock::list < int32_t > clips;

	directing_clips ( scene.troupe, scene.file, clips );

	for ( int32_t clip : clips ) {

		const guest_clip& one = scene.troupe.clips [ clip ];

		for ( const guest_cue& cue : one.cues ) {

			if ( cue.name.empty ( ) || scene.made.events.count ( ) >= MACHINES_EVENTS_MOST )
				continue;

			animation::machine_event& made = scene.made.events.emplace ( );

			made.clip = one.name;
			made.time = cue.time;
			animation::machines_event_name ( made, cue.name.get ( ) );

		}

	}

}

void content::directing_note ( guest_scene& scene, const char* what ) {

	turning_left ( scene.troupe.tally, stock::text ( what ) );

}

int32_t content::directing_node ( const guest_scene& scene, int64_t id, int32_t type ) {

	const int32_t* found = id == 0 ? nullptr : scene.page_at.find ( id );

	if ( !found || ( type != 0 && scene.from.pages [ *found ].type != type ) )
		return SHEETS_NONE;

	return scene.from.nodes [ scene.from.pages [ *found ].root ].first;

}

bool content::directing_dropped ( const guest_scene& scene, int32_t node ) {

	return sheets_whole ( scene.from, sheets_child ( scene.from, node, "m_Mute" ), 0 ) != 0;

}