#include "play/deciding/deciding.h"
#include "play/characters/characters.h"
#include "play/seeking/seeking.h"
#include "play/sensing/sensing.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/packs/mounting/mounting.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/transforms/transforms.h"
#include "world/resources/resources.h"
#include "world/scenes/scenes.h"
#include "world/store/store.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit play::deciding_hold play::deciding_now;

const play::decided_file* play::deciding_find ( const char* path ) {

	if ( !path || !path [ 0 ] )
		return nullptr;

	stock::text full = animation::shelf_full ( path );
	stock::spin_hold held ( deciding_now.guard );

	if ( !deciding_now.open )
		deciding_now.open = stock::create < deciding_shelf > ( stock::memory_tag::ASSETS );

	for ( const decided_file* one : deciding_now.open->files )
		if ( one->full == full )
			return one;

	decided_file* made = stock::create < decided_file > ( stock::memory_tag::ASSETS );

	made->path = stock::text ( path );
	made->full = full;

	if ( !deciding_load ( made->path, 0, *made, made->made, made->problem ) )
		made->made = mind_tree ( );

	deciding_now.open->files.push ( made );

	return made;

}

bool play::deciding_load ( const stock::text& path, int32_t inside, decided_file& into, mind_tree& out, stock::text& why ) {

	stock::text full = animation::shelf_full ( path.get ( ) );
	stock::list < uint8_t > bytes;

	if ( into.sources.find ( full ) < 0 )
		into.sources.push ( full );

	if ( inside >= DECIDING_INSIDE_MOST ) {

		why = stock::writer ( ).add ( path ).add ( " holds itself, or minds in minds more than 8 deep" ).take ( );

		return false;

	}

	if ( !content::mounting_fetch ( full, "a mind file", MINDS_FILE_MOST, bytes, why ) )
		return false;

	bool read = minds_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, why );

	if ( read && inside == 0 ) {

		into.plain = out;

		for ( int32_t i = 0; i < out.nodes.count ( ); i++ )
			into.places.push ( i );

	}

	if ( read && deciding_inside ( inside, into, out, why ) )
		return true;

	if ( inside == 0 )
		why = stock::writer ( ).add ( path ).add ( ": " ).add ( why ).take ( );

	return false;

}

bool play::deciding_inside ( int32_t inside, decided_file& into, mind_tree& out, stock::text& why ) {

	for ( int32_t i = 0; i < out.nodes.count ( ); i++ ) {

		if ( out.nodes [ i ].kind != mind_kind::MIND )
			continue;

		mind_tree other;

		if ( !deciding_load ( out.nodes [ i ].word, inside + 1, into, other, why ) ) {

			why = stock::writer ( ).add ( out.nodes [ i ].word ).add ( ": " ).add ( why ).take ( );

			return false;

		}

		if ( out.nodes.count ( ) + other.nodes.count ( ) > MINDS_NODES_MOST ) {

			why = stock::text ( "with the minds inside it, it has more than 512 steps" );

			return false;

		}

		for ( const mind_fact& fact : other.facts ) {

			bool known = false;

			for ( const mind_fact& each : out.facts )
				known = known || each.name == fact.name;

			if ( !known )
				out.facts.push ( fact );

		}

		mind_node& holder = out.nodes [ i ];

		holder.name = holder.name.empty ( ) ? holder.word : holder.name;
		holder.kind = mind_kind::EACH;
		minds_put ( out, i + 1, other, 0, holder.depth + 1 );
		out.stamp = stock::hash_fold ( out.stamp, other.stamp );

		for ( int32_t& place : into.places )
			place += inside == 0 && place > i ? other.nodes.count ( ) : 0;

		i += other.nodes.count ( );

	}

	return minds_fine ( out, why );

}

void play::deciding_forget ( const stock::text& full ) {

	stock::spin_hold held ( deciding_now.guard );

	for ( int32_t i = 0; deciding_now.open && i < deciding_now.open->files.count ( ); i++ ) {

		if ( deciding_now.open->files [ i ]->sources.find ( full ) < 0 )
			continue;

		stock::destroy ( deciding_now.open->files [ i ] );
		deciding_now.open->files.remove_fast ( i );
		i--;

	}

}

void play::deciding_close ( ) {

	stock::spin_hold held ( deciding_now.guard );

	if ( !deciding_now.open )
		return;

	for ( decided_file* one : deciding_now.open->files )
		stock::destroy ( one );

	stock::destroy ( deciding_now.open );
	deciding_now.open = nullptr;

}

