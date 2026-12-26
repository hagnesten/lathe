#include "play/enacting/enacting.h"
#include "play/characters/characters.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/packs/mounting/mounting.h"
#include "world/assets/assets.h"
#include "world/binary/binary.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/passage/passage.h"
#include "world/patterns/patterns.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "world/store/store.h"
#include "world/tags/tags.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

constinit play::enacting_hold play::enacting_now;

const play::enacted_file* play::enacting_find ( const char* path ) {

	if ( !path || !path [ 0 ] )
		return nullptr;

	stock::text full = animation::shelf_full ( path );
	stock::spin_hold held ( enacting_now.guard );

	if ( !enacting_now.open )
		enacting_now.open = stock::create < enacting_shelf > ( stock::memory_tag::ASSETS );

	for ( const enacted_file* one : enacting_now.open->files )
		if ( one->full == full )
			return one;

	enacted_file* made = stock::create < enacted_file > ( stock::memory_tag::ASSETS );
	stock::list < uint8_t > bytes;

	made->full = full;

	if ( content::mounting_fetch ( full, "a deeds file", DEEDS_FILE_MOST, bytes, made->problem ) && !deeds_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), made->made, made->problem ) )
		made->problem = stock::writer ( ).add ( path ).add ( ": " ).add ( made->problem ).take ( );

	enacting_now.open->files.push ( made );

	return made;

}

void play::enacting_forget ( const stock::text& full ) {

	stock::spin_hold held ( enacting_now.guard );

	for ( int32_t i = 0; enacting_now.open && i < enacting_now.open->files.count ( ); i++ ) {

		if ( !( enacting_now.open->files [ i ]->full == full ) )
			continue;

		stock::destroy ( enacting_now.open->files [ i ] );
		enacting_now.open->files.remove_fast ( i );
		i--;

	}

}

void play::enacting_close ( ) {

	stock::spin_hold held ( enacting_now.guard );

	if ( !enacting_now.open )
		return;

	for ( enacted_file* one : enacting_now.open->files )
		stock::destroy ( one );

	stock::destroy ( enacting_now.open );
	enacting_now.open = nullptr;

}

void play::enacting_buttons ( const input::action_map& from ) {

	stock::spin_hold held ( enacting_now.guard );

	if ( !enacting_now.open )
		enacting_now.open = stock::create < enacting_shelf > ( stock::memory_tag::ASSETS );

	enacting_now.open->buttons.clear ( );

	for ( const input::action& one : from.actions )
		if ( one.target == input::action_target::BUTTON && one.bit >= 0 && one.bit < 32 )
			enacting_now.open->buttons.push ( { one.name, 1u << one.bit } );

}

void play::enacting_ready ( const input::action_map& from ) {

	{

		stock::spin_hold held ( enacting_now.guard );

		if ( from.actions.empty ( ) || ( enacting_now.open && !enacting_now.open->buttons.empty ( ) ) )
			return;

	}

	enacting_buttons ( from );

}

uint32_t play::enacting_button_bit ( const stock::text& name ) {

	stock::spin_hold held ( enacting_now.guard );
	uint32_t bits = 0;

	for ( int32_t i = 0; enacting_now.open && i < enacting_now.open->buttons.count ( ); i++ )
		if ( enacting_now.open->buttons [ i ].name == name )
			bits |= enacting_now.open->buttons [ i ].bit;

	return bits;

}

void play::enacting_say ( const stock::text& words ) {

	stock::spin_hold held ( enacting_now.guard );

	if ( enacting_now.open && enacting_now.open->said.count ( ) < ENACTING_SAID_MOST )
		enacting_now.open->said.push ( words );

}

void play::enacting_check ( telling_state& telling, const world::world& in ) {

	stock::list < stock::text > lines;

	{

		stock::spin_hold held ( enacting_now.guard );

		if ( !enacting_now.open )
			return;

		for ( enacted_file* one : enacting_now.open->files ) {

			if ( one->told || one->problem.empty ( ) )
				continue;

			one->told = true;
			lines.push ( one->problem );

		}

		for ( stock::text& one : enacting_now.open->said )
			lines.push ( stock::move ( one ) );

		enacting_now.open->said.clear ( );

	}

	for ( const stock::text& line : lines )
		telling_warn ( telling, in, line );

}

