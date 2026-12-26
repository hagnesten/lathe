#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/materials/materials.h"
#include "models/mtlx/documents/documents.h"
#include "models/mtlx/networks/networks.h"
#include "models/mtlx/steps/steps.h"
#include "models/wires/files/files.h"

#define MTLX_LOOKS_MOST 1024
#define MTLX_COLUMN 260.0f
#define MTLX_ROW 180.0f
#define MTLX_NITS 1000.0f
#define MTLX_SHADERS 5

namespace models {

	struct mtlx_look {

		stock::text name;
		material made;
		wire_graph graph;
		stock::list < stock::text > notes;
		stock::list < stock::text > pictures;
		stock::text why;

	};

	struct mtlx_finish {

		mtlx_value color;
		mtlx_value opacity;
		mtlx_value metal;
		mtlx_value rough;
		mtlx_value bump;
		mtlx_value glow;
		mtlx_value shade;
		mtlx_value coat;
		mtlx_value coat_rough;
		mtlx_value cloth;
		mtlx_value cloth_rough;
		mtlx_value through;
		mtlx_value soft;
		mtlx_value soft_depth;
		mtlx_value stretch;
		mtlx_value stretch_turn;
		mtlx_value glass;
		mtlx_value bend;
		mtlx_value thick;
		float cutout = 0.0f;
		bool see_through = false;

	};

	struct mtlx_finish_row {

		const char* name = nullptr;
		const mtlx_value* value = nullptr;
		int32_t count = 1;
		bool wired = true;

	};

	typedef void ( *mtlx_shader ) ( const mtlx_call& at, mtlx_finish& out );

	struct mtlx_shader_row {

		const char* kind = nullptr;
		mtlx_shader run = nullptr;

	};

	extern const mtlx_shader_row mtlx_shader_rows [ MTLX_SHADERS ];

	void mtlx_looks ( const mtlx_document& from, stock::list < mtlx_look >& out );

	void mtlx_look_make ( const mtlx_document& from, const mtlx_input& surface, mtlx_look& out );

	const mtlx_node* mtlx_shader_find ( mtlx_weave& weave, const mtlx_input& from, int32_t& frame );

	mtlx_finish mtlx_plain_finish ( );

	void mtlx_tint ( const mtlx_call& at, mtlx_finish& out, const mtlx_value& amount, const mtlx_value& color );

	void mtlx_soften ( const mtlx_call& at, mtlx_finish& out, const mtlx_value& amount, const mtlx_value& color, const mtlx_value& reach, bool thin );

	void mtlx_open ( mtlx_finish& out, float edge );

	void mtlx_standard ( const mtlx_call& at, mtlx_finish& out );

	void mtlx_open_surface ( const mtlx_call& at, mtlx_finish& out );

	void mtlx_shared ( const mtlx_call& at, mtlx_finish& out );

	void mtlx_preview ( const mtlx_call& at, mtlx_finish& out );

	void mtlx_unlit ( const mtlx_call& at, mtlx_finish& out );

	void mtlx_field ( material& into, const char* name, const mtlx_value& value );

	mtlx_value mtlx_shown ( const mtlx_value& light );

	void mtlx_picture_field ( material& into, const char* name, const stock::text& path );

	bool mtlx_direct ( const mtlx_weave& weave, const mtlx_value& of, const char* kind, stock::text& picture, float& strength );

	void mtlx_settle_glow ( mtlx_finish& finish, material& into );

	void mtlx_finish_write ( mtlx_weave& weave, mtlx_finish& finish, mtlx_look& out );

	void mtlx_arrange ( wire_graph& graph, uint64_t surface );

}