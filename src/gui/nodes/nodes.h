#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "fonts/file/face/face.h"
#include "graphics/canvas/canvas.h"
#include "gui/style/style.h"
#include "gui/skins/skins.h"
#include "gui/input/input.h"

#define NODES_NONE -1
#define NODES_ROOT_ID 0x4C41544845475549ull
#define NODES_FACE 1u
#define NODES_ICON_FACE 2u
#define NODES_FAR 1.0e9f
#define NODES_GLOW_SECONDS 0.12
#define NODES_PRESS_SECONDS 0.06
#define NODES_GLOW_STEP_MOST 0.1

namespace gui {

	enum class node_kind : uint8_t {

		BOX,
		TEXT,
		BUTTON,
		SELECTABLE,
		FIELD,
		VIEWPORT,
		SLIDER,
		TAB,
		GRIP,
		MENU_ITEM,
		ICON,
		TILE,
		PICTURE,
		CHECK,
		SWATCH,
		CHOICE,
		PROGRESS

	};

	enum class glyph : uint8_t {

		FOLDER,
		FILE,
		SCENE,
		CODE,
		PICTURE,
		SOUND,
		GAME,
		LIST,
		REPLAY,
		PLAY,
		PAUSE,
		STOP,
		STEP,
		SHIP,
		ADD,
		UNDO,
		REDO,
		REMOVE,
		SEARCH,
		HIERARCHY,
		INSPECTOR,
		CONSOLE,
		CONTENT,
		KEYS,
		CAMERA,
		BOX,
		CIRCLE,
		DOWN,
		RIGHT,
		CLOSE,
		RECORD,
		SETTINGS,
		ENTITY,
		CHECK,
		WARNING,
		SAVE,
		ZOOM,
		LOGO,
		LIGHT,
		SPHERE,
		MOVE,
		TURN,
		SIZE,
		MINIMIZE,
		MAXIMIZE,
		RESTORE,
		CLOSE_WINDOW,
		BLANK,
		RENAME,
		PLANE,
		CYLINDER,
		CONE,
		CAPSULE,
		TORUS,
		ZOOM_OUT,
		MOON,
		SOURCE,
		HEADER,
		SHADER,
		TEXT_FILE,
		RULER,
		BRUSH,
		ERASER,
		BUCKET,
		PIN,
		ERROR,
		INFO,
		BRANCH,
		CHART,
		EYE,
		HIDDEN,
		LOCK,
		LAYERS,
		CURVE,
		NETWORK,
		SPEECH,
		LINK,
		AXES,
		MAGNET,
		SIDES,
		DROPPER,
		WHEELS,
		TAKE,
		SCATTER,
		COLUMNS,
		TREE,
		GLOBE,
		BONE,
		PERSON,
		RAGDOLL,
		MACHINE,
		SHIRT,
		SKIN,
		WEIGHT,
		ROUTE,
		STANCE,
		BRACES,
		BRING,
		SEND,
		LEGS,
		FOOT,
		REACH,
		SWAY,
		JOINT,
		TARGET,
		GRAIN,
		VOXEL,
		OUTLINE,
		SHAPES,
		PEN,
		FLATTEN,
		ORBIT,
		DEPTH,
		FRONT,
		BACK,
		PLACEHOLDER,
		LASSO,
		HAIR,
		FILM,
		BED,
		NAVMESH,
		FLAME,
		STAMP,
		UNPACK,
		COPIES,
		FALL,
		WALK,
		THROW,
		WIND,
		FENCE,
		CONVEYOR,
		ROPE,
		CLOTH,
		JELLY,
		DROP,
		SHOVE,
		EQUAL,
		HILLS,
		CRACK,
		ROBOT,
		CAR,
		MERGE,
		FOLLOW,
		GROUP,
		SPLIT,
		POWER,
		HOME,
		SHARE,
		REFUSE,
		STAR,
		TEMPLATE,
		SCAN,
		VAULT,
		NODES,
		MATERIAL,
		COMMIT,
		CLOUD,
		PULL,
		PUSH,
		LEAVE,
		PULSE,
		FLAG,
		BOLT,
		QUESTION,
		SHOTS,
		LETTERS,
		SORT,
		POPOUT,
		DOCK,
		HAMMER,
		KEYFRAME,
		PHONE,
		SPRITE,
		MIXER,
		SKY,
		DAY,
		AIR,
		FOG,
		MIST,
		SURROUND,
		DECAL,
		ZONE,
		ROUNDED,
		TRIANGLE,
		HEXAGON,
		HINGE,
		SLIDE,
		SPRING,
		WHEEL,
		LADDER,
		WATER,
		ONE_WAY,
		FLOOD,
		ROOM,
		FIXED,
		BALL,
		DISTANCE,
		RUB,
		TILES,
		FRAMES,
		ASPECT,
		POINTS,
		TABLE

	};

	typedef void ( *viewport_draw ) ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	enum class node_axis : uint8_t {

		ROW,
		COLUMN

	};

	enum class node_align : uint8_t {

		START,
		CENTER,
		END,
		STRETCH

	};

	struct node {

