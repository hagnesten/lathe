#pragma once

#include "stock/essentials/integers/integers.h"

#define VULKAN_CALL __stdcall
#define VULKAN_HANDLE( name ) struct name##_object; typedef name##_object* name

#define VULKAN_VERSION( major, minor, patch ) ( ( static_cast < uint32_t > ( major ) << 22 ) | ( static_cast < uint32_t > ( minor ) << 12 ) | static_cast < uint32_t > ( patch ) )
#define VULKAN_VERSION_MAJOR( version ) ( ( static_cast < uint32_t > ( version ) >> 22 ) & 0x7Fu )
#define VULKAN_VERSION_MINOR( version ) ( ( static_cast < uint32_t > ( version ) >> 12 ) & 0x3FFu )
#define VULKAN_VERSION_PATCH( version ) ( static_cast < uint32_t > ( version ) & 0xFFFu )

#define VULKAN_SUCCESS 0
#define VULKAN_NOT_READY 1
#define VULKAN_TIMEOUT 2
#define VULKAN_INCOMPLETE 5
#define VULKAN_SUBOPTIMAL 1000001003
#define VULKAN_PIPELINE_COMPILE_REQUIRED 1000297000
#define VULKAN_ERROR_OUT_OF_HOST_MEMORY ( -1 )
#define VULKAN_ERROR_OUT_OF_DEVICE_MEMORY ( -2 )
#define VULKAN_ERROR_INITIALIZATION_FAILED ( -3 )
#define VULKAN_ERROR_DEVICE_LOST ( -4 )
#define VULKAN_ERROR_MEMORY_MAP_FAILED ( -5 )
#define VULKAN_ERROR_LAYER_NOT_PRESENT ( -6 )
#define VULKAN_ERROR_EXTENSION_NOT_PRESENT ( -7 )
#define VULKAN_ERROR_FEATURE_NOT_PRESENT ( -8 )
#define VULKAN_ERROR_INCOMPATIBLE_DRIVER ( -9 )
#define VULKAN_ERROR_TOO_MANY_OBJECTS ( -10 )
#define VULKAN_ERROR_FORMAT_NOT_SUPPORTED ( -11 )
#define VULKAN_ERROR_FRAGMENTED_POOL ( -12 )
#define VULKAN_ERROR_UNKNOWN ( -13 )
#define VULKAN_ERROR_SURFACE_LOST ( -1000000000 )
#define VULKAN_ERROR_NATIVE_WINDOW_IN_USE ( -1000000001 )
#define VULKAN_ERROR_OUT_OF_DATE ( -1000001004 )
#define VULKAN_ERROR_OUT_OF_POOL_MEMORY ( -1000069000 )
#define VULKAN_ERROR_FRAGMENTATION ( -1000161000 )
#define VULKAN_ERROR_FULL_SCREEN_LOST ( -1000255000 )

#define VULKAN_STRUCTURE_APPLICATION_INFO 0u
#define VULKAN_STRUCTURE_INSTANCE_CREATE_INFO 1u
#define VULKAN_STRUCTURE_DEVICE_QUEUE_CREATE_INFO 2u
#define VULKAN_STRUCTURE_DEVICE_CREATE_INFO 3u
#define VULKAN_STRUCTURE_MEMORY_ALLOCATE_INFO 5u
#define VULKAN_STRUCTURE_MAPPED_MEMORY_RANGE 6u
#define VULKAN_STRUCTURE_FENCE_CREATE_INFO 8u
#define VULKAN_STRUCTURE_SEMAPHORE_CREATE_INFO 9u
#define VULKAN_STRUCTURE_QUERY_POOL_CREATE_INFO 11u
#define VULKAN_STRUCTURE_BUFFER_CREATE_INFO 12u
#define VULKAN_STRUCTURE_IMAGE_CREATE_INFO 14u
#define VULKAN_STRUCTURE_IMAGE_VIEW_CREATE_INFO 15u
#define VULKAN_STRUCTURE_SHADER_MODULE_CREATE_INFO 16u
#define VULKAN_STRUCTURE_PIPELINE_CACHE_CREATE_INFO 17u
#define VULKAN_STRUCTURE_PIPELINE_SHADER_STAGE_CREATE_INFO 18u
#define VULKAN_STRUCTURE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO 19u
#define VULKAN_STRUCTURE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO 20u
#define VULKAN_STRUCTURE_PIPELINE_VIEWPORT_STATE_CREATE_INFO 22u
#define VULKAN_STRUCTURE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO 23u
#define VULKAN_STRUCTURE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO 24u
#define VULKAN_STRUCTURE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO 25u
#define VULKAN_STRUCTURE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO 26u
#define VULKAN_STRUCTURE_PIPELINE_DYNAMIC_STATE_CREATE_INFO 27u
#define VULKAN_STRUCTURE_GRAPHICS_PIPELINE_CREATE_INFO 28u
#define VULKAN_STRUCTURE_COMPUTE_PIPELINE_CREATE_INFO 29u
#define VULKAN_STRUCTURE_PIPELINE_LAYOUT_CREATE_INFO 30u
#define VULKAN_STRUCTURE_SAMPLER_CREATE_INFO 31u
#define VULKAN_STRUCTURE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO 32u
#define VULKAN_STRUCTURE_DESCRIPTOR_POOL_CREATE_INFO 33u
#define VULKAN_STRUCTURE_DESCRIPTOR_SET_ALLOCATE_INFO 34u
#define VULKAN_STRUCTURE_WRITE_DESCRIPTOR_SET 35u
#define VULKAN_STRUCTURE_MEMORY_ALLOCATE_FLAGS_INFO 1000060000u
#define VULKAN_STRUCTURE_RAY_BUILD_INFO 1000150000u
#define VULKAN_STRUCTURE_RAY_ADDRESS_INFO 1000150002u
#define VULKAN_STRUCTURE_RAY_ITEMS 1000150004u
#define VULKAN_STRUCTURE_RAY_TRIANGLES 1000150005u
#define VULKAN_STRUCTURE_RAY_GEOMETRY 1000150006u
#define VULKAN_STRUCTURE_RAY_WRITE 1000150007u
#define VULKAN_STRUCTURE_RAY_STRUCTURE_FEATURES 1000150013u
#define VULKAN_STRUCTURE_RAY_CREATE_INFO 1000150017u
#define VULKAN_STRUCTURE_RAY_BUILD_SIZES 1000150020u
#define VULKAN_STRUCTURE_BUFFER_ADDRESS_INFO 1000244001u
#define VULKAN_STRUCTURE_RAY_QUERY_FEATURES 1000348013u
#define VULKAN_STRUCTURE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO 1000161000u
#define VULKAN_LAYOUT_CHANGED_AFTER_BIND 0x2u
#define VULKAN_BINDING_CHANGED_AFTER_BIND 0x1u
#define VULKAN_BINDING_UNUSED_CHANGED_WHILE_PENDING 0x2u
#define VULKAN_BINDING_PARTLY_BOUND 0x4u
#define VULKAN_STRUCTURE_COMMAND_POOL_CREATE_INFO 39u
#define VULKAN_STRUCTURE_COMMAND_BUFFER_ALLOCATE_INFO 40u
#define VULKAN_STRUCTURE_COMMAND_BUFFER_BEGIN_INFO 42u
#define VULKAN_STRUCTURE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES 49u
#define VULKAN_STRUCTURE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES 51u
#define VULKAN_STRUCTURE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES 53u
#define VULKAN_STRUCTURE_SWAPCHAIN_CREATE_INFO 1000001000u
#define VULKAN_STRUCTURE_PRESENT_INFO 1000001001u
#define VULKAN_STRUCTURE_WIN32_SURFACE_CREATE_INFO 1000009000u
#define VULKAN_STRUCTURE_RENDERING_INFO 1000044000u
#define VULKAN_STRUCTURE_RENDERING_ATTACHMENT_INFO 1000044001u
#define VULKAN_STRUCTURE_PIPELINE_RENDERING_CREATE_INFO 1000044002u
#define VULKAN_STRUCTURE_PHYSICAL_DEVICE_FEATURES_2 1000059000u
#define VULKAN_STRUCTURE_PHYSICAL_DEVICE_PROPERTIES_2 1000059001u
#define VULKAN_STRUCTURE_MEMORY_BARRIER_2 1000314000u
#define VULKAN_STRUCTURE_HDR_METADATA 1000105000u
#define VULKAN_STRUCTURE_DEBUG_UTILS_OBJECT_NAME_INFO 1000128000u
#define VULKAN_STRUCTURE_DEBUG_UTILS_LABEL 1000128002u
#define VULKAN_STRUCTURE_PIPELINE_FEEDBACK_CREATE_INFO 1000192000u
#define VULKAN_STRUCTURE_SEMAPHORE_TYPE_CREATE_INFO 1000207002u
#define VULKAN_STRUCTURE_SEMAPHORE_WAIT_INFO 1000207004u
#define VULKAN_STRUCTURE_BUFFER_MEMORY_BARRIER_2 1000314001u
#define VULKAN_STRUCTURE_IMAGE_MEMORY_BARRIER_2 1000314002u
#define VULKAN_STRUCTURE_DEPENDENCY_INFO 1000314003u
#define VULKAN_STRUCTURE_SUBMIT_INFO_2 1000314004u
#define VULKAN_STRUCTURE_SEMAPHORE_SUBMIT_INFO 1000314005u
#define VULKAN_STRUCTURE_COMMAND_BUFFER_SUBMIT_INFO 1000314006u

#define VULKAN_OBJECT_INSTANCE 1u
#define VULKAN_OBJECT_PHYSICAL_DEVICE 2u
#define VULKAN_OBJECT_DEVICE 3u
#define VULKAN_OBJECT_QUEUE 4u
#define VULKAN_OBJECT_SEMAPHORE 5u
#define VULKAN_OBJECT_COMMAND_BUFFER 6u
#define VULKAN_OBJECT_DEVICE_MEMORY 8u
#define VULKAN_OBJECT_BUFFER 9u
#define VULKAN_OBJECT_IMAGE 10u
#define VULKAN_OBJECT_QUERY_POOL 12u
#define VULKAN_OBJECT_IMAGE_VIEW 14u
#define VULKAN_OBJECT_SHADER_MODULE 15u
#define VULKAN_OBJECT_PIPELINE_CACHE 16u
#define VULKAN_OBJECT_PIPELINE_LAYOUT 17u
#define VULKAN_OBJECT_PIPELINE 19u
#define VULKAN_OBJECT_DESCRIPTOR_SET_LAYOUT 20u
#define VULKAN_OBJECT_SAMPLER 21u
#define VULKAN_OBJECT_DESCRIPTOR_POOL 22u
#define VULKAN_OBJECT_DESCRIPTOR_SET 23u
#define VULKAN_OBJECT_COMMAND_POOL 25u
#define VULKAN_OBJECT_SURFACE 1000000000u
#define VULKAN_OBJECT_SWAPCHAIN 1000001000u

#define VULKAN_DEVICE_TYPE_OTHER 0u
#define VULKAN_DEVICE_TYPE_INTEGRATED 1u
#define VULKAN_DEVICE_TYPE_DISCRETE 2u
#define VULKAN_DEVICE_TYPE_VIRTUAL 3u
#define VULKAN_DEVICE_TYPE_PROCESSOR 4u

#define VULKAN_QUEUE_GRAPHICS 0x1u
#define VULKAN_QUEUE_COMPUTE 0x2u
#define VULKAN_QUEUE_TRANSFER 0x4u

#define VULKAN_MEMORY_DEVICE_LOCAL 0x1u
#define VULKAN_MEMORY_HOST_VISIBLE 0x2u
#define VULKAN_MEMORY_HOST_COHERENT 0x4u
#define VULKAN_MEMORY_HOST_CACHED 0x8u
#define VULKAN_MEMORY_LAZILY_ALLOCATED 0x10u
#define VULKAN_MEMORY_PROTECTED 0x20u
#define VULKAN_HEAP_DEVICE_LOCAL 0x1u
#define VULKAN_MEMORY_TYPE_MOST 32
#define VULKAN_MEMORY_HEAP_MOST 16

