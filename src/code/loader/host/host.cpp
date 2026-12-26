#include "code/loader/host/host.h"
#include "code/errands/errands.h"
#include "world/tags/tags.h"
#include "code/loader/making/making.h"
#include "content/links/links.h"
#include "content/teaching/teaching.h"
#include "world/beside/beside.h"
#include "world/cells/cells.h"
#include "world/passage/passage.h"
#include "world/patterns/patterns.h"
#include "world/assets/assets.h"
#include "world/rosters/rosters.h"
#include "world/commands/commands.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/resources/resources.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "world/streams/streams.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "stock/characters/collating/ordering/ordering.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/numbers/random/random.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

code::module_host::~module_host ( ) {

	module_host_stop ( *this );

}

void code::module_host_start ( module_host& host, world::world& in, world::schedule& plan ) {

	module_host_stop ( host );
	host.in = &in;
	host.plan = &plan;
	host.calls = lathe::engine ( );
	host.calls.type_add = module_type_add;
	host.calls.type_find = module_type_find;
	host.calls.system_add = module_system_add;
	host.calls.chunk_next = module_chunk_next;
	host.calls.chunk_find = module_chunk_find;
	host.calls.resource = module_resource;
	host.calls.create = module_create;
	host.calls.place = module_place;
	host.calls.open_scene = module_open_scene;
	host.calls.scene_ask = module_scene_ask;
	host.calls.turn = module_turn;
	host.calls.attach = module_attach;
	host.calls.family_look = module_family_look;
	host.calls.family_place = module_family_place;
	host.calls.tag_find = module_tag_find;
	host.calls.tag_has = module_tag_has;
	host.calls.tag_next = module_tag_next;
	host.calls.kept_look = module_kept_look;
	host.calls.kept_room = module_kept_room;
	host.calls.destroy = module_destroy;
	host.calls.add = module_add;
	host.calls.remove = module_remove;
	host.calls.set = module_set;
	host.calls.emit = module_emit;
	host.calls.emit_after = module_emit_after;
	host.calls.emit_forget = module_emit_forget;
	host.calls.events = module_events;
	host.calls.draw_shape = module_draw_shape;
	host.calls.draw_line = module_draw_line;
	host.calls.draw_text = module_draw_text;
	host.calls.draw_push = module_draw_push;
	host.calls.draw_pop = module_draw_pop;
	host.calls.sound_play = module_sound_play;
	host.calls.sine = module_sine;
	host.calls.cosine = module_cosine;
	host.calls.arc_tangent = module_arc_tangent;
	host.calls.ray_cast_parts = module_ray_cast_parts;
	host.calls.probe_find = module_probe_find;
	host.calls.probe_many = module_probe_many;
	host.calls.ui_add = module_ui_add;
	host.calls.ui_set = module_ui_set;
	host.calls.ui_press = module_ui_press;
	host.calls.ui_style = module_ui_style;
	host.calls.ui_stack = module_ui_stack;
	host.calls.ui_say = module_ui_say;
	host.calls.ui_language = module_ui_language;
	host.calls.ui_case = module_ui_case;
	host.calls.ui_order = module_ui_order;
	host.calls.ui_prompt = module_ui_prompt;
	host.calls.ui_find = module_ui_find;
	host.calls.ui_page = module_ui_page;
	host.calls.sound_ask = module_sound_ask;
	host.calls.random_start = module_random_start;
	host.calls.online_ask = module_online_ask;
	host.calls.online_code = module_online_code;
	host.calls.online_listings = module_online_listings;
	host.calls.online_speaking = module_online_speaking;
	host.calls.web_ask = module_web_ask;
	host.calls.save_ask = module_save_ask;
	host.calls.choice_ask = module_choice_ask;
	host.calls.photo_ask = module_photo_ask;
	host.calls.seat_ask = module_seat_ask;
	host.calls.replay_mark = module_replay_mark;
	host.calls.report_say = module_report_say;
	host.calls.report_check = module_report_check;
	host.calls.sketch_on = module_sketch_on;
	host.calls.sketch_add = module_sketch_add;
	host.calls.asset_find = module_asset_find;
	host.calls.asset_path = module_asset_path;
	host.calls.microphone_ask = module_microphone_ask;
	host.calls.sound_look = module_sound_look;
	host.calls.bus_look = module_bus_look;
	host.calls.block_add = module_block_add;
	host.calls.osc_ask = module_osc_ask;
	host.calls.asset_ask = module_asset_ask;
	host.calls.part_ask = module_part_ask;
	host.calls.asset_read = module_asset_read;
	host.calls.rows_look = module_rows_look;
	host.calls.rows_find = module_rows_find;
	host.calls.rows_key = module_rows_key;
	host.calls.rows_held = module_rows_held;
	host.calls.rows_any = module_rows_any;
	host.calls.rows_read = module_rows_read;
	host.calls.importer_add = module_importer_add;
	host.calls.check_add = module_check_add;
	host.calls.errand_add = module_errand_add;
	host.calls.trial_add = module_trial_add;
	host.calls.control_context = module_control_context;
	host.calls.control_read = module_control_read;
	host.calls.control_shake = module_control_shake;
	host.calls.control_down = module_control_down;
	host.calls.control_pad = module_control_pad;
	host.calls.control_light = module_control_light;
	host.calls.control_trigger = module_control_trigger;
	host.calls.control_seat = module_control_seat;
	host.calls.control_screen = module_control_screen;
	host.calls.control_force = module_control_force;
	host.calls.control_phone = module_control_phone;
	host.calls.fill = module_fill;
	host.calls.filled = module_filled;
	host.calls.ways_ask = module_ways_ask;
	host.calls.tile_at = module_tile_at;
	host.calls.tile_cell = module_tile_cell;
	host.calls.tile_middle = module_tile_middle;

}

void code::module_host_stop ( module_host& host ) {

	for ( module_system* one : host.systems )
		stock::destroy ( one );

	host.systems.clear ( );
	host.blocks.clear ( );
	host.importers.clear ( );
	host.checks = 0;
	host.trials.clear ( );
	host.in = nullptr;
	host.plan = nullptr;

}

bool code::module_register ( module_host& host, module_entry entry, stock::text& why ) {

	if ( !entry || !host.in || !host.plan ) {

		why = stock::text ( "there is no module or no world to register it in" );

		return false;

	}

	lathe::registry into;

	into.calls = &host.calls;
	into.self = &host;
	host.problem = stock::text ( );
	host.owner = reinterpret_cast < const void* > ( entry );

	int32_t result = entry ( &into );

	if ( result != 0 || !host.problem.empty ( ) ) {

		why = host.problem.empty ( ) ? stock::text ( "the module refused to register" ) : host.problem;

		return false;

	}

	return true;

}

code::module_host* code::module_host_of ( lathe::registry* into ) {

	return into ? static_cast < module_host* > ( into->self ) : nullptr;

}

code::module_bridge* code::module_bridge_of ( lathe::context* at ) {

	return at ? static_cast < module_bridge* > ( at->self ) : nullptr;

}

