#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "jobs/pool/pool.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/queries/queries.h"
#include "code/loader/splitting/splitting.h"
#include "sdk/lathe/lathe.h"
#include "graphics/lighting/lighting.h"

namespace graphics {

	struct scene_keep;

	struct scene_view;

	struct sprite_sheaf;

	struct sheaf_run;

	struct coat_wish;

}

#define HOST_BLOCK_ALIGN 16

namespace code {

	typedef int32_t ( *module_entry ) ( lathe::registry* into );

	struct module_host;

	struct module_system {

		stock::text name;
		void ( *run ) ( lathe::context& at ) = nullptr;
		stock::list < world::query > queries;
		int32_t index = -1;
		module_host* host = nullptr;
		module_split split;

	};

	struct module_picture {

		const char* path = nullptr;
		float center [ 2 ] = { 0.0f, 0.0f };
		float size [ 2 ] = { 1.0f, 1.0f };
		float angle = 0.0f;
		float window [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		bool flip_x = false;
		bool flip_y = false;
		bool crisp = true;
		const char* normals = nullptr;
		const uint8_t* pixels = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		uint64_t version = 0;

	};

	struct module_mesh {

		const char* path = nullptr;
		const float* points = nullptr;
		const float* corners = nullptr;
		int32_t count = 0;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		bool crisp = true;

	};

	struct module_report {

		lathe::report_level level = lathe::report_level::NOTE;
		const char* words = nullptr;
		const lathe::report_value* given = nullptr;
		int32_t count = 0;
		const char* system = nullptr;
		const world::system_context* from = nullptr;
		int32_t block = 0;
		const char* file = "";
		int32_t line = 0;

	};

	struct module_sketch {

		const lathe::sketch_shape* shape = nullptr;
		const lathe::report_value* given = nullptr;
		int32_t count = 0;
		const char* system = nullptr;
		const world::system_context* from = nullptr;
		int32_t block = 0;

	};

	struct module_output {