		uint64_t id = 0;
		int32_t parent = NODES_NONE;
		int32_t first = NODES_NONE;
		int32_t last = NODES_NONE;
		int32_t next = NODES_NONE;
		node_kind kind = node_kind::BOX;
		node_axis axis = node_axis::COLUMN;
		node_align align = node_align::STRETCH;
		float want_width = 0.0f;
		float want_height = 0.0f;
		float grow = 0.0f;
		float padding = 0.0f;
		float inset = 0.0f;
		float gap = 0.0f;
		tone fill = tone::NONE;
		tone ink = tone::TEXT;
		float radius = 0.0f;
		float text_size = 16.0f;
		stock::text words;
		stock::text hint;
		float measured_width = 0.0f;
		float measured_height = 0.0f;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		bool hovered = false;
		bool pressed = false;
		bool selected = false;
		bool focused = false;
		int32_t caret = 0;
		float amount = 0.0f;
		viewport_draw draw = nullptr;
		void* given = nullptr;
		bool scrolls = false;
		float scroll = 0.0f;
		float content = 0.0f;
		float clip_x = -NODES_FAR;
		float clip_y = -NODES_FAR;
		float clip_right = NODES_FAR;
		float clip_bottom = NODES_FAR;
		bool placed = false;
		float place_x = 0.0f;
		float place_y = 0.0f;
		bool blocks = false;
		bool outlined = false;
		float shrink = 0.0f;
		bool cut_start = false;
		bool cut_middle = false;
		bool numeric = false;
		bool cut_end = false;
		bool wraps = false;
		float cell_width = 0.0f;
		float cell_height = 0.0f;
		float last_width = 0.0f;
		glyph shape = glyph::FILE;
		bool iconic = false;
		bool icon_only = false;
		tone icon_ink = tone::NONE;
		bool flat = false;
		int32_t fold = -1;
		float fold_at = 0.0f;
		float color [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		stock::text tip;
		float glow = 0.0f;
		float press_glow = 0.0f;
		tone hover_fill = tone::NONE;
		tone hover_ink = tone::NONE;
		bool square = false;
		float icon_size = 0.0f;
		bool bar_room = false;
		bool tinted = false;
		bool inked = false;
		int32_t anchor = -1;
		bool left_inset = false;
		bool top_rounded = false;
		bool across = false;
		bool rooted = false;
		bool anchored = false;
		float anchor_x = 0.0f;
		float anchor_y = 0.0f;
		float anchor_dx = 0.0f;
		float anchor_dy = 0.0f;
		bool stretch_x = false;
		bool stretch_y = false;
		bool bleed = false;
		int32_t columns = 0;
		int32_t skin = SKINS_NONE;
		const fonts::face* font = nullptr;
		uint32_t face = 0;
		bool disabled = false;
		bool steerable = false;
		bool navigated = false;
		bool leads = false;
		bool ruled = false;
		int32_t flag = 0;
		float slide = 0.0f;
		bool flows = false;
		bool worded = false;
		bool leftward = false;
		bool glued = false;
		bool styled = false;
		bool underlined = false;
		float under = 0.0f;
		int32_t spaces = 0;
		int32_t breaks = 0;
		int32_t link = -1;

	};

	struct node_glow {

		uint64_t id = 0;
		float hover = 0.0f;
		float press = 0.0f;

	};

	struct block {

		uint64_t id = 0;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	struct phrase_book;

	struct context {

		const theme* look = nullptr;
		phrase_book* phrases = nullptr;
		const fonts::face* font = nullptr;
		uint32_t face = NODES_FACE;
		const fonts::face* icons = nullptr;
		uint32_t icon_face = NODES_ICON_FACE;
		pointer_state pointer;
		keyboard_state keys;
		uint64_t focus = 0;
		stock::text editing;
		int32_t caret = 0;
		int32_t anchor = -1;
		bool field_held = false;
		int32_t field_from = 0;
		float field_from_x = 0.0f;
		float field_slide = 0.0f;
		clipboard_hook clipboard;
		bool was_down = false;
		bool was_right = false;
		float width = 0.0f;
		float height = 0.0f;
		stock::list < node > nodes;
		stock::list < node > previous;
		stock::list < int32_t > open;
		uint64_t active = 0;
		int32_t frame = 0;
		bool wheel_used = false;
		stock::list < block > blocks;
		stock::list < block > areas;
		float drag_from_x = 0.0f;
		double drag_value = 0.0;
		bool dragging = false;
		uint64_t tip_id = 0;
		double tip_since = 0.0;
		stock::text tip_words;
		float tip_x = 0.0f;
		float tip_y = 0.0f;
		uint64_t popup_id = 0;
		float popup_box [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		stock::list < stock::text > popup_options;
		stock::list < stock::text > popup_flags;
		uint64_t popup_done = 0;
		int32_t popup_pick = -1;
		stock::list < node_glow > glows;
		double glow_time = 0.0;
		const stock::list < skin >* skins = nullptr;
		float skin_scale = 1.0f;

	};

	void nodes_begin ( context& ui, const theme& look, const fonts::face* font, float width, float height, const pointer_state& pointer );

	void nodes_end ( context& ui );

	void nodes_glow ( context& ui );

	float nodes_toward ( float from, float to, float step );

	int32_t nodes_add ( context& ui, node_kind kind, const char* key, int32_t index );

	void nodes_push ( context& ui, int32_t at );

	void nodes_pop ( context& ui );

	uint64_t nodes_id ( const context& ui, const char* key, int32_t index );

	const node* nodes_before ( const context& ui, uint64_t id );

	const node* nodes_find ( const context& ui, uint64_t id );

	node& nodes_last ( context& ui );

	bool nodes_press ( context& ui, int32_t at );

	bool nodes_hit ( const pointer_state& pointer, const node& one );

	bool nodes_blocked ( const context& ui, int32_t parent );

	bool nodes_over_block ( const context& ui );

	block nodes_area ( const context& ui, float x, float y );

}