int32_t code::module_type_add ( lathe::registry* into, const lathe::type_info* info ) {

	module_host* host = module_host_of ( into );

	if ( !host || !info || !info->name )
		return -1;

	world::type_record record;
	stock::text why;
	int32_t id = TYPES_NONE;

	record.name = stock::text ( info->name );
	record.size = info->size;
	record.align = info->align;
	record.role = static_cast < world::type_role > ( info->role );
	record.clock = static_cast < world::type_clock > ( info->clock );
	record.interpolated = info->interpolated;
	record.replicated = info->replicated;
	record.flow = static_cast < uint8_t > ( info->flow );
	record.unreliable = info->unreliable;
	record.guessed = info->guessed;
	record.needs = stock::text ( info->needs ? info->needs : "" );
	record.roster = stock::text ( info->rows ? info->rows : "" );
	record.was = stock::text ( info->was ? info->was : "" );
	record.version = info->version;
	record.upgrade = info->upgrade;
	record.typed = info->typed != nullptr;
	record.waits = record.typed;
	record.typed_tip = stock::text ( info->typed ? info->typed : "" );

	if ( record.role == world::type_role::TAG )
		record.size = 0;

	for ( int32_t i = 0; i < info->field_count; i++ ) {

		const lathe::field_info& field = info->fields [ i ];
		world::field_record made = world::field_make ( field.name, static_cast < world::field_kind > ( field.kind ), field.offset, field.count, field.record );

		made.was = stock::text ( field.was ? field.was : "" );
		made.replicate = field.replicate;
		made.step = field.step;
		made.item = static_cast < world::field_kind > ( field.item );
		made.item_record = field.item_record;
		made.keyed = field.keyed;
		made.least = field.least;
		made.most = field.most;
		made.unit = stock::text ( field.unit ? field.unit : "" );
		made.tip = stock::text ( field.tip ? field.tip : "" );
		made.object = stock::text ( field.object ? field.object : "" );
		made.hidden = field.hidden;
		made.unsaved = field.unsaved;
		made.translated = field.translated;
		made.typed = field.typed;
		module_choices ( field.choices, made.names );
		made.color = made.kind == world::field_kind::RECORD && made.record == host->in->types.vector4 && world::field_names_color ( field.name );
		made.asset = made.kind == world::field_kind::TEXT || made.kind == world::field_kind::ASSET ? world::field_names_asset ( field.name ) : TYPES_ASSET_NONE;
		record.fields.push ( stock::move ( made ) );

	}

	if ( info->defaults && record.size > 0 )
		record.defaults.add ( static_cast < const uint8_t* > ( info->defaults ), record.size );

	module_labels ( record );

	int32_t known = world::types_find ( host->in->types, info->name );

	if ( known != TYPES_NONE ) {

		world::type_record copy = record;

		world::types_ranges ( host->in->types, copy );

		world::type_record& kept = host->in->types.types [ known ];

		if ( world::types_layout_hash ( host->in->types, copy ) == kept.layout_hash ) {

			kept.flow = record.flow;
			kept.unreliable = record.unreliable;
			kept.guessed = record.guessed;
			kept.needs = record.needs;
			kept.roster = record.roster;
			kept.was = record.was;
			kept.version = record.version;
			kept.upgrade = record.upgrade;
			kept.typed = record.typed;
			kept.waits = record.waits;
			kept.typed_tip = record.typed_tip;

			for ( int32_t i = 0; i < kept.fields.count ( ); i++ ) {

				kept.fields [ i ].least = record.fields [ i ].least;
				kept.fields [ i ].most = record.fields [ i ].most;
				kept.fields [ i ].unit = record.fields [ i ].unit;
				kept.fields [ i ].tip = record.fields [ i ].tip;
				kept.fields [ i ].object = record.fields [ i ].object;
				kept.fields [ i ].hidden = record.fields [ i ].hidden;
				kept.fields [ i ].unsaved = record.fields [ i ].unsaved;
				kept.fields [ i ].translated = record.fields [ i ].translated;
				kept.fields [ i ].typed = record.fields [ i ].typed;

			}

			module_told ( host->in->types, *info, known );

			return known;

		}

		stock::writer problem;

		problem.add ( info->name ).add ( " is already registered with another layout" );
		host->problem = stock::text ( problem.get ( ) );

		return -1;

	}

	if ( !world::types_add ( host->in->types, stock::move ( record ), id, why ) ) {

		host->problem = why;

		return -1;

	}

	world::rosters_link ( *host->in, id );
	module_told ( host->in->types, *info, id );

	return id;

}

void code::module_told ( world::type_registry& types, const lathe::type_info& info, int32_t id ) {

	if ( info.told == lathe::type_told::NOTHING || info.of < 0 || info.of >= types.types.count ( ) )
		return;

	world::type_record& of = types.types [ info.of ];
	stock::list < int32_t >& queues = info.told == lathe::type_told::LOST ? of.lost : of.gained;

	types.types [ id ].told = true;

	if ( !queues.has ( id ) )
		queues.push ( id );

}

void code::module_choices ( const char* words, stock::list < stock::text >& out ) {

	for ( int32_t from = 0, at = 0; words && words [ from ]; at++ ) {

		if ( words [ at ] && words [ at ] != ' ' )
			continue;

		out.push ( stock::text ( words + from, at - from ) );
		from = words [ at ] ? at + 1 : at;

	}

}

void code::module_labels ( world::type_record& record ) {

	for ( world::field_record& field : record.fields ) {

		const char* words = nullptr;

		if ( field.kind != world::field_kind::LABEL || field.count != 1 || field.offset < 0 || field.offset + 8 > record.defaults.count ( ) )
			continue;

		stock::bytes_copy ( &words, record.defaults.data ( ) + field.offset, 8 );
		stock::bytes_zero ( record.defaults.data ( ) + field.offset, 8 );
		field.words = stock::text ( words ? words : "" );

	}

}

int32_t code::module_type_find ( lathe::registry* into, const char* name ) {

	module_host* host = module_host_of ( into );

	return host ? world::types_find ( host->in->types, name ) : -1;

}

int32_t code::module_system_add ( lathe::registry* into, const lathe::system_info* info ) {

	module_host* host = module_host_of ( into );

	if ( !host || !info || !info->name || !info->run )
		return -1;

	module_system* made = stock::create < module_system > ( stock::memory_tag::CODE );
	world::system_record record;

	made->name = stock::text ( info->name );
	made->run = info->run;
	made->host = host;
	made->split.on = info->parallel && info->query_count > 0;

	for ( int32_t q = 0; q < info->query_count; q++ ) {

		world::query query;
		const lathe::query_info& asked = info->queries [ q ];

		for ( int32_t t = 0; t < asked.count; t++ )
			world::query_add ( query, asked.types [ t ], static_cast < world::query_access > ( asked.accesses [ t ] ) );

		world::query_keep ( *host->in, query, stock::hash_of ( info->name ) + static_cast < uint64_t > ( q ) );
		made->queries.push ( stock::move ( query ) );

	}

	record.name = made->name;
	record.when = static_cast < world::phase > ( info->when );
	record.run = module_system_run;
	record.given = made;

	for ( int32_t i = 0; i < info->read_count; i++ )
		record.reads.push ( info->reads [ i ] );

	for ( int32_t i = 0; i < info->write_count; i++ )
		record.writes.push ( info->writes [ i ] );

	for ( int32_t i = 0; i < info->before_count; i++ )
		record.before.push ( stock::text ( info->before [ i ] ) );

	for ( int32_t i = 0; i < info->after_count; i++ )
		record.after.push ( stock::text ( info->after [ i ] ) );

	record.ahead = info->ahead;
	record.ordered = info->ordered;
	record.always = info->always;
	record.keeps = info->keeps;

	if ( info->scene && info->scene [ 0 ] ) {

		record.scene_file = stock::text ( info->scene );
		record.scene = stock::hash_of ( record.scene_file );

	}

	for ( int32_t type : record.writes ) {

		const world::type_record* written = world::types_at ( host->in->types, type );

		if ( record.ahead && written && written->holds_handles )
			host->problem = stock::text ( stock::writer ( ).add ( record.name ).add ( " runs ahead, so it cannot write " ).add ( written->name ).add ( ", which holds a buffer" ).get ( ) );

	}

	made->index = world::schedule_add ( *host->plan, record );
	host->systems.push ( made );

	return made->index;

}

