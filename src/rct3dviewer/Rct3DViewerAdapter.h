/*****************************************************************************
 * Copyright (c) 2026 OpenRCT2 developers
 *
 * This file is part of OpenRCT2.
 * OpenRCT2 is licensed under the GNU General Public License version 3.
 *****************************************************************************/

#pragma once

#include <stdint.h>

#if defined(_WIN32)
	#define RCT3D_OPENRCT2_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
	#define RCT3D_OPENRCT2_EXPORT __attribute__((visibility("default")))
#else
	#define RCT3D_OPENRCT2_EXPORT
#endif

#ifdef __cplusplus
extern "C"
{
#endif

#define RCT3D_OPENRCT2_ABI_VERSION 70u
#define RCT3D_OPENRCT2_DATE_TEXT_CAPACITY 1024u
#define RCT3D_OPENRCT2_STATUS_TEXT_CAPACITY 1024u

typedef struct Rct3DOpenRCT2Context Rct3DOpenRCT2Context;

#pragma pack(push, 1)
typedef struct Rct3DOpenRCT2ParkStatus
{
	int64_t cash;
	uint32_t guests;
	int32_t year;
	int32_t month;
	int32_t day;
	int32_t temperature;
	uint16_t rating;
	uint16_t weather_timer;
	uint8_t no_money;
	uint8_t guest_change;
	uint8_t weather;
	uint8_t next_weather;
	uint8_t weather_gloom;
} Rct3DOpenRCT2ParkStatus;
#pragma pack(pop)

typedef struct Rct3DOpenRCT2SurfaceData
{
	uint32_t terrain_surface_id_hash;
	uint32_t terrain_edge_id_hash;
	uint8_t base_z;
	uint8_t slope_flags;
	uint8_t north_corner_height;
	uint8_t east_corner_height;
	uint8_t south_corner_height;
	uint8_t west_corner_height;
	uint16_t water_height;
	uint8_t grass_state;
	uint8_t can_grow_grass;
	uint8_t surface_palette_index;
	uint8_t park_fences;
} Rct3DOpenRCT2SurfaceData;

#pragma pack(push, 1)
typedef struct Rct3DOpenRCT2PathData
{
	int32_t tile_x;
	int32_t tile_y;
	uint32_t surface_id_hash;
	uint32_t railings_id_hash;
	uint8_t base_z;
	uint8_t clearance_height;
	uint8_t slope_direction;
	uint8_t edges;
	uint8_t corners;
	uint8_t flags;
	uint8_t railings_support_type;
	uint8_t support_orientation;
	uint32_t addition_id_hash;
	uint8_t addition_flags;
} Rct3DOpenRCT2PathData;
#pragma pack(pop)

enum Rct3DOpenRCT2ObstacleKind
{
	RCT3D_OBSTACLE_OTHER = 0,
	RCT3D_OBSTACLE_WALL = 1,
	RCT3D_OBSTACLE_SMALL_SCENERY = 2,
	RCT3D_OBSTACLE_LARGE_SCENERY = 3,
};

enum Rct3DOpenRCT2SceneryFlags
{
	RCT3D_SCENERY_OCCUPIES_FULL_TILE = 1,
	RCT3D_SCENERY_V_OFFSET_CENTRE = 2,
	RCT3D_SCENERY_ALLOW_SUPPORTS_ABOVE = 4,
};

#pragma pack(push, 1)
typedef struct Rct3DOpenRCT2ObstacleData
{
	int32_t tile_x;
	int32_t tile_y;
	uint8_t base_height;
	uint8_t clearance_height;
	uint8_t kind;
	uint8_t scenery_flags;
	uint8_t occupied_quadrants;
	int32_t support_z;
} Rct3DOpenRCT2ObstacleData;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct Rct3DOpenRCT2TreeData
{
	int32_t x;
	int32_t y;
	int32_t z;
	uint8_t direction;
	uint8_t reserved[3];
	uint32_t object_id_hash;
} Rct3DOpenRCT2TreeData;

typedef struct Rct3DOpenRCT2SmallSceneryData
{
	int32_t x;
	int32_t y;
	int32_t z;
	uint32_t object_id_hash;
	uint8_t direction;
	uint8_t primary_palette_index;
	uint8_t secondary_palette_index;
	uint8_t tertiary_palette_index;
} Rct3DOpenRCT2SmallSceneryData;

typedef struct Rct3DOpenRCT2WallSceneryData
{
	int32_t tile_x;
	int32_t tile_y;
	uint8_t base_height;
	uint8_t direction;
	uint8_t slope;
	uint8_t height;
	uint8_t primary_palette_index;
	uint8_t secondary_palette_index;
	uint8_t tertiary_palette_index;
	uint8_t reserved;
	uint32_t object_id_hash;
} Rct3DOpenRCT2WallSceneryData;
#pragma pack(pop)

typedef struct Rct3DOpenRCT2VehicleData
{
	uint16_t entity_id;
	int32_t x;
	int32_t y;
	int32_t z;
	uint8_t orientation;
	uint8_t pitch;
	uint8_t roll;
	uint8_t body_palette_index;
	float pitch_radians;
	float roll_radians;
	uint16_t ride_id;
	uint16_t train_head_entity_id;
	uint8_t current_station;
	uint8_t status;
	int32_t track_location_x;
	int32_t track_location_y;
	int32_t track_location_z;
	uint16_t track_progress;
	uint16_t track_progress_total;
	uint16_t track_type_and_direction;
	uint8_t track_subposition;
	uint8_t trim_palette_index;
	int16_t swing_position;
	uint32_t object_id_hash;
	uint8_t vehicle_type;
	uint8_t paint_style;
	uint16_t rotation_frame_mask;
	uint8_t spin_position;
	uint8_t has_independent_spin;
	uint8_t is_reversed;
	uint8_t tertiary_palette_index;
} Rct3DOpenRCT2VehicleData;

/* Sound IDs are native OpenRCT2 SoundId values; 255 means no sound.
 * Only LOOP_FRICTION and LOOP_LIFT are safe looping candidates. All other
 * classes, including unknown IDs, must not be looped. Volumes are native
 * 0..255 values, not linear gains. Velocity is signed 16.16 mph.
 * Coordinates are native world units. Join entity_id to vehicle data for
 * train-head identity; sound2_flags contains native lift-hill bit 1. */
#define RCT3D_AUDIO_SOUND_NONE 0u
#define RCT3D_AUDIO_SOUND_LOOP_FRICTION 1u
#define RCT3D_AUDIO_SOUND_LOOP_LIFT 2u
#define RCT3D_AUDIO_SOUND_SCREAM 3u
#define RCT3D_AUDIO_SOUND_OTHER 4u
#pragma pack(push, 1)
typedef struct Rct3DOpenRCT2VehicleAudio
{
    uint16_t entity_id, ride_id;
    int32_t x, y, z, velocity;
    uint16_t sound2_flags;
    uint8_t sound1_id, sound1_volume, sound1_class;
    uint8_t sound2_id, sound2_volume, sound2_class;
    int8_t doppler_shift;
    uint8_t frequency_doubled; /* car entry doubleSoundFrequency bit 0 */
} Rct3DOpenRCT2VehicleAudio;

/* Station is slot zero, matching native default ride music positioning.
 * music_object_index and tune_id are native slots (null = 65535 / 255).
 * music_position is a native PCM byte offset, not a byte offset in the asset;
 * it may not advance in the headless adapter. track_length and bytes_per_tick
 * are native metadata, which may be approximate with the dummy audio backend.
 * status: 0 closed, 1 open, 2 testing, 3 simulating; music_enabled is the
 * native flag, not proof of audible playback. Circus uses special sound logic.
 * music_stopped_by_breakdown is the current native stop predicate, not an
 * event: pending or broken, non-control-failure, and modifier == 255. */
typedef struct Rct3DOpenRCT2RideAudio
{
    uint16_t ride_id, music_object_index;
    uint32_t music_object_id_hash, music_position;
    uint64_t track_length, bytes_per_tick;
    int32_t station_x, station_y, station_z;
    int32_t sample_rate;
    uint32_t track_count;
    uint8_t status, music_enabled, tune_id, station_valid;
    uint8_t breakdown_pending, broken_down, breakdown_sound_modifier;
    uint8_t music_stopped_by_breakdown;
} Rct3DOpenRCT2RideAudio;
#pragma pack(pop)

typedef struct Rct3DOpenRCT2VehiclePathSample
{
	uint32_t path_id;
	int32_t x;
	int32_t y;
	int32_t z;
	float pitch_radians;
	float roll_radians;
	uint16_t ride_id;
	uint8_t orientation;
	uint8_t track_subposition;
	int32_t track_location_x;
	int32_t track_location_y;
	int32_t track_location_z;
	uint16_t track_progress;
	uint16_t track_progress_total;
	uint16_t track_type_and_direction;
} Rct3DOpenRCT2VehiclePathSample;

#pragma pack(push, 1)
typedef struct Rct3DOpenRCT2PeepData
{
	uint16_t entity_id;
	int32_t x;
	int32_t y;
	int32_t z;
	uint8_t state;
	uint16_t ride_id;
	uint8_t station_index;
	uint8_t train_index;
	uint8_t car_index;
	uint8_t seat_index;
	uint16_t train_head_entity_id;
	uint16_t vehicle_entity_id;
	uint8_t reserved;
} Rct3DOpenRCT2PeepData;

/* Sprite IDs are indexed by native camera rotation 0..3. Positions are native units. */
typedef struct Rct3DOpenRCT2PeepRenderData
{
    uint16_t entity_id;
    int32_t x, y, z;
    uint8_t primary_colour, secondary_colour, accessory_colour, is_guest;
    uint32_t sprite_id_0, sprite_id_1, sprite_id_2, sprite_id_3;
    uint32_t accessory_id_0, accessory_id_1, accessory_id_2, accessory_id_3;
} Rct3DOpenRCT2PeepRenderData;

typedef struct Rct3DOpenRCT2PeepRenderSpriteInfo
{
    int16_t width, height, offset_x, offset_y;
    uint8_t is_accessory;
} Rct3DOpenRCT2PeepRenderSpriteInfo;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct Rct3DOpenRCT2TrackData
{
	int32_t tile_x;
	int32_t tile_y;
	uint16_t track_type;
	uint8_t sequence;
	uint8_t direction;
	uint8_t base_height;
	uint8_t main_palette_index;
	uint8_t additional_palette_index;
	uint8_t support_palette_index;
	uint8_t sequence_count;
	int8_t sequence_offset_x;
	int8_t sequence_offset_y;
	int8_t sequence_offset_z;
	uint8_t clearance_height;
	int8_t rotation_begin;
	int8_t rotation_end;
	int8_t spline_z_begin;
	int8_t spline_z_end;
	uint16_t ride_id;
	uint16_t ride_type;
	int8_t roll_begin;
	int8_t roll_end;
	uint8_t has_chain_lift;
	uint8_t is_ride_platform_base;
	uint8_t tunnel_side_mask;
	uint8_t connection_side_mask;
	uint8_t is_shop_or_facility;
	uint32_t object_id_hash;
	uint8_t is_invisible;
	/* Maze tiles: unrotated native 16-bit mask and raw wall style
	 * (0 brick, 1 hedge, 2 ice, 3 wood). Both are zero for other tracks.
	 * Maze sequence is 0, count is 1, and sequence offsets are zero. */
	uint16_t maze_entry;
	uint8_t maze_style;
	uint8_t is_inverted_variant;
} Rct3DOpenRCT2TrackData;

typedef struct Rct3DOpenRCT2RideEntranceData
{
	int32_t tile_x;
	int32_t tile_y;
	uint16_t ride_id;
	uint8_t station_index;
	uint8_t entrance_type;
	uint8_t base_height;
	uint8_t direction;
	uint8_t clearance_height;
	uint32_t station_object_id_hash;
} Rct3DOpenRCT2RideEntranceData;

typedef struct Rct3DOpenRCT2PaletteEntry
{
	uint8_t red;
	uint8_t green;
	uint8_t blue;
	uint8_t alpha;
} Rct3DOpenRCT2PaletteEntry;
#pragma pack(pop)

#define RCT3D_OPENRCT2_PATH_FLAG_SLOPED (1u << 0)
#define RCT3D_OPENRCT2_PATH_FLAG_QUEUE (1u << 1)
#define RCT3D_OPENRCT2_PATH_FLAG_INVISIBLE (1u << 2)
#define RCT3D_OPENRCT2_PATH_ADDITION_FLAG_LAMP (1u << 0)
#define RCT3D_OPENRCT2_PATH_ADDITION_FLAG_BROKEN (1u << 1)
#define RCT3D_OPENRCT2_PATH_ADDITION_FLAG_BENCH (1u << 2)
#define RCT3D_OPENRCT2_PATH_ADDITION_FLAG_BIN (1u << 3)

typedef enum Rct3DOpenRCT2Status
{
	RCT3D_OPENRCT2_OK = 0,
	RCT3D_OPENRCT2_INVALID_ARGUMENT = 1,
	RCT3D_OPENRCT2_INVALID_STATE = 2,
	RCT3D_OPENRCT2_INITIALIZATION_FAILED = 3,
	RCT3D_OPENRCT2_PARK_LOAD_FAILED = 4,
	RCT3D_OPENRCT2_BUFFER_TOO_SMALL = 5,
	RCT3D_OPENRCT2_WRONG_THREAD = 6,
	RCT3D_OPENRCT2_INTERNAL_ERROR = 7
} Rct3DOpenRCT2Status;

RCT3D_OPENRCT2_EXPORT uint32_t rct3d_openrct2_get_abi_version(void);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_initialize(
	const char* openrct2_path_utf8, Rct3DOpenRCT2Context** out_context);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_load_park(
	Rct3DOpenRCT2Context* context, const char* park_path_utf8);
/* Park-scoped UTF-8 JSON array of Category, Hash, Identifier and Descriptor
 * records. Legacy path surface identifiers may be mapped aliases. Descriptor is
 * diagnostic for legacy objects or objects with missing identifiers, otherwise empty.
 * required_capacity includes the NUL; capacity 0 queries the required size.
 * A nonzero insufficient capacity returns BUFFER_TOO_SMALL without copying. */
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_object_identities(
	Rct3DOpenRCT2Context* context, char* output, uint64_t capacity, uint64_t* required_capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_map_dimensions(
	Rct3DOpenRCT2Context* context, int32_t* width, int32_t* height);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_surface_data(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2SurfaceData* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_path_count(
	Rct3DOpenRCT2Context* context, uint64_t* count);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_path_data(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2PathData* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_tree_count(
	Rct3DOpenRCT2Context* context, uint64_t* count);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_tree_data(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2TreeData* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_small_scenery_count(
	Rct3DOpenRCT2Context* context, uint64_t* count);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_small_scenery_data(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2SmallSceneryData* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_wall_scenery_count(
	Rct3DOpenRCT2Context* context, uint64_t* count);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_wall_scenery_data(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2WallSceneryData* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_obstacle_count(
	Rct3DOpenRCT2Context* context, uint64_t* count);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_obstacle_data(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2ObstacleData* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_track_count(
	Rct3DOpenRCT2Context* context, uint64_t* count);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_track_data(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2TrackData* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_ride_entrance_count(
	Rct3DOpenRCT2Context* context, uint64_t* count);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_ride_entrance_data(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2RideEntranceData* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_palette_data(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2PaletteEntry* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_water_colour(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2PaletteEntry* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_advance_simulation(Rct3DOpenRCT2Context* context);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_pause_state(Rct3DOpenRCT2Context* context, int32_t* is_paused);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_toggle_pause(Rct3DOpenRCT2Context* context, int32_t* is_paused);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_time_of_day_hours(
	Rct3DOpenRCT2Context* context, float* hours);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_park_status(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2ParkStatus* output,
	char* date_text_utf8, uint32_t date_text_capacity, uint32_t* date_text_length,
	char* money_text_utf8, uint32_t money_text_capacity, uint32_t* money_text_length,
	char* temperature_text_utf8, uint32_t temperature_text_capacity, uint32_t* temperature_text_length);
/* StandardPalette is unlit. Remap is colour_count rows of 256 palette indices.
 * Source or remapped index 0 is transparent. */
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_peep_render_palette(
    Rct3DOpenRCT2Context* context, Rct3DOpenRCT2PaletteEntry* output, uint64_t capacity);
/* Enumerates renderable images of all loaded peep animation objects and built-in accessories; version changes when that set changes.
 * Query with capacity 0, then copy count IDs. Version is scoped to the current park. */
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_peep_render_catalog(
    Rct3DOpenRCT2Context* context, uint32_t* ids, uint64_t capacity, uint64_t* count, uint64_t* version);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_peep_render_remaps(
	Rct3DOpenRCT2Context* context, uint8_t* output, uint64_t capacity, uint32_t* colour_count);
/* Base mapping for two-colour sprites before substituting the two 12-entry ramps. */
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_peep_render_secondary_base_remap(
    Rct3DOpenRCT2Context* context, uint8_t* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_peep_render_count(Rct3DOpenRCT2Context* context, uint64_t* count);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_peep_render_data(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2PeepRenderData* output, uint64_t capacity);
/* Only sprite IDs in the current peep catalog are accepted. Query info with capacity 0;
 * otherwise indices and coverage each require width*height bytes. Coverage is 0 or 255. */
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_peep_render_sprite(
	Rct3DOpenRCT2Context* context, uint32_t sprite_id, Rct3DOpenRCT2PeepRenderSpriteInfo* info,
	uint8_t* indices, uint8_t* coverage, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_vehicle_count(
	Rct3DOpenRCT2Context* context, uint64_t* count);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_vehicle_data(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2VehicleData* output, uint64_t capacity);
/* Same positioned-vehicle population as get_vehicle_count. */
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_vehicle_audio(
    Rct3DOpenRCT2Context* context, Rct3DOpenRCT2VehicleAudio* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_ride_audio_count(
    Rct3DOpenRCT2Context* context, uint64_t* count);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_ride_audio(
    Rct3DOpenRCT2Context* context, Rct3DOpenRCT2RideAudio* output, uint64_t capacity);
/* Copies the exact UTF-8 object identifier including its NUL terminator.
 * required_capacity includes the terminator; capacity 0 queries the size.
 * A missing music object returns INVALID_STATE. */
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_ride_music_identifier(
    Rct3DOpenRCT2Context* context, uint16_t ride_id, char* output, uint64_t capacity, uint64_t* required_capacity);
/* Read original music track file bytes, not decoded PCM or asset-pack overrides.
 * A zero capacity queries total_size. Reads at most capacity bytes from offset;
 * offset == total_size is valid. Outputs are caller-owned, never borrowed. */
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_read_music_asset(
    Rct3DOpenRCT2Context* context, uint16_t ride_id, uint32_t track_index, uint64_t offset,
    uint8_t* output, uint64_t capacity, uint64_t* total_size, uint64_t* bytes_read);
/* CSS is a container with a sample index; ENCODED is a complete original
 * WAV, OGG, FLAC, or other file, identified by its contents, not decoded PCM.
 * For ENCODED sample_index is RCT3D_AUDIO_NO_SAMPLE_INDEX. Values are uint32_t
 * for ABI stability. Sound IDs outside the native supported range are invalid. */
#define RCT3D_AUDIO_ASSET_CSS 1u
#define RCT3D_AUDIO_ASSET_ENCODED 2u
#define RCT3D_AUDIO_NO_SAMPLE_INDEX UINT32_MAX
/* capacity 0 queries total_size; offset may equal total_size. Reads at most
 * capacity bytes into caller-owned storage. Missing assets return INVALID_STATE;
 * malformed CSS returns INVALID_STATE with details in get_last_error. */
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_read_sound_asset(
    Rct3DOpenRCT2Context* context, uint8_t sound_id, uint64_t offset,
    uint8_t* output, uint64_t capacity, uint64_t* total_size, uint64_t* bytes_read,
    uint32_t* kind, uint32_t* sample_index, int32_t* modifier);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_vehicle_path_sample_count(
	Rct3DOpenRCT2Context* context, uint64_t* count);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_copy_vehicle_path_samples(
	Rct3DOpenRCT2Context* context, Rct3DOpenRCT2VehiclePathSample* output, uint64_t capacity);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_vehicle_look_ahead(
	Rct3DOpenRCT2Context* context, uint16_t entity_id, float distance,
	Rct3DOpenRCT2VehiclePathSample* start, Rct3DOpenRCT2VehiclePathSample* end, float* amount, int32_t* available);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_create_peep(
	Rct3DOpenRCT2Context* context, int32_t x, int32_t y, int32_t z, uint16_t* entity_id);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_move_peep(
	Rct3DOpenRCT2Context* context, uint16_t entity_id, int32_t x, int32_t y, int32_t z, uint8_t direction);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_take_control_peep(
	Rct3DOpenRCT2Context* context, uint16_t entity_id, int32_t x, int32_t y, int32_t z, uint8_t direction);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_release_peep(
	Rct3DOpenRCT2Context* context, uint16_t entity_id);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_enter_ride(
	Rct3DOpenRCT2Context* context, uint16_t entity_id, uint16_t ride_id, uint8_t station_index);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_get_peep_data(
	Rct3DOpenRCT2Context* context, uint16_t entity_id, Rct3DOpenRCT2PeepData* output);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_remove_peep(
	Rct3DOpenRCT2Context* context, uint16_t entity_id);
RCT3D_OPENRCT2_EXPORT const char* rct3d_openrct2_get_last_error(void);
RCT3D_OPENRCT2_EXPORT int32_t rct3d_openrct2_shutdown(Rct3DOpenRCT2Context* context);

#ifdef __cplusplus
}
#endif