#define VULKAN_FORMAT_UNDEFINED 0u
#define VULKAN_FORMAT_R8_UNORM 9u
#define VULKAN_FORMAT_R8_SNORM 10u
#define VULKAN_FORMAT_R8_UINT 13u
#define VULKAN_FORMAT_R8_SINT 14u
#define VULKAN_FORMAT_R8G8_UNORM 16u
#define VULKAN_FORMAT_R8G8_SNORM 17u
#define VULKAN_FORMAT_R8G8_UINT 20u
#define VULKAN_FORMAT_R8G8_SINT 21u
#define VULKAN_FORMAT_R8G8B8A8_UNORM 37u
#define VULKAN_FORMAT_R8G8B8A8_SNORM 38u
#define VULKAN_FORMAT_R8G8B8A8_UINT 41u
#define VULKAN_FORMAT_R8G8B8A8_SINT 42u
#define VULKAN_FORMAT_R8G8B8A8_SRGB 43u
#define VULKAN_FORMAT_B8G8R8A8_UNORM 44u
#define VULKAN_FORMAT_B8G8R8A8_SRGB 50u
#define VULKAN_FORMAT_A2B10G10R10_UNORM 64u
#define VULKAN_FORMAT_A2B10G10R10_UINT 68u
#define VULKAN_FORMAT_R16_UNORM 70u
#define VULKAN_FORMAT_R16_SNORM 71u
#define VULKAN_FORMAT_R16_UINT 74u
#define VULKAN_FORMAT_R16_SINT 75u
#define VULKAN_FORMAT_R16_SFLOAT 76u
#define VULKAN_FORMAT_R16G16_UNORM 77u
#define VULKAN_FORMAT_R16G16_SNORM 78u
#define VULKAN_FORMAT_R16G16_UINT 81u
#define VULKAN_FORMAT_R16G16_SINT 82u
#define VULKAN_FORMAT_R16G16_SFLOAT 83u
#define VULKAN_FORMAT_R16G16B16A16_UNORM 91u
#define VULKAN_FORMAT_R16G16B16A16_SNORM 92u
#define VULKAN_FORMAT_R16G16B16A16_UINT 95u
#define VULKAN_FORMAT_R16G16B16A16_SINT 96u
#define VULKAN_FORMAT_R16G16B16A16_SFLOAT 97u
#define VULKAN_FORMAT_R32_UINT 98u
#define VULKAN_FORMAT_R32_SINT 99u
#define VULKAN_FORMAT_R32_SFLOAT 100u
#define VULKAN_FORMAT_R32G32_UINT 101u
#define VULKAN_FORMAT_R32G32_SINT 102u
#define VULKAN_FORMAT_R32G32_SFLOAT 103u
#define VULKAN_FORMAT_R32G32B32_UINT 104u
#define VULKAN_FORMAT_R32G32B32_SINT 105u
#define VULKAN_FORMAT_R32G32B32_SFLOAT 106u
#define VULKAN_FORMAT_R32G32B32A32_UINT 107u
#define VULKAN_FORMAT_R32G32B32A32_SINT 108u
#define VULKAN_FORMAT_R32G32B32A32_SFLOAT 109u
#define VULKAN_FORMAT_B10G11R11_UFLOAT 122u
#define VULKAN_FORMAT_E5B9G9R9_UFLOAT 123u
#define VULKAN_FORMAT_D16_UNORM 124u
#define VULKAN_FORMAT_D32_SFLOAT 126u
#define VULKAN_FORMAT_D24_UNORM_S8_UINT 129u
#define VULKAN_FORMAT_D32_SFLOAT_S8_UINT 130u
#define VULKAN_FORMAT_BC1_RGBA_UNORM 133u
#define VULKAN_FORMAT_BC1_RGBA_SRGB 134u
#define VULKAN_FORMAT_BC2_UNORM 135u
#define VULKAN_FORMAT_BC2_SRGB 136u
#define VULKAN_FORMAT_BC3_UNORM 137u
#define VULKAN_FORMAT_BC3_SRGB 138u
#define VULKAN_FORMAT_BC4_UNORM 139u
#define VULKAN_FORMAT_BC4_SNORM 140u
#define VULKAN_FORMAT_BC5_UNORM 141u
#define VULKAN_FORMAT_BC5_SNORM 142u
#define VULKAN_FORMAT_BC6H_UFLOAT 143u
#define VULKAN_FORMAT_BC6H_SFLOAT 144u
#define VULKAN_FORMAT_BC7_UNORM 145u
#define VULKAN_FORMAT_BC7_SRGB 146u
#define VULKAN_FORMAT_ETC2_RGB_UNORM 147u
#define VULKAN_FORMAT_ETC2_RGB_SRGB 148u
#define VULKAN_FORMAT_ETC2_RGBA_UNORM 151u
#define VULKAN_FORMAT_ETC2_RGBA_SRGB 152u
#define VULKAN_FORMAT_ASTC_4X4_UNORM 157u
#define VULKAN_FORMAT_ASTC_4X4_SRGB 158u
#define VULKAN_FORMAT_ASTC_5X4_UNORM 159u
#define VULKAN_FORMAT_ASTC_5X4_SRGB 160u
#define VULKAN_FORMAT_ASTC_5X5_UNORM 161u
#define VULKAN_FORMAT_ASTC_5X5_SRGB 162u
#define VULKAN_FORMAT_ASTC_6X5_UNORM 163u
#define VULKAN_FORMAT_ASTC_6X5_SRGB 164u
#define VULKAN_FORMAT_ASTC_6X6_UNORM 165u
#define VULKAN_FORMAT_ASTC_6X6_SRGB 166u
#define VULKAN_FORMAT_ASTC_8X5_UNORM 167u
#define VULKAN_FORMAT_ASTC_8X5_SRGB 168u
#define VULKAN_FORMAT_ASTC_8X6_UNORM 169u
#define VULKAN_FORMAT_ASTC_8X6_SRGB 170u
#define VULKAN_FORMAT_ASTC_8X8_UNORM 171u
#define VULKAN_FORMAT_ASTC_8X8_SRGB 172u
#define VULKAN_FORMAT_ASTC_10X5_UNORM 173u
#define VULKAN_FORMAT_ASTC_10X5_SRGB 174u
#define VULKAN_FORMAT_ASTC_10X6_UNORM 175u
#define VULKAN_FORMAT_ASTC_10X6_SRGB 176u
#define VULKAN_FORMAT_ASTC_10X8_UNORM 177u
#define VULKAN_FORMAT_ASTC_10X8_SRGB 178u
#define VULKAN_FORMAT_ASTC_10X10_UNORM 179u
#define VULKAN_FORMAT_ASTC_10X10_SRGB 180u
#define VULKAN_FORMAT_ASTC_12X10_UNORM 181u
#define VULKAN_FORMAT_ASTC_12X10_SRGB 182u
#define VULKAN_FORMAT_ASTC_12X12_UNORM 183u
#define VULKAN_FORMAT_ASTC_12X12_SRGB 184u

#define VULKAN_FORMAT_FEATURE_SAMPLED 0x1u
#define VULKAN_FORMAT_FEATURE_STORAGE 0x2u
#define VULKAN_FORMAT_FEATURE_VERTEX 0x40u
#define VULKAN_FORMAT_FEATURE_COLOR_TARGET 0x80u
#define VULKAN_FORMAT_FEATURE_BLEND 0x100u
#define VULKAN_FORMAT_FEATURE_DEPTH_TARGET 0x200u
#define VULKAN_FORMAT_FEATURE_STORAGE_ATOMIC 0x4u
#define VULKAN_FORMAT_FEATURE_BLIT_SOURCE 0x400u
#define VULKAN_FORMAT_FEATURE_BLIT_TARGET 0x800u
#define VULKAN_FORMAT_FEATURE_FILTER_LINEAR 0x1000u
#define VULKAN_FORMAT_FEATURE_TRANSFER_SOURCE 0x4000u
#define VULKAN_FORMAT_FEATURE_TRANSFER_TARGET 0x8000u

#define VULKAN_IMAGE_TYPE_1D 0u
#define VULKAN_IMAGE_TYPE_2D 1u
#define VULKAN_IMAGE_TYPE_3D 2u
#define VULKAN_IMAGE_VIEW_2D 1u
#define VULKAN_IMAGE_VIEW_3D 2u
#define VULKAN_IMAGE_VIEW_CUBE 3u
#define VULKAN_IMAGE_VIEW_2D_ARRAY 5u
#define VULKAN_IMAGE_VIEW_CUBE_ARRAY 6u
#define VULKAN_IMAGE_TILING_OPTIMAL 0u
#define VULKAN_IMAGE_CREATE_MUTABLE_FORMAT 0x8u
#define VULKAN_IMAGE_CREATE_CUBE_COMPATIBLE 0x10u
#define VULKAN_IMAGE_USAGE_TRANSFER_SOURCE 0x1u
#define VULKAN_IMAGE_USAGE_TRANSFER_TARGET 0x2u
#define VULKAN_IMAGE_USAGE_SAMPLED 0x4u
#define VULKAN_IMAGE_USAGE_STORAGE 0x8u
#define VULKAN_IMAGE_USAGE_COLOR_TARGET 0x10u
#define VULKAN_IMAGE_USAGE_DEPTH_TARGET 0x20u
#define VULKAN_ASPECT_COLOR 0x1u
#define VULKAN_ASPECT_DEPTH 0x2u
#define VULKAN_ASPECT_STENCIL 0x4u
#define VULKAN_LAYOUT_UNDEFINED 0u
#define VULKAN_LAYOUT_GENERAL 1u
#define VULKAN_LAYOUT_COLOR_TARGET 2u
#define VULKAN_LAYOUT_DEPTH_TARGET 3u
#define VULKAN_LAYOUT_DEPTH_READ 4u
#define VULKAN_LAYOUT_SHADER_READ 5u
#define VULKAN_LAYOUT_TRANSFER_SOURCE 6u
#define VULKAN_LAYOUT_TRANSFER_TARGET 7u
#define VULKAN_LAYOUT_PREINITIALIZED 8u
#define VULKAN_LAYOUT_READ_ONLY 1000314000u
#define VULKAN_LAYOUT_ATTACHMENT 1000314001u
#define VULKAN_LAYOUT_PRESENT 1000001002u
#define VULKAN_SHARING_EXCLUSIVE 0u
#define VULKAN_QUEUE_FAMILY_IGNORED 0xFFFFFFFFu
#define VULKAN_WHOLE_SIZE 0xFFFFFFFFFFFFFFFFull
#define VULKAN_REMAINING 0xFFFFFFFFu

#define VULKAN_BUFFER_USAGE_TRANSFER_SOURCE 0x1u
#define VULKAN_BUFFER_USAGE_TRANSFER_TARGET 0x2u
#define VULKAN_BUFFER_USAGE_UNIFORM 0x10u
#define VULKAN_BUFFER_USAGE_STORAGE 0x20u
#define VULKAN_BUFFER_USAGE_INDEX 0x40u
#define VULKAN_BUFFER_USAGE_VERTEX 0x80u
#define VULKAN_BUFFER_USAGE_INDIRECT 0x100u
#define VULKAN_BUFFER_USAGE_ADDRESS 0x20000u
#define VULKAN_BUFFER_USAGE_RAY_INPUT 0x80000u
#define VULKAN_BUFFER_USAGE_RAY_STORAGE 0x100000u

#define VULKAN_FILTER_NEAREST 0u
#define VULKAN_FILTER_LINEAR 1u
#define VULKAN_MIP_NEAREST 0u
#define VULKAN_MIP_LINEAR 1u
#define VULKAN_ADDRESS_REPEAT 0u
#define VULKAN_ADDRESS_MIRROR 1u
#define VULKAN_ADDRESS_CLAMP 2u
#define VULKAN_ADDRESS_BORDER 3u
#define VULKAN_ADDRESS_MIRROR_ONCE 4u
#define VULKAN_BORDER_FLOAT_CLEAR 0u
#define VULKAN_BORDER_INT_CLEAR 1u
#define VULKAN_BORDER_FLOAT_BLACK 2u
#define VULKAN_BORDER_INT_BLACK 3u
#define VULKAN_BORDER_FLOAT_WHITE 4u
#define VULKAN_BORDER_INT_WHITE 5u
#define VULKAN_COMPARE_NEVER 0u
#define VULKAN_COMPARE_LESS 1u
#define VULKAN_COMPARE_EQUAL 2u
#define VULKAN_COMPARE_LESS_EQUAL 3u
#define VULKAN_COMPARE_GREATER 4u
#define VULKAN_COMPARE_NOT_EQUAL 5u
#define VULKAN_COMPARE_GREATER_EQUAL 6u
#define VULKAN_COMPARE_ALWAYS 7u

#define VULKAN_DESCRIPTOR_SAMPLER 0u
#define VULKAN_DESCRIPTOR_SAMPLED_IMAGE 2u
#define VULKAN_DESCRIPTOR_STORAGE_IMAGE 3u
#define VULKAN_DESCRIPTOR_UNIFORM_BUFFER 6u
#define VULKAN_DESCRIPTOR_STORAGE_BUFFER 7u
#define VULKAN_DESCRIPTOR_RAY_STRUCTURE 1000150000u
#define VULKAN_DESCRIPTOR_KINDS 11
#define VULKAN_DESCRIPTOR_POOL_FREE_SETS 0x1u
#define VULKAN_DESCRIPTOR_POOL_CHANGED_AFTER_BIND 0x2u
#define VULKAN_SHADER_STAGE_VERTEX 0x1u
#define VULKAN_SHADER_STAGE_PIXEL 0x10u
#define VULKAN_SHADER_STAGE_COMPUTE 0x20u