int32_t code::module_block_add ( lathe::registry* into, const lathe::block_info* info ) {

	module_host* host = module_host_of ( into );

	if ( !host || !info || !info->name || !info->run || !info->defaults || info->size < 1 )
		return -1;

	if ( info->align > HOST_BLOCK_ALIGN ) {

		host->problem = stock::writer ( ).add ( "the sound block " ).add ( info->name ).add ( " needs an alignment over " ).number ( HOST_BLOCK_ALIGN ).take ( );

		return -1;

	}

	module_block made;

	made.name = stock::text ( info->name );
	made.channels = info->channels;
	made.defaults.add ( static_cast < const uint8_t* > ( info->defaults ), info->size );
	made.run = info->run;

	for ( int32_t i = 0; i < info->setting_count; i++ ) {

		const lathe::block_setting& from = info->settings [ i ];
		module_knob knob = { stock::text ( from.name ), from.offset, from.least, from.most };

		stock::bytes_copy ( &knob.usual, made.defaults.data ( ) + from.offset, sizeof ( float ) );
		made.knobs.push ( knob );

	}

	for ( const module_block& one : host->blocks ) {

		if ( !( one.name == made.name ) )
			continue;

		host->problem = stock::writer ( ).add ( "there are two sound blocks named " ).add ( made.name ).take ( );

		return -1;

	}

	host->blocks.push ( stock::move ( made ) );

	return host->blocks.count ( ) - 1;

}

int32_t code::module_importer_add ( lathe::registry* into, const lathe::importer_info* info ) {

	const content::asset_kind kinds [ ] = { content::asset_kind::PICTURE, content::asset_kind::MODEL, content::asset_kind::SOUND, content::asset_kind::DATA };
	const content::taught_make makes [ ] = { making_run_as < lathe::import_kind::PICTURE >, making_run_as < lathe::import_kind::MODEL >, making_run_as < lathe::import_kind::SOUND >, making_run_as < lathe::import_kind::DATA > };
	module_host* host = module_host_of ( into );
	int32_t kind = info ? static_cast < int32_t > ( info->kind ) : -1;

	if ( !host || !info || !info->ending || !info->run || kind < 0 || kind > static_cast < int32_t > ( lathe::import_kind::DATA ) )
		return -1;

	content::taught_reader made;

	made.ending = stock::text ( info->ending );
	made.kind = kinds [ kind ];
	made.make = makes [ kind ];
	made.stamp = info->stamp;
	made.run = reinterpret_cast < void* > ( info->run );
	made.owner = host->owner;

	if ( content::links_reserved ( made.ending ) || host->importers.find ( made.ending ) >= 0 ) {

		host->problem = stock::writer ( ).add ( content::links_reserved ( made.ending ) ? "the engine reads this kind of file itself: ." : "there are two importers for ." ).add ( made.ending ).take ( );

		return -1;

	}

	host->importers.push ( made.ending );
	content::teaching_add ( made );

	return host->importers.count ( ) - 1;

}

int32_t code::module_check_add ( lathe::registry* into, const lathe::check_info* info ) {

	module_host* host = module_host_of ( into );

	if ( !host || !info || !info->ending || !info->run )
		return -1;

	content::asked_check made;

	made.ending = stock::text ( info->ending );
	made.stamp = info->stamp;
	made.make = making_check;
	made.run = reinterpret_cast < void* > ( info->run );
	made.owner = host->owner;
	content::asking_add ( made );

	return host->checks++;

}

int32_t code::module_errand_add ( lathe::registry* into, const lathe::errand_info* info ) {

	module_host* host = module_host_of ( into );

	return host && info && errands_add ( *info, host->owner ) ? 0 : -1;

}

int32_t code::module_trial_add ( lathe::registry* into, const lathe::trial_info* info ) {

	module_host* host = module_host_of ( into );

	if ( !host || !info || !info->name || !info->title || !info->run )
		return -1;

	module_trial& made = host->trials.emplace ( );

	made.name = stock::text ( info->name );
	made.title = stock::text ( info->title );
	made.scene = stock::text ( info->scene ? info->scene : "" );
	made.file = stock::text ( info->file ? info->file : "" );
	made.line = info->line;
	made.most = info->most;
	made.run = info->run;

	return host->trials.count ( ) - 1;

}

void code::module_system_run ( world::system_context& context ) {

	module_system* owner = static_cast < module_system* > ( context.record->given );
	module_bridge bridge;
	lathe::context at;

	bridge.system = &context;
	bridge.owner = owner;
	at.calls = &owner->host->calls;
	at.self = &bridge;
	at.position = context.position;

	if ( owner->split.on )
		splitting_run ( context );
	else
		owner->run ( at );

	for ( world::query& query : owner->queries )
		world::query_finish ( *context.in, query );

}

bool code::module_chunk_next ( lathe::context* at, int32_t query, int32_t* walk, lathe::chunk_view* out ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( !bridge || query < 0 || query >= bridge->owner->queries.count ( ) || !walk || !out )
		return false;

	world::query& asked = bridge->owner->queries [ query ];
	world::query_walk place;
	world::query_chunk chunk;

	if ( bridge->block != SPLITTING_NONE && query == 0 ) {

		if ( walk [ 0 ] != 0 )
			return false;

		chunk = bridge->owner->split.blocks [ bridge->block ];
		walk [ 0 ] = 1;

	} else {

		world::world& in = *bridge->system->in;
		uint64_t scene = bridge->system->record->scene;
		uint32_t number = scene != 0 ? world::beside_home ( in, scene ) : 0;
		bool whole = false;

		while ( !whole ) {

			if ( walk [ 2 ] > 0 )
				world::query_fill ( in, asked, asked.tables [ walk [ 0 ] ], walk [ 1 ] - 1, chunk );
			else {

				place.table_at = walk [ 0 ];
				place.chunk_at = walk [ 1 ];

				bool found = world::query_next ( in, asked, place, chunk );

				walk [ 0 ] = place.table_at;
				walk [ 1 ] = place.chunk_at;

				if ( !found )
					return false;

			}

			whole = scene == 0 || world::beside_run ( in, asked, number, walk [ 2 ], chunk );
			walk [ 2 ] = scene != 0 && whole ? chunk.first + chunk.count : 0;

		}

	}

	module_chunk_give ( chunk, *out );

	return true;

}