		void* given = nullptr;
		void ( *shape ) ( void* given, const lathe::shape& one ) = nullptr;
		void ( *line ) ( void* given, float x0, float y0, float x1, float y1, float width, const float* color ) = nullptr;
		float ( *text ) ( void* given, const char* words, float size, float x, float y, lathe::align how, const float* color ) = nullptr;
		void ( *push ) ( void* given, const float* affine ) = nullptr;
		void ( *pop ) ( void* given ) = nullptr;
		void ( *clip ) ( void* given, float x, float y, float width, float height ) = nullptr;
		void ( *unclip ) ( void* given ) = nullptr;
		void ( *scene ) ( void* given, const graphics::scene_view& view, float x, float y, float width, float height ) = nullptr;
		graphics::scene_keep* kept = nullptr;
		void ( *picture ) ( void* given, const module_picture& one ) = nullptr;
		void* lineup = nullptr;
		void* films = nullptr;
		void ( *sheaf ) ( void* given, const graphics::sprite_sheaf& from, const float* affine, const graphics::sheaf_run* runs, int32_t count ) = nullptr;
		bool ( *stencil_open ) ( void* given ) = nullptr;
		int32_t ( *stencil_close ) ( void* given ) = nullptr;
		void ( *cut ) ( void* given, int32_t stencil, bool outside, float edge ) = nullptr;
		void ( *coat ) ( void* given, const graphics::coat_wish* wish ) = nullptr;
		bool ( *coarse_open ) ( void* given, float x, float y, float step, int32_t across, int32_t down ) = nullptr;
		void ( *coarse_close ) ( void* given ) = nullptr;
		void* listener = nullptr;
		void ( *sound ) ( void* listener, const char* name, float volume, float pitch ) = nullptr;
		int32_t ( *probe ) ( world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most ) = nullptr;
		void ( *probe_many ) ( world::world& in, const lathe::probe* list, int32_t count, lathe::hit* hits, jobs::pool* workers ) = nullptr;
		void* keeper = nullptr;
		uint32_t ( *asset_ask ) ( void* keeper, world::world& in, uint64_t key, lathe::asset_verb verb ) = nullptr;
		const uint8_t* ( *asset_read ) ( void* keeper, world::world& in, uint64_t key, int64_t& size ) = nullptr;
		void* packer = nullptr;
		int64_t ( *part_ask ) ( void* packer, const char* name, lathe::part_verb verb ) = nullptr;
		void* rewinder = nullptr;
		bool ( *parts ) ( world::world& in, const lathe::part_ray& ray, lathe::part_hit& out ) = nullptr;
		bool ( *parts_seen ) ( void* rewinder, world::world& in, const lathe::part_ray& ray, lathe::part_hit& out ) = nullptr;
		int32_t ( *probe_seen ) ( void* rewinder, world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most ) = nullptr;
		void ( *ways ) ( world::world& in, const lathe::way_ask* list, int32_t count, lathe::way_found* out, lathe::vector3* corners, int32_t most, jobs::pool* workers ) = nullptr;
		uint32_t ( *tile_at ) ( const world::world& in, world::entity map, int32_t x, int32_t y ) = nullptr;
		bool ( *tile_cell ) ( const world::world& in, world::entity map, const float* point, int32_t* cell ) = nullptr;
		bool ( *tile_middle ) ( const world::world& in, world::entity map, int32_t x, int32_t y, float* point ) = nullptr;
		void ( *lights ) ( void* given, const graphics::flat_lighting& lighting, float width, float height ) = nullptr;
		void ( *mesh ) ( void* given, const module_mesh& one ) = nullptr;
		void* stage = nullptr;
		bool ( *ui_add ) ( void* stage, const lathe::ui_item& item, lathe::ui_result& out ) = nullptr;
		void ( *ui_set ) ( void* stage, lathe::ui_property what, const float* values, int32_t count ) = nullptr;
		bool ( *ui_press ) ( void* stage, const char* action ) = nullptr;
		bool ( *ui_style ) ( void* stage, const char* name ) = nullptr;
		int32_t ( *ui_stack ) ( void* stage, lathe::ui_verb verb, const char* name ) = nullptr;
		const char* ( *ui_say ) ( void* stage, const char* key, const lathe::ui_argument* given, int32_t given_count, bool counted, int64_t amount ) = nullptr;
		const char* ( *ui_language ) ( void* stage, const char* code ) = nullptr;
		const char* ( *ui_case ) ( void* stage, const char* words, bool capitals ) = nullptr;
		const char* ( *ui_prompt ) ( void* stage, const char* action, int32_t* device ) = nullptr;
		bool ( *ui_find ) ( world::world& in, const lathe::ui_spot_ask& ask, lathe::ui_spot& out ) = nullptr;
		void ( *ui_page ) ( module_output& output, world::world& in, const lathe::ui_page_ask& ask, lathe::ui_page_told& out ) = nullptr;
		int32_t ( *ui_order ) ( void* stage, const char* a, const char* b ) = nullptr;
		void ( *sound_ask ) ( void* listener, const lathe::sound_request& one ) = nullptr;
		void* party = nullptr;
		void ( *online_ask ) ( void* party, const lathe::online_request& one ) = nullptr;
		const char* ( *online_code ) ( void* party ) = nullptr;
		int32_t ( *online_listings ) ( void* party, const lathe::listing** out ) = nullptr;
		bool ( *online_speaking ) ( void* party, int32_t slot ) = nullptr;
		bool ( *seat_ask ) ( void* rewinder, const lathe::seat_request& one ) = nullptr;
		void* desk = nullptr;
		void ( *control_context ) ( void* desk, const char* name, bool on ) = nullptr;
		bool ( *control_read ) ( void* desk, const char* action, int32_t player, lathe::control& out ) = nullptr;
		void ( *control_shake ) ( void* desk, const lathe::pad_shake& one ) = nullptr;
		bool ( *control_down ) ( void* desk, const char* name, bool mouse ) = nullptr;
		bool ( *control_pad ) ( void* desk, int32_t pad, lathe::pad_look& out ) = nullptr;
		void ( *control_light ) ( void* desk, const lathe::vector3& color, int32_t pad ) = nullptr;
		void ( *control_trigger ) ( void* desk, const lathe::pad_trigger& one ) = nullptr;
		void ( *control_force ) ( void* desk, const lathe::pad_force& one ) = nullptr;
		void ( *control_phone ) ( void* desk, uint32_t which, lathe::phone_look& out ) = nullptr;
		int32_t ( *control_seat ) ( void* desk, int32_t player, bool leave ) = nullptr;
		void ( *control_screen ) ( void* desk, lathe::screen_look& out ) = nullptr;
		bool ( *web_ask ) ( void* desk, lathe::web_act act, int32_t& number, const lathe::web_request* request, lathe::web_answer* out ) = nullptr;
		bool ( *save_ask ) ( void* desk, lathe::save_act act, const char* slot, const char* title, int32_t& number, lathe::save_facts* out ) = nullptr;
		bool ( *choice_ask ) ( void* desk, lathe::choice_act act, const char* name, double* number, const char** words ) = nullptr;
		bool ( *photo_ask ) ( void* desk, const lathe::photo_request* request, lathe::photo_facts* out ) = nullptr;
		void* recorder = nullptr;
		void ( *mark ) ( void* recorder, const char* name, float before, float after ) = nullptr;
		void* teller = nullptr;
		void ( *report ) ( void* teller, const module_report& one ) = nullptr;
		void* sketcher = nullptr;
		bool ( *sketch_on ) ( void* sketcher, const char* name, const char* system ) = nullptr;
		void ( *sketch ) ( void* sketcher, const module_sketch& one ) = nullptr;
		int32_t ( *microphone_ask ) ( void* listener, const lathe::microphone_request& one, lathe::microphone_facts* facts ) = nullptr;
		int32_t ( *osc_ask ) ( void* listener, const lathe::osc_request& one ) = nullptr;
		void ( *sound_look ) ( void* listener, lathe::sound_facts& facts ) = nullptr;
		void ( *bus_look ) ( void* listener, const char* bus, lathe::bus_facts& facts ) = nullptr;

	};