#define VULKAN_BIND_POINT_GRAPHICS 0u
#define VULKAN_BIND_POINT_COMPUTE 1u
#define VULKAN_TOPOLOGY_POINTS 0u
#define VULKAN_TOPOLOGY_LINES 1u
#define VULKAN_TOPOLOGY_LINE_STRIP 2u
#define VULKAN_TOPOLOGY_TRIANGLES 3u
#define VULKAN_TOPOLOGY_TRIANGLE_STRIP 4u
#define VULKAN_POLYGON_FILL 0u
#define VULKAN_POLYGON_LINE 1u
#define VULKAN_CULL_NONE 0u
#define VULKAN_CULL_FRONT 1u
#define VULKAN_CULL_BACK 2u
#define VULKAN_FRONT_COUNTER_CLOCKWISE 0u
#define VULKAN_FRONT_CLOCKWISE 1u
#define VULKAN_BLEND_ZERO 0u
#define VULKAN_BLEND_ONE 1u
#define VULKAN_BLEND_SOURCE_COLOR 2u
#define VULKAN_BLEND_ONE_MINUS_SOURCE_COLOR 3u
#define VULKAN_BLEND_TARGET_COLOR 4u
#define VULKAN_BLEND_ONE_MINUS_TARGET_COLOR 5u
#define VULKAN_BLEND_SOURCE_ALPHA 6u
#define VULKAN_BLEND_ONE_MINUS_SOURCE_ALPHA 7u
#define VULKAN_BLEND_TARGET_ALPHA 8u
#define VULKAN_BLEND_ONE_MINUS_TARGET_ALPHA 9u
#define VULKAN_BLEND_CONSTANT_COLOR 10u
#define VULKAN_BLEND_ONE_MINUS_CONSTANT_COLOR 11u
#define VULKAN_BLEND_SOURCE_ALPHA_SATURATE 14u
#define VULKAN_BLEND_OP_ADD 0u
#define VULKAN_BLEND_OP_SUBTRACT 1u
#define VULKAN_BLEND_OP_REVERSE_SUBTRACT 2u
#define VULKAN_BLEND_OP_MIN 3u
#define VULKAN_BLEND_OP_MAX 4u
#define VULKAN_STENCIL_KEEP 0u
#define VULKAN_STENCIL_ZERO 1u
#define VULKAN_STENCIL_REPLACE 2u
#define VULKAN_STENCIL_INCREMENT_CLAMP 3u
#define VULKAN_STENCIL_DECREMENT_CLAMP 4u
#define VULKAN_STENCIL_INVERT 5u
#define VULKAN_STENCIL_INCREMENT_WRAP 6u
#define VULKAN_STENCIL_DECREMENT_WRAP 7u
#define VULKAN_DYNAMIC_VIEWPORT 0u
#define VULKAN_DYNAMIC_SCISSOR 1u
#define VULKAN_DYNAMIC_BLEND_CONSTANTS 4u
#define VULKAN_DYNAMIC_STENCIL_REFERENCE 8u
#define VULKAN_INPUT_RATE_VERTEX 0u
#define VULKAN_INPUT_RATE_INSTANCE 1u
#define VULKAN_INDEX_UINT16 0u
#define VULKAN_INDEX_UINT32 1u
#define VULKAN_LOAD_LOAD 0u
#define VULKAN_LOAD_CLEAR 1u
#define VULKAN_LOAD_DISCARD 2u
#define VULKAN_STORE_STORE 0u
#define VULKAN_STORE_DISCARD 1u
#define VULKAN_RESOLVE_NONE 0u
#define VULKAN_RESOLVE_SAMPLE_ZERO 0x1u
#define VULKAN_RESOLVE_AVERAGE 0x2u
#define VULKAN_STENCIL_FACE_BOTH 0x3u

#define VULKAN_FENCE_SIGNALED 0x1u
#define VULKAN_SHADER_STAGE_ALL_GRAPHICS 0x1Fu
#define VULKAN_SHADER_STAGE_ALL 0x7FFFFFFFu
#define VULKAN_COLOR_WRITE_ALL 0xFu
#define VULKAN_PIPELINE_CACHE_HEADER_ONE 1u
#define VULKAN_PIPELINE_FEEDBACK_VALID 1u
#define VULKAN_PIPELINE_FEEDBACK_FOUND 2u
#define VULKAN_PIPELINE_FAIL_ON_COMPILE_REQUIRED 0x100u
#define VULKAN_COMMAND_POOL_TRANSIENT 0x1u
#define VULKAN_COMMAND_POOL_RESET_EACH 0x2u
#define VULKAN_COMMAND_LEVEL_PRIMARY 0u
#define VULKAN_COMMAND_ONE_TIME 0x1u
#define VULKAN_QUERY_TIMESTAMP 2u
#define VULKAN_QUERY_RESULT_64 0x1u
#define VULKAN_QUERY_RESULT_WITH_AVAILABILITY 0x4u
#define VULKAN_SEMAPHORE_BINARY 0u
#define VULKAN_SEMAPHORE_TIMELINE 1u

#define VULKAN_STAGE_NONE 0x0ull
#define VULKAN_STAGE_TOP 0x1ull
#define VULKAN_STAGE_DRAW_INDIRECT 0x2ull
#define VULKAN_STAGE_VERTEX_SHADER 0x8ull
#define VULKAN_STAGE_PIXEL_SHADER 0x80ull
#define VULKAN_STAGE_EARLY_TESTS 0x100ull
#define VULKAN_STAGE_LATE_TESTS 0x200ull
#define VULKAN_STAGE_COLOR_OUTPUT 0x400ull
#define VULKAN_STAGE_COMPUTE_SHADER 0x800ull
#define VULKAN_STAGE_TRANSFER 0x1000ull
#define VULKAN_STAGE_BOTTOM 0x2000ull
#define VULKAN_STAGE_HOST 0x4000ull
#define VULKAN_STAGE_ALL_GRAPHICS 0x8000ull
#define VULKAN_STAGE_ALL_COMMANDS 0x10000ull
#define VULKAN_STAGE_COPY 0x100000000ull
#define VULKAN_STAGE_RESOLVE 0x200000000ull
#define VULKAN_STAGE_BLIT 0x400000000ull
#define VULKAN_STAGE_CLEAR 0x800000000ull
#define VULKAN_STAGE_INDEX_INPUT 0x1000000000ull
#define VULKAN_STAGE_VERTEX_INPUT 0x2000000000ull
#define VULKAN_STAGE_RAY_BUILD 0x2000000ull

#define VULKAN_ACCESS_NONE 0x0ull
#define VULKAN_ACCESS_INDIRECT_READ 0x1ull
#define VULKAN_ACCESS_INDEX_READ 0x2ull
#define VULKAN_ACCESS_VERTEX_READ 0x4ull
#define VULKAN_ACCESS_UNIFORM_READ 0x8ull
#define VULKAN_ACCESS_SHADER_READ 0x20ull
#define VULKAN_ACCESS_SHADER_WRITE 0x40ull
#define VULKAN_ACCESS_COLOR_READ 0x80ull
#define VULKAN_ACCESS_COLOR_WRITE 0x100ull
#define VULKAN_ACCESS_DEPTH_READ 0x200ull
#define VULKAN_ACCESS_DEPTH_WRITE 0x400ull
#define VULKAN_ACCESS_TRANSFER_READ 0x800ull
#define VULKAN_ACCESS_TRANSFER_WRITE 0x1000ull
#define VULKAN_ACCESS_HOST_READ 0x2000ull
#define VULKAN_ACCESS_HOST_WRITE 0x4000ull
#define VULKAN_ACCESS_MEMORY_READ 0x8000ull
#define VULKAN_ACCESS_MEMORY_WRITE 0x10000ull
#define VULKAN_ACCESS_SAMPLED_READ 0x100000000ull
#define VULKAN_ACCESS_STORAGE_READ 0x200000000ull
#define VULKAN_ACCESS_STORAGE_WRITE 0x400000000ull
#define VULKAN_ACCESS_RAY_READ 0x200000ull
#define VULKAN_ACCESS_RAY_WRITE 0x400000ull

#define VULKAN_RAY_TOP 0u
#define VULKAN_RAY_BOTTOM 1u
#define VULKAN_RAY_TRIANGLES 0u
#define VULKAN_RAY_ITEMS 2u
#define VULKAN_RAY_SOLID 1u
#define VULKAN_RAY_BUILD_FOR_TRACING 4u
#define VULKAN_RAY_BUILD_QUICKLY 8u
#define VULKAN_RAY_BUILD_ON_DEVICE 1u
#define VULKAN_RAY_ITEM_BOTH_SIDES 1u
#define VULKAN_RAY_SCRATCH_ALIGNMENT 256
#define VULKAN_MEMORY_HAS_ADDRESS 2u

#define VULKAN_PRESENT_IMMEDIATE 0u
#define VULKAN_PRESENT_MAILBOX 1u
#define VULKAN_PRESENT_FIFO 2u
#define VULKAN_PRESENT_FIFO_RELAXED 3u
#define VULKAN_COLOR_SPACE_SRGB 0u
#define VULKAN_COLOR_SPACE_EXTENDED_SRGB_LINEAR 1000104002u
#define VULKAN_COLOR_SPACE_HDR10_ST2084 1000104008u
#define VULKAN_COMPOSITE_OPAQUE 0x1u
#define VULKAN_COMPOSITE_INHERIT 0x8u
#define VULKAN_TRANSFORM_IDENTITY 0x1u

namespace gpu {

	VULKAN_HANDLE ( vulkan_instance );
	VULKAN_HANDLE ( vulkan_physical_device );
	VULKAN_HANDLE ( vulkan_device );
	VULKAN_HANDLE ( vulkan_queue );
	VULKAN_HANDLE ( vulkan_command_buffer );
	VULKAN_HANDLE ( vulkan_memory );
	VULKAN_HANDLE ( vulkan_buffer );
	VULKAN_HANDLE ( vulkan_image );
	VULKAN_HANDLE ( vulkan_image_view );
	VULKAN_HANDLE ( vulkan_sampler );
	VULKAN_HANDLE ( vulkan_shader_module );
	VULKAN_HANDLE ( vulkan_set_layout );
	VULKAN_HANDLE ( vulkan_pipeline_layout );
	VULKAN_HANDLE ( vulkan_descriptor_pool );
	VULKAN_HANDLE ( vulkan_descriptor_set );
	VULKAN_HANDLE ( vulkan_ray_structure );
	VULKAN_HANDLE ( vulkan_pipeline );
	VULKAN_HANDLE ( vulkan_pipeline_cache );
	VULKAN_HANDLE ( vulkan_command_pool );
	VULKAN_HANDLE ( vulkan_semaphore );
	VULKAN_HANDLE ( vulkan_fence );
	VULKAN_HANDLE ( vulkan_query_pool );
	VULKAN_HANDLE ( vulkan_surface );
	VULKAN_HANDLE ( vulkan_swapchain );

	typedef void ( VULKAN_CALL *vulkan_function ) ( );

	struct vulkan_extent_2d {

		uint32_t width = 0;
		uint32_t height = 0;

	};

	struct vulkan_extent_3d {

		uint32_t width = 0;
		uint32_t height = 0;
		uint32_t depth = 0;

	};

	struct vulkan_offset_2d {

		int32_t x = 0;
		int32_t y = 0;

	};

	struct vulkan_offset_3d {

		int32_t x = 0;
		int32_t y = 0;
		int32_t z = 0;

	};

	struct vulkan_rect_2d {

		vulkan_offset_2d offset;
		vulkan_extent_2d extent;

	};

	struct vulkan_viewport {

		float x = 0;
		float y = 0;
		float width = 0;
		float height = 0;
		float depth_least = 0;
		float depth_most = 1;

	};

	struct vulkan_application_info {

		uint32_t type = VULKAN_STRUCTURE_APPLICATION_INFO;
		const void* next = nullptr;
		const char* application_name = nullptr;
		uint32_t application_version = 0;
		const char* engine_name = nullptr;
		uint32_t engine_version = 0;
		uint32_t api_version = 0;

	};

	struct vulkan_instance_create_info {

		uint32_t type = VULKAN_STRUCTURE_INSTANCE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		const vulkan_application_info* application = nullptr;
		uint32_t layer_count = 0;
		const char* const* layers = nullptr;
		uint32_t extension_count = 0;
		const char* const* extensions = nullptr;

	};

	struct vulkan_extension_properties {

		char name [ 256 ] = { };
		uint32_t version = 0;

	};

	struct vulkan_physical_device_limits {