int32_t code::module_chunk_find ( lathe::context* at, int32_t query, lathe::entity which, lathe::chunk_view* out ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( !bridge || query < 0 || query >= bridge->owner->queries.count ( ) || !out )
		return -1;

	world::world& in = *bridge->system->in;
	world::query_chunk chunk;

	if ( bridge->block != SPLITTING_NONE && query == 0 ) {

		const world::query_chunk& own = bridge->owner->split.blocks [ bridge->block ];
		const world::entity_slot* slot = world::entities_slot ( in.entities, module_entity ( which ) );

		if ( !slot || slot->table != own.table_index || slot->chunk != own.chunk || slot->row < own.first || slot->row >= own.first + own.count )
			return -1;

		module_chunk_give ( own, *out );

		return slot->row - own.first;

	}

	uint64_t scene = bridge->system->record->scene;

	if ( scene != 0 && world::beside_of ( in, module_entity ( which ) ) != world::beside_home ( in, scene ) )
		return -1;

	int32_t row = world::query_find ( in, bridge->owner->queries [ query ], module_entity ( which ), chunk );

	if ( row >= 0 )
		module_chunk_give ( chunk, *out );

	return row;

}

void code::module_chunk_give ( const world::query_chunk& chunk, lathe::chunk_view& out ) {

	out = lathe::chunk_view ( );
	out.count = chunk.count;
	out.ids = reinterpret_cast < const lathe::entity* > ( chunk.ids );

	for ( int32_t i = 0; i < QUERY_TERMS_MOST && i < LATHE_QUERY_TERMS; i++ )
		out.arrays [ i ] = chunk.arrays [ i ];

}

void* code::module_resource ( lathe::context* at, int32_t type, bool write ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( !bridge )
		return nullptr;

	world::world& in = *bridge->system->in;

	if ( !world::resource_find ( in, type ) )
		return world::resource_add ( in, type );

	return write ? world::resource_write ( in, type ) : const_cast < uint8_t* > ( world::resource_read ( in, type ) );

}

lathe::entity code::module_create ( lathe::context* at, const int32_t* types, int32_t count ) {

	module_bridge* bridge = module_bridge_of ( at );

	return bridge ? module_entity ( world::commands_create ( *bridge->system->commands, types, count ) ) : lathe::entity ( );

}

void code::module_stand ( world::command_list& into, const world::type_registry& types, world::entity which, const lathe::pattern_spot& where ) {

	if ( where.stand == lathe::pattern_stand::FLAT ) {

		lathe::position_2d place;
		lathe::rotation_2d turn;

		place.value = { where.at.x, where.at.y };
		turn.angle = where.angle;
		world::commands_add ( into, which, types.position_2d, &place, sizeof ( place ) );
		world::commands_add ( into, which, types.rotation_2d, &turn, sizeof ( turn ) );

	}

	if ( where.stand == lathe::pattern_stand::AT || where.stand == lathe::pattern_stand::AT_TURNED )
		world::commands_add ( into, which, types.position, &where.at, sizeof ( where.at ) );

	if ( where.stand == lathe::pattern_stand::AT_TURNED )
		world::commands_add ( into, which, types.rotation, &where.turned, sizeof ( where.turned ) );

}

void code::module_attach ( lathe::context* at, lathe::entity child, lathe::entity parent, bool stay ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( bridge )
		world::commands_attach ( *bridge->system->commands, module_entity ( child ), module_entity ( parent ), stay );

}

void code::module_family_look ( lathe::context* at, lathe::entity which, lathe::family_facts* facts ) {

	module_bridge* bridge = module_bridge_of ( at );
	const world::entity* children = nullptr;

	if ( !bridge || !facts )
		return;

	const world::world& in = *bridge->system->in;

	facts->parent = module_entity ( world::hierarchy_parent ( in, module_entity ( which ) ) );
	facts->count = world::hierarchy_children ( in, module_entity ( which ), children );
	facts->children = reinterpret_cast < const lathe::entity* > ( children );

}

void code::module_family_place ( lathe::context* at, lathe::entity which, lathe::placed* out ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( !bridge || !out )
		return;

	world::placed_transform found = world::transforms_world ( *bridge->system->in, module_entity ( which ) );

	stock::bytes_copy ( &out->position, &found.position, sizeof ( out->position ) );
	stock::bytes_copy ( &out->rotation, &found.rotation, sizeof ( out->rotation ) );
	stock::bytes_copy ( &out->scale, &found.scale, sizeof ( out->scale ) );

}

int32_t code::module_tag_find ( lathe::context* at, const char* name ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( !bridge || !name )
		return TYPES_NONE;

	int32_t found = world::tags_find ( bridge->system->in->types, stock::text ( name ) );

	if ( found == TYPES_NONE ) {

		const lathe::report_value given ( name );

		module_report_say ( at, lathe::report_level::FAULT, "there is no tag {}: neither the project nor its scenes name it", &given, 1 );

	}

	return found;

}

bool code::module_tag_has ( lathe::context* at, lathe::entity which, int32_t tag ) {

	module_bridge* bridge = module_bridge_of ( at );

	return bridge && world::world_has ( *bridge->system->in, module_entity ( which ), tag );

}

bool code::module_tag_next ( lathe::context* at, int32_t tag, int32_t* walk, lathe::chunk_view* out ) {

	module_bridge* bridge = module_bridge_of ( at );
	world::query_walk place;
	world::query_chunk chunk;

	if ( !bridge || !walk || !out )
		return false;

	place.table_at = walk [ 0 ];
	place.chunk_at = walk [ 1 ];

	bool found = world::query_each ( *bridge->system->in, tag, place, chunk );

	walk [ 0 ] = place.table_at;
	walk [ 1 ] = place.chunk_at;
	*out = lathe::chunk_view ( );
	out->count = chunk.count;
	out->ids = reinterpret_cast < const lathe::entity* > ( chunk.ids );

	return found;

}

const void* code::module_kept_look ( lathe::context* at, const void* handle, int32_t* size ) {

	module_bridge* bridge = module_bridge_of ( at );
	world::store_handle which;

	if ( !bridge || !handle || !size )
		return nullptr;

	const world::store& data = bridge->system->in->data;

	stock::bytes_copy ( &which, handle, sizeof ( which ) );
	*size = world::store_size ( data, which );

	return world::store_bytes ( data, which );

}

void* code::module_kept_room ( lathe::context* at, void* handle, int32_t size ) {

	module_bridge* bridge = module_bridge_of ( at );
	world::store_handle which;

	if ( !bridge || !handle || size < 0 )
		return nullptr;

	world::world& in = *bridge->system->in;
	const world::system_record& record = *bridge->system->record;

	if ( bridge->block != SPLITTING_NONE || record.ahead || !world::schedule_keeps ( in, record ) ) {

		module_report_say ( at, lathe::report_level::FAULT, bridge->block != SPLITTING_NONE ? "a system split across the cores can read stored text and lists, not change them" : record.ahead ? "a system that runs ahead can read stored text and lists, not change them" : "this system changes stored text or a list, but takes no component that holds one to write", nullptr, 0 );

		return nullptr;

	}

	stock::bytes_copy ( &which, handle, sizeof ( which ) );

	if ( size == 0 ) {

		world::store_free ( in.data, which );
		stock::bytes_zero ( handle, sizeof ( which ) );

		return nullptr;

	}

	if ( !world::store_slot_of ( in.data, which ) )
		which = world::store_make ( in.data, size );
	else if ( !world::store_resize ( in.data, which, size ) )
		return nullptr;

	stock::bytes_copy ( handle, &which, sizeof ( which ) );

	return world::store_bytes ( in.data, which );

}