	struct module_knob {

		stock::text name;
		int32_t offset = 0;
		float least = 0.0f;
		float most = 1.0f;
		float usual = 0.0f;

	};

	struct module_block {

		stock::text name;
		int32_t channels = 1;
		stock::list < uint8_t > defaults;
		void ( *run ) ( void* self, lathe::sound_span& span ) = nullptr;
		stock::list < module_knob > knobs;

	};

	struct module_trial {

		stock::text name;
		stock::text title;
		stock::text scene;
		stock::text file;
		int32_t line = 0;
		double most = 0.0;
		void ( *run ) ( lathe::trial& at ) = nullptr;

	};

	struct module_host {

		world::world* in = nullptr;
		world::schedule* plan = nullptr;
		stock::list < module_system* > systems;
		stock::list < module_block > blocks;
		stock::list < stock::text > importers;
		int32_t checks = 0;
		stock::list < module_trial > trials;
		const void* owner = nullptr;
		lathe::engine calls;
		module_output output;
		stock::text problem;

		module_host ( ) = default;

		module_host ( const module_host& ) = delete;

		module_host& operator = ( const module_host& ) = delete;

		~module_host ( );

	};

	struct module_bridge {

		world::system_context* system = nullptr;
		module_system* owner = nullptr;
		int32_t block = SPLITTING_NONE;

	};

	void module_host_start ( module_host& host, world::world& in, world::schedule& plan );

	void module_host_stop ( module_host& host );

	bool module_register ( module_host& host, module_entry entry, stock::text& why );

	module_host* module_host_of ( lathe::registry* into );

	module_bridge* module_bridge_of ( lathe::context* at );

	int32_t module_type_add ( lathe::registry* into, const lathe::type_info* info );

	int32_t module_type_find ( lathe::registry* into, const char* name );

	int32_t module_system_add ( lathe::registry* into, const lathe::system_info* info );

	int32_t module_block_add ( lathe::registry* into, const lathe::block_info* info );

	int32_t module_importer_add ( lathe::registry* into, const lathe::importer_info* info );

	int32_t module_check_add ( lathe::registry* into, const lathe::check_info* info );

	int32_t module_errand_add ( lathe::registry* into, const lathe::errand_info* info );

	int32_t module_trial_add ( lathe::registry* into, const lathe::trial_info* info );

	void module_system_run ( world::system_context& context );

	void module_chunk_give ( const world::query_chunk& chunk, lathe::chunk_view& out );

	bool module_chunk_next ( lathe::context* at, int32_t query, int32_t* walk, lathe::chunk_view* out );

	int32_t module_chunk_find ( lathe::context* at, int32_t query, lathe::entity which, lathe::chunk_view* out );

	void* module_resource ( lathe::context* at, int32_t type, bool write );

	lathe::entity module_create ( lathe::context* at, const int32_t* types, int32_t count );

	void module_attach ( lathe::context* at, lathe::entity child, lathe::entity parent, bool stay );

	void module_family_look ( lathe::context* at, lathe::entity which, lathe::family_facts* facts );

	void module_family_place ( lathe::context* at, lathe::entity which, lathe::placed* out );