		uint32_t image_dimension_1d = 0;
		uint32_t image_dimension_2d = 0;
		uint32_t image_dimension_3d = 0;
		uint32_t image_dimension_cube = 0;
		uint32_t image_array_layers = 0;
		uint32_t texel_buffer_elements = 0;
		uint32_t uniform_buffer_range = 0;
		uint32_t storage_buffer_range = 0;
		uint32_t push_constants_size = 0;
		uint32_t memory_allocation_count = 0;
		uint32_t sampler_allocation_count = 0;
		uint64_t buffer_image_granularity = 0;
		uint64_t sparse_address_space_size = 0;
		uint32_t bound_descriptor_sets = 0;
		uint32_t per_stage_samplers = 0;
		uint32_t per_stage_uniform_buffers = 0;
		uint32_t per_stage_storage_buffers = 0;
		uint32_t per_stage_sampled_images = 0;
		uint32_t per_stage_storage_images = 0;
		uint32_t per_stage_input_attachments = 0;
		uint32_t per_stage_resources = 0;
		uint32_t set_samplers = 0;
		uint32_t set_uniform_buffers = 0;
		uint32_t set_uniform_buffers_dynamic = 0;
		uint32_t set_storage_buffers = 0;
		uint32_t set_storage_buffers_dynamic = 0;
		uint32_t set_sampled_images = 0;
		uint32_t set_storage_images = 0;
		uint32_t set_input_attachments = 0;
		uint32_t vertex_input_attributes = 0;
		uint32_t vertex_input_bindings = 0;
		uint32_t vertex_input_attribute_offset = 0;
		uint32_t vertex_input_binding_stride = 0;
		uint32_t vertex_output_components = 0;
		uint32_t tessellation_generation_level = 0;
		uint32_t tessellation_patch_size = 0;
		uint32_t tessellation_control_per_vertex_input_components = 0;
		uint32_t tessellation_control_per_vertex_output_components = 0;
		uint32_t tessellation_control_per_patch_output_components = 0;
		uint32_t tessellation_control_total_output_components = 0;
		uint32_t tessellation_evaluation_input_components = 0;
		uint32_t tessellation_evaluation_output_components = 0;
		uint32_t geometry_shader_invocations = 0;
		uint32_t geometry_input_components = 0;
		uint32_t geometry_output_components = 0;
		uint32_t geometry_output_vertices = 0;
		uint32_t geometry_total_output_components = 0;
		uint32_t fragment_input_components = 0;
		uint32_t fragment_output_attachments = 0;
		uint32_t fragment_dual_source_attachments = 0;
		uint32_t fragment_combined_output_resources = 0;
		uint32_t compute_shared_memory_size = 0;
		uint32_t compute_group_count [ 3 ] = { };
		uint32_t compute_group_invocations = 0;
		uint32_t compute_group_size [ 3 ] = { };
		uint32_t sub_pixel_precision_bits = 0;
		uint32_t sub_texel_precision_bits = 0;
		uint32_t mipmap_precision_bits = 0;
		uint32_t draw_indexed_index_value = 0;
		uint32_t draw_indirect_count = 0;
		float sampler_lod_bias = 0;
		float sampler_anisotropy = 0;
		uint32_t viewports = 0;
		uint32_t viewport_dimensions [ 2 ] = { };
		float viewport_bounds_range [ 2 ] = { };
		uint32_t viewport_sub_pixel_bits = 0;
		size_t memory_map_alignment = 0;
		uint64_t texel_buffer_offset_alignment = 0;
		uint64_t uniform_buffer_offset_alignment = 0;
		uint64_t storage_buffer_offset_alignment = 0;
		int32_t texel_offset_least = 0;
		uint32_t texel_offset_most = 0;
		int32_t texel_gather_offset_least = 0;
		uint32_t texel_gather_offset_most = 0;
		float interpolation_offset_least = 0;
		float interpolation_offset_most = 0;
		uint32_t sub_pixel_interpolation_offset_bits = 0;
		uint32_t framebuffer_width = 0;
		uint32_t framebuffer_height = 0;
		uint32_t framebuffer_layers = 0;
		uint32_t framebuffer_color_sample_counts = 0;
		uint32_t framebuffer_depth_sample_counts = 0;
		uint32_t framebuffer_stencil_sample_counts = 0;
		uint32_t framebuffer_no_attachments_sample_counts = 0;
		uint32_t color_attachments = 0;
		uint32_t sampled_image_color_sample_counts = 0;
		uint32_t sampled_image_integer_sample_counts = 0;
		uint32_t sampled_image_depth_sample_counts = 0;
		uint32_t sampled_image_stencil_sample_counts = 0;
		uint32_t storage_image_sample_counts = 0;
		uint32_t sample_mask_words = 0;
		uint32_t timestamp_compute_and_graphics = 0;
		float timestamp_period = 0;
		uint32_t clip_distances = 0;
		uint32_t cull_distances = 0;
		uint32_t combined_clip_and_cull_distances = 0;
		uint32_t discrete_queue_priorities = 0;
		float point_size_range [ 2 ] = { };
		float line_width_range [ 2 ] = { };
		float point_size_granularity = 0;
		float line_width_granularity = 0;
		uint32_t strict_lines = 0;
		uint32_t standard_sample_locations = 0;
		uint64_t optimal_buffer_copy_offset_alignment = 0;
		uint64_t optimal_buffer_copy_row_pitch_alignment = 0;
		uint64_t non_coherent_atom_size = 0;

	};

	struct vulkan_physical_device_sparse_properties {

		uint32_t standard_2d_block_shape = 0;
		uint32_t standard_2d_multisample_block_shape = 0;
		uint32_t standard_3d_block_shape = 0;
		uint32_t aligned_mip_size = 0;
		uint32_t non_resident_strict = 0;

	};

	struct vulkan_physical_device_properties {

		uint32_t api_version = 0;
		uint32_t driver_version = 0;
		uint32_t vendor = 0;
		uint32_t device = 0;
		uint32_t device_type = 0;
		char name [ 256 ] = { };
		uint8_t pipeline_cache_id [ 16 ] = { };
		vulkan_physical_device_limits limits;
		vulkan_physical_device_sparse_properties sparse;

	};

	struct vulkan_physical_device_features {

		uint32_t robust_buffer_access = 0;
		uint32_t full_draw_index_uint32 = 0;
		uint32_t image_cube_array = 0;
		uint32_t independent_blend = 0;
		uint32_t geometry_shader = 0;
		uint32_t tessellation_shader = 0;
		uint32_t sample_rate_shading = 0;
		uint32_t dual_source_blend = 0;
		uint32_t logic_op = 0;
		uint32_t multi_draw_indirect = 0;
		uint32_t draw_indirect_first_instance = 0;
		uint32_t depth_clamp = 0;
		uint32_t depth_bias_clamp = 0;
		uint32_t fill_mode_non_solid = 0;
		uint32_t depth_bounds = 0;
		uint32_t wide_lines = 0;
		uint32_t large_points = 0;
		uint32_t alpha_to_one = 0;
		uint32_t multi_viewport = 0;
		uint32_t sampler_anisotropy = 0;
		uint32_t texture_compression_etc2 = 0;
		uint32_t texture_compression_astc = 0;
		uint32_t texture_compression_bc = 0;
		uint32_t occlusion_query_precise = 0;
		uint32_t pipeline_statistics_query = 0;
		uint32_t vertex_pipeline_stores_and_atomics = 0;
		uint32_t fragment_stores_and_atomics = 0;
		uint32_t shader_tessellation_and_geometry_point_size = 0;
		uint32_t shader_image_gather_extended = 0;
		uint32_t shader_storage_image_extended_formats = 0;
		uint32_t shader_storage_image_multisample = 0;
		uint32_t shader_storage_image_read_without_format = 0;
		uint32_t shader_storage_image_write_without_format = 0;
		uint32_t shader_uniform_buffer_array_dynamic_indexing = 0;
		uint32_t shader_sampled_image_array_dynamic_indexing = 0;
		uint32_t shader_storage_buffer_array_dynamic_indexing = 0;
		uint32_t shader_storage_image_array_dynamic_indexing = 0;
		uint32_t shader_clip_distance = 0;
		uint32_t shader_cull_distance = 0;
		uint32_t shader_float64 = 0;
		uint32_t shader_int64 = 0;
		uint32_t shader_int16 = 0;
		uint32_t shader_resource_residency = 0;
		uint32_t shader_resource_min_lod = 0;
		uint32_t sparse_binding = 0;
		uint32_t sparse_residency_buffer = 0;
		uint32_t sparse_residency_image_2d = 0;
		uint32_t sparse_residency_image_3d = 0;
		uint32_t sparse_residency_2_samples = 0;
		uint32_t sparse_residency_4_samples = 0;
		uint32_t sparse_residency_8_samples = 0;
		uint32_t sparse_residency_16_samples = 0;
		uint32_t sparse_residency_aliased = 0;
		uint32_t variable_multisample_rate = 0;
		uint32_t inherited_queries = 0;

	};

	struct vulkan_features_11 {

		uint32_t type = VULKAN_STRUCTURE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
		void* next = nullptr;
		uint32_t storage_buffer_16_bit_access = 0;
		uint32_t uniform_and_storage_buffer_16_bit_access = 0;
		uint32_t storage_push_constant_16 = 0;
		uint32_t storage_input_output_16 = 0;
		uint32_t multiview = 0;
		uint32_t multiview_geometry_shader = 0;
		uint32_t multiview_tessellation_shader = 0;
		uint32_t variable_pointers_storage_buffer = 0;
		uint32_t variable_pointers = 0;
		uint32_t protected_memory = 0;
		uint32_t sampler_ycbcr_conversion = 0;
		uint32_t shader_draw_parameters = 0;

	};

	struct vulkan_features_12 {

		uint32_t type = VULKAN_STRUCTURE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
		void* next = nullptr;
		uint32_t sampler_mirror_clamp_to_edge = 0;
		uint32_t draw_indirect_count = 0;
		uint32_t storage_buffer_8_bit_access = 0;
		uint32_t uniform_and_storage_buffer_8_bit_access = 0;
		uint32_t storage_push_constant_8 = 0;
		uint32_t shader_buffer_int64_atomics = 0;
		uint32_t shader_shared_int64_atomics = 0;
		uint32_t shader_float16 = 0;
		uint32_t shader_int8 = 0;
		uint32_t descriptor_indexing = 0;
		uint32_t shader_input_attachment_array_dynamic_indexing = 0;
		uint32_t shader_uniform_texel_buffer_array_dynamic_indexing = 0;
		uint32_t shader_storage_texel_buffer_array_dynamic_indexing = 0;
		uint32_t shader_uniform_buffer_array_non_uniform_indexing = 0;
		uint32_t shader_sampled_image_array_non_uniform_indexing = 0;
		uint32_t shader_storage_buffer_array_non_uniform_indexing = 0;
		uint32_t shader_storage_image_array_non_uniform_indexing = 0;
		uint32_t shader_input_attachment_array_non_uniform_indexing = 0;
		uint32_t shader_uniform_texel_buffer_array_non_uniform_indexing = 0;
		uint32_t shader_storage_texel_buffer_array_non_uniform_indexing = 0;
		uint32_t binding_uniform_buffer_update_after_bind = 0;
		uint32_t binding_sampled_image_update_after_bind = 0;
		uint32_t binding_storage_image_update_after_bind = 0;
		uint32_t binding_storage_buffer_update_after_bind = 0;
		uint32_t binding_uniform_texel_buffer_update_after_bind = 0;
		uint32_t binding_storage_texel_buffer_update_after_bind = 0;
		uint32_t binding_update_unused_while_pending = 0;
		uint32_t binding_partially_bound = 0;
		uint32_t binding_variable_descriptor_count = 0;
		uint32_t runtime_descriptor_array = 0;
		uint32_t sampler_filter_minmax = 0;
		uint32_t scalar_block_layout = 0;
		uint32_t imageless_framebuffer = 0;
		uint32_t uniform_buffer_standard_layout = 0;
		uint32_t shader_subgroup_extended_types = 0;
		uint32_t separate_depth_stencil_layouts = 0;
		uint32_t host_query_reset = 0;
		uint32_t timeline_semaphore = 0;
		uint32_t buffer_device_address = 0;
		uint32_t buffer_device_address_capture_replay = 0;
		uint32_t buffer_device_address_multi_device = 0;
		uint32_t vulkan_memory_model = 0;
		uint32_t vulkan_memory_model_deterministic = 0;
		uint32_t vulkan_memory_model_availability_visibility_chains = 0;
		uint32_t shader_output_viewport_index = 0;
		uint32_t shader_output_layer = 0;
		uint32_t subgroup_broadcast_dynamic_id = 0;

	};

	struct vulkan_features_13 {

		uint32_t type = VULKAN_STRUCTURE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
		void* next = nullptr;
		uint32_t robust_image_access = 0;
		uint32_t inline_uniform_block = 0;
		uint32_t binding_inline_uniform_block_update_after_bind = 0;
		uint32_t pipeline_creation_cache_control = 0;
		uint32_t private_data = 0;
		uint32_t shader_demote_to_helper_invocation = 0;
		uint32_t shader_terminate_invocation = 0;
		uint32_t subgroup_size_control = 0;
		uint32_t compute_full_subgroups = 0;
		uint32_t synchronization_2 = 0;
		uint32_t texture_compression_astc_hdr = 0;
		uint32_t shader_zero_initialize_workgroup_memory = 0;
		uint32_t dynamic_rendering = 0;
		uint32_t shader_integer_dot_product = 0;
		uint32_t maintenance_4 = 0;

	};

	struct vulkan_features_2 {

		uint32_t type = VULKAN_STRUCTURE_PHYSICAL_DEVICE_FEATURES_2;
		void* next = nullptr;
		vulkan_physical_device_features features;

	};

	struct vulkan_queue_family_properties {

		uint32_t flags = 0;
		uint32_t count = 0;
		uint32_t timestamp_bits = 0;
		vulkan_extent_3d transfer_granularity;

	};

	struct vulkan_memory_type {

		uint32_t flags = 0;
		uint32_t heap = 0;

	};

	struct vulkan_memory_heap {

		uint64_t size = 0;
		uint32_t flags = 0;

	};

	struct vulkan_memory_properties {