void code::module_turn ( lathe::context* at, lathe::entity which, bool on ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( !bridge )
		return;

	world::command_list& commands = *bridge->system->commands;
	int32_t type = bridge->system->in->types.switched_off;

	if ( on )
		world::commands_remove ( commands, module_entity ( which ), type );
	else
		world::commands_add ( commands, module_entity ( which ), type, nullptr, 0 );

}

lathe::entity code::module_place ( lathe::context* at, const char* pattern, const lathe::pattern_spot* where ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( !bridge || !pattern )
		return lathe::entity ( );

	const world::world& in = *bridge->system->in;
	const world::pattern_entry* entry = world::patterns_ready ( in, pattern );

	if ( entry ) {

		world::entity made = world::commands_place ( *bridge->system->commands, entry->key );

		if ( where )
			module_stand ( *bridge->system->commands, in.types, made, *where );

		return module_entity ( made );

	}

	const char* words = "there is no pattern {}";
	const lathe::report_value name ( pattern );
	lathe::report_value given [ 2 ] = { name, name };
	int32_t count = 1;

	for ( const world::pattern_file& file : in.pattern_files ) {

		if ( !( file.name == pattern ) )
			continue;

		words = "the pattern {} does not read: {}";
		given [ 1 ] = lathe::report_value ( file.problem.get ( ) );
		count = 2;

	}

	module_report_say ( at, lathe::report_level::FAULT, words, given, count );

	return lathe::entity ( );

}

bool code::module_open_scene ( lathe::context* at, const char* scene ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( !bridge || !scene )
		return false;

	const world::world& in = *bridge->system->in;
	const uint8_t* network = world::resource_read ( in, in.types.network );
	const lathe::report_value name ( scene );
	int32_t file = world::passage_find ( in, scene );
	uint32_t role = lathe::NETWORK_OFFLINE;

	if ( network )
		stock::bytes_copy ( &role, network + __builtin_offsetof ( lathe::network, role ), sizeof ( role ) );

	if ( role == lathe::NETWORK_CLIENT )
		return false;

	if ( file < 0 ) {

		module_report_say ( at, lathe::report_level::FAULT, "there is no scene {}", &name, 1 );

		return false;

	}

	world::commands_open ( *bridge->system->commands, file );

	return true;

}

bool code::module_scene_ask ( lathe::context* at, lathe::scene_act act, const char* scene, int32_t a_tick, lathe::scene_state* state ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( !bridge || !scene )
		return false;

	const world::world& in = *bridge->system->in;
	const lathe::report_value name ( scene );
	lathe::network network;
	int32_t file = world::passage_find ( in, scene );

	if ( file < 0 ) {

		module_report_say ( at, lathe::report_level::FAULT, "there is no scene {}", &name, 1 );

		return false;

	}

	uint64_t key = stock::hash_of ( in.scene_files [ file ].name );
	world::beside_state now = world::beside_look ( in, key );

	if ( state )
		*state = static_cast < lathe::scene_state > ( now );

	if ( act == lathe::scene_act::LOOK )
		return true;

	world::cells_resource ( in, in.types.network, network );

	if ( network.role == lathe::NETWORK_CLIENT || ( act == lathe::scene_act::ADD ) != ( now == world::beside_state::SHUT ) )
		return false;

	if ( act == lathe::scene_act::ADD )
		world::commands_beside ( *bridge->system->commands, file, a_tick );
	else
		world::commands_shut ( *bridge->system->commands, key );

	return true;

}

void code::module_destroy ( lathe::context* at, lathe::entity which ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( bridge )
		world::commands_destroy ( *bridge->system->commands, module_entity ( which ) );

}

void code::module_add ( lathe::context* at, lathe::entity which, int32_t type, const void* bytes, int32_t size ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( bridge )
		world::commands_add ( *bridge->system->commands, module_entity ( which ), type, bytes, size );

}

void code::module_remove ( lathe::context* at, lathe::entity which, int32_t type ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( bridge )
		world::commands_remove ( *bridge->system->commands, module_entity ( which ), type );

}

void code::module_set ( lathe::context* at, lathe::entity which, int32_t type, const void* bytes, int32_t size ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( bridge )
		world::commands_set ( *bridge->system->commands, module_entity ( which ), type, bytes, size );

}

void code::module_emit ( lathe::context* at, int32_t type, const void* bytes, int32_t size ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( bridge )
		world::commands_emit ( *bridge->system->commands, type, bytes, size );

}

void code::module_emit_after ( lathe::context* at, int32_t type, const void* bytes, int32_t size, double seconds, lathe::entity who ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( bridge )
		world::commands_emit ( *bridge->system->commands, type, bytes, size, world::schedule_ticks_in ( *bridge->system->in, seconds ), module_entity ( who ) );

}

void code::module_emit_forget ( lathe::context* at, int32_t type, lathe::entity who ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( bridge )
		world::commands_forget ( *bridge->system->commands, type, module_entity ( who ) );

}

const void* code::module_events ( lathe::context* at, int32_t type, int32_t* count ) {

	module_bridge* bridge = module_bridge_of ( at );
	int32_t found = 0;
	const void* first = bridge ? world::events_read ( *bridge->system->in, type, found ) : nullptr;

	if ( count )
		*count = found;

	return first;

}

void code::module_random_start ( lathe::context* at, const lathe::entity* one, lathe::random_stream* out ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( !bridge || !one || !out )
		return;

	stock::random_state made = world::stream_start ( *bridge->system->in, bridge->owner->name, module_entity ( *one ) );

	if ( bridge->block > 0 && !module_entity ( *one ).valid ( ) )
		made = stock::random_seeded ( stock::hash_fold ( made.state, static_cast < uint64_t > ( bridge->block ) ), made.increment >> 1 );

	out->state = made.state;
	out->increment = made.increment;

}

world::entity code::module_entity ( lathe::entity which ) {

	return world::entity { which.index, which.generation };

}

lathe::entity code::module_entity ( world::entity which ) {

	lathe::entity made;

	made.index = which.index;
	made.generation = which.generation;

	return made;

}

code::module_output* code::module_output_of ( lathe::context* at ) {

	module_bridge* bridge = module_bridge_of ( at );

	return bridge && bridge->owner && bridge->owner->host ? &bridge->owner->host->output : nullptr;

}

void code::module_draw_shape ( lathe::context* at, const lathe::shape* one ) {

	module_output* out = module_output_of ( at );

	if ( out && out->shape && one )
		out->shape ( out->given, *one );

}