void play::enacting_add ( world::schedule& plan ) {

	if ( world::schedule_find ( plan, ENACTING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( ENACTING_SYSTEM );
	made.when = world::phase::AFTER_TICK;
	made.run = enacting_tick;
	made.module = -1;
	world::schedule_add ( plan, made );
	made.name = stock::text ( ENACTING_HEARING );
	made.when = world::phase::TICK;
	made.run = enacting_hear;
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::enacting_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = ENACTING_STEP;
	stock::list < world::entity > all;
	enacting_news news;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	if ( !( step > 0.0 ) || !context.commands || !enacting_ruled ( in ) )
		return;

	characters_gather ( in, in.types.deeds, all );

	if ( all.empty ( ) )
		return;

	enacting_news_read ( in, news );

	for ( world::entity one : all ) {

		enacting_run run;

		run.in = &in;
		run.commands = context.commands;
		run.one = one;
		enacting_one ( run, news, static_cast < float > ( step ) );

	}

}

bool play::enacting_ruled ( const world::world& in ) {

	lathe::network network;

	return in.types.deeds >= 0 && ( !world::cells_resource ( in, in.types.network, network ) || network.role != lathe::NETWORK_CLIENT );

}

void play::enacting_hear ( world::system_context& context ) {

	world::world& in = *context.in;
	int32_t count = 0;
	const uint8_t* events = in.types.deed_sent >= 0 ? world::events_read ( in, in.types.deed_sent, count ) : nullptr;
	stock::list < lathe::deed_sent > words;
	stock::list < world::entity > all;

	if ( !events || count <= 0 || !enacting_ruled ( in ) )
		return;

	words.resize ( count );
	stock::bytes_copy ( words.data ( ), events, count * static_cast < int32_t > ( sizeof ( lathe::deed_sent ) ) );
	characters_gather ( in, in.types.deeds, all );

	for ( world::entity one : all ) {

		enacting_run run;

		run.in = &in;
		run.one = one;
		enacting_hear_one ( run, words.data ( ), count );

	}

}

void play::enacting_hear_one ( enacting_run& run, const lathe::deed_sent* words, int32_t count ) {

	if ( !world::cells_read ( *run.in, run.one, run.in->types.deeds, run.now ) || !run.now.running )
		return;

	const enacted_file* file = enacting_find ( world::cells_text ( *run.in, run.now.file ) );
	bool heard = false;

	if ( !file || !file->problem.empty ( ) )
		return;

	run.book = &file->made;

	if ( !enacting_open ( run ) )
		return;

	for ( int32_t i = 0; i < run.book->deeds.count ( ); i++ ) {

		const deed& of = run.book->deeds [ i ];
		deed_memory& memory = run.memory [ i ];

		for ( int32_t w = 0; of.start == deed_start::HEAR && memory.at < 0 && memory.was == 0 && w < count; w++ ) {

			if ( words [ w ].word != lathe::event_key ( of.word.get ( ) ) )
				continue;

			memory.other = world::cells_link ( *run.in, words [ w ].from );
			memory.was = 1;
			heard = true;

		}

	}

	if ( heard )
		enacting_keep ( run );

}

void play::enacting_news_read ( const world::world& in, enacting_news& out ) {

	lathe::input alone;
	lathe::local_inputs shared;
	int32_t count = 0;

	if ( world::cells_resource ( in, in.types.input, alone ) )
		out.pressed |= alone.pressed;

	for ( int32_t i = 0; i < LATHE_LOCAL_PLAYERS && world::cells_resource ( in, in.types.local_inputs, shared ); i++ )
		out.pressed |= shared.joined ( i ) ? shared.players [ i ].pressed : 0u;

	const uint8_t* events = in.types.collision_3d >= 0 ? world::events_read ( in, in.types.collision_3d, count ) : nullptr;

	for ( int32_t i = 0; events && i < count; i++ ) {

		lathe::collision_3d met;

		stock::bytes_copy ( &met, events + i * static_cast < int32_t > ( sizeof ( met ) ), sizeof ( met ) );
		out.touches.push ( { world::cells_link ( in, met.a ), world::cells_link ( in, met.b ), met.kind == lathe::COLLISION_END } );

	}

	events = in.types.collision_2d >= 0 ? world::events_read ( in, in.types.collision_2d, count ) : nullptr;

	for ( int32_t i = 0; events && i < count; i++ ) {

		lathe::collision_2d met;

		stock::bytes_copy ( &met, events + i * static_cast < int32_t > ( sizeof ( met ) ), sizeof ( met ) );
		out.touches.push ( { world::cells_link ( in, met.a ), world::cells_link ( in, met.b ), met.kind == lathe::COLLISION_END } );

	}

}

bool play::enacting_open ( enacting_run& run ) {

	const deed_book& book = *run.book;
	world::store_handle handle = world::cells_handle ( run.now.state );
	int32_t size = book.deeds.count ( ) * static_cast < int32_t > ( sizeof ( deed_memory ) );
	uint64_t stamp = 0;

	run.memory.clear ( );
	run.memory.resize ( book.deeds.count ( ) );

	if ( world::store_size ( run.in->data, handle ) != size + 8 )
		return false;

	const uint8_t* bytes = world::store_bytes ( run.in->data, handle );

	stock::bytes_copy ( &stamp, bytes, 8 );

	if ( stamp != book.stamp )
		return false;

	stock::bytes_copy ( run.memory.data ( ), bytes + 8, size );

	return true;

}

void play::enacting_keep ( enacting_run& run ) {

	int32_t size = run.memory.count ( ) * static_cast < int32_t > ( sizeof ( deed_memory ) );
	world::store_handle handle = world::cells_handle ( run.now.state );
	stock::list < uint8_t > bytes;
	lathe::deeds held;

	bytes.resize ( size + 8 );
	stock::bytes_copy ( bytes.data ( ), &run.book->stamp, 8 );
	stock::bytes_copy ( bytes.data ( ) + 8, run.memory.data ( ), size );
	world::store_put ( run.in->data, handle, bytes.data ( ), bytes.count ( ) );

	if ( !world::cells_read ( *run.in, run.one, run.in->types.deeds, held ) )
		return;

	world::cells_hold ( held.state, handle );
	stock::bytes_copy ( held.keys, run.now.keys, sizeof ( held.keys ) );
	stock::bytes_copy ( held.values, run.now.values, sizeof ( held.values ) );
	world::cells_write ( *run.in, run.one, run.in->types.deeds, held );

}

void play::enacting_one ( enacting_run& run, const enacting_news& news, float step ) {

	if ( !world::cells_read ( *run.in, run.one, run.in->types.deeds, run.now ) || !run.now.running )
		return;

	const enacted_file* file = enacting_find ( world::cells_text ( *run.in, run.now.file ) );

	if ( !file || !file->problem.empty ( ) )
		return;

	run.book = &file->made;

	bool fresh = !enacting_open ( run );

	for ( const mind_fact& value : run.book->values )
		if ( fresh && !run.now.has ( value.name.get ( ) ) )
			run.now.set ( value.name.get ( ), value.value );

	for ( int32_t i = 0; i < run.book->deeds.count ( ); i++ ) {

		deed_memory& memory = run.memory [ i ];

		if ( memory.at >= 0 ) {

			memory.wait -= step;

			if ( memory.wait <= 0.0f )
				enacting_go ( run, i );

			enacting_starts ( run, i, news, fresh, step );

			continue;

		}

		if ( !enacting_starts ( run, i, news, fresh, step ) )
			continue;

		memory.at = 0;
		memory.wait = 0.0f;
		enacting_go ( run, i );

	}

	enacting_keep ( run );

}

bool play::enacting_starts ( enacting_run& run, int32_t which, const enacting_news& news, bool fresh, float step ) {

	const deed& of = run.book->deeds [ which ];
	deed_memory& memory = run.memory [ which ];
	bool busy = memory.at >= 0;
	bool begins = false;
	mind_run facts;
	world::entity other;

	facts.keys = run.now.keys;
	facts.values = run.now.values;

	bool holds = minds_holding ( facts, of.tests );

	if ( of.start == deed_start::START )
		begins = fresh;

	if ( of.start == deed_start::EVERY ) {

		memory.time += fresh ? 0.0f : step;

		if ( memory.time >= of.seconds ) {

			memory.time = stock::max ( memory.time - of.seconds, 0.0f );
			memory.time = memory.time >= of.seconds ? 0.0f : memory.time;
			begins = true;

		}

	}

	if ( of.start == deed_start::PRESS )
		begins = ( news.pressed & enacting_button_bit ( of.word ) ) != 0;

	for ( int32_t i = 0; ( of.start == deed_start::TOUCH || of.start == deed_start::LEAVE ) && !begins && i < news.touches.count ( ); i++ ) {

		const deed_touch& touch = news.touches [ i ];
		bool mine = touch.one == run.one || touch.other == run.one;
		world::entity met = touch.one == run.one ? touch.other : touch.one;

		if ( !mine || touch.ends != ( of.start == deed_start::LEAVE ) || ( !of.word.empty ( ) && !enacting_called ( *run.in, met, of.word ) ) )
			continue;

		other = met;
		begins = true;

	}

	if ( of.start == deed_start::HEAR ) {

		begins = memory.was != 0;
		other = memory.other;
		memory.was = 0;

	}

	if ( of.start == deed_start::BECOME ) {

		begins = holds && memory.was == 0;
		memory.was = holds ? 1u : 0u;

	}

	if ( !begins || !holds || busy )
		return false;

	memory.other = other;

	return true;

}

void play::enacting_go ( enacting_run& run, int32_t which ) {

	const deed& of = run.book->deeds [ which ];
	deed_memory& memory = run.memory [ which ];

	while ( memory.at < of.steps.count ( ) ) {

		const deed_step& step = of.steps [ memory.at++ ];

		if ( step.act == deed_act::WAIT && step.amount > 0.0f ) {

			memory.wait = step.amount;

			return;

		}

		enacting_do ( run, of, step, memory.other );

	}

	memory.at = ENACTING_IDLE;

}

void play::enacting_do ( enacting_run& run, const deed& of, const deed_step& step, world::entity other ) {

	world::world& in = *run.in;
	world::entity who = deeds_act_who ( step.act ) ? enacting_who ( run, step.who, other ) : run.one;
	stock::text why;

	auto wrong = [ & ] ( const char* words, const stock::text& about ) {

		enacting_say ( stock::writer ( ).add ( deeds_title ( of ) ).add ( ": " ).add ( words ).add ( about ).take ( ) );

	};

	if ( !who.valid ( ) ) {

		if ( !( step.who == "other" ) )
			wrong ( "there is no entity named ", step.who );

		return;

	}

	switch ( step.act ) {

		case deed_act::SET:

			run.now.set ( step.word.get ( ), step.amount );

			break;

		case deed_act::ADD:

			run.now.set ( step.word.get ( ), run.now.get ( step.word.get ( ) ) + step.amount );

			break;

		case deed_act::FIELD:
		case deed_act::GROW:

			if ( !enacting_field ( run, who, step, other, why ) )
				wrong ( "", why );

			break;

		case deed_act::MAKE:

			enacting_make ( run, of, step, who );

			break;

		case deed_act::REMOVE:

			world::commands_destroy ( *run.commands, who );

			break;

		case deed_act::ON:

			world::commands_remove ( *run.commands, who, in.types.switched_off );

			break;

		case deed_act::OFF:

			world::commands_add ( *run.commands, who, in.types.switched_off );

			break;

		case deed_act::SEND: {

			lathe::deed_sent word;

			word.word = lathe::event_key ( step.word.get ( ) );
			word.from = world::cells_entity ( run.one );
			word.value = step.amount;
			world::commands_emit ( *run.commands, in.types.deed_sent, &word, sizeof ( word ) );

			break;

		}

		case deed_act::SCENE: {

			int32_t file = world::passage_find ( in, step.word.get ( ) );

			if ( file >= 0 )
				world::commands_open ( *run.commands, file );
			else
				wrong ( "there is no scene ", step.word );

			break;

		}

		case deed_act::GIVE:
		case deed_act::TAKE: {

			lathe::bag* bag = world::cells_edit < lathe::bag > ( in, who, in.types.bag );
			int32_t amount = static_cast < int32_t > ( stock::clamp ( step.amount, 0.0f, 1000000.0f ) );

			if ( !bag )
				wrong ( "who gives or takes has no bag: ", step.word );
			else if ( step.act == deed_act::GIVE )
				bag->add ( step.word.get ( ), amount );
			else if ( !bag->take ( step.word.get ( ), amount ) )
				bag->take ( step.word.get ( ), bag->count ( step.word.get ( ) ) );

			break;

		}

		case deed_act::SAY:

			enacting_say ( step.value );

			break;

		default: break;

	}

}

void play::enacting_make ( enacting_run& run, const deed& of, const deed_step& step, world::entity at ) {

	world::world& in = *run.in;
	const world::pattern_entry* entry = world::patterns_ready ( in, step.word.get ( ) );

	if ( !entry ) {

		enacting_say ( stock::writer ( ).add ( deeds_title ( of ) ).add ( ": there is no pattern " ).add ( step.word ).take ( ) );

		return;

	}

	world::entity made = world::commands_place ( *run.commands, entry->key );

	world::placed_transform placed = world::transforms_world ( in, at );

	if ( world::world_has ( in, at, in.types.position_2d ) ) {

		lathe::position_2d place;

		place.value = { static_cast < float > ( placed.position.x ), static_cast < float > ( placed.position.y ) };
		world::commands_add ( *run.commands, made, in.types.position_2d, &place, sizeof ( place ) );

		return;

	}

	world::commands_add ( *run.commands, made, in.types.position, &placed.position, sizeof ( placed.position ) );

}

bool play::enacting_called ( const world::world& in, world::entity one, const stock::text& word ) {

	lathe::text name;
	int32_t tag = world::tags_find ( in.types, word );

	if ( !one.valid ( ) )
		return false;

	if ( tag >= 0 && world::world_has ( in, one, tag ) )
		return true;

	return world::cells_read ( in, one, in.types.name, name ) && word == world::cells_text ( in, name );

}

world::entity play::enacting_who ( const enacting_run& run, const stock::text& who, world::entity other ) {

	world::world& in = *run.in;

	if ( who.empty ( ) || who == "self" )
		return run.one;

	if ( who == "other" )
		return world::entities_alive ( in.entities, other ) ? other : world::entity ( );

	if ( who == "parent" )
		return world::hierarchy_parent ( in, run.one );

	return enacting_named ( in, who );

}

world::entity play::enacting_named ( world::world& in, const stock::text& name ) {

	world::query_walk walk;
	world::query_chunk chunk;
	world::entity found;

	while ( in.types.name >= 0 && world::query_each ( in, in.types.name, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::text written;

			if ( found.valid ( ) || !world::cells_read ( in, chunk.ids [ r ], in.types.name, written ) || !( name == world::cells_text ( in, written ) ) )
				continue;

			found = chunk.ids [ r ];

		}

	}

	return found;

}

void play::enacting_leaves ( const world::type_registry& types, const world::field_record& field, int32_t offset, stock::list < enacting_leaf >& out ) {

	const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( types, field.record ) : nullptr;
	int32_t each = field.count > 0 ? world::field_bytes ( types, field ) / field.count : 0;

	for ( int32_t i = 0; i < field.count && out.count ( ) < ENACTING_LEAVES; i++ ) {

		int32_t at = offset + field.offset + i * each;

		if ( !nested )
			out.push ( { &field, at } );

		for ( int32_t k = 0; nested && k < nested->fields.count ( ); k++ )
			enacting_leaves ( types, nested->fields [ k ], at, out );

	}

}

bool play::enacting_reach ( const world::world& in, world::entity one, const stock::text& word, int32_t& type, stock::list < enacting_leaf >& out, stock::text& why ) {

	int32_t dot = word.find ( "." );
	int32_t next = dot < 0 ? -1 : word.find ( ".", dot + 1 );
	stock::text component = word.part ( 0, dot < 0 ? word.size ( ) : dot );
	stock::text name = dot < 0 ? stock::text ( ) : word.part ( dot + 1, ( next < 0 ? word.size ( ) : next ) - dot - 1 );
	stock::text part = next < 0 ? stock::text ( ) : word.part ( next + 1, word.size ( ) - next - 1 );
	const world::type_record* record = nullptr;

	type = world::types_find ( in.types, component.get ( ) );
	record = world::types_at ( in.types, type );

	const world::field_record* field = record ? world::types_field ( *record, name.get ( ) ) : nullptr;

	if ( !field ) {

		why = stock::writer ( ).add ( "there is no field " ).add ( word ).take ( );

		return false;

	}

	if ( !world::world_has ( in, one, type ) ) {

		why = stock::writer ( ).add ( "the entity has no " ).add ( component ).take ( );

		return false;

	}

	enacting_leaves ( in.types, *field, 0, out );

	for ( int32_t i = out.count ( ) - 1; !part.empty ( ) && i >= 0; i-- )
		if ( !( out [ i ].field->name == part ) && !( stock::writer ( ).number ( i ).take ( ) == part ) )
			out.remove ( i );

	if ( !out.empty ( ) )
		return true;

	why = stock::writer ( ).add ( word ).add ( " has no such part" ).take ( );

	return false;

}

bool play::enacting_field ( enacting_run& run, world::entity one, const deed_step& step, world::entity other, stock::text& why ) {

	world::world& in = *run.in;
	stock::list < enacting_leaf > leaves;
	stock::list < stock::text > words;
	int32_t type = TYPES_NONE;

	if ( !enacting_reach ( in, one, step.word, type, leaves, why ) )
		return false;

	uint8_t* cell = world::world_write ( in, one, type );

	if ( !cell )
		return false;

	if ( step.act == deed_act::GROW ) {

		for ( const enacting_leaf& leaf : leaves ) {

			if ( !world::binary_numeric ( leaf.field->kind ) || leaf.field->kind == world::field_kind::BOOLEAN ) {

				why = stock::writer ( ).add ( step.word ).add ( " is not a number" ).take ( );

				return false;

			}

			world::binary_put_number ( cell + leaf.offset, leaf.field->kind, world::binary_number ( cell + leaf.offset, leaf.field->kind ) + static_cast < double > ( step.amount ) );

		}

		return true;

	}

	if ( leaves [ 0 ].field->kind == world::field_kind::TEXT ) {

		words.push ( step.value );

	} else {

		int32_t from = 0;

		for ( int32_t i = 0; i <= step.value.size ( ); i++ ) {

			if ( i < step.value.size ( ) && step.value [ i ] != ' ' )
				continue;

			if ( i > from )
				words.push ( step.value.part ( from, i - from ) );

			from = i + 1;

		}

	}

	if ( words.empty ( ) || words.count ( ) > leaves.count ( ) ) {

		why = stock::writer ( ).add ( step.word ).add ( " takes " ).number ( leaves.count ( ) ).add ( leaves.count ( ) == 1 ? " value" : " values" ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < words.count ( ); i++ ) {

		if ( enacting_put ( run, leaves [ i ], words [ i ], other, cell ) )
			continue;

		why = stock::writer ( ).add ( step.word ).add ( " cannot be " ).add ( words [ i ] ).take ( );

		return false;

	}

	return true;

}

bool play::enacting_put ( enacting_run& run, const enacting_leaf& leaf, const stock::text& word, world::entity other, uint8_t* cell ) {

	world::world& in = *run.in;
	const world::field_record& field = *leaf.field;
	uint8_t* at = cell + leaf.offset;
	double value = 0.0;

	if ( field.kind == world::field_kind::TEXT ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, at, sizeof ( handle ) );
		world::store_text_set ( in.data, handle, word.get ( ) );
		stock::bytes_copy ( at, &handle, sizeof ( handle ) );

		return true;

	}

	if ( field.kind == world::field_kind::ENTITY ) {

		lathe::entity link = word == "none" ? lathe::entity ( ) : world::cells_entity ( enacting_who ( run, word, other ) );

		stock::bytes_copy ( at, &link, sizeof ( link ) );

		return true;

	}

	if ( field.kind == world::field_kind::ASSET ) {

		uint64_t key = world::assets_read ( in, word );

		stock::bytes_copy ( at, &key, sizeof ( key ) );

		return true;

	}

	if ( !world::binary_numeric ( field.kind ) )
		return false;

	int32_t named = field.names.find ( word );

	if ( word == "true" || word == "false" )
		value = word == "true" ? 1.0 : 0.0;
	else if ( word [ 0 ] == '=' )
		value = static_cast < double > ( run.now.get ( word.get ( ) + 1 ) );
	else if ( named >= 0 )
		value = static_cast < double > ( named );
	else if ( !stock::scan_real ( word.get ( ), word.size ( ), value ).fine || !stock::is_finite ( value ) )
		return false;

	if ( field.kind == world::field_kind::BOOLEAN )
		value = value != 0.0 ? 1.0 : 0.0;

	world::binary_put_number ( at, field.kind, value );

	return true;

}