		uint32_t type_count = 0;
		vulkan_memory_type types [ VULKAN_MEMORY_TYPE_MOST ];
		uint32_t heap_count = 0;
		vulkan_memory_heap heaps [ VULKAN_MEMORY_HEAP_MOST ];

	};

	struct vulkan_format_properties {

		uint32_t linear_tiling = 0;
		uint32_t optimal_tiling = 0;
		uint32_t buffer = 0;

	};

	struct vulkan_image_format_properties {

		vulkan_extent_3d extent_most;
		uint32_t mips_most = 0;
		uint32_t layers_most = 0;
		uint32_t sample_counts = 0;
		uint64_t size_most = 0;

	};

	struct vulkan_queue_create_info {

		uint32_t type = VULKAN_STRUCTURE_DEVICE_QUEUE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t family = 0;
		uint32_t count = 0;
		const float* priorities = nullptr;

	};

	struct vulkan_device_create_info {

		uint32_t type = VULKAN_STRUCTURE_DEVICE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t queue_count = 0;
		const vulkan_queue_create_info* queues = nullptr;
		uint32_t layer_count = 0;
		const char* const* layers = nullptr;
		uint32_t extension_count = 0;
		const char* const* extensions = nullptr;
		const vulkan_physical_device_features* features = nullptr;

	};

	struct vulkan_memory_allocate_info {

		uint32_t type = VULKAN_STRUCTURE_MEMORY_ALLOCATE_INFO;
		const void* next = nullptr;
		uint64_t size = 0;
		uint32_t memory_type = 0;

	};

	struct vulkan_memory_requirements {

		uint64_t size = 0;
		uint64_t alignment = 0;
		uint32_t memory_types = 0;

	};

	struct vulkan_buffer_create_info {

		uint32_t type = VULKAN_STRUCTURE_BUFFER_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint64_t size = 0;
		uint32_t usage = 0;
		uint32_t sharing = VULKAN_SHARING_EXCLUSIVE;
		uint32_t family_count = 0;
		const uint32_t* families = nullptr;

	};

	struct vulkan_image_create_info {

		uint32_t type = VULKAN_STRUCTURE_IMAGE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t image_type = VULKAN_IMAGE_TYPE_2D;
		uint32_t format = VULKAN_FORMAT_UNDEFINED;
		vulkan_extent_3d extent;
		uint32_t mips = 1;
		uint32_t layers = 1;
		uint32_t samples = 1;
		uint32_t tiling = VULKAN_IMAGE_TILING_OPTIMAL;
		uint32_t usage = 0;
		uint32_t sharing = VULKAN_SHARING_EXCLUSIVE;
		uint32_t family_count = 0;
		const uint32_t* families = nullptr;
		uint32_t initial_layout = VULKAN_LAYOUT_UNDEFINED;

	};

	struct vulkan_component_mapping {

		uint32_t r = 0;
		uint32_t g = 0;
		uint32_t b = 0;
		uint32_t a = 0;

	};

	struct vulkan_subresource_range {

		uint32_t aspects = 0;
		uint32_t first_mip = 0;
		uint32_t mips = 0;
		uint32_t first_layer = 0;
		uint32_t layers = 0;

	};

	struct vulkan_subresource_layers {

		uint32_t aspects = 0;
		uint32_t mip = 0;
		uint32_t first_layer = 0;
		uint32_t layers = 0;

	};

	struct vulkan_image_view_create_info {

		uint32_t type = VULKAN_STRUCTURE_IMAGE_VIEW_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		vulkan_image image = nullptr;
		uint32_t view_type = VULKAN_IMAGE_VIEW_2D;
		uint32_t format = VULKAN_FORMAT_UNDEFINED;
		vulkan_component_mapping components;
		vulkan_subresource_range range;

	};

	struct vulkan_sampler_create_info {

		uint32_t type = VULKAN_STRUCTURE_SAMPLER_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t filter_larger = VULKAN_FILTER_NEAREST;
		uint32_t filter_smaller = VULKAN_FILTER_NEAREST;
		uint32_t mip_mode = VULKAN_MIP_NEAREST;
		uint32_t address_u = VULKAN_ADDRESS_REPEAT;
		uint32_t address_v = VULKAN_ADDRESS_REPEAT;
		uint32_t address_w = VULKAN_ADDRESS_REPEAT;
		float lod_bias = 0;
		uint32_t anisotropy_on = 0;
		float anisotropy_most = 1;
		uint32_t compare_on = 0;
		uint32_t compare = VULKAN_COMPARE_NEVER;
		float lod_least = 0;
		float lod_most = 0;
		uint32_t border = VULKAN_BORDER_FLOAT_CLEAR;
		uint32_t unnormalized = 0;

	};

	struct vulkan_shader_module_create_info {

		uint32_t type = VULKAN_STRUCTURE_SHADER_MODULE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		size_t code_bytes = 0;
		const uint32_t* code = nullptr;

	};

	struct vulkan_set_layout_binding {

		uint32_t binding = 0;
		uint32_t descriptor = 0;
		uint32_t count = 0;
		uint32_t stages = 0;
		const vulkan_sampler* fixed_samplers = nullptr;

	};

	struct vulkan_set_layout_create_info {

		uint32_t type = VULKAN_STRUCTURE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t binding_count = 0;
		const vulkan_set_layout_binding* bindings = nullptr;

	};

	struct vulkan_push_constant_range {

		uint32_t stages = 0;
		uint32_t offset = 0;
		uint32_t size = 0;

	};

	struct vulkan_pipeline_layout_create_info {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_LAYOUT_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t set_layout_count = 0;
		const vulkan_set_layout* set_layouts = nullptr;
		uint32_t push_range_count = 0;
		const vulkan_push_constant_range* push_ranges = nullptr;

	};

	struct vulkan_binding_flags_create_info {

		uint32_t type = VULKAN_STRUCTURE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO;
		const void* next = nullptr;
		uint32_t binding_count = 0;
		const uint32_t* flags = nullptr;

	};

	struct vulkan_descriptor_pool_size {

		uint32_t descriptor = 0;
		uint32_t count = 0;

	};

	struct vulkan_descriptor_pool_create_info {

		uint32_t type = VULKAN_STRUCTURE_DESCRIPTOR_POOL_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t sets_most = 0;
		uint32_t size_count = 0;
		const vulkan_descriptor_pool_size* sizes = nullptr;

	};

	struct vulkan_descriptor_set_allocate_info {

		uint32_t type = VULKAN_STRUCTURE_DESCRIPTOR_SET_ALLOCATE_INFO;
		const void* next = nullptr;
		vulkan_descriptor_pool pool = nullptr;
		uint32_t set_count = 0;
		const vulkan_set_layout* layouts = nullptr;

	};

	struct vulkan_descriptor_image_info {

		vulkan_sampler sampler = nullptr;
		vulkan_image_view view = nullptr;
		uint32_t layout = VULKAN_LAYOUT_UNDEFINED;

	};

	struct vulkan_descriptor_buffer_info {

		vulkan_buffer buffer = nullptr;
		uint64_t offset = 0;
		uint64_t range = 0;

	};

	struct vulkan_write_descriptor_set {

		uint32_t type = VULKAN_STRUCTURE_WRITE_DESCRIPTOR_SET;
		const void* next = nullptr;
		vulkan_descriptor_set set = nullptr;
		uint32_t binding = 0;
		uint32_t first_element = 0;
		uint32_t count = 0;
		uint32_t descriptor = 0;
		const vulkan_descriptor_image_info* images = nullptr;
		const vulkan_descriptor_buffer_info* buffers = nullptr;
		const void* texel_views = nullptr;

	};

	struct vulkan_shader_stage_create_info {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t stage = 0;
		vulkan_shader_module module = nullptr;
		const char* entry = nullptr;
		const void* specialization = nullptr;

	};

	struct vulkan_vertex_binding {

		uint32_t binding = 0;
		uint32_t stride = 0;
		uint32_t rate = VULKAN_INPUT_RATE_VERTEX;

	};

	struct vulkan_vertex_attribute {

		uint32_t location = 0;
		uint32_t binding = 0;
		uint32_t format = VULKAN_FORMAT_UNDEFINED;
		uint32_t offset = 0;

	};

	struct vulkan_vertex_input_state {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t binding_count = 0;
		const vulkan_vertex_binding* bindings = nullptr;
		uint32_t attribute_count = 0;
		const vulkan_vertex_attribute* attributes = nullptr;

	};

	struct vulkan_input_assembly_state {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t topology = VULKAN_TOPOLOGY_TRIANGLES;
		uint32_t restart = 0;

	};

	struct vulkan_viewport_state {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t viewport_count = 0;
		const vulkan_viewport* viewports = nullptr;
		uint32_t scissor_count = 0;
		const vulkan_rect_2d* scissors = nullptr;

	};

	struct vulkan_rasterization_state {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t depth_clamp = 0;
		uint32_t discard = 0;
		uint32_t polygon_mode = VULKAN_POLYGON_FILL;
		uint32_t cull = VULKAN_CULL_NONE;
		uint32_t front = VULKAN_FRONT_COUNTER_CLOCKWISE;
		uint32_t depth_bias_on = 0;
		float depth_bias_constant = 0;
		float depth_bias_clamp = 0;
		float depth_bias_slope = 0;
		float line_width = 1;

	};

	struct vulkan_multisample_state {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t samples = 1;
		uint32_t sample_shading = 0;
		float sample_shading_least = 0;
		const uint32_t* sample_mask = nullptr;
		uint32_t alpha_to_coverage = 0;
		uint32_t alpha_to_one = 0;

	};

	struct vulkan_stencil_state {

		uint32_t fail = VULKAN_STENCIL_KEEP;
		uint32_t pass = VULKAN_STENCIL_KEEP;
		uint32_t depth_fail = VULKAN_STENCIL_KEEP;
		uint32_t compare = VULKAN_COMPARE_ALWAYS;
		uint32_t compare_mask = 0;
		uint32_t write_mask = 0;
		uint32_t reference = 0;

	};

	struct vulkan_depth_stencil_state {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t depth_test = 0;
		uint32_t depth_write = 0;
		uint32_t depth_compare = VULKAN_COMPARE_ALWAYS;
		uint32_t depth_bounds_test = 0;
		uint32_t stencil_test = 0;
		vulkan_stencil_state front;
		vulkan_stencil_state back;
		float depth_bounds_least = 0;
		float depth_bounds_most = 1;

	};

	struct vulkan_blend_attachment {

		uint32_t blend = 0;
		uint32_t color_source = VULKAN_BLEND_ONE;
		uint32_t color_target = VULKAN_BLEND_ZERO;
		uint32_t color_op = VULKAN_BLEND_OP_ADD;
		uint32_t alpha_source = VULKAN_BLEND_ONE;
		uint32_t alpha_target = VULKAN_BLEND_ZERO;
		uint32_t alpha_op = VULKAN_BLEND_OP_ADD;
		uint32_t write_mask = 0;

	};

	struct vulkan_blend_state {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t logic_op_on = 0;
		uint32_t logic_op = 0;
		uint32_t attachment_count = 0;
		const vulkan_blend_attachment* attachments = nullptr;
		float constants [ 4 ] = { };

	};

	struct vulkan_dynamic_state {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t state_count = 0;
		const uint32_t* states = nullptr;

	};

	struct vulkan_pipeline_rendering_create_info {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_RENDERING_CREATE_INFO;
		const void* next = nullptr;
		uint32_t view_mask = 0;
		uint32_t color_count = 0;
		const uint32_t* color_formats = nullptr;
		uint32_t depth_format = VULKAN_FORMAT_UNDEFINED;
		uint32_t stencil_format = VULKAN_FORMAT_UNDEFINED;

	};

	struct vulkan_graphics_pipeline_create_info {

		uint32_t type = VULKAN_STRUCTURE_GRAPHICS_PIPELINE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t stage_count = 0;
		const vulkan_shader_stage_create_info* stages = nullptr;
		const vulkan_vertex_input_state* vertex_input = nullptr;
		const vulkan_input_assembly_state* input_assembly = nullptr;
		const void* tessellation = nullptr;
		const vulkan_viewport_state* viewport = nullptr;
		const vulkan_rasterization_state* rasterization = nullptr;
		const vulkan_multisample_state* multisample = nullptr;
		const vulkan_depth_stencil_state* depth_stencil = nullptr;
		const vulkan_blend_state* blend = nullptr;
		const vulkan_dynamic_state* dynamic = nullptr;
		vulkan_pipeline_layout layout = nullptr;
		void* render_pass = nullptr;
		uint32_t subpass = 0;
		vulkan_pipeline base_pipeline = nullptr;
		int32_t base_index = -1;

	};

	struct vulkan_compute_pipeline_create_info {

		uint32_t type = VULKAN_STRUCTURE_COMPUTE_PIPELINE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		vulkan_shader_stage_create_info stage;
		vulkan_pipeline_layout layout = nullptr;
		vulkan_pipeline base_pipeline = nullptr;
		int32_t base_index = -1;

	};

	struct vulkan_pipeline_feedback {

		uint32_t flags = 0;
		uint64_t nanoseconds = 0;

	};

	struct vulkan_pipeline_feedback_create_info {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_FEEDBACK_CREATE_INFO;
		const void* next = nullptr;
		vulkan_pipeline_feedback* whole = nullptr;
		uint32_t stage_count = 0;
		vulkan_pipeline_feedback* stages = nullptr;

	};