void code::module_draw_line ( lathe::context* at, float x0, float y0, float x1, float y1, float width, const float* color ) {

	module_output* out = module_output_of ( at );

	if ( out && out->line && color )
		out->line ( out->given, x0, y0, x1, y1, width, color );

}

float code::module_draw_text ( lathe::context* at, const char* words, float size, float x, float y, lathe::align how, const float* color ) {

	module_output* out = module_output_of ( at );

	return out && out->text && words && color ? out->text ( out->given, words, size, x, y, how, color ) : 0.0f;

}

void code::module_draw_push ( lathe::context* at, const float* affine ) {

	module_output* out = module_output_of ( at );

	if ( out && out->push && affine )
		out->push ( out->given, affine );

}

void code::module_draw_pop ( lathe::context* at ) {

	module_output* out = module_output_of ( at );

	if ( out && out->pop )
		out->pop ( out->given );

}

int32_t code::module_probe_find ( lathe::context* at, const lathe::probe* what, lathe::hit* hits, lathe::passage* passages, int32_t most ) {

	module_bridge* bridge = module_bridge_of ( at );
	module_output* output = module_output_of ( at );

	if ( !what || !bridge || !bridge->system || !bridge->system->in || !output || !output->probe )
		return 0;

	if ( what->seer.valid ( ) && output->probe_seen )
		return output->probe_seen ( output->rewinder, *bridge->system->in, *what, hits, passages, most );

	return output->probe ( *bridge->system->in, *what, hits, passages, most );

}

void code::module_probe_many ( lathe::context* at, const lathe::probe* list, int32_t count, lathe::hit* hits ) {

	module_bridge* bridge = module_bridge_of ( at );
	module_output* output = module_output_of ( at );

	if ( !list || !hits || !bridge || !bridge->system || !bridge->system->in || !output || !output->probe_many )
		return;

	output->probe_many ( *bridge->system->in, list, count, hits, bridge->system->workers );

	for ( int32_t i = 0; output->probe_seen && i < count; i++ )
		if ( list [ i ].seer.valid ( ) && output->probe_seen ( output->rewinder, *bridge->system->in, list [ i ], &hits [ i ], nullptr, 1 ) == 0 )
			hits [ i ] = lathe::hit ( );

}

bool code::module_ray_cast_parts ( lathe::context* at, const lathe::part_ray* ray, lathe::part_hit* out ) {

	module_bridge* bridge = module_bridge_of ( at );
	module_output* output = module_output_of ( at );

	if ( !ray || !out || !bridge || !bridge->system || !bridge->system->in || !output || !output->parts )
		return false;

	*out = lathe::part_hit ( );

	return ray->seen && output->parts_seen ? output->parts_seen ( output->rewinder, *bridge->system->in, *ray, *out ) : output->parts ( *bridge->system->in, *ray, *out );

}

void code::module_ways_ask ( lathe::context* at, const lathe::way_ask* list, int32_t count, lathe::way_found* out, lathe::vector3* corners, int32_t most ) {

	module_bridge* bridge = module_bridge_of ( at );
	module_output* output = module_output_of ( at );

	if ( !list || !out || !bridge || !bridge->system || !bridge->system->in || !output || !output->ways )
		return;

	output->ways ( *bridge->system->in, list, count, out, corners, most, bridge->system->workers );

}

uint32_t code::module_tile_at ( lathe::context* at, const lathe::entity* map, int32_t x, int32_t y ) {

	module_bridge* bridge = module_bridge_of ( at );
	module_output* output = module_output_of ( at );

	return bridge && output && output->tile_at ? output->tile_at ( *bridge->system->in, module_entity ( *map ), x, y ) : 0u;

}

bool code::module_tile_cell ( lathe::context* at, const lathe::entity* map, const float* point, int32_t* cell ) {

	module_bridge* bridge = module_bridge_of ( at );
	module_output* output = module_output_of ( at );

	return bridge && output && output->tile_cell && output->tile_cell ( *bridge->system->in, module_entity ( *map ), point, cell );

}

bool code::module_tile_middle ( lathe::context* at, const lathe::entity* map, int32_t x, int32_t y, float* point ) {

	module_bridge* bridge = module_bridge_of ( at );
	module_output* output = module_output_of ( at );

	return bridge && output && output->tile_middle && output->tile_middle ( *bridge->system->in, module_entity ( *map ), x, y, point );

}

void code::module_sound_play ( lathe::context* at, const char* name, float volume, float pitch ) {

	module_output* out = module_output_of ( at );

	if ( out && out->sound && name )
		out->sound ( out->listener ? out->listener : out->given, name, volume, pitch );

}

int32_t code::module_microphone_ask ( lathe::context* at, const lathe::microphone_request* request, lathe::microphone_facts* facts ) {

	module_output* out = module_output_of ( at );

	return out && out->microphone_ask && out->listener && request ? out->microphone_ask ( out->listener, *request, facts ) : 0;

}

int32_t code::module_osc_ask ( lathe::context* at, const lathe::osc_request* request ) {

	module_output* out = module_output_of ( at );

	return out && out->osc_ask && out->listener && request ? out->osc_ask ( out->listener, *request ) : 0;

}

void code::module_sound_look ( lathe::context* at, lathe::sound_facts* facts ) {

	module_output* out = module_output_of ( at );

	if ( out && out->sound_look && out->listener && facts )
		out->sound_look ( out->listener, *facts );

}

void code::module_bus_look ( lathe::context* at, const char* bus, lathe::bus_facts* facts ) {

	module_output* out = module_output_of ( at );

	if ( out && out->bus_look && out->listener && facts )
		out->bus_look ( out->listener, bus, *facts );

}

void code::module_sound_ask ( lathe::context* at, const lathe::sound_request* request ) {

	module_output* out = module_output_of ( at );

	if ( out && out->sound_ask && request )
		out->sound_ask ( out->listener ? out->listener : out->given, *request );

}

void code::module_online_ask ( lathe::context* at, const lathe::online_request* request ) {

	module_output* out = module_output_of ( at );

	if ( out && out->online_ask && request )
		out->online_ask ( out->party, *request );

}

const char* code::module_online_code ( lathe::context* at ) {

	module_output* out = module_output_of ( at );

	return out && out->online_code ? out->online_code ( out->party ) : "";

}

int32_t code::module_online_listings ( lathe::context* at, const lathe::listing** out ) {

	module_output* output = module_output_of ( at );

	return output && output->online_listings ? output->online_listings ( output->party, out ) : 0;

}

bool code::module_online_speaking ( lathe::context* at, int32_t slot ) {

	module_output* out = module_output_of ( at );

	return out && out->online_speaking && out->online_speaking ( out->party, slot );

}

bool code::module_web_ask ( lathe::context* at, lathe::web_act act, int32_t* number, const lathe::web_request* request, lathe::web_answer* out ) {

	module_output* output = module_output_of ( at );

	return output && output->web_ask && number && output->web_ask ( output->desk, act, *number, request, out );

}

bool code::module_save_ask ( lathe::context* at, lathe::save_act act, const char* slot, const char* title, int32_t* number, lathe::save_facts* out ) {

	module_output* output = module_output_of ( at );

	return output && output->save_ask && number && output->save_ask ( output->desk, act, slot, title, *number, out );

}

