#pragma once

#include "basics.h"
#include "placement.h"
#include "input.h"
#include "assets.h"
#include "graphics.h"
#include "sound.h"
#include "physics.h"
#include "navigation.h"
#include "network.h"
#include "saves.h"
#include "devices.h"
#include "ui.h"
#include "report.h"
#include "sketch.h"
#include "registry.h"
#include "importing.h"
#include "checking.h"
#include "desk.h"

namespace lathe {

	struct trial_info;

	struct engine {

		uint32_t version = LATHE_SDK_VERSION;
		int32_t ( *type_add ) ( registry* into, const type_info* info ) = nullptr;
		int32_t ( *type_find ) ( registry* into, const char* name ) = nullptr;
		int32_t ( *system_add ) ( registry* into, const system_info* info ) = nullptr;
		bool ( *chunk_next ) ( context* at, int32_t query, int32_t* walk, chunk_view* out ) = nullptr;
		void* ( *resource ) ( context* at, int32_t type, bool write ) = nullptr;
		entity ( *create ) ( context* at, const int32_t* types, int32_t count ) = nullptr;
		void ( *destroy ) ( context* at, entity which ) = nullptr;
		void ( *add ) ( context* at, entity which, int32_t type, const void* bytes, int32_t size ) = nullptr;
		void ( *remove ) ( context* at, entity which, int32_t type ) = nullptr;
		void ( *set ) ( context* at, entity which, int32_t type, const void* bytes, int32_t size ) = nullptr;
		void ( *emit ) ( context* at, int32_t type, const void* bytes, int32_t size ) = nullptr;
		void ( *emit_after ) ( context* at, int32_t type, const void* bytes, int32_t size, double seconds, entity who ) = nullptr;
		void ( *emit_forget ) ( context* at, int32_t type, entity who ) = nullptr;
		const void* ( *events ) ( context* at, int32_t type, int32_t* count ) = nullptr;
		void ( *draw_shape ) ( context* at, const shape* one ) = nullptr;
		void ( *draw_line ) ( context* at, float x0, float y0, float x1, float y1, float width, const float* color ) = nullptr;
		float ( *draw_text ) ( context* at, const char* words, float size, float x, float y, align how, const float* color ) = nullptr;
		void ( *draw_push ) ( context* at, const float* affine ) = nullptr;
		void ( *draw_pop ) ( context* at ) = nullptr;
		void ( *sound_play ) ( context* at, const char* name, float volume, float pitch ) = nullptr;
		float ( *sine ) ( float value ) = nullptr;
		float ( *cosine ) ( float value ) = nullptr;
		float ( *arc_tangent ) ( float y, float x ) = nullptr;
		bool ( *ui_add ) ( context* at, const ui_item* item, ui_result* out ) = nullptr;
		void ( *ui_set ) ( context* at, ui_property what, const float* values, int32_t count ) = nullptr;
		bool ( *ui_press ) ( context* at, const char* action ) = nullptr;
		bool ( *ui_style ) ( context* at, const char* name ) = nullptr;
		int32_t ( *ui_stack ) ( context* at, ui_verb verb, const char* name ) = nullptr;
		const char* ( *ui_say ) ( context* at, const char* key, const ui_argument* given, int32_t given_count, bool counted, int64_t amount ) = nullptr;
		const char* ( *ui_language ) ( context* at, const char* code ) = nullptr;
		const char* ( *ui_case ) ( context* at, const char* words, bool capitals ) = nullptr;
		int32_t ( *ui_order ) ( context* at, const char* a, const char* b ) = nullptr;
		void ( *sound_ask ) ( context* at, const sound_request* request ) = nullptr;
		void ( *random_start ) ( context* at, const entity* one, random_stream* out ) = nullptr;
		void ( *online_ask ) ( context* at, const online_request* request ) = nullptr;
		bool ( *seat_ask ) ( context* at, const seat_request* request ) = nullptr;
		void ( *replay_mark ) ( context* at, const char* name, float before, float after ) = nullptr;
		uint64_t ( *asset_find ) ( context* at, const char* path ) = nullptr;
		const char* ( *asset_path ) ( context* at, uint64_t key ) = nullptr;
		bool ( *ray_cast_parts ) ( context* at, const part_ray* ray, part_hit* out ) = nullptr;
		const char* ( *online_code ) ( context* at ) = nullptr;
		int32_t ( *online_listings ) ( context* at, const listing** out ) = nullptr;
		bool ( *online_speaking ) ( context* at, int32_t slot ) = nullptr;
		bool ( *web_ask ) ( context* at, web_act act, int32_t* number, const web_request* request, web_answer* out ) = nullptr;
		int32_t ( *microphone_ask ) ( context* at, const microphone_request* request, microphone_facts* facts ) = nullptr;
		void ( *sound_look ) ( context* at, sound_facts* facts ) = nullptr;
		void ( *bus_look ) ( context* at, const char* bus, bus_facts* facts ) = nullptr;
		int32_t ( *block_add ) ( registry* into, const block_info* info ) = nullptr;
		int32_t ( *osc_ask ) ( context* at, const osc_request* request ) = nullptr;
		void ( *report_say ) ( context* at, report_level level, const char* words, const report_value* given, int32_t count ) = nullptr;
		void ( *report_check ) ( context* at, const report_spot* where, const report_value* given, int32_t count ) = nullptr;
		bool ( *sketch_on ) ( context* at, const char* name ) = nullptr;
		void ( *sketch_add ) ( context* at, const sketch_shape* one, const report_value* given, int32_t count ) = nullptr;
		int32_t ( *probe_find ) ( context* at, const probe* what, hit* hits, passage* passages, int32_t most ) = nullptr;
		void ( *probe_many ) ( context* at, const probe* list, int32_t count, hit* hits ) = nullptr;
		uint32_t ( *asset_ask ) ( context* at, uint64_t key, asset_verb verb ) = nullptr;
		const uint8_t* ( *asset_read ) ( context* at, uint64_t key, int64_t* size ) = nullptr;
		const void* ( *rows_look ) ( context* at, int32_t type, int32_t* count ) = nullptr;
		int32_t ( *rows_find ) ( context* at, int32_t type, const char* key ) = nullptr;
		const char* ( *rows_key ) ( context* at, int32_t type, int32_t index ) = nullptr;
		int32_t ( *rows_held ) ( context* at, int32_t type, uint64_t file ) = nullptr;
		int32_t ( *importer_add ) ( registry* into, const importer_info* info ) = nullptr;
		int32_t ( *check_add ) ( registry* into, const check_info* info ) = nullptr;
		int32_t ( *errand_add ) ( registry* into, const errand_info* info ) = nullptr;
		int32_t ( *trial_add ) ( registry* into, const trial_info* info ) = nullptr;