	struct vulkan_pipeline_cache_create_info {

		uint32_t type = VULKAN_STRUCTURE_PIPELINE_CACHE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		size_t data_bytes = 0;
		const void* data = nullptr;

	};

	struct vulkan_pipeline_cache_header {

		uint32_t size = 0;
		uint32_t version = 0;
		uint32_t vendor = 0;
		uint32_t device = 0;
		uint8_t id [ 16 ] = { };

	};

	struct vulkan_command_pool_create_info {

		uint32_t type = VULKAN_STRUCTURE_COMMAND_POOL_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t family = 0;

	};

	struct vulkan_command_buffer_allocate_info {

		uint32_t type = VULKAN_STRUCTURE_COMMAND_BUFFER_ALLOCATE_INFO;
		const void* next = nullptr;
		vulkan_command_pool pool = nullptr;
		uint32_t level = VULKAN_COMMAND_LEVEL_PRIMARY;
		uint32_t count = 0;

	};

	struct vulkan_command_buffer_begin_info {

		uint32_t type = VULKAN_STRUCTURE_COMMAND_BUFFER_BEGIN_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		const void* inheritance = nullptr;

	};

	union vulkan_clear_color {

		float real [ 4 ] = { };
		int32_t whole [ 4 ];
		uint32_t natural [ 4 ];

	};

	struct vulkan_clear_depth_stencil {

		float depth = 0;
		uint32_t stencil = 0;

	};

	union vulkan_clear_value {

		vulkan_clear_color color = { };
		vulkan_clear_depth_stencil depth_stencil;

	};

	struct vulkan_rendering_attachment_info {

		uint32_t type = VULKAN_STRUCTURE_RENDERING_ATTACHMENT_INFO;
		const void* next = nullptr;
		vulkan_image_view view = nullptr;
		uint32_t layout = VULKAN_LAYOUT_UNDEFINED;
		uint32_t resolve_mode = VULKAN_RESOLVE_NONE;
		vulkan_image_view resolve_view = nullptr;
		uint32_t resolve_layout = VULKAN_LAYOUT_UNDEFINED;
		uint32_t load = VULKAN_LOAD_LOAD;
		uint32_t store = VULKAN_STORE_STORE;
		vulkan_clear_value clear;

	};

	struct vulkan_rendering_info {

		uint32_t type = VULKAN_STRUCTURE_RENDERING_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		vulkan_rect_2d area;
		uint32_t layers = 1;
		uint32_t view_mask = 0;
		uint32_t color_count = 0;
		const vulkan_rendering_attachment_info* colors = nullptr;
		const vulkan_rendering_attachment_info* depth = nullptr;
		const vulkan_rendering_attachment_info* stencil = nullptr;

	};

	struct vulkan_buffer_copy {

		uint64_t source_offset = 0;
		uint64_t target_offset = 0;
		uint64_t size = 0;

	};

	struct vulkan_image_copy {

		vulkan_subresource_layers source;
		vulkan_offset_3d source_offset;
		vulkan_subresource_layers target;
		vulkan_offset_3d target_offset;
		vulkan_extent_3d extent;

	};

	struct vulkan_buffer_image_copy {

		uint64_t buffer_offset = 0;
		uint32_t row_length = 0;
		uint32_t image_height = 0;
		vulkan_subresource_layers image;
		vulkan_offset_3d image_offset;
		vulkan_extent_3d image_extent;

	};

	struct vulkan_buffer_barrier {

		uint32_t type = VULKAN_STRUCTURE_BUFFER_MEMORY_BARRIER_2;
		const void* next = nullptr;
		uint64_t stages_before = 0;
		uint64_t access_before = 0;
		uint64_t stages_after = 0;
		uint64_t access_after = 0;
		uint32_t family_before = VULKAN_QUEUE_FAMILY_IGNORED;
		uint32_t family_after = VULKAN_QUEUE_FAMILY_IGNORED;
		vulkan_buffer buffer = nullptr;
		uint64_t offset = 0;
		uint64_t size = VULKAN_WHOLE_SIZE;

	};

	struct vulkan_image_barrier {

		uint32_t type = VULKAN_STRUCTURE_IMAGE_MEMORY_BARRIER_2;
		const void* next = nullptr;
		uint64_t stages_before = 0;
		uint64_t access_before = 0;
		uint64_t stages_after = 0;
		uint64_t access_after = 0;
		uint32_t layout_before = VULKAN_LAYOUT_UNDEFINED;
		uint32_t layout_after = VULKAN_LAYOUT_UNDEFINED;
		uint32_t family_before = VULKAN_QUEUE_FAMILY_IGNORED;
		uint32_t family_after = VULKAN_QUEUE_FAMILY_IGNORED;
		vulkan_image image = nullptr;
		vulkan_subresource_range range;

	};

	struct vulkan_dependency_info {

		uint32_t type = VULKAN_STRUCTURE_DEPENDENCY_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t memory_count = 0;
		const void* memory = nullptr;
		uint32_t buffer_count = 0;
		const vulkan_buffer_barrier* buffers = nullptr;
		uint32_t image_count = 0;
		const vulkan_image_barrier* images = nullptr;

	};

	struct vulkan_semaphore_create_info {

		uint32_t type = VULKAN_STRUCTURE_SEMAPHORE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;

	};

	struct vulkan_semaphore_type_create_info {

		uint32_t type = VULKAN_STRUCTURE_SEMAPHORE_TYPE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t semaphore_type = VULKAN_SEMAPHORE_TIMELINE;
		uint64_t first_value = 0;

	};

	struct vulkan_semaphore_wait_info {

		uint32_t type = VULKAN_STRUCTURE_SEMAPHORE_WAIT_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t count = 0;
		const vulkan_semaphore* semaphores = nullptr;
		const uint64_t* values = nullptr;

	};

	struct vulkan_semaphore_submit_info {

		uint32_t type = VULKAN_STRUCTURE_SEMAPHORE_SUBMIT_INFO;
		const void* next = nullptr;
		vulkan_semaphore semaphore = nullptr;
		uint64_t value = 0;
		uint64_t stages = 0;
		uint32_t device_index = 0;

	};

	struct vulkan_command_buffer_submit_info {

		uint32_t type = VULKAN_STRUCTURE_COMMAND_BUFFER_SUBMIT_INFO;
		const void* next = nullptr;
		vulkan_command_buffer commands = nullptr;
		uint32_t device_mask = 0;

	};

	struct vulkan_submit_info {

		uint32_t type = VULKAN_STRUCTURE_SUBMIT_INFO_2;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t wait_count = 0;
		const vulkan_semaphore_submit_info* waits = nullptr;
		uint32_t command_count = 0;
		const vulkan_command_buffer_submit_info* commands = nullptr;
		uint32_t signal_count = 0;
		const vulkan_semaphore_submit_info* signals = nullptr;

	};

	struct vulkan_query_pool_create_info {

		uint32_t type = VULKAN_STRUCTURE_QUERY_POOL_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t query_type = VULKAN_QUERY_TIMESTAMP;
		uint32_t count = 0;
		uint32_t statistics = 0;

	};

	struct vulkan_object_name_info {

		uint32_t type = VULKAN_STRUCTURE_DEBUG_UTILS_OBJECT_NAME_INFO;
		const void* next = nullptr;
		uint32_t object_type = 0;
		uint64_t object = 0;
		const char* name = nullptr;

	};

	struct vulkan_label {

		uint32_t type = VULKAN_STRUCTURE_DEBUG_UTILS_LABEL;
		const void* next = nullptr;
		const char* name = nullptr;
		float color [ 4 ] = { };

	};

	struct vulkan_surface_capabilities {

		uint32_t image_count_least = 0;
		uint32_t image_count_most = 0;
		vulkan_extent_2d extent_now;
		vulkan_extent_2d extent_least;
		vulkan_extent_2d extent_most;
		uint32_t layers_most = 0;
		uint32_t transforms = 0;
		uint32_t transform_now = 0;
		uint32_t composite_alpha = 0;
		uint32_t usage = 0;

	};

	struct vulkan_surface_format {

		uint32_t format = VULKAN_FORMAT_UNDEFINED;
		uint32_t color_space = VULKAN_COLOR_SPACE_SRGB;

	};

	struct vulkan_swapchain_create_info {

		uint32_t type = VULKAN_STRUCTURE_SWAPCHAIN_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		vulkan_surface surface = nullptr;
		uint32_t image_count_least = 0;
		uint32_t format = VULKAN_FORMAT_UNDEFINED;
		uint32_t color_space = VULKAN_COLOR_SPACE_SRGB;
		vulkan_extent_2d extent;
		uint32_t layers = 1;
		uint32_t usage = 0;
		uint32_t sharing = VULKAN_SHARING_EXCLUSIVE;
		uint32_t family_count = 0;
		const uint32_t* families = nullptr;
		uint32_t transform = VULKAN_TRANSFORM_IDENTITY;
		uint32_t composite_alpha = VULKAN_COMPOSITE_OPAQUE;
		uint32_t present_mode = VULKAN_PRESENT_FIFO;
		uint32_t clipped = 0;
		vulkan_swapchain old = nullptr;

	};

	struct vulkan_present_info {

		uint32_t type = VULKAN_STRUCTURE_PRESENT_INFO;
		const void* next = nullptr;
		uint32_t wait_count = 0;
		const vulkan_semaphore* waits = nullptr;
		uint32_t swapchain_count = 0;
		const vulkan_swapchain* swapchains = nullptr;
		const uint32_t* image_indices = nullptr;
		int32_t* results = nullptr;

	};

	struct vulkan_chromaticity {

		float x = 0;
		float y = 0;

	};

	struct vulkan_hdr_metadata {

		uint32_t type = VULKAN_STRUCTURE_HDR_METADATA;
		const void* next = nullptr;
		vulkan_chromaticity red;
		vulkan_chromaticity green;
		vulkan_chromaticity blue;
		vulkan_chromaticity white;
		float luminance_most = 0;
		float luminance_least = 0;
		float content_light_most = 0;
		float frame_light_most = 0;

	};

	struct vulkan_win32_surface_create_info {

		uint32_t type = VULKAN_STRUCTURE_WIN32_SURFACE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		void* module = nullptr;
		void* window = nullptr;

	};

	struct vulkan_draw_indirect {

		uint32_t vertex_count = 0;
		uint32_t instance_count = 0;
		uint32_t first_vertex = 0;
		uint32_t first_instance = 0;

	};

	struct vulkan_draw_indexed_indirect {

		uint32_t index_count = 0;
		uint32_t instance_count = 0;
		uint32_t first_index = 0;
		int32_t vertex_offset = 0;
		uint32_t first_instance = 0;

	};

	struct vulkan_fence_create_info {

		uint32_t type = VULKAN_STRUCTURE_FENCE_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;

	};

	struct vulkan_mapped_memory_range {

		uint32_t type = VULKAN_STRUCTURE_MAPPED_MEMORY_RANGE;
		const void* next = nullptr;
		vulkan_memory memory = nullptr;
		uint64_t offset = 0;
		uint64_t size = 0;

	};

	struct vulkan_memory_barrier {

		uint32_t type = VULKAN_STRUCTURE_MEMORY_BARRIER_2;
		const void* next = nullptr;
		uint64_t stages_before = 0;
		uint64_t access_before = 0;
		uint64_t stages_after = 0;
		uint64_t access_after = 0;

	};

	struct vulkan_ray_structure_features {

		uint32_t type = VULKAN_STRUCTURE_RAY_STRUCTURE_FEATURES;
		void* next = nullptr;
		uint32_t structures = 0;
		uint32_t capture_replay = 0;
		uint32_t indirect_build = 0;
		uint32_t host_commands = 0;
		uint32_t update_after_bind = 0;

	};

	struct vulkan_ray_query_features {

		uint32_t type = VULKAN_STRUCTURE_RAY_QUERY_FEATURES;
		void* next = nullptr;
		uint32_t queries = 0;

	};

	struct vulkan_memory_flags_info {

		uint32_t type = VULKAN_STRUCTURE_MEMORY_ALLOCATE_FLAGS_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t device_mask = 0;

	};

	struct vulkan_buffer_address_info {

		uint32_t type = VULKAN_STRUCTURE_BUFFER_ADDRESS_INFO;
		const void* next = nullptr;
		vulkan_buffer buffer = nullptr;

	};

	struct vulkan_ray_address_info {

		uint32_t type = VULKAN_STRUCTURE_RAY_ADDRESS_INFO;
		const void* next = nullptr;
		vulkan_ray_structure structure = nullptr;

	};

	struct vulkan_ray_triangles {

		uint32_t type = VULKAN_STRUCTURE_RAY_TRIANGLES;
		const void* next = nullptr;
		uint32_t format = VULKAN_FORMAT_R32G32B32_SFLOAT;
		uint64_t points = 0;
		uint64_t point_bytes = 0;
		uint32_t last_point = 0;
		uint32_t index_type = VULKAN_INDEX_UINT32;
		uint64_t indices = 0;
		uint64_t transform = 0;

	};

	struct vulkan_ray_items {