bool code::module_choice_ask ( lathe::context* at, lathe::choice_act act, const char* name, double* number, const char** words ) {

	module_output* output = module_output_of ( at );

	return output && output->choice_ask && output->choice_ask ( output->desk, act, name, number, words );

}

bool code::module_photo_ask ( lathe::context* at, const lathe::photo_request* request, lathe::photo_facts* out ) {

	module_output* output = module_output_of ( at );

	return output && output->photo_ask && output->photo_ask ( output->desk, request, out );

}

void code::module_control_context ( lathe::context* at, const char* name, bool on ) {

	module_output* out = module_output_of ( at );

	if ( out && out->control_context && name )
		out->control_context ( out->desk, name, on );

}

bool code::module_control_read ( lathe::context* at, const char* action, int32_t player, lathe::control* out ) {

	module_output* output = module_output_of ( at );

	return output && output->control_read && action && out && output->control_read ( output->desk, action, player, *out );

}

void code::module_control_shake ( lathe::context* at, const lathe::pad_shake* one ) {

	module_output* out = module_output_of ( at );

	if ( out && out->control_shake && one )
		out->control_shake ( out->desk, *one );

}

bool code::module_control_down ( lathe::context* at, const char* name, bool mouse ) {

	module_output* out = module_output_of ( at );

	return out && out->control_down && name && out->control_down ( out->desk, name, mouse );

}

bool code::module_control_pad ( lathe::context* at, int32_t pad, lathe::pad_look* out ) {

	module_output* output = module_output_of ( at );

	return output && output->control_pad && out && output->control_pad ( output->desk, pad, *out );

}

void code::module_control_light ( lathe::context* at, const lathe::vector3* color, int32_t pad ) {

	module_output* out = module_output_of ( at );

	if ( out && out->control_light && color )
		out->control_light ( out->desk, *color, pad );

}

void code::module_control_trigger ( lathe::context* at, const lathe::pad_trigger* one ) {

	module_output* out = module_output_of ( at );

	if ( out && out->control_trigger && one )
		out->control_trigger ( out->desk, *one );

}

void code::module_control_force ( lathe::context* at, const lathe::pad_force* one ) {

	module_output* out = module_output_of ( at );

	if ( out && out->control_force && one )
		out->control_force ( out->desk, *one );

}

void code::module_control_phone ( lathe::context* at, uint32_t which, lathe::phone_look* out ) {

	module_output* output = module_output_of ( at );

	if ( output && output->control_phone && out )
		output->control_phone ( output->desk, which, *out );

}

int32_t code::module_control_seat ( lathe::context* at, int32_t player, bool leave ) {

	module_output* out = module_output_of ( at );

	return out && out->control_seat ? out->control_seat ( out->desk, player, leave ) : -1;

}

void code::module_control_screen ( lathe::context* at, lathe::screen_look* out ) {

	module_output* output = module_output_of ( at );

	if ( output && output->control_screen && out )
		output->control_screen ( output->desk, *out );

}

bool code::module_seat_ask ( lathe::context* at, const lathe::seat_request* request ) {

	module_output* out = module_output_of ( at );

	return !out || !out->seat_ask || !request || !request->right || out->seat_ask ( out->rewinder, *request );

}

void code::module_replay_mark ( lathe::context* at, const char* name, float before, float after ) {

	module_output* out = module_output_of ( at );

	if ( out && out->mark && name )
		out->mark ( out->recorder, name, before, after );

}

void code::module_report_say ( lathe::context* at, lathe::report_level level, const char* words, const lathe::report_value* given, int32_t count ) {

	module_report one;

	one.level = level;
	one.words = words;
	one.given = given;
	one.count = count;
	module_report_give ( at, one );

}

void code::module_report_check ( lathe::context* at, const lathe::report_spot* where, const lathe::report_value* given, int32_t count ) {

	module_report one;

	if ( !where )
		return;

	one.level = lathe::report_level::FAULT;
	one.words = where->words;
	one.given = given;
	one.count = count;
	one.file = where->file ? where->file : "";
	one.line = where->line;
	module_report_give ( at, one );

}

void code::module_report_give ( lathe::context* at, module_report& one ) {

	module_output* out = module_output_of ( at );

	if ( !out || !out->report || !one.words )
		return;

	const module_bridge* bridge = module_bridge_of ( at );

	one.system = bridge->owner->name.get ( );
	one.from = bridge->system;
	one.block = stock::max ( bridge->block, 0 );
	out->report ( out->teller, one );

}

bool code::module_sketch_on ( lathe::context* at, const char* name ) {

	module_output* out = module_output_of ( at );

	return out && out->sketch_on && out->sketch_on ( out->sketcher, name, module_bridge_of ( at )->owner->name.get ( ) );

}

void code::module_sketch_add ( lathe::context* at, const lathe::sketch_shape* one, const lathe::report_value* given, int32_t count ) {

	module_output* out = module_output_of ( at );

	if ( !out || !out->sketch || !one )
		return;

	const module_bridge* bridge = module_bridge_of ( at );
	module_sketch made;

	made.shape = one;
	made.given = given;
	made.count = count;
	made.system = bridge->owner->name.get ( );
	made.from = bridge->system;
	made.block = stock::max ( bridge->block, 0 );
	out->sketch ( out->sketcher, made );

}

uint64_t code::module_asset_find ( lathe::context* at, const char* path ) {

	module_bridge* bridge = module_bridge_of ( at );

	return path && bridge && bridge->system && bridge->system->in ? world::assets_find ( *bridge->system->in, stock::text ( path ) ) : 0;

}

const void* code::module_rows_look ( lathe::context* at, int32_t type, int32_t* count ) {

	module_bridge* bridge = module_bridge_of ( at );
	const world::roster* found = bridge && bridge->system && bridge->system->in ? world::rosters_at ( *bridge->system->in, type ) : nullptr;

	*count = found ? found->count : 0;

	return found ? found->first : nullptr;

}

int32_t code::module_rows_find ( lathe::context* at, int32_t type, const char* key ) {

	module_bridge* bridge = module_bridge_of ( at );
	const world::roster* found = bridge && bridge->system && bridge->system->in ? world::rosters_at ( *bridge->system->in, type ) : nullptr;

	return found ? world::rosters_find ( *found, key ) : -1;

}

const char* code::module_rows_key ( lathe::context* at, int32_t type, int32_t index ) {

	module_bridge* bridge = module_bridge_of ( at );
	const world::roster* found = bridge && bridge->system && bridge->system->in ? world::rosters_at ( *bridge->system->in, type ) : nullptr;

	return found && index >= 0 && index < found->keys.count ( ) ? found->keys [ index ].get ( ) : "";

}

int32_t code::module_rows_any ( lathe::context* at, uint32_t key, int32_t* type, const char** table ) {

	module_bridge* bridge = module_bridge_of ( at );
	const world::world* in = bridge && bridge->system ? bridge->system->in : nullptr;

	if ( !in || !type || !table )
		return -1;

	int32_t index = world::rosters_marked ( *in, key, *type );

	*table = index >= 0 ? world::rosters_at ( *in, *type )->type.get ( ) : "";

	return index;

}