		int64_t ( *part_ask ) ( context* at, const char* name, part_verb verb ) = nullptr;
		entity ( *place ) ( context* at, const char* pattern, const pattern_spot* where ) = nullptr;
		void ( *turn ) ( context* at, entity which, bool on ) = nullptr;
		void ( *attach ) ( context* at, entity child, entity parent, bool stay ) = nullptr;
		void ( *family_look ) ( context* at, entity which, family_facts* facts ) = nullptr;
		void ( *family_place ) ( context* at, entity which, placed* out ) = nullptr;
		int32_t ( *tag_find ) ( context* at, const char* name ) = nullptr;
		bool ( *tag_has ) ( context* at, entity which, int32_t tag ) = nullptr;
		bool ( *tag_next ) ( context* at, int32_t tag, int32_t* walk, chunk_view* out ) = nullptr;
		const void* ( *kept_look ) ( context* at, const void* handle, int32_t* size ) = nullptr;
		void* ( *kept_room ) ( context* at, void* handle, int32_t size ) = nullptr;
		bool ( *open_scene ) ( context* at, const char* scene ) = nullptr;
		bool ( *scene_ask ) ( context* at, scene_act act, const char* scene, int32_t a_tick, scene_state* state ) = nullptr;
		bool ( *save_ask ) ( context* at, save_act act, const char* slot, const char* title, int32_t* number, save_facts* out ) = nullptr;
		bool ( *choice_ask ) ( context* at, choice_act act, const char* name, double* number, const char** words ) = nullptr;
		bool ( *photo_ask ) ( context* at, const photo_request* request, photo_facts* out ) = nullptr;

		void ( *control_context ) ( context* at, const char* name, bool on ) = nullptr;
		bool ( *control_read ) ( context* at, const char* action, int32_t player, control* out ) = nullptr;
		void ( *control_shake ) ( context* at, const pad_shake* one ) = nullptr;
		bool ( *control_down ) ( context* at, const char* name, bool mouse ) = nullptr;
		bool ( *control_pad ) ( context* at, int32_t pad, pad_look* out ) = nullptr;
		void ( *control_light ) ( context* at, const vector3* color, int32_t pad ) = nullptr;
		void ( *control_trigger ) ( context* at, const pad_trigger* one ) = nullptr;
		int32_t ( *control_seat ) ( context* at, int32_t player, bool leave ) = nullptr;
		void ( *control_screen ) ( context* at, screen_look* out ) = nullptr;
		void ( *control_force ) ( context* at, const pad_force* one ) = nullptr;
		void ( *control_phone ) ( context* at, uint32_t which, phone_look* out ) = nullptr;
		void ( *fill ) ( context* at, entity which, int32_t type, int32_t field_offset, const void* bytes, int32_t size ) = nullptr;
		const void* ( *filled ) ( context* at, uint32_t slot, uint32_t generation, int32_t* size ) = nullptr;

		uint32_t ( *tile_at ) ( context* at, const entity* map, int32_t x, int32_t y ) = nullptr;
		bool ( *tile_cell ) ( context* at, const entity* map, const float* point, int32_t* cell ) = nullptr;
		bool ( *tile_middle ) ( context* at, const entity* map, int32_t x, int32_t y, float* point ) = nullptr;
		int32_t ( *chunk_find ) ( context* at, int32_t query, entity which, chunk_view* out ) = nullptr;
		void ( *ways_ask ) ( context* at, const way_ask* list, int32_t count, way_found* out, vector3* corners, int32_t most ) = nullptr;
		int32_t ( *rows_any ) ( context* at, uint32_t key, int32_t* type, const char** table ) = nullptr;
		bool ( *rows_read ) ( context* at, int32_t type, int32_t index, const char* field, row_value* out ) = nullptr;

		const char* ( *ui_prompt ) ( context* at, const char* action, int32_t* device ) = nullptr;
		bool ( *ui_find ) ( context* at, const ui_spot_ask* ask, ui_spot* out ) = nullptr;
		void ( *ui_page ) ( context* at, const ui_page_ask* ask, ui_page_told* out ) = nullptr;

	};

}