	int32_t module_tag_find ( lathe::context* at, const char* name );

	bool module_tag_has ( lathe::context* at, lathe::entity which, int32_t tag );

	bool module_tag_next ( lathe::context* at, int32_t tag, int32_t* walk, lathe::chunk_view* out );

	const void* module_kept_look ( lathe::context* at, const void* handle, int32_t* size );

	void* module_kept_room ( lathe::context* at, void* handle, int32_t size );

	void module_turn ( lathe::context* at, lathe::entity which, bool on );

	lathe::entity module_place ( lathe::context* at, const char* pattern, const lathe::pattern_spot* where );

	void module_stand ( world::command_list& into, const world::type_registry& types, world::entity which, const lathe::pattern_spot& where );

	bool module_open_scene ( lathe::context* at, const char* scene );

	bool module_scene_ask ( lathe::context* at, lathe::scene_act act, const char* scene, int32_t a_tick, lathe::scene_state* state );

	void module_destroy ( lathe::context* at, lathe::entity which );

	void module_add ( lathe::context* at, lathe::entity which, int32_t type, const void* bytes, int32_t size );

	void module_remove ( lathe::context* at, lathe::entity which, int32_t type );

	void module_set ( lathe::context* at, lathe::entity which, int32_t type, const void* bytes, int32_t size );

	void module_emit ( lathe::context* at, int32_t type, const void* bytes, int32_t size );

	void module_emit_after ( lathe::context* at, int32_t type, const void* bytes, int32_t size, double seconds, lathe::entity who );

	void module_emit_forget ( lathe::context* at, int32_t type, lathe::entity who );

	const void* module_events ( lathe::context* at, int32_t type, int32_t* count );

	module_output* module_output_of ( lathe::context* at );

	void module_draw_shape ( lathe::context* at, const lathe::shape* one );

	void module_draw_line ( lathe::context* at, float x0, float y0, float x1, float y1, float width, const float* color );

	float module_draw_text ( lathe::context* at, const char* words, float size, float x, float y, lathe::align how, const float* color );

	void module_draw_push ( lathe::context* at, const float* affine );

	void module_draw_pop ( lathe::context* at );

	void module_sound_play ( lathe::context* at, const char* name, float volume, float pitch );

	uint64_t module_asset_find ( lathe::context* at, const char* path );

	const char* module_asset_path ( lathe::context* at, uint64_t key );

	void module_fill ( lathe::context* at, lathe::entity which, int32_t type, int32_t field_offset, const void* bytes, int32_t size );

	const void* module_filled ( lathe::context* at, uint32_t slot, uint32_t generation, int32_t* size );

	int32_t module_osc_ask ( lathe::context* at, const lathe::osc_request* request );

	void module_sound_look ( lathe::context* at, lathe::sound_facts* facts );

	void module_bus_look ( lathe::context* at, const char* bus, lathe::bus_facts* facts );

	int64_t module_part_ask ( lathe::context* at, const char* name, lathe::part_verb verb );

	uint32_t module_asset_ask ( lathe::context* at, uint64_t key, lathe::asset_verb verb );

	const uint8_t* module_asset_read ( lathe::context* at, uint64_t key, int64_t* size );

	void module_told ( world::type_registry& types, const lathe::type_info& info, int32_t id );

	void module_choices ( const char* words, stock::list < stock::text >& out );

	void module_labels ( world::type_record& record );

	const void* module_rows_look ( lathe::context* at, int32_t type, int32_t* count );

	int32_t module_rows_find ( lathe::context* at, int32_t type, const char* key );

	const char* module_rows_key ( lathe::context* at, int32_t type, int32_t index );

	int32_t module_rows_any ( lathe::context* at, uint32_t key, int32_t* type, const char** table );

	bool module_rows_read ( lathe::context* at, int32_t type, int32_t index, const char* field, lathe::row_value* out );

	int32_t module_rows_held ( lathe::context* at, int32_t type, uint64_t file );

	void module_sound_ask ( lathe::context* at, const lathe::sound_request* request );

	void module_online_ask ( lathe::context* at, const lathe::online_request* request );

	const char* module_online_code ( lathe::context* at );

	int32_t module_online_listings ( lathe::context* at, const lathe::listing** out );

	bool module_online_speaking ( lathe::context* at, int32_t slot );

	bool module_save_ask ( lathe::context* at, lathe::save_act act, const char* slot, const char* title, int32_t* number, lathe::save_facts* out );