bool code::module_rows_read ( lathe::context* at, int32_t type, int32_t index, const char* field, lathe::row_value* out ) {

	module_bridge* bridge = module_bridge_of ( at );
	const world::world* in = bridge && bridge->system ? bridge->system->in : nullptr;

	return in && field && out && world::rosters_read ( *in, type, index, stock::text ( field ), *out );

}

int32_t code::module_rows_held ( lathe::context* at, int32_t type, uint64_t file ) {

	module_bridge* bridge = module_bridge_of ( at );
	const world::world* in = bridge && bridge->system ? bridge->system->in : nullptr;
	const world::roster* found = in ? world::rosters_at ( *in, type ) : nullptr;

	return found && file != 0 ? world::rosters_held ( *found, stock::text ( world::assets_path ( *in, file ) ) ) : -1;

}

int64_t code::module_part_ask ( lathe::context* at, const char* name, lathe::part_verb verb ) {

	module_output* out = module_output_of ( at );

	if ( out && out->part_ask && out->packer )
		return out->part_ask ( out->packer, name ? name : "", verb );

	return verb == lathe::part_verb::STATE || verb == lathe::part_verb::FETCH ? static_cast < int64_t > ( lathe::part_state::READY ) : 0;

}

uint32_t code::module_asset_ask ( lathe::context* at, uint64_t key, lathe::asset_verb verb ) {

	module_bridge* bridge = module_bridge_of ( at );
	module_output* out = module_output_of ( at );

	if ( !bridge || !bridge->system || !bridge->system->in )
		return static_cast < uint32_t > ( verb == lathe::asset_verb::LEFT ? lathe::asset_state::ABSENT : lathe::asset_state::MISSING );

	if ( out && out->asset_ask && out->keeper )
		return out->asset_ask ( out->keeper, *bridge->system->in, key, verb );

	bool known = world::assets_path ( *bridge->system->in, key ) [ 0 ] != 0;

	return verb == lathe::asset_verb::LEFT ? 0 : static_cast < uint32_t > ( known ? lathe::asset_state::READY : lathe::asset_state::MISSING );

}

const uint8_t* code::module_asset_read ( lathe::context* at, uint64_t key, int64_t* size ) {

	module_bridge* bridge = module_bridge_of ( at );
	module_output* out = module_output_of ( at );
	bool able = bridge && bridge->system && bridge->system->in && out && out->asset_read && out->keeper;

	*size = 0;

	return able ? out->asset_read ( out->keeper, *bridge->system->in, key, *size ) : nullptr;

}

void code::module_fill ( lathe::context* at, lathe::entity which, int32_t type, int32_t field_offset, const void* bytes, int32_t size ) {

	module_bridge* bridge = module_bridge_of ( at );

	if ( bridge )
		world::commands_fill ( *bridge->system->commands, module_entity ( which ), type, field_offset, bytes, size );

}

const void* code::module_filled ( lathe::context* at, uint32_t slot, uint32_t generation, int32_t* size ) {

	module_bridge* bridge = module_bridge_of ( at );
	const world::world* in = bridge && bridge->system ? bridge->system->in : nullptr;
	world::store_handle handle = { slot, generation };

	*size = in ? stock::max ( world::store_size ( in->data, handle ), 0 ) : 0;

	return *size > 0 ? world::store_bytes ( in->data, handle ) : nullptr;

}

const char* code::module_asset_path ( lathe::context* at, uint64_t key ) {

	module_bridge* bridge = module_bridge_of ( at );

	return bridge && bridge->system && bridge->system->in ? world::assets_path ( *bridge->system->in, key ) : "";

}

bool code::module_ui_add ( lathe::context* at, const lathe::ui_item* item, lathe::ui_result* out ) {

	module_output* output = module_output_of ( at );

	if ( !out )
		return false;

	*out = lathe::ui_result ( );

	return item && output && output->ui_add && output->ui_add ( output->stage, *item, *out );

}

void code::module_ui_set ( lathe::context* at, lathe::ui_property what, const float* values, int32_t count ) {

	module_output* output = module_output_of ( at );

	if ( output && output->ui_set && values )
		output->ui_set ( output->stage, what, values, count );

}

bool code::module_ui_press ( lathe::context* at, const char* action ) {

	module_output* output = module_output_of ( at );

	return action && output && output->ui_press && output->ui_press ( output->stage, action );

}

bool code::module_ui_style ( lathe::context* at, const char* name ) {

	module_output* output = module_output_of ( at );

	return name && output && output->ui_style && output->ui_style ( output->stage, name );

}

int32_t code::module_ui_stack ( lathe::context* at, lathe::ui_verb verb, const char* name ) {

	module_output* output = module_output_of ( at );

	return output && output->ui_stack ? output->ui_stack ( output->stage, verb, name ) : 0;

}

const char* code::module_ui_say ( lathe::context* at, const char* key, const lathe::ui_argument* given, int32_t given_count, bool counted, int64_t amount ) {

	module_output* output = module_output_of ( at );

	if ( !key )
		return "";

	return output && output->ui_say ? output->ui_say ( output->stage, key, given, given_count, counted, amount ) : key;

}

const char* code::module_ui_language ( lathe::context* at, const char* wanted ) {

	module_output* output = module_output_of ( at );

	return output && output->ui_language ? output->ui_language ( output->stage, wanted ) : "";

}

const char* code::module_ui_case ( lathe::context* at, const char* words, bool capitals ) {

	module_output* output = module_output_of ( at );

	if ( !words )
		return "";

	return output && output->ui_case ? output->ui_case ( output->stage, words, capitals ) : words;

}

const char* code::module_ui_prompt ( lathe::context* at, const char* action, int32_t* device ) {

	module_output* output = module_output_of ( at );

	if ( device )
		*device = 0;

	return output && output->ui_prompt ? output->ui_prompt ( output->stage, action, device ) : "";

}

bool code::module_ui_find ( lathe::context* at, const lathe::ui_spot_ask* ask, lathe::ui_spot* out ) {

	module_bridge* bridge = module_bridge_of ( at );
	module_output* output = module_output_of ( at );

	return ask && out && bridge && bridge->system && bridge->system->in && output && output->ui_find && output->ui_find ( *bridge->system->in, *ask, *out );

}

void code::module_ui_page ( lathe::context* at, const lathe::ui_page_ask* ask, lathe::ui_page_told* out ) {

	module_bridge* bridge = module_bridge_of ( at );
	module_output* output = module_output_of ( at );

	if ( !ask || !out )
		return;

	*out = lathe::ui_page_told ( );

	if ( bridge && bridge->system && bridge->system->in && output && output->stage && output->ui_page )
		output->ui_page ( *output, *bridge->system->in, *ask, *out );

}

int32_t code::module_ui_order ( lathe::context* at, const char* a, const char* b ) {

	module_output* output = module_output_of ( at );

	if ( !a || !b )
		return ( a ? 1 : 0 ) - ( b ? 1 : 0 );

	if ( output && output->ui_order )
		return output->ui_order ( output->stage, a, b );

	return stock::text_order ( a, b, "" );

}

float code::module_sine ( float value ) {

	return stock::sin ( value );

}

float code::module_cosine ( float value ) {

	return stock::cos ( value );

}

float code::module_arc_tangent ( float y, float x ) {

	return stock::atan2 ( y, x );

}