		uint32_t type = VULKAN_STRUCTURE_RAY_ITEMS;
		const void* next = nullptr;
		uint32_t pointers = 0;
		uint64_t items = 0;

	};

	union vulkan_ray_shape {

		vulkan_ray_triangles triangles = { };
		vulkan_ray_items items;

	};

	struct vulkan_ray_geometry {

		uint32_t type = VULKAN_STRUCTURE_RAY_GEOMETRY;
		const void* next = nullptr;
		uint32_t kind = VULKAN_RAY_TRIANGLES;
		vulkan_ray_shape shape;
		uint32_t flags = VULKAN_RAY_SOLID;

	};

	struct vulkan_ray_build_info {

		uint32_t type = VULKAN_STRUCTURE_RAY_BUILD_INFO;
		const void* next = nullptr;
		uint32_t level = VULKAN_RAY_BOTTOM;
		uint32_t flags = 0;
		uint32_t mode = 0;
		vulkan_ray_structure from = nullptr;
		vulkan_ray_structure into = nullptr;
		uint32_t geometry_count = 0;
		const vulkan_ray_geometry* geometries = nullptr;
		const vulkan_ray_geometry* const* geometry_pointers = nullptr;
		uint64_t scratch = 0;

	};

	struct vulkan_ray_build_range {

		uint32_t count = 0;
		uint32_t offset = 0;
		uint32_t first_point = 0;
		uint32_t transform_offset = 0;

	};

	struct vulkan_ray_create_info {

		uint32_t type = VULKAN_STRUCTURE_RAY_CREATE_INFO;
		const void* next = nullptr;
		uint32_t flags = 0;
		vulkan_buffer buffer = nullptr;
		uint64_t offset = 0;
		uint64_t size = 0;
		uint32_t level = VULKAN_RAY_BOTTOM;
		uint64_t address = 0;

	};

	struct vulkan_ray_build_sizes {

		uint32_t type = VULKAN_STRUCTURE_RAY_BUILD_SIZES;
		const void* next = nullptr;
		uint64_t structure = 0;
		uint64_t update_scratch = 0;
		uint64_t build_scratch = 0;

	};

	struct vulkan_ray_write {

		uint32_t type = VULKAN_STRUCTURE_RAY_WRITE;
		const void* next = nullptr;
		uint32_t count = 0;
		const vulkan_ray_structure* structures = nullptr;

	};

	struct vulkan_ray_item {

		float place [ 12 ] = { };
		uint32_t number_and_mask = 0;
		uint32_t table_and_flags = 0;
		uint64_t mesh = 0;

	};

	struct vulkan_image_blit {

		vulkan_subresource_layers source;
		vulkan_offset_3d source_offsets [ 2 ];
		vulkan_subresource_layers target;
		vulkan_offset_3d target_offsets [ 2 ];

	};

	typedef vulkan_function ( VULKAN_CALL *vulkan_get_instance_address_call ) ( vulkan_instance instance, const char* name );
	typedef vulkan_function ( VULKAN_CALL *vulkan_get_device_address_call ) ( vulkan_device device, const char* name );
	typedef int32_t ( VULKAN_CALL *vulkan_instance_version_call ) ( uint32_t* version );
	typedef int32_t ( VULKAN_CALL *vulkan_instance_extensions_call ) ( const char* layer, uint32_t* count, vulkan_extension_properties* found );
	typedef int32_t ( VULKAN_CALL *vulkan_create_instance_call ) ( const vulkan_instance_create_info* info, const void* allocator, vulkan_instance* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_instance_call ) ( vulkan_instance instance, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_physical_devices_call ) ( vulkan_instance instance, uint32_t* count, vulkan_physical_device* found );
	typedef void ( VULKAN_CALL *vulkan_physical_properties_call ) ( vulkan_physical_device physical, vulkan_physical_device_properties* into );
	typedef void ( VULKAN_CALL *vulkan_physical_features_call ) ( vulkan_physical_device physical, vulkan_features_2* into );
	typedef void ( VULKAN_CALL *vulkan_queue_families_call ) ( vulkan_physical_device physical, uint32_t* count, vulkan_queue_family_properties* found );
	typedef void ( VULKAN_CALL *vulkan_physical_memory_call ) ( vulkan_physical_device physical, vulkan_memory_properties* into );
	typedef void ( VULKAN_CALL *vulkan_format_properties_call ) ( vulkan_physical_device physical, uint32_t format, vulkan_format_properties* into );
	typedef int32_t ( VULKAN_CALL *vulkan_image_format_properties_call ) ( vulkan_physical_device physical, uint32_t format, uint32_t image_type, uint32_t tiling, uint32_t usage, uint32_t flags, vulkan_image_format_properties* into );
	typedef int32_t ( VULKAN_CALL *vulkan_device_extensions_call ) ( vulkan_physical_device physical, const char* layer, uint32_t* count, vulkan_extension_properties* found );
	typedef int32_t ( VULKAN_CALL *vulkan_create_device_call ) ( vulkan_physical_device physical, const vulkan_device_create_info* info, const void* allocator, vulkan_device* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_device_call ) ( vulkan_device device, const void* allocator );
	typedef void ( VULKAN_CALL *vulkan_get_queue_call ) ( vulkan_device device, uint32_t family, uint32_t index, vulkan_queue* into );
	typedef int32_t ( VULKAN_CALL *vulkan_device_wait_call ) ( vulkan_device device );
	typedef int32_t ( VULKAN_CALL *vulkan_queue_wait_call ) ( vulkan_queue queue );
	typedef int32_t ( VULKAN_CALL *vulkan_allocate_memory_call ) ( vulkan_device device, const vulkan_memory_allocate_info* info, const void* allocator, vulkan_memory* made );
	typedef void ( VULKAN_CALL *vulkan_free_memory_call ) ( vulkan_device device, vulkan_memory memory, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_map_memory_call ) ( vulkan_device device, vulkan_memory memory, uint64_t offset, uint64_t size, uint32_t flags, void** mapped );
	typedef void ( VULKAN_CALL *vulkan_unmap_memory_call ) ( vulkan_device device, vulkan_memory memory );
	typedef int32_t ( VULKAN_CALL *vulkan_memory_ranges_call ) ( vulkan_device device, uint32_t count, const vulkan_mapped_memory_range* ranges );
	typedef int32_t ( VULKAN_CALL *vulkan_create_buffer_call ) ( vulkan_device device, const vulkan_buffer_create_info* info, const void* allocator, vulkan_buffer* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_buffer_call ) ( vulkan_device device, vulkan_buffer buffer, const void* allocator );
	typedef void ( VULKAN_CALL *vulkan_buffer_requirements_call ) ( vulkan_device device, vulkan_buffer buffer, vulkan_memory_requirements* into );
	typedef int32_t ( VULKAN_CALL *vulkan_bind_buffer_call ) ( vulkan_device device, vulkan_buffer buffer, vulkan_memory memory, uint64_t offset );
	typedef int32_t ( VULKAN_CALL *vulkan_create_image_call ) ( vulkan_device device, const vulkan_image_create_info* info, const void* allocator, vulkan_image* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_image_call ) ( vulkan_device device, vulkan_image image, const void* allocator );
	typedef void ( VULKAN_CALL *vulkan_image_requirements_call ) ( vulkan_device device, vulkan_image image, vulkan_memory_requirements* into );
	typedef int32_t ( VULKAN_CALL *vulkan_bind_image_call ) ( vulkan_device device, vulkan_image image, vulkan_memory memory, uint64_t offset );
	typedef int32_t ( VULKAN_CALL *vulkan_create_image_view_call ) ( vulkan_device device, const vulkan_image_view_create_info* info, const void* allocator, vulkan_image_view* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_image_view_call ) ( vulkan_device device, vulkan_image_view view, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_create_sampler_call ) ( vulkan_device device, const vulkan_sampler_create_info* info, const void* allocator, vulkan_sampler* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_sampler_call ) ( vulkan_device device, vulkan_sampler sampler, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_create_shader_module_call ) ( vulkan_device device, const vulkan_shader_module_create_info* info, const void* allocator, vulkan_shader_module* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_shader_module_call ) ( vulkan_device device, vulkan_shader_module module, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_create_set_layout_call ) ( vulkan_device device, const vulkan_set_layout_create_info* info, const void* allocator, vulkan_set_layout* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_set_layout_call ) ( vulkan_device device, vulkan_set_layout layout, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_create_pipeline_layout_call ) ( vulkan_device device, const vulkan_pipeline_layout_create_info* info, const void* allocator, vulkan_pipeline_layout* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_pipeline_layout_call ) ( vulkan_device device, vulkan_pipeline_layout layout, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_create_descriptor_pool_call ) ( vulkan_device device, const vulkan_descriptor_pool_create_info* info, const void* allocator, vulkan_descriptor_pool* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_descriptor_pool_call ) ( vulkan_device device, vulkan_descriptor_pool pool, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_allocate_sets_call ) ( vulkan_device device, const vulkan_descriptor_set_allocate_info* info, vulkan_descriptor_set* made );
	typedef int32_t ( VULKAN_CALL *vulkan_free_sets_call ) ( vulkan_device device, vulkan_descriptor_pool pool, uint32_t count, const vulkan_descriptor_set* sets );
	typedef void ( VULKAN_CALL *vulkan_update_sets_call ) ( vulkan_device device, uint32_t write_count, const vulkan_write_descriptor_set* writes, uint32_t copy_count, const void* copies );
	typedef int32_t ( VULKAN_CALL *vulkan_create_graphics_pipelines_call ) ( vulkan_device device, vulkan_pipeline_cache cache, uint32_t count, const vulkan_graphics_pipeline_create_info* infos, const void* allocator, vulkan_pipeline* made );
	typedef int32_t ( VULKAN_CALL *vulkan_create_compute_pipelines_call ) ( vulkan_device device, vulkan_pipeline_cache cache, uint32_t count, const vulkan_compute_pipeline_create_info* infos, const void* allocator, vulkan_pipeline* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_pipeline_call ) ( vulkan_device device, vulkan_pipeline pipeline, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_create_pipeline_cache_call ) ( vulkan_device device, const vulkan_pipeline_cache_create_info* info, const void* allocator, vulkan_pipeline_cache* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_pipeline_cache_call ) ( vulkan_device device, vulkan_pipeline_cache cache, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_pipeline_cache_data_call ) ( vulkan_device device, vulkan_pipeline_cache cache, size_t* size, void* data );
	typedef int32_t ( VULKAN_CALL *vulkan_create_command_pool_call ) ( vulkan_device device, const vulkan_command_pool_create_info* info, const void* allocator, vulkan_command_pool* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_command_pool_call ) ( vulkan_device device, vulkan_command_pool pool, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_reset_command_pool_call ) ( vulkan_device device, vulkan_command_pool pool, uint32_t flags );
	typedef int32_t ( VULKAN_CALL *vulkan_allocate_command_buffers_call ) ( vulkan_device device, const vulkan_command_buffer_allocate_info* info, vulkan_command_buffer* made );
	typedef void ( VULKAN_CALL *vulkan_free_command_buffers_call ) ( vulkan_device device, vulkan_command_pool pool, uint32_t count, const vulkan_command_buffer* buffers );
	typedef int32_t ( VULKAN_CALL *vulkan_begin_command_buffer_call ) ( vulkan_command_buffer commands, const vulkan_command_buffer_begin_info* info );
	typedef int32_t ( VULKAN_CALL *vulkan_end_command_buffer_call ) ( vulkan_command_buffer commands );
	typedef int32_t ( VULKAN_CALL *vulkan_create_semaphore_call ) ( vulkan_device device, const vulkan_semaphore_create_info* info, const void* allocator, vulkan_semaphore* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_semaphore_call ) ( vulkan_device device, vulkan_semaphore semaphore, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_semaphore_value_call ) ( vulkan_device device, vulkan_semaphore semaphore, uint64_t* value );
	typedef int32_t ( VULKAN_CALL *vulkan_wait_semaphores_call ) ( vulkan_device device, const vulkan_semaphore_wait_info* info, uint64_t timeout );
	typedef int32_t ( VULKAN_CALL *vulkan_create_fence_call ) ( vulkan_device device, const vulkan_fence_create_info* info, const void* allocator, vulkan_fence* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_fence_call ) ( vulkan_device device, vulkan_fence fence, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_wait_fences_call ) ( vulkan_device device, uint32_t count, const vulkan_fence* fences, uint32_t all, uint64_t timeout );
	typedef int32_t ( VULKAN_CALL *vulkan_reset_fences_call ) ( vulkan_device device, uint32_t count, const vulkan_fence* fences );
	typedef int32_t ( VULKAN_CALL *vulkan_queue_submit_call ) ( vulkan_queue queue, uint32_t count, const vulkan_submit_info* submits, vulkan_fence fence );
	typedef int32_t ( VULKAN_CALL *vulkan_create_query_pool_call ) ( vulkan_device device, const vulkan_query_pool_create_info* info, const void* allocator, vulkan_query_pool* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_query_pool_call ) ( vulkan_device device, vulkan_query_pool pool, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_query_results_call ) ( vulkan_device device, vulkan_query_pool pool, uint32_t first, uint32_t count, size_t size, void* data, uint64_t stride, uint32_t flags );
	typedef void ( VULKAN_CALL *vulkan_reset_query_pool_call ) ( vulkan_device device, vulkan_query_pool pool, uint32_t first, uint32_t count );
	typedef int32_t ( VULKAN_CALL *vulkan_set_object_name_call ) ( vulkan_device device, const vulkan_object_name_info* info );
	typedef void ( VULKAN_CALL *vulkan_destroy_surface_call ) ( vulkan_instance instance, vulkan_surface surface, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_create_win32_surface_call ) ( vulkan_instance instance, const vulkan_win32_surface_create_info* info, const void* allocator, vulkan_surface* made );
	typedef int32_t ( VULKAN_CALL *vulkan_surface_support_call ) ( vulkan_physical_device physical, uint32_t family, vulkan_surface surface, uint32_t* supported );
	typedef int32_t ( VULKAN_CALL *vulkan_surface_capabilities_call ) ( vulkan_physical_device physical, vulkan_surface surface, vulkan_surface_capabilities* into );
	typedef int32_t ( VULKAN_CALL *vulkan_surface_formats_call ) ( vulkan_physical_device physical, vulkan_surface surface, uint32_t* count, vulkan_surface_format* found );
	typedef int32_t ( VULKAN_CALL *vulkan_surface_present_modes_call ) ( vulkan_physical_device physical, vulkan_surface surface, uint32_t* count, uint32_t* found );
	typedef int32_t ( VULKAN_CALL *vulkan_create_swapchain_call ) ( vulkan_device device, const vulkan_swapchain_create_info* info, const void* allocator, vulkan_swapchain* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_swapchain_call ) ( vulkan_device device, vulkan_swapchain swapchain, const void* allocator );
	typedef int32_t ( VULKAN_CALL *vulkan_swapchain_images_call ) ( vulkan_device device, vulkan_swapchain swapchain, uint32_t* count, vulkan_image* found );
	typedef int32_t ( VULKAN_CALL *vulkan_acquire_image_call ) ( vulkan_device device, vulkan_swapchain swapchain, uint64_t timeout, vulkan_semaphore semaphore, vulkan_fence fence, uint32_t* index );
	typedef int32_t ( VULKAN_CALL *vulkan_queue_present_call ) ( vulkan_queue queue, const vulkan_present_info* info );
	typedef void ( VULKAN_CALL *vulkan_set_hdr_metadata_call ) ( vulkan_device device, uint32_t count, const vulkan_swapchain* swapchains, const vulkan_hdr_metadata* metadata );
	typedef void ( VULKAN_CALL *vulkan_command_barrier_call ) ( vulkan_command_buffer commands, const vulkan_dependency_info* info );
	typedef void ( VULKAN_CALL *vulkan_command_begin_rendering_call ) ( vulkan_command_buffer commands, const vulkan_rendering_info* info );
	typedef void ( VULKAN_CALL *vulkan_command_end_rendering_call ) ( vulkan_command_buffer commands );
	typedef void ( VULKAN_CALL *vulkan_command_bind_pipeline_call ) ( vulkan_command_buffer commands, uint32_t point, vulkan_pipeline pipeline );
	typedef void ( VULKAN_CALL *vulkan_command_bind_sets_call ) ( vulkan_command_buffer commands, uint32_t point, vulkan_pipeline_layout layout, uint32_t first, uint32_t count, const vulkan_descriptor_set* sets, uint32_t offset_count, const uint32_t* offsets );
	typedef void ( VULKAN_CALL *vulkan_command_push_constants_call ) ( vulkan_command_buffer commands, vulkan_pipeline_layout layout, uint32_t stages, uint32_t offset, uint32_t size, const void* values );
	typedef void ( VULKAN_CALL *vulkan_command_bind_vertex_buffers_call ) ( vulkan_command_buffer commands, uint32_t first, uint32_t count, const vulkan_buffer* buffers, const uint64_t* offsets );
	typedef void ( VULKAN_CALL *vulkan_command_bind_index_buffer_call ) ( vulkan_command_buffer commands, vulkan_buffer buffer, uint64_t offset, uint32_t index_type );
	typedef void ( VULKAN_CALL *vulkan_command_set_viewport_call ) ( vulkan_command_buffer commands, uint32_t first, uint32_t count, const vulkan_viewport* viewports );
	typedef void ( VULKAN_CALL *vulkan_command_set_scissor_call ) ( vulkan_command_buffer commands, uint32_t first, uint32_t count, const vulkan_rect_2d* scissors );
	typedef void ( VULKAN_CALL *vulkan_command_set_blend_constants_call ) ( vulkan_command_buffer commands, const float* constants );
	typedef void ( VULKAN_CALL *vulkan_command_set_stencil_reference_call ) ( vulkan_command_buffer commands, uint32_t faces, uint32_t reference );
	typedef void ( VULKAN_CALL *vulkan_command_draw_call ) ( vulkan_command_buffer commands, uint32_t vertex_count, uint32_t instance_count, uint32_t first_vertex, uint32_t first_instance );
	typedef void ( VULKAN_CALL *vulkan_command_draw_indexed_call ) ( vulkan_command_buffer commands, uint32_t index_count, uint32_t instance_count, uint32_t first_index, int32_t vertex_offset, uint32_t first_instance );
	typedef void ( VULKAN_CALL *vulkan_command_draw_indirect_call ) ( vulkan_command_buffer commands, vulkan_buffer buffer, uint64_t offset, uint32_t count, uint32_t stride );
	typedef void ( VULKAN_CALL *vulkan_command_dispatch_call ) ( vulkan_command_buffer commands, uint32_t x, uint32_t y, uint32_t z );
	typedef void ( VULKAN_CALL *vulkan_command_dispatch_indirect_call ) ( vulkan_command_buffer commands, vulkan_buffer buffer, uint64_t offset );
	typedef void ( VULKAN_CALL *vulkan_command_copy_buffer_call ) ( vulkan_command_buffer commands, vulkan_buffer source, vulkan_buffer target, uint32_t count, const vulkan_buffer_copy* regions );
	typedef void ( VULKAN_CALL *vulkan_command_copy_image_call ) ( vulkan_command_buffer commands, vulkan_image source, uint32_t source_layout, vulkan_image target, uint32_t target_layout, uint32_t count, const vulkan_image_copy* regions );
	typedef void ( VULKAN_CALL *vulkan_command_copy_buffer_to_image_call ) ( vulkan_command_buffer commands, vulkan_buffer source, vulkan_image target, uint32_t target_layout, uint32_t count, const vulkan_buffer_image_copy* regions );
	typedef void ( VULKAN_CALL *vulkan_command_copy_image_to_buffer_call ) ( vulkan_command_buffer commands, vulkan_image source, uint32_t source_layout, vulkan_buffer target, uint32_t count, const vulkan_buffer_image_copy* regions );
	typedef void ( VULKAN_CALL *vulkan_command_blit_image_call ) ( vulkan_command_buffer commands, vulkan_image source, uint32_t source_layout, vulkan_image target, uint32_t target_layout, uint32_t count, const vulkan_image_blit* regions, uint32_t filter );
	typedef void ( VULKAN_CALL *vulkan_command_clear_color_call ) ( vulkan_command_buffer commands, vulkan_image image, uint32_t layout, const vulkan_clear_color* color, uint32_t count, const vulkan_subresource_range* ranges );
	typedef void ( VULKAN_CALL *vulkan_command_clear_depth_call ) ( vulkan_command_buffer commands, vulkan_image image, uint32_t layout, const vulkan_clear_depth_stencil* value, uint32_t count, const vulkan_subresource_range* ranges );
	typedef void ( VULKAN_CALL *vulkan_command_fill_buffer_call ) ( vulkan_command_buffer commands, vulkan_buffer buffer, uint64_t offset, uint64_t size, uint32_t value );
	typedef void ( VULKAN_CALL *vulkan_command_write_timestamp_call ) ( vulkan_command_buffer commands, uint64_t stage, vulkan_query_pool pool, uint32_t query );
	typedef void ( VULKAN_CALL *vulkan_command_reset_queries_call ) ( vulkan_command_buffer commands, vulkan_query_pool pool, uint32_t first, uint32_t count );
	typedef void ( VULKAN_CALL *vulkan_command_label_begin_call ) ( vulkan_command_buffer commands, const vulkan_label* label );
	typedef void ( VULKAN_CALL *vulkan_command_label_end_call ) ( vulkan_command_buffer commands );
	typedef uint64_t ( VULKAN_CALL *vulkan_buffer_address_call ) ( vulkan_device device, const vulkan_buffer_address_info* info );
	typedef int32_t ( VULKAN_CALL *vulkan_create_rays_call ) ( vulkan_device device, const vulkan_ray_create_info* info, const void* allocator, vulkan_ray_structure* made );
	typedef void ( VULKAN_CALL *vulkan_destroy_rays_call ) ( vulkan_device device, vulkan_ray_structure structure, const void* allocator );
	typedef uint64_t ( VULKAN_CALL *vulkan_ray_address_call ) ( vulkan_device device, const vulkan_ray_address_info* info );
	typedef void ( VULKAN_CALL *vulkan_ray_sizes_call ) ( vulkan_device device, uint32_t where, const vulkan_ray_build_info* info, const uint32_t* counts, vulkan_ray_build_sizes* into );
	typedef void ( VULKAN_CALL *vulkan_command_build_rays_call ) ( vulkan_command_buffer commands, uint32_t count, const vulkan_ray_build_info* infos, const vulkan_ray_build_range* const* ranges );

}