	bool module_choice_ask ( lathe::context* at, lathe::choice_act act, const char* name, double* number, const char** words );

	bool module_photo_ask ( lathe::context* at, const lathe::photo_request* request, lathe::photo_facts* out );

	bool module_web_ask ( lathe::context* at, lathe::web_act act, int32_t* number, const lathe::web_request* request, lathe::web_answer* out );

	void module_control_context ( lathe::context* at, const char* name, bool on );

	bool module_control_read ( lathe::context* at, const char* action, int32_t player, lathe::control* out );

	void module_control_shake ( lathe::context* at, const lathe::pad_shake* one );

	bool module_control_down ( lathe::context* at, const char* name, bool mouse );

	bool module_control_pad ( lathe::context* at, int32_t pad, lathe::pad_look* out );

	void module_control_light ( lathe::context* at, const lathe::vector3* color, int32_t pad );

	void module_control_trigger ( lathe::context* at, const lathe::pad_trigger* one );

	void module_control_force ( lathe::context* at, const lathe::pad_force* one );

	void module_control_phone ( lathe::context* at, uint32_t which, lathe::phone_look* out );

	int32_t module_control_seat ( lathe::context* at, int32_t player, bool leave );

	void module_control_screen ( lathe::context* at, lathe::screen_look* out );

	bool module_seat_ask ( lathe::context* at, const lathe::seat_request* request );

	void module_replay_mark ( lathe::context* at, const char* name, float before, float after );

	void module_report_say ( lathe::context* at, lathe::report_level level, const char* words, const lathe::report_value* given, int32_t count );

	void module_report_check ( lathe::context* at, const lathe::report_spot* where, const lathe::report_value* given, int32_t count );

	void module_report_give ( lathe::context* at, module_report& one );

	bool module_sketch_on ( lathe::context* at, const char* name );

	void module_sketch_add ( lathe::context* at, const lathe::sketch_shape* one, const lathe::report_value* given, int32_t count );

	int32_t module_microphone_ask ( lathe::context* at, const lathe::microphone_request* request, lathe::microphone_facts* facts );

	bool module_ui_add ( lathe::context* at, const lathe::ui_item* item, lathe::ui_result* out );

	void module_ui_set ( lathe::context* at, lathe::ui_property what, const float* values, int32_t count );

	bool module_ui_press ( lathe::context* at, const char* action );

	bool module_ui_style ( lathe::context* at, const char* name );

	int32_t module_ui_stack ( lathe::context* at, lathe::ui_verb verb, const char* name );

	const char* module_ui_say ( lathe::context* at, const char* key, const lathe::ui_argument* given, int32_t given_count, bool counted, int64_t amount );

	const char* module_ui_language ( lathe::context* at, const char* wanted );

	const char* module_ui_case ( lathe::context* at, const char* words, bool capitals );

	const char* module_ui_prompt ( lathe::context* at, const char* action, int32_t* device );

	bool module_ui_find ( lathe::context* at, const lathe::ui_spot_ask* ask, lathe::ui_spot* out );

	void module_ui_page ( lathe::context* at, const lathe::ui_page_ask* ask, lathe::ui_page_told* out );

	int32_t module_ui_order ( lathe::context* at, const char* a, const char* b );

	float module_sine ( float value );

	float module_cosine ( float value );

	float module_arc_tangent ( float y, float x );

	int32_t module_probe_find ( lathe::context* at, const lathe::probe* what, lathe::hit* hits, lathe::passage* passages, int32_t most );

	void module_probe_many ( lathe::context* at, const lathe::probe* list, int32_t count, lathe::hit* hits );

	void module_random_start ( lathe::context* at, const lathe::entity* one, lathe::random_stream* out );

	bool module_ray_cast_parts ( lathe::context* at, const lathe::part_ray* ray, lathe::part_hit* out );
	void module_ways_ask ( lathe::context* at, const lathe::way_ask* list, int32_t count, lathe::way_found* out, lathe::vector3* corners, int32_t most );

	uint32_t module_tile_at ( lathe::context* at, const lathe::entity* map, int32_t x, int32_t y );

	bool module_tile_cell ( lathe::context* at, const lathe::entity* map, const float* point, int32_t* cell );

	bool module_tile_middle ( lathe::context* at, const lathe::entity* map, int32_t x, int32_t y, float* point );

	world::entity module_entity ( lathe::entity which );

	lathe::entity module_entity ( world::entity which );

}