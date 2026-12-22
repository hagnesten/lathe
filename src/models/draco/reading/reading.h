#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/draco/faces/faces.h"
#include "models/draco/order/order.h"
#include "models/draco/values/values.h"

#define DRACO_HEAD 11
#define DRACO_MAJOR 2
#define DRACO_MINOR 2
#define DRACO_METADATA 0x8000
#define DRACO_ATTRIBUTES_MOST 64
#define DRACO_NESTED_MOST 16
#define DRACO_BYTES 0
#define DRACO_WHOLE 1
#define DRACO_QUANTIZED 2
#define DRACO_NORMALS 3
#define DRACO_POSITION 0
#define DRACO_BITS_MOST 30

namespace models {

	enum class draco_type : int32_t {

		NONE,
		INT8,
		UINT8,
		INT16,
		UINT16,
		INT32,
		UINT32,
		INT64,
		UINT64,
		FLOAT32,
		FLOAT64,
		TRUTH

	};

	struct draco_attribute {

		int32_t use = 0;
		draco_type type = draco_type::NONE;
		int32_t parts = 0;
		bool normalized = false;
		int32_t id = 0;
		int32_t coding = DRACO_BYTES;
		int32_t group = 0;
		int32_t bits = 0;
		float range = 0.0f;
		float least [ DRACO_PARTS_MOST ] = { };
		stock::list < int32_t > values;
		stock::list < uint8_t > bytes;

	};

	struct draco_group {

		int32_t part = -1;
		int32_t way = DRACO_DEPTH_FIRST;
		int32_t first = 0;
		int32_t count = 0;
		draco_order order;
		stock::list < int32_t > value_at;

	};

	struct draco_mesh {

		draco_faces faces;
		stock::list < draco_group > groups;
		stock::list < draco_attribute > attributes;

	};

	bool draco_read ( const uint8_t* data, int64_t size, int32_t faces_most, int32_t points_most, draco_mesh& out, stock::text& why );

	bool draco_head ( draco_bytes& in, int32_t& way, stock::text& why );

	bool draco_notes ( draco_bytes& in, int32_t depth );

	bool draco_groups ( draco_bytes& in, bool woven, draco_mesh& out );

	void draco_sort ( draco_mesh& out, draco_group& group, bool woven );

	bool draco_values ( draco_bytes& in, draco_mesh& out, draco_group& group );

	bool draco_whole ( draco_bytes& in, const draco_mesh& mesh, const draco_group& group, draco_attribute& out );

	int32_t draco_type_size ( draco_type type );

	void draco_number ( const draco_mesh& mesh, const draco_attribute& from, int32_t point, double* out );

}