void play::deciding_check ( telling_state& telling, const world::world& in ) {

	stock::list < stock::text > problems;

	{

		stock::spin_hold held ( deciding_now.guard );

		for ( int32_t i = 0; deciding_now.open && i < deciding_now.open->files.count ( ); i++ ) {

			decided_file& one = *deciding_now.open->files [ i ];

			if ( one.told || one.problem.empty ( ) )
				continue;

			one.told = true;
			problems.push ( one.problem );

		}

	}

	for ( const stock::text& problem : problems )
		telling_warn ( telling, in, problem );

}

void play::deciding_add ( world::schedule& plan ) {

	if ( world::schedule_find ( plan, DECIDING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( DECIDING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = deciding_tick;
	made.module = -1;
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::deciding_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = DECIDING_STEP;
	lathe::network network;
	stock::list < world::entity > minds;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	if ( !( step > 0.0 ) || in.types.mind < 0 )
		return;

	if ( world::cells_resource ( in, in.types.network, network ) && network.role == lathe::NETWORK_CLIENT )
		return;

	int32_t finds = 0;

	seeking_step ( in, static_cast < float > ( step ) );
	characters_gather ( in, in.types.mind, minds );

	for ( world::entity one : minds )
		deciding_one ( in, one, static_cast < float > ( step ), minds, finds );

}

void play::deciding_one ( world::world& in, world::entity one, float step, const stock::list < world::entity >& others, int32_t& finds ) {

	lathe::mind now;

	if ( !world::cells_read ( in, one, in.types.mind, now ) || !now.thinking )
		return;

	const decided_file* file = deciding_find ( world::cells_text ( in, now.file ) );

	if ( !file || !file->problem.empty ( ) )
		return;

	const mind_tree& tree = file->made;
	mind_state state;
	mind_run run;
	bool answered = false;
	bool going = false;
	bool aim_goal = false;
	bool fresh = !deciding_state_read ( in, now, tree, state );
	uint64_t key = world::scene_key ( in, one );

	if ( fresh ) {

		minds_start ( tree, key, state );

		for ( int32_t a = 0; a < MINDS_ACTS_MOST; a++ ) {

			going = going || now.acts [ a ] == lathe::event_key ( "go" );
			now.acts [ a ] = 0;
			now.answers [ a ] = 0;
			now.times [ a ] = 0.0f;

		}

		for ( const mind_fact& fact : tree.facts ) {

			float had = 0.0f;

			run.keys = now.keys;
			run.values = now.values;

			if ( !minds_fact ( run, lathe::event_key ( fact.name.get ( ) ), had ) )
				minds_fact_set ( run, lathe::event_key ( fact.name.get ( ) ), fact.value );

		}

	}

	for ( int32_t a = 0; a < MINDS_ACTS_MOST; a++ ) {

		int32_t node = state.acts [ a ];

		if ( node < 0 )
			continue;

		bool go = tree.nodes [ node ].kind == mind_kind::GO;

		if ( go && now.answers [ a ] == 0 )
			now.answers [ a ] = deciding_went ( in, one );

		if ( minds_engine ( tree.nodes [ node ].kind ) && now.answers [ a ] == 0 )
			now.answers [ a ] = deciding_engine ( in, one, tree.nodes [ node ], others, finds, now );

		aim_goal = go ? tree.nodes [ node ].word == "goal" : aim_goal;

		going = going || go;
		now.times [ a ] += step;
		answered = answered || now.answers [ a ] != 0;

	}

	now.waited += step;

	if ( fresh || answered || now.waited >= now.every ) {

		bool went = going;

		run.tree = &tree;
		run.state = &state;
		run.keys = now.keys;
		run.values = now.values;
		run.step = fresh ? 0.0f : now.waited;
		stock::bytes_copy ( run.answers, now.answers, sizeof ( run.answers ) );
		deciding_known ( in, one, tree, run, now );
		minds_think ( run );
		deciding_acts ( run, now );
		now.waited = fresh ? now.every * static_cast < float > ( stock::hash_fold ( key, tree.stamp ) % 1000 ) * 0.001f : 0.0f;
		going = false;

		bool began = false;

		for ( int32_t a = 0; a < MINDS_ACTS_MOST; a++ ) {

			if ( state.acts [ a ] < 0 || tree.nodes [ state.acts [ a ] ].kind != mind_kind::GO )
				continue;

			going = true;
			began = began || now.times [ a ] == 0.0f;
			aim_goal = tree.nodes [ state.acts [ a ] ].word == "goal";

		}

		deciding_state_write ( in, now, state );

		if ( going || went )
			deciding_go ( in, one, aim_goal ? now.goal : deciding_aim ( in, now ), going, began );

	}

	world::cells_write ( in, one, in.types.mind, now );

}

bool play::deciding_state_read ( const world::world& in, const lathe::mind& of, const mind_tree& tree, mind_state& out ) {

	const int32_t head = static_cast < int32_t > ( sizeof ( out.stamp ) + sizeof ( out.seed ) + sizeof ( out.acts ) );
	world::store_handle handle = world::cells_handle ( of.state );
	int32_t size = world::store_size ( in.data, handle );
	int32_t memory = tree.nodes.count ( ) * static_cast < int32_t > ( sizeof ( mind_memory ) );

	if ( size != head + memory )
		return false;

	const uint8_t* bytes = world::store_bytes ( in.data, handle );

	stock::bytes_copy ( &out.stamp, bytes, sizeof ( out.stamp ) );
	stock::bytes_copy ( &out.seed, bytes + sizeof ( out.stamp ), sizeof ( out.seed ) );
	stock::bytes_copy ( out.acts, bytes + sizeof ( out.stamp ) + sizeof ( out.seed ), sizeof ( out.acts ) );
	out.nodes.resize ( tree.nodes.count ( ) );
	stock::bytes_copy ( out.nodes.data ( ), bytes + head, memory );

	for ( int32_t node : out.acts )
		if ( node < MINDS_NONE || node >= tree.nodes.count ( ) )
			return false;

	return out.stamp == tree.stamp;

}

void play::deciding_state_write ( world::world& in, lathe::mind& of, const mind_state& from ) {

	const int32_t head = static_cast < int32_t > ( sizeof ( from.stamp ) + sizeof ( from.seed ) + sizeof ( from.acts ) );
	int32_t memory = from.nodes.count ( ) * static_cast < int32_t > ( sizeof ( mind_memory ) );
	world::store_handle handle = world::cells_handle ( of.state );
	stock::list < uint8_t > bytes;

	bytes.resize ( head + memory );
	stock::bytes_copy ( bytes.data ( ), &from.stamp, sizeof ( from.stamp ) );
	stock::bytes_copy ( bytes.data ( ) + sizeof ( from.stamp ), &from.seed, sizeof ( from.seed ) );
	stock::bytes_copy ( bytes.data ( ) + sizeof ( from.stamp ) + sizeof ( from.seed ), from.acts, sizeof ( from.acts ) );
	stock::bytes_copy ( bytes.data ( ) + head, from.nodes.data ( ), memory );
	world::store_put ( in.data, handle, bytes.data ( ), bytes.count ( ) );
	world::cells_hold ( of.state, handle );

}

void play::deciding_known ( world::world& in, world::entity one, const mind_tree& tree, mind_run& run, const lathe::mind& of ) {

	const uint32_t about = lathe::event_key ( "about" );
	const uint32_t distance = lathe::event_key ( "distance" );
	const uint32_t sensed [ 4 ] = { lathe::event_key ( "seen" ), lathe::event_key ( "heard" ), lathe::event_key ( "known" ), lathe::event_key ( "since" ) };
	const uint32_t held = lathe::event_key ( "spot" );
	lathe::senses senses;
	bool feels = world::cells_read ( in, one, in.types.senses, senses );

	for ( const mind_fact& fact : tree.facts ) {

		uint32_t key = lathe::event_key ( fact.name.get ( ) );

		if ( key == about )
			minds_fact_set ( run, key, world::cells_link ( in, of.about ).valid ( ) ? 1.0f : 0.0f );

		if ( feels ) {

			const float values [ 4 ] = { senses.how == lathe::SENSE_SEEN ? 1.0f : 0.0f, senses.how == lathe::SENSE_HEARD ? 1.0f : 0.0f, senses.how != lathe::SENSE_NOTHING ? 1.0f : 0.0f, senses.since };

			for ( int32_t i = 0; i < 4; i++ )
				if ( key == sensed [ i ] )
					minds_fact_set ( run, key, values [ i ] );

		}

		if ( key == held )
			minds_fact_set ( run, key, seeking_holds ( in, one ) ? 1.0f : 0.0f );

		if ( key != distance )
			continue;

		world::placed_transform placed = world::transforms_world ( in, one );
		lathe::vector3 aim = deciding_aim ( in, of );
		double x = static_cast < double > ( aim.x ) - placed.position.x;
		double y = static_cast < double > ( aim.y ) - placed.position.y;
		double z = static_cast < double > ( aim.z ) - placed.position.z;

		minds_fact_set ( run, key, stock::sqrt ( static_cast < float > ( x * x + y * y + z * z ) ) );

	}

}

void play::deciding_acts ( mind_run& run, lathe::mind& of ) {

	int32_t next [ MINDS_ACTS_MOST ];
	float times [ MINDS_ACTS_MOST ] = { };

	minds_gather ( run, next );

	for ( int32_t a = 0; a < MINDS_ACTS_MOST; a++ )
		for ( int32_t b = 0; next [ a ] >= 0 && b < MINDS_ACTS_MOST; b++ )
			if ( run.state->acts [ b ] == next [ a ] )
				times [ a ] = of.times [ b ];

	for ( int32_t a = 0; a < MINDS_ACTS_MOST; a++ ) {

		const mind_node* node = next [ a ] >= 0 ? &run.tree->nodes [ next [ a ] ] : nullptr;

		run.state->acts [ a ] = next [ a ];
		of.acts [ a ] = !node ? 0 : node->kind == mind_kind::ACT ? node->key : lathe::event_key ( minds_kind_name ( node->kind ) );
		of.answers [ a ] = 0;
		of.times [ a ] = times [ a ];

	}

}

lathe::vector3 play::deciding_aim ( const world::world& in, const lathe::mind& of ) {

	world::entity about = world::cells_link ( in, of.about );

	if ( !about.valid ( ) )
		return of.goal;

	world::placed_transform placed = world::transforms_world ( in, about );

	return { static_cast < float > ( placed.position.x ), static_cast < float > ( placed.position.y ), static_cast < float > ( placed.position.z ) };

}

void play::deciding_go ( world::world& in, world::entity one, lathe::vector3 aim, bool going, bool fresh ) {

	lathe::nav_agent_3d* agent = world::cells_edit < lathe::nav_agent_3d > ( in, one, in.types.nav_agent_3d );
	lathe::nav_agent_2d* flat = world::cells_edit < lathe::nav_agent_2d > ( in, one, in.types.nav_agent_2d );

	if ( agent ) {

		float x = aim.x - agent->target.x;
		float y = aim.y - agent->target.y;
		float z = aim.z - agent->target.z;

		if ( going && ( fresh || x * x + y * y + z * z > DECIDING_MOVED * DECIDING_MOVED ) )
			agent->target = aim;

		if ( fresh )
			agent->state = lathe::NAV_AGENT_IDLE;

		agent->going = going;

	}

	if ( lathe::nav_flyer_3d* flyer = world::cells_edit < lathe::nav_flyer_3d > ( in, one, in.types.nav_flyer_3d ) ) {

		float x = aim.x - flyer->target.x;
		float y = aim.y - flyer->target.y;
		float z = aim.z - flyer->target.z;

		if ( going && ( fresh || x * x + y * y + z * z > DECIDING_MOVED * DECIDING_MOVED ) )
			flyer->target = aim;

		if ( fresh )
			flyer->state = lathe::NAV_AGENT_IDLE;

		flyer->going = going;

	}

	if ( flat ) {

		float x = aim.x - flat->target.x;
		float y = aim.y - flat->target.y;

		if ( going && ( fresh || x * x + y * y > DECIDING_MOVED * DECIDING_MOVED ) )
			flat->target = { aim.x, aim.y };

		if ( fresh )
			flat->state = lathe::NAV_AGENT_IDLE;

		flat->going = going;

	}

}

uint32_t play::deciding_engine ( world::world& in, world::entity one, const mind_node& node, const stock::list < world::entity >& others, int32_t& finds, lathe::mind& now ) {

	if ( node.kind == mind_kind::LEAVE ) {

		seeking_leave ( in, one, world::entity ( ) );

		return lathe::MIND_DONE;

	}

	if ( node.kind == mind_kind::TAKE )
		return seeking_take ( in, one, node, now ) ? lathe::MIND_DONE : lathe::MIND_FAILED;

	if ( finds >= SEEKING_A_TICK )
		return lathe::MIND_RUNNING;

	finds++;

	return seeking_find ( in, one, node, others, now ) ? lathe::MIND_DONE : lathe::MIND_FAILED;

}

uint32_t play::deciding_went ( const world::world& in, world::entity one ) {

	lathe::nav_agent_3d agent;
	lathe::nav_agent_2d flat;
	lathe::nav_flyer_3d flyer;
	uint32_t state = lathe::NAV_AGENT_BLOCKED;

	if ( world::cells_read ( in, one, in.types.nav_agent_3d, agent ) )
		state = agent.state;
	else if ( world::cells_read ( in, one, in.types.nav_agent_2d, flat ) )
		state = flat.state;
	else if ( world::cells_read ( in, one, in.types.nav_flyer_3d, flyer ) )
		state = flyer.state;

	return state == lathe::NAV_AGENT_ARRIVED ? lathe::MIND_DONE : state == lathe::NAV_AGENT_BLOCKED ? lathe::MIND_FAILED : lathe::MIND_RUNNING;

}