static_assert ( sizeof ( gpu::vulkan_physical_device_limits ) == 504 );
static_assert ( sizeof ( gpu::vulkan_physical_device_properties ) == 824 );
static_assert ( sizeof ( gpu::vulkan_physical_device_features ) == 220 );
static_assert ( sizeof ( gpu::vulkan_features_11 ) == 64 );
static_assert ( sizeof ( gpu::vulkan_features_12 ) == 208 );
static_assert ( sizeof ( gpu::vulkan_features_13 ) == 80 );
static_assert ( sizeof ( gpu::vulkan_memory_properties ) == 520 );
static_assert ( sizeof ( gpu::vulkan_instance_create_info ) == 64 );
static_assert ( sizeof ( gpu::vulkan_device_create_info ) == 72 );
static_assert ( sizeof ( gpu::vulkan_buffer_create_info ) == 56 );
static_assert ( sizeof ( gpu::vulkan_image_create_info ) == 88 );
static_assert ( sizeof ( gpu::vulkan_image_view_create_info ) == 80 );
static_assert ( sizeof ( gpu::vulkan_sampler_create_info ) == 80 );
static_assert ( sizeof ( gpu::vulkan_write_descriptor_set ) == 64 );
static_assert ( sizeof ( gpu::vulkan_graphics_pipeline_create_info ) == 144 );
static_assert ( sizeof ( gpu::vulkan_compute_pipeline_create_info ) == 96 );
static_assert ( sizeof ( gpu::vulkan_depth_stencil_state ) == 104 );
static_assert ( sizeof ( gpu::vulkan_rendering_attachment_info ) == 72 );
static_assert ( sizeof ( gpu::vulkan_rendering_info ) == 72 );
static_assert ( sizeof ( gpu::vulkan_buffer_barrier ) == 80 );
static_assert ( sizeof ( gpu::vulkan_image_barrier ) == 96 );
static_assert ( sizeof ( gpu::vulkan_dependency_info ) == 64 );
static_assert ( sizeof ( gpu::vulkan_submit_info ) == 64 );
static_assert ( sizeof ( gpu::vulkan_semaphore_submit_info ) == 48 );
static_assert ( sizeof ( gpu::vulkan_swapchain_create_info ) == 104 );
static_assert ( sizeof ( gpu::vulkan_present_info ) == 64 );
static_assert ( sizeof ( gpu::vulkan_buffer_image_copy ) == 56 );
static_assert ( sizeof ( gpu::vulkan_image_copy ) == 68 );
static_assert ( sizeof ( gpu::vulkan_image_blit ) == 80 );
static_assert ( sizeof ( gpu::vulkan_mapped_memory_range ) == 40 );
static_assert ( sizeof ( gpu::vulkan_memory_barrier ) == 48 );
static_assert ( sizeof ( gpu::vulkan_extension_properties ) == 260 );
static_assert ( sizeof ( gpu::vulkan_queue_family_properties ) == 24 );
static_assert ( sizeof ( gpu::vulkan_surface_capabilities ) == 52 );
static_assert ( sizeof ( gpu::vulkan_label ) == 40 );
static_assert ( sizeof ( gpu::vulkan_ray_structure_features ) == 40 );
static_assert ( sizeof ( gpu::vulkan_ray_triangles ) == 64 );
static_assert ( sizeof ( gpu::vulkan_ray_geometry ) == 96 );
static_assert ( sizeof ( gpu::vulkan_ray_build_info ) == 80 );
static_assert ( sizeof ( gpu::vulkan_ray_create_info ) == 64 );
static_assert ( sizeof ( gpu::vulkan_ray_build_sizes ) == 40 );
static_assert ( sizeof ( gpu::vulkan_ray_item ) == 64 );
static_assert ( sizeof ( gpu::vulkan_object_name_info ) == 40 );