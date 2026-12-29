/*****************************************************************************
 * Copyright (c) 2026 OpenRCT2 developers
 *
 * This file is part of OpenRCT2.
 * OpenRCT2 is licensed under the GNU General Public License version 3.
 *****************************************************************************/

#include "Rct3DViewerAdapter.h"

#include "../openrct2-ui/UiStringIds.h"
#include "../openrct2/Context.h"
#include "../openrct2/audio/Audio.h"
#include "../openrct2/audio/AudioContext.h"
#include "../openrct2/audio/AudioSource.h"
#include "../openrct2/core/Json.hpp"
#include "../openrct2/object/AudioObject.h"
#include "../openrct2/object/MusicObject.h"
#include "../openrct2/ride/RideManager.hpp"
#include "../openrct2/ride/RideEntry.h"
#include "../openrct2/ui/UiContext.h"
#include "../openrct2/Date.h"
#include "../openrct2/Game.h"
#include "../openrct2/entity/Guest.h"
#include "../openrct2/entity/Staff.h"
#include "../openrct2/entity/EntityList.h"
#include "../openrct2/GameState.h"
#include "../openrct2/config/Config.h"
#include "../openrct2/localisation/CurrencyTypes.h"
#include "../openrct2/localisation/Formatter.h"
#include "../openrct2/localisation/Formatting.h"
#include "../openrct2/localisation/Localisation.Date.h"
#include "../openrct2/interface/Cursors.h"
#include "../openrct2/management/Marketing.h"
#include "../openrct2/OpenRCT2.h"
#include "../openrct2/PlatformEnvironment.h"
#include "../openrct2/drawing/Colour.h"
#include "../openrct2/drawing/ColourMap.h"
#include "../openrct2/drawing/Drawing.h"
#include "../openrct2/drawing/Drawing.Sprite.h"
#include "../openrct2/drawing/ImageImporter.h"
#include "../openrct2/drawing/Palette.h"
#include "../openrct2/drawing/PaletteType.h"
#include "../openrct2/object/WaterEntry.h"
#include "../openrct2/object/Object.h"
#include "../openrct2/object/ObjectManager.h"
#include "../openrct2/object/PeepAnimationsObject.h"
#include "../openrct2/object/ObjectLimits.h"
#include "../openrct2/object/SmallSceneryEntry.h"
#include "../openrct2/object/WallSceneryEntry.h"
#include "../openrct2/object/FootpathObject.h"
#include "../openrct2/object/FootpathRailingsObject.h"
#include "../openrct2/object/FootpathSurfaceObject.h"
#include "../openrct2/object/PathAdditionEntry.h"
#include "../openrct2/object/StationObject.h"
#include "../openrct2/object/TerrainEdgeObject.h"
#include "../openrct2/paint/tile_element/Paint.Path.h"
#include "../openrct2/paint/entity/Paint.Peep.h"
#include "../openrct2/peep/PeepSpriteIds.h"
#include "../openrct2/object/TerrainSurfaceObject.h"
#include "../openrct2/park/Legacy.h"
#include "../openrct2/rct2/RCT2.h"
#include "../openrct2/ride/Vehicle.h"
#include "../openrct2/ride/VehicleGeometry.h"
#include "../openrct2/ride/VehicleSubpositionData.h"
#include "../openrct2/ride/Ride.h"
#include "../openrct2/ride/RideData.h"
#include "../openrct2/ride/TrackData.h"
#include "../openrct2/ride/TrackIteration.h"
#include "../openrct2/ride/ted/TrackElementDescriptor.h"
#include "../openrct2/ride/RideColour.h"
#include "../openrct2/scenario/Scenario.h"
#include "../openrct2/world/Footpath.h"
#include "../openrct2/world/Map.h"
#include "../openrct2/world/Scenery.h"
#include "../openrct2/world/Weather.h"
#include "../openrct2/world/tile_element/Slope.h"
#include "../openrct2/world/tile_element/PathElement.h"
#include "../openrct2/world/tile_element/EntranceElement.h"
#include "../openrct2/world/tile_element/SurfaceElement.h"
#include "../openrct2/world/tile_element/SmallSceneryElement.h"
#include "../openrct2/world/tile_element/LargeSceneryElement.h"
#include "../openrct2/world/tile_element/WallElement.h"
#include "../openrct2/world/tile_element/TrackElement.h"
#include "../openrct2/world/tile_element/TileElement.h"
#include "../openrct2/world/tile_element/TileElementType.h"

#include <filesystem>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <thread>

static_assert(sizeof(Rct3DOpenRCT2VehicleAudio) == 30);
static_assert(sizeof(Rct3DOpenRCT2RideAudio) == 56);
static_assert(sizeof(Rct3DOpenRCT2ParkStatus) == 37);
static_assert(sizeof(Rct3DOpenRCT2SurfaceData) == 20);
static_assert(offsetof(Rct3DOpenRCT2SurfaceData, surface_palette_index) == 18);
static_assert(offsetof(Rct3DOpenRCT2SurfaceData, park_fences) == 19);
static_assert(sizeof(Rct3DOpenRCT2PathData) == 29);
static_assert(sizeof(Rct3DOpenRCT2TreeData) == 20);
static_assert(sizeof(Rct3DOpenRCT2SmallSceneryData) == 20);
static_assert(sizeof(Rct3DOpenRCT2WallSceneryData) == 20);
static_assert(sizeof(Rct3DOpenRCT2ObstacleData) == 17);
static_assert(offsetof(Rct3DOpenRCT2ObstacleData, support_z) == 13);
static_assert(sizeof(Rct3DOpenRCT2VehicleData) == 72);
static_assert(offsetof(Rct3DOpenRCT2VehicleData, body_palette_index) == 19);
static_assert(offsetof(Rct3DOpenRCT2VehicleData, trim_palette_index) == 55);
static_assert(offsetof(Rct3DOpenRCT2VehicleData, object_id_hash) == 60);
static_assert(offsetof(Rct3DOpenRCT2VehicleData, rotation_frame_mask) == 66);
static_assert(offsetof(Rct3DOpenRCT2VehicleData, spin_position) == 68);
static_assert(offsetof(Rct3DOpenRCT2VehicleData, has_independent_spin) == 69);
static_assert(offsetof(Rct3DOpenRCT2VehicleData, is_reversed) == 70);
static_assert(offsetof(Rct3DOpenRCT2VehicleData, tertiary_palette_index) == 71);
static_assert(sizeof(Rct3DOpenRCT2VehiclePathSample) == 48);
static_assert(offsetof(Rct3DOpenRCT2VehiclePathSample, track_location_x) == 28);
static_assert(sizeof(Rct3DOpenRCT2PeepData) == 26);
static_assert(sizeof(Rct3DOpenRCT2PeepRenderData) == 50);
static_assert(sizeof(Rct3DOpenRCT2PeepRenderSpriteInfo) == 9);
static_assert(sizeof(Rct3DOpenRCT2TrackData) == 45);
static_assert(offsetof(Rct3DOpenRCT2TrackData, object_id_hash) == 36);
static_assert(offsetof(Rct3DOpenRCT2TrackData, is_invisible) == 40);
static_assert(offsetof(Rct3DOpenRCT2TrackData, maze_entry) == 41);
static_assert(offsetof(Rct3DOpenRCT2TrackData, maze_style) == 43);
static_assert(offsetof(Rct3DOpenRCT2TrackData, is_inverted_variant) == 44);
static_assert(sizeof(Rct3DOpenRCT2RideEntranceData) == 19);
static_assert(offsetof(Rct3DOpenRCT2RideEntranceData, station_object_id_hash) == 15);
static_assert(sizeof(Rct3DOpenRCT2PaletteEntry) == 4);

struct Rct3DOpenRCT2Context
{
    std::unique_ptr<OpenRCT2::IContext> openrct2;
    std::thread::id ownerThread;
    bool parkLoaded = false;
    bool previousHeadless = false;
    bool previousNoGraphics = false;
    bool processSettingsCaptured = false;
    std::string previousDataPath;
    std::set<uint32_t> peepRenderSpriteIds;
    std::vector<std::string> peepRenderCatalogObjects;
    uint64_t peepRenderCatalogVersion = 0;
    uint16_t peepEntityId = UINT16_MAX;
};

namespace
{
    std::mutex gAdapterMutex;
    Rct3DOpenRCT2Context* gActiveContext = nullptr;
    thread_local std::string gLastError;

    class ScopedDisableAutosave
    {
    public:
        ScopedDisableAutosave()
            : _frequency(OpenRCT2::Config::Get().general.autosaveFrequency), _previousFrequency(_frequency)
        {
            _frequency = AUTOSAVE_NEVER;
        }
        ~ScopedDisableAutosave() { _frequency = _previousFrequency; }

    private:
        int32_t& _frequency;
        int32_t _previousFrequency;
    };

    // AudioObject owns each source until unload; no mixer or audio device is created.
    class CapturedAudioSource final : public OpenRCT2::Audio::IAudioSource
    {
    public:
        CapturedAudioSource(std::unique_ptr<OpenRCT2::IStream> sourceStream, uint32_t assetKind, uint32_t sampleIndex)
            : stream(std::move(sourceStream)), kind(assetKind), index(sampleIndex), length(stream->GetLength()) {}
        void Release() override { delete this; }
        bool IsReleased() const override { return false; }
        // MusicObject uses these methods during loading. Preserve its dummy-backend fallback.
        int32_t GetBytesPerSecond() const override { return 1378 * 40; }
        uint64_t GetLength() const override { return length; }
        size_t Read(void*, uint64_t, size_t) override { return 0; }
        std::unique_ptr<OpenRCT2::IStream> stream;
        uint32_t kind;
        uint32_t index;
        uint64_t length;
    };

    class CaptureAudioContext final : public OpenRCT2::Audio::IAudioContext
    {
    public:
        OpenRCT2::Audio::IAudioMixer* GetMixer() override { return nullptr; }
        std::vector<std::string> GetOutputDevices() override { return {}; }
        void SetOutputDevice(const std::string&) override {}
        OpenRCT2::Audio::IAudioSource* CreateStreamFromCSS(
            std::unique_ptr<OpenRCT2::IStream> stream, uint32_t index) override
        {
            return new CapturedAudioSource(std::move(stream), RCT3D_AUDIO_ASSET_CSS, index);
        }
        OpenRCT2::Audio::IAudioSource* CreateStreamFromWAV(std::unique_ptr<OpenRCT2::IStream> stream) override
        {
            return new CapturedAudioSource(std::move(stream), RCT3D_AUDIO_ASSET_ENCODED, RCT3D_AUDIO_NO_SAMPLE_INDEX);
        }
        void StartTitleMusic() override {}
        void ToggleAllSounds() override {}
        void PauseSounds() override {}
        void UnpauseSounds() override {}
        void StopAll() override {}
        void StopCrowdSound() override {}
        void StopRideMusic() override {}
        void StopTitleMusic() override {}
        void StopVehicleSounds() override {}
    };

    uint8_t ClassifyVehicleSound(OpenRCT2::Audio::SoundId id, bool secondary)
    {
        using OpenRCT2::Audio::SoundId;
        switch (id)
        {
            case SoundId::null: case SoundId::noScream: return RCT3D_AUDIO_SOUND_NONE;
            case SoundId::scream1: case SoundId::scream2: case SoundId::scream3:
            case SoundId::scream4: case SoundId::scream5: case SoundId::scream6:
            case SoundId::scream7: case SoundId::scream8: return RCT3D_AUDIO_SOUND_SCREAM;
            default: break;
        }
        if (secondary)
        {
            switch (id)
            {
                case SoundId::liftClassic: case SoundId::liftFrictionWheels: case SoundId::liftArrow:
                case SoundId::liftWood: case SoundId::liftWildMouse: case SoundId::liftBM:
                case SoundId::liftRMC: case SoundId::liftFlume: return RCT3D_AUDIO_SOUND_LOOP_LIFT;
                default: return RCT3D_AUDIO_SOUND_OTHER;
            }
        }
        switch (id)
        {
            case SoundId::liftClassic: case SoundId::trackFrictionClassicWood: case SoundId::frictionClassic:
            case SoundId::goKartEngine: case SoundId::trackFrictionTrain: case SoundId::trackFrictionWater:
            case SoundId::trackFrictionWood: case SoundId::trackFrictionBM: case SoundId::trackFrictionRMC:
            case SoundId::liftFrictionWheels: case SoundId::liftArrow: case SoundId::liftWood:
            case SoundId::liftWildMouse: case SoundId::liftBM: case SoundId::liftRMC: case SoundId::liftFlume:
                return RCT3D_AUDIO_SOUND_LOOP_FRICTION;
            default: return RCT3D_AUDIO_SOUND_OTHER;
        }
    }

    class ScopedNoGraphicsOverride
    {
    public:
        ScopedNoGraphicsOverride()
            : _previousValue(OpenRCT2::gOpenRCT2NoGraphics)
        {
            OpenRCT2::gOpenRCT2NoGraphics = false;
        }

        ~ScopedNoGraphicsOverride()
        {
            OpenRCT2::gOpenRCT2NoGraphics = _previousValue;
        }

        ScopedNoGraphicsOverride(const ScopedNoGraphicsOverride&) = delete;
        ScopedNoGraphicsOverride& operator=(const ScopedNoGraphicsOverride&) = delete;

    private:
        bool _previousValue;
    };

    uint32_t HashTerrainSurfaceIdentifier(std::string_view identifier)
    {
        uint32_t hash = 2166136261u;
        for (const auto character : identifier)
        {
            hash ^= static_cast<uint8_t>(character);
            hash *= 16777619u;
        }
        return hash;
    }

    uint32_t HashTerrainEdgeIdentifier(std::string_view identifier)
    {
        uint32_t hash = 2166136261u;
        for (const auto character : identifier)
        {
            hash ^= static_cast<uint8_t>(character);
            hash *= 16777619u;
        }
        return hash;
    }

    uint32_t HashObjectIdentifier(std::string_view identifier)
    {
        uint32_t hash = 2166136261u;
        for (const auto character : identifier)
        {
            hash ^= static_cast<uint8_t>(character);
            hash *= 16777619u;
        }
        return hash;
    }

    json_t MakeObjectIdentityCatalog()
    {
        auto records = json_t::array();
        auto& manager = OpenRCT2::GetContext()->GetObjectManager();
        const auto add = [&records](const char* category, const OpenRCT2::Object& object,
                             std::string_view identifier, bool ride) {
            const auto& descriptor = object.GetDescriptor();
            const auto descriptorText = descriptor.ToString();
            const auto hash = HashObjectIdentifier(ride && identifier.empty() ? std::string_view(descriptorText) : identifier);
            json_t record = { { "Category", category }, { "Hash", hash }, { "Identifier", std::string(identifier) },
                { "Descriptor", "" } };
            if (descriptor.GetType() == OpenRCT2::ObjectType::paths
                || descriptor.Generation == OpenRCT2::ObjectGeneration::dat || object.GetIdentifier().empty())
                record["Descriptor"] = descriptorText;
            records.push_back(std::move(record));
        };
        const auto addType = [&manager, &add](OpenRCT2::ObjectType type, size_t limit, const char* category, bool ride = false) {
            for (size_t slot = 0; slot < limit; ++slot)
            {
                const auto* object = manager.GetLoadedObject(type, slot);
                if (object != nullptr) add(category, *object, object->GetIdentifier(), ride);
            }
        };
        addType(OpenRCT2::ObjectType::pathAdditions, OpenRCT2::kMaxPathAdditionObjects, "accessory");
        addType(OpenRCT2::ObjectType::walls, OpenRCT2::kMaxWallSceneryObjects, "wall");
        addType(OpenRCT2::ObjectType::smallScenery, OpenRCT2::kMaxSmallSceneryObjects, "small_scenery");
        addType(OpenRCT2::ObjectType::footpathSurface, OpenRCT2::kMaxFootpathSurfaceObjects, "surface");
        addType(OpenRCT2::ObjectType::footpathRailings, OpenRCT2::kMaxFootpathRailingsObjects, "railing");
        addType(OpenRCT2::ObjectType::ride, OpenRCT2::kMaxRideObjects, "ride", true);
        for (size_t slot = 0; slot < OpenRCT2::kMaxPathObjects; ++slot)
        {
            const auto* object = manager.GetLoadedObject(OpenRCT2::ObjectType::paths, slot);
            if (object == nullptr) continue;
            add("railing", *object, object->GetIdentifier(), false);
            const auto* mapping = GetFootpathMapping(object->GetDescriptor());
            if (mapping == nullptr)
            {
                add("surface", *object, object->GetIdentifier(), false);
            }
            else
            {
                add("surface", *object, mapping->NormalSurface, false);
                add("surface", *object, mapping->QueueSurface, false);
            }
        }
        return records;
    }

    Rct3DOpenRCT2PathData MakePathData(const OpenRCT2::PathElement& path, int32_t tileX, int32_t tileY)
    {
        const auto* surfaceObject = path.hasLegacyPathEntry()
            ? static_cast<const OpenRCT2::Object*>(path.getLegacyPathEntry())
            : static_cast<const OpenRCT2::Object*>(path.getSurfaceEntry());
        const auto* railingsObject = path.hasLegacyPathEntry()
            ? static_cast<const OpenRCT2::Object*>(path.getLegacyPathEntry())
            : static_cast<const OpenRCT2::Object*>(path.getRailingsEntry());
        auto surfaceIdentifier = surfaceObject == nullptr ? std::string_view{} : surfaceObject->GetIdentifier();
        if (path.hasLegacyPathEntry() && surfaceObject != nullptr)
        {
            const auto* mapping = GetFootpathMapping(surfaceObject->GetDescriptor());
            if (mapping != nullptr)
                surfaceIdentifier = path.isQueue() ? mapping->QueueSurface : mapping->NormalSurface;
        }
        const auto* railingsDescriptor = path.getRailingsDescriptor();
        const auto* additionEntry = path.getAdditionEntry();
        const auto* additionObject = additionEntry == nullptr
            ? nullptr
            : OpenRCT2::GetContext()->GetObjectManager().GetLoadedObject(
                  OpenRCT2::ObjectType::pathAdditions, path.getAdditionEntryIndex());

        uint8_t flags = 0;
        if (path.isSloped())
        {
            flags |= RCT3D_OPENRCT2_PATH_FLAG_SLOPED;
        }
        if (path.isQueue())
        {
            flags |= RCT3D_OPENRCT2_PATH_FLAG_QUEUE;
        }
        if (path.isInvisible())
        {
            flags |= RCT3D_OPENRCT2_PATH_FLAG_INVISIBLE;
        }

        uint8_t additionFlags = 0;
        if (additionEntry != nullptr && additionEntry->flags.has(OpenRCT2::PathAdditionFlag::lamp))
        {
            additionFlags |= RCT3D_OPENRCT2_PATH_ADDITION_FLAG_LAMP;
        }
        if (additionEntry != nullptr && additionEntry->flags.has(OpenRCT2::PathAdditionFlag::isBench))
        {
            additionFlags |= RCT3D_OPENRCT2_PATH_ADDITION_FLAG_BENCH;
        }
        if (additionEntry != nullptr && additionEntry->flags.has(OpenRCT2::PathAdditionFlag::isBin))
        {
            additionFlags |= RCT3D_OPENRCT2_PATH_ADDITION_FLAG_BIN;
        }
        if (path.isBroken())
        {
            additionFlags |= RCT3D_OPENRCT2_PATH_ADDITION_FLAG_BROKEN;
        }

        return {
            tileX,
            tileY,
            surfaceObject == nullptr ? 0u : HashObjectIdentifier(surfaceIdentifier),
            railingsObject == nullptr ? 0u : HashObjectIdentifier(railingsObject->GetIdentifier()),
            path.baseHeight,
            path.clearanceHeight,
            static_cast<uint8_t>(path.getSlopeDirection()),
            path.getEdges(),
            path.getCorners(),
            flags,
            railingsDescriptor == nullptr ? static_cast<uint8_t>(OpenRCT2::RailingEntrySupportType::box)
                                           : static_cast<uint8_t>(railingsDescriptor->supportType),
            static_cast<uint8_t>(OpenRCT2::GetPathSupportOrientation(path.getEdges())),
            additionObject == nullptr ? 0u : HashObjectIdentifier(additionObject->GetIdentifier()),
            additionFlags,
        };
    }

    template<typename TCallback>
    bool ForEachPath(TCallback&& callback)
    {
        const auto& mapSize = OpenRCT2::getGameState().mapSize;
        for (int32_t y = 0; y < mapSize.y; ++y)
        {
            for (int32_t x = 0; x < mapSize.x; ++x)
            {
                const TileCoordsXY tilePosition(x, y);
                auto* element = OpenRCT2::MapGetFirstElementAt(tilePosition);
                if (element == nullptr)
                {
                    return false;
                }

                while (true)
                {
                    const bool lastForTile = element->isLastForTile();
                    const auto* path = element->asPath();
                    if (path != nullptr && !callback(MakePathData(*path, x, y)))
                    {
                        return false;
                    }
                    if (lastForTile)
                    {
                        break;
                    }
                    ++element;
                }
            }
        }
        return true;
    }

    Rct3DOpenRCT2TreeData MakeTreeData(
        const OpenRCT2::SmallSceneryElement& scenery, const OpenRCT2::SmallSceneryEntry& entry,
        int32_t tileX, int32_t tileY)
    {
        const auto* object = OpenRCT2::GetContext()->GetObjectManager().GetLoadedObject(
            OpenRCT2::ObjectType::smallScenery, scenery.getEntryIndex());
        const auto objectIdHash = object == nullptr ? 0u : HashTerrainSurfaceIdentifier(object->GetIdentifier());

        int32_t offsetX = 15;
        int32_t offsetY = 15;
        if (entry.flags.has(OpenRCT2::SmallSceneryFlag::occupiesFullTile))
        {
            if (entry.flags.has(OpenRCT2::SmallSceneryFlag::occupiesHalfTile))
            {
                static constexpr int32_t offsets[4][2] = { { 3, 3 }, { 3, 17 }, { 17, 3 }, { 3, 3 } };
                const auto direction = static_cast<uint8_t>(scenery.getDirection());
                offsetX = offsets[direction][0];
                offsetY = offsets[direction][1];
            }
            else if (entry.flags.has(OpenRCT2::SmallSceneryFlag::vOffsetCentre))
            {
                offsetX = entry.flags.has(OpenRCT2::SmallSceneryFlag::prohibitWalls) ? 1 : 3;
                offsetY = offsetX;
            }
        }
        else
        {
            const auto quadrant = scenery.getSceneryQuadrant();
            const auto offset = SceneryQuadrantOffsets[quadrant];
            offsetX = offset.x - 1;
            offsetY = offset.y - 1;
        }

        return {
            tileX * 32 + offsetX,
            tileY * 32 + offsetY,
            scenery.getBaseZ(),
            static_cast<uint8_t>(scenery.getDirection()),
            { 0, 0, 0 },
            objectIdHash,
        };
    }

    bool IsTreeOrShrub(const OpenRCT2::SmallSceneryEntry& entry)
    {
        return entry.flags.has(OpenRCT2::SmallSceneryFlag::isTree)
            || entry.tool_id == CursorID::treeDown
            || entry.tool_id == CursorID::flowerDown;
    }

    template<typename TCallback>
    bool ForEachTree(TCallback&& callback)
    {
        const auto& mapSize = OpenRCT2::getGameState().mapSize;
        for (int32_t y = 0; y < mapSize.y; ++y)
        {
            for (int32_t x = 0; x < mapSize.x; ++x)
            {
                const TileCoordsXY tilePosition(x, y);
                auto* element = OpenRCT2::MapGetFirstElementAt(tilePosition);
                if (element == nullptr)
                {
                    return false;
                }

                while (true)
                {
                    const bool lastForTile = element->isLastForTile();
                    const auto* scenery = element->asSmallScenery();
                    if (scenery != nullptr && !scenery->isGhost() && !scenery->isInvisible())
                    {
                        const auto* entry = scenery->getEntry();
                        if (entry != nullptr && IsTreeOrShrub(*entry)
                            && !callback(MakeTreeData(*scenery, *entry, x, y)))
                        {
                            return false;
                        }
                    }
                    if (lastForTile)
                    {
                        break;
                    }
                    ++element;
                }
            }
        }
        return true;
    }

    Rct3DOpenRCT2SmallSceneryData MakeSmallSceneryData(
        const OpenRCT2::SmallSceneryElement& scenery, const OpenRCT2::SmallSceneryEntry& entry,
        int32_t tileX, int32_t tileY)
    {
        const auto offset = entry.flags.has(OpenRCT2::SmallSceneryFlag::occupiesFullTile)
            ? CoordsXY{ 16, 16 }
            : SceneryQuadrantOffsets[scenery.getSceneryQuadrant()];

        const auto* object = OpenRCT2::GetContext()->GetObjectManager().GetLoadedObject(
            OpenRCT2::ObjectType::smallScenery, scenery.getEntryIndex());
        return {
            tileX * 32 + offset.x,
            tileY * 32 + offset.y,
            scenery.getBaseZ(),
            object == nullptr ? 0u : HashObjectIdentifier(object->GetIdentifier()),
            static_cast<uint8_t>(scenery.getDirection()),
            static_cast<uint8_t>(OpenRCT2::Drawing::getColourMapShade(scenery.getPrimaryColour(), 6)),
            static_cast<uint8_t>(OpenRCT2::Drawing::getColourMapShade(scenery.getSecondaryColour(), 6)),
            static_cast<uint8_t>(OpenRCT2::Drawing::getColourMapShade(scenery.getTertiaryColour(), 6)),
        };
    }

    template<typename TCallback>
    bool ForEachSmallScenery(TCallback&& callback)
    {
        const auto& mapSize = OpenRCT2::getGameState().mapSize;
        for (int32_t y = 0; y < mapSize.y; ++y)
        {
            for (int32_t x = 0; x < mapSize.x; ++x)
            {
                auto* element = OpenRCT2::MapGetFirstElementAt(TileCoordsXY(x, y));
                if (element == nullptr)
                    return false;

                while (true)
                {
                    const bool lastForTile = element->isLastForTile();
                    const auto* scenery = element->asSmallScenery();
                    if (scenery != nullptr && !scenery->isGhost() && !scenery->isInvisible())
                    {
                        const auto* entry = scenery->getEntry();
                        const auto* object = OpenRCT2::GetContext()->GetObjectManager().GetLoadedObject(
                            OpenRCT2::ObjectType::smallScenery, scenery->getEntryIndex());
                        if (entry != nullptr && object != nullptr && !IsTreeOrShrub(*entry)
                            && !callback(MakeSmallSceneryData(*scenery, *entry, x, y)))
                            return false;
                    }
                    if (lastForTile)
                        break;
                    ++element;
                }
            }
        }
        return true;
    }

    Rct3DOpenRCT2WallSceneryData MakeWallSceneryData(
        const OpenRCT2::WallElement& wall, int32_t tileX, int32_t tileY)
    {
        const auto* object = OpenRCT2::GetContext()->GetObjectManager().GetLoadedObject(
            OpenRCT2::ObjectType::walls, wall.getEntryIndex());
        const auto* entry = wall.getEntry();
        return {
            tileX,
            tileY,
            wall.baseHeight,
            static_cast<uint8_t>(wall.getDirection()),
            wall.getSlope(),
            static_cast<uint8_t>(entry == nullptr ? 0u : entry->height),
            static_cast<uint8_t>(OpenRCT2::Drawing::getColourMapShade(wall.getPrimaryColour(), 6)),
            static_cast<uint8_t>(OpenRCT2::Drawing::getColourMapShade(wall.getSecondaryColour(), 6)),
            static_cast<uint8_t>(OpenRCT2::Drawing::getColourMapShade(wall.getTertiaryColour(), 6)),
            0,
            object == nullptr ? 0u : HashObjectIdentifier(object->GetIdentifier()),
        };
    }

    template<typename TCallback>
    bool ForEachWallScenery(TCallback&& callback)
    {
        const auto& mapSize = OpenRCT2::getGameState().mapSize;
        for (int32_t y = 0; y < mapSize.y; ++y)
        {
            for (int32_t x = 0; x < mapSize.x; ++x)
            {
                auto* element = OpenRCT2::MapGetFirstElementAt(TileCoordsXY(x, y));
                if (element == nullptr)
                    return false;

                while (true)
                {
                    const bool lastForTile = element->isLastForTile();
                    const auto* wall = element->asWall();
                    if (wall != nullptr && !wall->isGhost() && !wall->isInvisible())
                    {
                        const auto* object = OpenRCT2::GetContext()->GetObjectManager().GetLoadedObject(
                            OpenRCT2::ObjectType::walls, wall->getEntryIndex());
                        if (object != nullptr && wall->getEntry() != nullptr
                            && !callback(MakeWallSceneryData(*wall, x, y)))
                            return false;
                    }
                    if (lastForTile)
                        break;
                    ++element;
                }
            }
        }
        return true;
    }

    template<typename TCallback>
    bool ForEachObstacle(TCallback&& callback)
    {
        const auto& mapSize = OpenRCT2::getGameState().mapSize;
        for (int32_t y = 0; y < mapSize.y; ++y)
        {
            for (int32_t x = 0; x < mapSize.x; ++x)
            {
                auto* element = OpenRCT2::MapGetFirstElementAt(TileCoordsXY(x, y));
                if (element == nullptr)
                {
                    return false;
                }

                do
                {
                    if (element->isGhost() || element->isInvisible())
                    {
                        continue;
                    }
                    const auto type = element->getType();
                    switch (type)
                    {
                        case OpenRCT2::TileElementType::smallScenery:
                        case OpenRCT2::TileElementType::largeScenery:
                        case OpenRCT2::TileElementType::wall:
                        case OpenRCT2::TileElementType::entrance:
                        case OpenRCT2::TileElementType::banner:
                        {
                            Rct3DOpenRCT2ObstacleData obstacle{
                                x, y, element->baseHeight, element->clearanceHeight,
                                RCT3D_OBSTACLE_OTHER, 0, element->getOccupiedQuadrants(), 0 };
                            if (type == OpenRCT2::TileElementType::wall)
                            {
                                obstacle.kind = RCT3D_OBSTACLE_WALL;
                            }
                            else if (const auto* scenery = element->asSmallScenery())
                            {
                                obstacle.kind = RCT3D_OBSTACLE_SMALL_SCENERY;
                                const auto* entry = scenery->getEntry();
                                if (entry == nullptr)
                                    throw std::runtime_error("A small scenery element refers to a missing object.");
                                if (entry->flags.has(OpenRCT2::SmallSceneryFlag::occupiesFullTile))
                                    obstacle.scenery_flags |= RCT3D_SCENERY_OCCUPIES_FULL_TILE;
                                if (entry->flags.has(OpenRCT2::SmallSceneryFlag::vOffsetCentre))
                                    obstacle.scenery_flags |= RCT3D_SCENERY_V_OFFSET_CENTRE;
                                if (entry->flags.has(OpenRCT2::SmallSceneryFlag::allowSupportsAbove))
                                {
                                    obstacle.scenery_flags |= RCT3D_SCENERY_ALLOW_SUPPORTS_ABOVE;
                                    obstacle.support_z = scenery->getBaseZ() + entry->height;
                                }
                            }
                            else if (const auto* largeScenery = element->asLargeScenery())
                            {
                                obstacle.kind = RCT3D_OBSTACLE_LARGE_SCENERY;
                                const auto* entry = largeScenery->getEntry();
                                if (entry == nullptr || largeScenery->getSequenceIndex() >= entry->tiles.size())
                                    throw std::runtime_error("A large scenery element refers to a missing object or invalid tile sequence.");
                                const auto& tile = entry->tiles[largeScenery->getSequenceIndex()];
                                if (tile.hasSupports && tile.allowSupportsAbove)
                                {
                                    obstacle.scenery_flags |= RCT3D_SCENERY_ALLOW_SUPPORTS_ABOVE;
                                    obstacle.support_z = OpenRCT2::Numerics::ceil2(largeScenery->getClearanceZ() + 15, 16);
                                }
                            }
                            if (!callback(obstacle))
                            {
                                return false;
                            }
                            break;
                        }
                        default:
                            break;
                    }
                } while (!(element++)->isLastForTile());
            }
        }
        return true;
    }

    Rct3DOpenRCT2TrackData MakeTrackData(const OpenRCT2::TrackElement& track, int32_t tileX, int32_t tileY)
    {
        const auto* ride = OpenRCT2::GetRide(track.getRideIndex());
        if (ride == nullptr)
        {
            throw std::runtime_error("A track element refers to a missing ride.");
        }

        if (track.getTrackType() == OpenRCT2::TrackElemType::maze)
        {
            const auto& colours = ride->trackColours[0];
            const auto style = static_cast<uint8_t>(colours.supports);
            if (style > 3)
            {
                throw std::runtime_error(
                    "Invalid maze wall style " + std::to_string(style) + " for ride "
                    + std::to_string(track.getRideIndex().ToUnderlying()) + " at tile (" + std::to_string(tileX)
                    + ", " + std::to_string(tileY) + "); expected 0..3.");
            }
            Rct3DOpenRCT2TrackData result{};
            result.tile_x = tileX;
            result.tile_y = tileY;
            result.track_type = static_cast<uint16_t>(track.getTrackType());
            result.direction = track.getDirection();
            result.base_height = track.baseHeight;
            result.clearance_height = track.clearanceHeight;
            result.main_palette_index = static_cast<uint8_t>(OpenRCT2::Drawing::getColourMapShade(colours.main, 6));
            result.additional_palette_index = static_cast<uint8_t>(OpenRCT2::Drawing::getColourMapShade(colours.additional, 6));
            result.support_palette_index = static_cast<uint8_t>(
                OpenRCT2::Drawing::getColourMapShade(OpenRCT2::Drawing::Colour::darkBrown, 6));
            result.sequence_count = 1;
            result.ride_id = track.getRideIndex().ToUnderlying();
            result.ride_type = static_cast<uint16_t>(track.getRideType());
            result.is_invisible = static_cast<uint8_t>(track.isInvisible());
            result.maze_entry = track.getMazeEntry();
            result.maze_style = style;
            return result;
        }

        const auto colourScheme = track.getColourScheme();
        if (colourScheme >= kNumRideColourSchemes)
        {
            throw std::runtime_error("A track element has an invalid colour scheme.");
        }

        const auto& colours = ride->trackColours[colourScheme];
        const auto mainPaletteIndex = OpenRCT2::Drawing::getColourMapShade(colours.main, 6);
        const auto additionalPaletteIndex = OpenRCT2::Drawing::getColourMapShade(colours.additional, 6);
        const auto supportPaletteIndex = OpenRCT2::Drawing::getColourMapShade(colours.supports, 6);
        const auto& descriptor = OpenRCT2::TrackMetadata::GetTrackElementDescriptor(track.getTrackType());
        const auto& rideDescriptor = OpenRCT2::GetRideTypeDescriptor(track.getRideType());
        const auto isShopOrFacility = rideDescriptor.flags.has(OpenRCT2::RtdFlag::isShopOrFacility);
        const auto* object = isShopOrFacility
            ? OpenRCT2::GetContext()->GetObjectManager().GetLoadedObject(OpenRCT2::ObjectType::ride, ride->subtype)
            : nullptr;
        const auto objectHash = object == nullptr ? 0u
            : object->GetIdentifier().empty() ? HashObjectIdentifier(object->GetDescriptor().ToString())
                                             : HashObjectIdentifier(object->GetIdentifier());
        const auto isFlatRidePlatformBase = rideDescriptor.flags.has(OpenRCT2::RtdFlag::isFlatRide)
            && !isShopOrFacility
            && rideDescriptor.flags.has(OpenRCT2::RtdFlag::hasSinglePieceStation)
            && track.getTrackType() == rideDescriptor.StartTrackPiece
            && descriptor.definition.group == OpenRCT2::TrackGroup::flatRideBase;
        const auto isTowerRidePlatformBase = rideDescriptor.flags.has(OpenRCT2::RtdFlag::hasSinglePieceStation)
            && track.getTrackType() == rideDescriptor.StartTrackPiece
            && descriptor.definition.group == OpenRCT2::TrackGroup::tower;
        const auto isRidePlatformBase = isFlatRidePlatformBase || isTowerRidePlatformBase;
        const auto getRollSign = [](OpenRCT2::TrackMetadata::TrackRoll roll) -> int8_t {
            switch (roll)
            {
                case OpenRCT2::TrackMetadata::TrackRoll::left:
                    return 1;
                case OpenRCT2::TrackMetadata::TrackRoll::right:
                    return -1;
                default:
                    return 0;
            }
        };
        const auto sequence = track.getSequenceIndex();
        if (sequence >= descriptor.sequenceData.numSequences)
        {
            throw std::runtime_error("A track element has an invalid sequence index.");
        }
        const auto& sequenceDescriptor = descriptor.sequenceData.sequences[sequence];
        uint8_t tunnelSideMask = 0;
        uint8_t connectionSideMask = 0;
        for (const auto& tunnel : sequenceDescriptor.tunnels)
        {
            if (tunnel.direction == track.getDirection())
            {
                tunnelSideMask |= 1u;
            }
            else if (tunnel.direction == DirectionNext(track.getDirection()))
            {
                tunnelSideMask |= 2u;
            }
        }
        const auto relativeConnectionSides = sequenceDescriptor.getEntranceConnectionSides();
        for (uint8_t side = 0; side < 4; ++side)
        {
            if ((relativeConnectionSides & (1u << side)) != 0)
            {
                const auto worldSide = (side + DirectionReverse(track.getDirection())) & 3;
                connectionSideMask |= static_cast<uint8_t>(1u << worldSide);
            }
        }
        const auto& sequenceOrigin = descriptor.sequenceData.sequences[0].clearance;
        const auto& sequenceClearance = descriptor.sequenceData.sequences[sequence].clearance;
        const auto offsetX = (sequenceClearance.x - sequenceOrigin.x) / 32;
        const auto offsetY = (sequenceClearance.y - sequenceOrigin.y) / 32;
        const auto offsetZ = (sequenceClearance.z - sequenceOrigin.z) / 8;
        const auto splineZBegin = (descriptor.coordinates.zBegin - sequenceOrigin.z) / 8;
        const auto splineZEnd = (descriptor.coordinates.zEnd - sequenceOrigin.z) / 8;
        if ((sequenceClearance.x - sequenceOrigin.x) % 32 != 0 || (sequenceClearance.y - sequenceOrigin.y) % 32 != 0
            || (sequenceClearance.z - sequenceOrigin.z) % 8 != 0
            || (descriptor.coordinates.zBegin - sequenceOrigin.z) % 8 != 0
            || (descriptor.coordinates.zEnd - sequenceOrigin.z) % 8 != 0
            || offsetX < std::numeric_limits<int8_t>::min() || offsetX > std::numeric_limits<int8_t>::max()
            || offsetY < std::numeric_limits<int8_t>::min() || offsetY > std::numeric_limits<int8_t>::max()
            || offsetZ < std::numeric_limits<int8_t>::min() || offsetZ > std::numeric_limits<int8_t>::max()
            || splineZBegin < std::numeric_limits<int8_t>::min() || splineZBegin > std::numeric_limits<int8_t>::max()
            || splineZEnd < std::numeric_limits<int8_t>::min() || splineZEnd > std::numeric_limits<int8_t>::max())
        {
            throw std::runtime_error("OpenRCT2 returned an unsupported track sequence tile offset.");
        }
        return {
            tileX,
            tileY,
            static_cast<uint16_t>(track.getTrackType()),
            sequence,
            track.getDirection(),
            track.baseHeight,
            static_cast<uint8_t>(mainPaletteIndex),
            static_cast<uint8_t>(additionalPaletteIndex),
            static_cast<uint8_t>(supportPaletteIndex),
            descriptor.sequenceData.numSequences,
            static_cast<int8_t>(offsetX),
            static_cast<int8_t>(offsetY),
            static_cast<int8_t>(offsetZ),
            track.clearanceHeight,
            descriptor.coordinates.rotationBegin,
            descriptor.coordinates.rotationEnd,
            static_cast<int8_t>(splineZBegin),
            static_cast<int8_t>(splineZEnd),
            track.getRideIndex().ToUnderlying(),
            static_cast<uint16_t>(track.getRideType()),
            getRollSign(descriptor.definition.rollStart),
            getRollSign(descriptor.definition.rollEnd),
            static_cast<uint8_t>(track.hasChain()),
            static_cast<uint8_t>(isRidePlatformBase),
            tunnelSideMask,
            connectionSideMask,
            static_cast<uint8_t>(isShopOrFacility),
            objectHash,
            static_cast<uint8_t>(track.isInvisible()),
            0,
            0,
            static_cast<uint8_t>(rideDescriptor.flags.has(OpenRCT2::RtdFlag::hasInvertedVariant) && track.isInverted()),
        };
    }

    template<typename TCallback>
    bool ForEachTrack(TCallback&& callback)
    {
        {
            ScopedNoGraphicsOverride graphicsDataAccess;
            OpenRCT2::Drawing::initColourMaps();
        }

        const auto& mapSize = OpenRCT2::getGameState().mapSize;
        for (int32_t y = 0; y < mapSize.y; ++y)
        {
            for (int32_t x = 0; x < mapSize.x; ++x)
            {
                const TileCoordsXY tilePosition(x, y);
                auto* element = OpenRCT2::MapGetFirstElementAt(tilePosition);
                if (element == nullptr)
                {
                    return false;
                }

                while (true)
                {
                    const bool lastForTile = element->isLastForTile();
                    const auto* track = element->asTrack();
                    if (track != nullptr && !track->isGhost() && !callback(MakeTrackData(*track, x, y)))
                    {
                        return false;
                    }
                    if (lastForTile)
                    {
                        break;
                    }
                    ++element;
                }
            }
        }
        return true;
    }

    template<typename TCallback>
    bool ForEachRideEntrance(TCallback&& callback)
    {
        const auto& mapSize = OpenRCT2::getGameState().mapSize;
        for (int32_t y = 0; y < mapSize.y; ++y)
        {
            for (int32_t x = 0; x < mapSize.x; ++x)
            {
                const TileCoordsXY tilePosition(x, y);
                auto* element = OpenRCT2::MapGetFirstElementAt(tilePosition);
                if (element == nullptr)
                {
                    return false;
                }

                while (true)
                {
                    const bool lastForTile = element->isLastForTile();
                    const auto* entrance = element->asEntrance();
                    if (entrance != nullptr && !entrance->isGhost()
                        && (entrance->getEntranceType() == OpenRCT2::EntranceType::rideEntrance
                            || entrance->getEntranceType() == OpenRCT2::EntranceType::rideExit))
                    {
                        const auto entranceType = entrance->getEntranceType() == OpenRCT2::EntranceType::rideEntrance ? 0u : 1u;
                        const auto* ride = OpenRCT2::GetRide(entrance->getRideIndex());
                        const auto* stationObject = ride == nullptr ? nullptr : ride->getStationObject();
                        const auto stationIdHash = stationObject == nullptr || stationObject->GetIdentifier().empty()
                            ? 0u : HashObjectIdentifier(stationObject->GetIdentifier());
                        const Rct3DOpenRCT2RideEntranceData data{
                            x,
                            y,
                            static_cast<uint16_t>(entrance->getRideIndex().ToUnderlying()),
                            static_cast<uint8_t>(entrance->getStationIndex().ToUnderlying()),
                            static_cast<uint8_t>(entranceType),
                            entrance->baseHeight,
                            static_cast<uint8_t>(entrance->getDirection()),
                            entrance->clearanceHeight,
                            stationIdHash,
                        };
                        if (!callback(data))
                        {
                            return false;
                        }
                    }
                    if (lastForTile)
                    {
                        break;
                    }
                    ++element;
                }
            }
        }
        return true;
    }

    bool VehicleHasTrackPitchAndRoll(const OpenRCT2::Vehicle& vehicle, const CarEntry* carEntry)
    {
        if (carEntry != nullptr)
        {
            // Tower movement is vertical, but the specialized vehicle visuals keep the cabin upright.
            switch (carEntry->paintStyle)
            {
                case OpenRCT2::VehiclePaintStyle::launchedFreefall:
                case OpenRCT2::VehiclePaintStyle::observationTower:
                case OpenRCT2::VehiclePaintStyle::rotoDrop:
                    return false;
                default:
                    break;
            }
        }

        switch (vehicle.status)
        {
            case OpenRCT2::Vehicle::Status::travellingDodgems:
            case OpenRCT2::Vehicle::Status::swinging:
            case OpenRCT2::Vehicle::Status::rotating:
            case OpenRCT2::Vehicle::Status::ferrisWheelRotating:
            case OpenRCT2::Vehicle::Status::simulatorOperating:
            case OpenRCT2::Vehicle::Status::showingFilm:
            case OpenRCT2::Vehicle::Status::spaceRingsOperating:
            case OpenRCT2::Vehicle::Status::topSpinOperating:
            case OpenRCT2::Vehicle::Status::hauntedHouseOperating:
            case OpenRCT2::Vehicle::Status::doingCircusShow:
            case OpenRCT2::Vehicle::Status::crookedHouseOperating:
            case OpenRCT2::Vehicle::Status::operating1A:
            case OpenRCT2::Vehicle::Status::stopping1B:
            case OpenRCT2::Vehicle::Status::unloadingPassengers1C:
                return false;
            default:
                return true;
        }
    }

    float GetVehiclePitchRadians(VehiclePitch pitch)
    {
        if (pitch >= VehiclePitch::pitchCount)
        {
            return 0.0f;
        }

        const auto pitchVector = OpenRCT2::RideVehicle::Geometry::getPitchVector32(pitch);
        return static_cast<float>(std::atan2(static_cast<double>(pitchVector.y), static_cast<double>(pitchVector.x)));
    }

    float GetVehicleRollRadians(VehicleRoll roll)
    {
        if (roll >= VehicleRoll::rollCount)
        {
            return 0.0f;
        }

        double sign = 1.0;
        switch (roll)
        {
            case VehicleRoll::right22:
            case VehicleRoll::right45:
            case VehicleRoll::right67:
            case VehicleRoll::right90:
            case VehicleRoll::right112:
            case VehicleRoll::right135:
            case VehicleRoll::right157:
            case VehicleRoll::uninvertingRight22:
            case VehicleRoll::uninvertingRight45:
                sign = -1.0;
                break;
            default:
                break;
        }

        const auto horizontalComponent = OpenRCT2::RideVehicle::Geometry::getRollHorizontalComponent(roll);
        const auto cosine = static_cast<double>(horizontalComponent) / std::numeric_limits<int32_t>::max();
        return static_cast<float>(sign * std::acos(std::clamp(cosine, -1.0, 1.0)));
    }

    Rct3DOpenRCT2VehicleData MakeVehicleData(const OpenRCT2::Vehicle& vehicle)
    {
        const auto* trainHead = vehicle.GetHead();
        const auto* rideEntry = vehicle.GetRideEntry();
        const auto* carEntry = rideEntry == nullptr ? nullptr : rideEntry->GetCar(vehicle.vehicle_type);
        auto swingPosition = static_cast<int16_t>(
            carEntry != nullptr && carEntry->flags.has(CarEntryFlag::hasSwinging) ? vehicle.SwingPosition : 0);
        if (carEntry != nullptr && carEntry->flags.has(CarEntryFlag::useWoodenWildMouseSwing)
            && !carEntry->flags.has(CarEntryFlag::useSlideSwing))
        {
            // Wild Mouse cars lean outward; slide-mode vehicles retain their inward roll convention.
            swingPosition = static_cast<int16_t>(-swingPosition);
        }

        // Match PaintVehicle's car-entry selection without changing the movement orientation.
        const auto vehicleType = static_cast<uint8_t>(
            vehicle.vehicle_type + (vehicle.flags.has(OpenRCT2::VehicleFlag::carIsInverted) ? 1 : 0));
        const auto* visualCarEntry = rideEntry == nullptr ? nullptr : rideEntry->GetCar(vehicleType);
        // These visuals use an absolute spin heading, independently of the track direction.
        const auto hasIndependentSpin = visualCarEntry != nullptr
            && visualCarEntry->flags.has(CarEntryFlag::hasSpinning)
            && !visualCarEntry->flags.has(CarEntryFlag::hasSpinningCombinedWithNonSpinning)
            && (visualCarEntry->paintStyle == OpenRCT2::VehiclePaintStyle::riverRapids
                || visualCarEntry->paintStyle == OpenRCT2::VehiclePaintStyle::virginiaReel);
        const auto* object = rideEntry == nullptr ? nullptr
            : OpenRCT2::GetContext()->GetObjectManager().GetLoadedObject(OpenRCT2::ObjectType::ride, vehicle.ride_subtype);
        const auto objectHash = object == nullptr ? 0u
            : object->GetIdentifier().empty() ? HashObjectIdentifier(object->GetDescriptor().ToString())
                                             : HashObjectIdentifier(object->GetIdentifier());
        return {
            vehicle.id.ToUnderlying(),
            vehicle.x,
            vehicle.y,
            vehicle.z,
            vehicle.orientation,
            static_cast<uint8_t>(vehicle.pitch),
            static_cast<uint8_t>(vehicle.roll),
            static_cast<uint8_t>(OpenRCT2::Drawing::getColourMapShade(vehicle.colours.Body, 6)),
            VehicleHasTrackPitchAndRoll(vehicle, visualCarEntry) ? GetVehiclePitchRadians(vehicle.pitch) : 0.0f,
            VehicleHasTrackPitchAndRoll(vehicle, visualCarEntry) ? GetVehicleRollRadians(vehicle.roll) : 0.0f,
            vehicle.ride.ToUnderlying(),
            trainHead == nullptr ? vehicle.id.ToUnderlying() : trainHead->id.ToUnderlying(),
            vehicle.current_station.ToUnderlying(),
            static_cast<uint8_t>(vehicle.status),
            vehicle.TrackLocation.x,
            vehicle.TrackLocation.y,
            vehicle.TrackLocation.z,
            vehicle.track_progress,
            vehicle.GetTrackProgress(),
            vehicle.TrackTypeAndDirection,
            static_cast<uint8_t>(vehicle.TrackSubposition),
            static_cast<uint8_t>(OpenRCT2::Drawing::getColourMapShade(vehicle.colours.Trim, 6)),
            swingPosition,
            objectHash,
            vehicleType,
            visualCarEntry == nullptr ? uint8_t{ 255 } : static_cast<uint8_t>(visualCarEntry->paintStyle),
            visualCarEntry == nullptr ? uint16_t{ 0 } : visualCarEntry->tabRotationMask,
            vehicle.spin_sprite,
            static_cast<uint8_t>(hasIndependentSpin),
            static_cast<uint8_t>(vehicle.flags.has(OpenRCT2::VehicleFlag::carIsReversed)),
            static_cast<uint8_t>(OpenRCT2::Drawing::getColourMapShade(vehicle.colours.Tertiary, 6)),
        };
    }

    template<typename TCallback>
    bool ForEachVehiclePathSample(TCallback&& callback)
    {
        std::set<std::pair<uint16_t, uint8_t>> rideSubpositions;
        for (const auto* vehicle : OpenRCT2::EntityList<OpenRCT2::Vehicle>())
        {
            const auto* ride = OpenRCT2::GetRide(vehicle->ride);
            if (ride != nullptr && !OpenRCT2::GetRideTypeDescriptor(ride->type).flags.has(OpenRCT2::RtdFlag::isFlatRide))
            {
                rideSubpositions.emplace(vehicle->ride.ToUnderlying(), static_cast<uint8_t>(vehicle->TrackSubposition));
            }
        }

        uint32_t pathId = 0;
        return ForEachTrack([&](const Rct3DOpenRCT2TrackData& track) {
            if (track.sequence != 0 || track.track_type == static_cast<uint16_t>(OpenRCT2::TrackElemType::maze))
                return true;
            const auto* ride = OpenRCT2::GetRide(RideId::FromUnderlying(track.ride_id));
            if (ride == nullptr)
                return true;
            for (const auto& [rideId, subposition] : rideSubpositions)
            {
                if (rideId != track.ride_id)
                    continue;
                const auto type = static_cast<OpenRCT2::TrackElemType>(track.track_type);
                const auto count = OpenRCT2::VehicleGetMoveInfoSize(
                    static_cast<VehicleTrackSubposition>(subposition), type, track.direction);
                if (count < 2)
                    continue;
                const auto* samples = gTrackVehicleInfo[subposition][(track.track_type << 2) | track.direction];
                const auto offsetZ = OpenRCT2::GetRideTypeDescriptor(ride->type).Heights.VehicleZOffset;
                ++pathId;
                for (uint16_t i = 0; i < count; ++i)
                {
                    const auto& sample = samples->info[i];
                    const Rct3DOpenRCT2VehiclePathSample output = {
                        pathId, track.tile_x * 32 + sample.x, track.tile_y * 32 + sample.y,
                        track.base_height * 8 + sample.z + offsetZ,
                        GetVehiclePitchRadians(sample.pitch), GetVehicleRollRadians(sample.roll),
                        rideId, sample.yaw, subposition,
                        track.tile_x * 32, track.tile_y * 32, track.base_height * 8,
                        i, count, static_cast<uint16_t>((track.track_type << 2) | track.direction),
                    };
                    if (!callback(output))
                        return false;
                }
            }
            return true;
        });
    }

    bool GetVehicleLookAheadSamples(
        const OpenRCT2::Vehicle& vehicle, float distance,
        Rct3DOpenRCT2VehiclePathSample& start, Rct3DOpenRCT2VehiclePathSample& end, float& amount)
    {
        const auto* ride = OpenRCT2::GetRide(vehicle.ride);
        if (ride == nullptr)
            return false;

        const auto& descriptor = OpenRCT2::GetRideTypeDescriptor(ride->type);
        if (!descriptor.flags.has(OpenRCT2::RtdFlag::hasTrack)
            || descriptor.flags.has(OpenRCT2::RtdFlag::isFlatRide)
            || descriptor.flags.has(OpenRCT2::RtdFlag::hasSinglePieceStation)
            || vehicle.status == OpenRCT2::Vehicle::Status::travellingBoat
            || vehicle.status == OpenRCT2::Vehicle::Status::travellingDodgems)
            return false;

        auto location = vehicle.TrackLocation;
        auto type = vehicle.GetTrackType();
        auto direction = vehicle.GetTrackDirection();
        auto subposition = vehicle.TrackSubposition;
        auto progress = static_cast<int32_t>(vehicle.track_progress);
        const bool backwards = vehicle.velocity < 0;
        const auto offsetZ = OpenRCT2::GetRideTypeDescriptor(ride->type).Heights.VehicleZOffset;
        auto count = OpenRCT2::VehicleGetMoveInfoSize(subposition, type, direction);
        auto readSample = [&]() {
            const auto& sample = gTrackVehicleInfo[static_cast<uint8_t>(subposition)]
                [(static_cast<uint16_t>(type) << 2) | direction]->info[progress];
            return Rct3DOpenRCT2VehiclePathSample{
                0, location.x + sample.x, location.y + sample.y, location.z + sample.z + offsetZ,
                GetVehiclePitchRadians(sample.pitch), GetVehicleRollRadians(sample.roll),
                vehicle.ride.ToUnderlying(), sample.yaw, static_cast<uint8_t>(subposition),
                location.x, location.y, location.z, static_cast<uint16_t>(progress), count,
                static_cast<uint16_t>((static_cast<uint16_t>(type) << 2) | direction),
            };
        };
        if (count < 2 || progress >= count)
            return false;
        start = { 0, vehicle.x, vehicle.y, vehicle.z,
            GetVehiclePitchRadians(vehicle.pitch), GetVehicleRollRadians(vehicle.roll),
            vehicle.ride.ToUnderlying(), vehicle.orientation, static_cast<uint8_t>(subposition),
            location.x, location.y, location.z, static_cast<uint16_t>(progress), count,
            static_cast<uint16_t>((static_cast<uint16_t>(type) << 2) | direction) };

        // Only inspect a short, bounded stretch of the native movement path; never move the actual vehicle.
        for (int32_t step = 0; step < 4096; ++step)
        {
            progress += backwards ? -1 : 1;
            if (progress < 0 || progress >= count)
            {
                auto* element = OpenRCT2::MapGetTrackElementAtOfTypeFromRide(location, type, vehicle.ride);
                if (element == nullptr || element->getDirection() != direction)
                    return false;

                bool previousBlock = backwards;
                switch (subposition)
                {
                    case VehicleTrackSubposition::chairliftGoingBack:
                        previousBlock = !backwards;
                        break;
                    case VehicleTrackSubposition::chairliftEndBullwheel:
                        subposition = backwards ? VehicleTrackSubposition::chairliftGoingOut
                                                : VehicleTrackSubposition::chairliftGoingBack;
                        previousBlock = true;
                        break;
                    case VehicleTrackSubposition::chairliftStartBullwheel:
                        subposition = backwards ? VehicleTrackSubposition::chairliftGoingBack
                                                : VehicleTrackSubposition::chairliftGoingOut;
                        previousBlock = false;
                        break;
                    case VehicleTrackSubposition::goKartsMovingToRightLane:
                        subposition = VehicleTrackSubposition::goKartsRightLane;
                        break;
                    case VehicleTrackSubposition::goKartsMovingToLeftLane:
                        subposition = VehicleTrackSubposition::goKartsLeftLane;
                        break;
                    default:
                        break;
                }

                if (previousBlock)
                {
                    OpenRCT2::TrackBeginEnd connection;
                    if (!OpenRCT2::trackBlockGetPrevious({ location, element }, &connection))
                        return false;
                    location = { connection.begin_x, connection.begin_y, connection.begin_z };
                    direction = connection.begin_direction & 3;
                    type = connection.begin_element->asTrack()->getTrackType();
                }
                else
                {
                    const CoordsXYE input{ location, element };
                    CoordsXYE output;
                    int32_t z, nextDirection;
                    if (!OpenRCT2::trackBlockGetNext(&input, &output, &z, &nextDirection))
                        return false;
                    location = { output, z };
                    direction = nextDirection & 3;
                    type = output.element->asTrack()->getTrackType();
                }

                if (subposition >= VehicleTrackSubposition::chairliftGoingOut
                    && subposition <= VehicleTrackSubposition::chairliftStartBullwheel)
                {
                    if (TileCoordsXYZ{ location } == ride->chairliftBullwheelLocation[1])
                        subposition = VehicleTrackSubposition::chairliftEndBullwheel;
                    else if (TileCoordsXYZ{ location } == ride->chairliftBullwheelLocation[0])
                        subposition = VehicleTrackSubposition::chairliftStartBullwheel;
                }
                count = OpenRCT2::VehicleGetMoveInfoSize(subposition, type, direction);
                if (count < 2)
                    return false;
                progress = backwards ? count - 1 : 0;
            }

            end = readSample();
            const auto dx = static_cast<float>(end.x - start.x);
            const auto dy = static_cast<float>(end.y - start.y);
            const auto dz = static_cast<float>(end.z - start.z);
            const auto length = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (length > 0.0001f && distance <= length)
            {
                amount = distance / length;
                return true;
            }
            distance -= length;
            start = end;
        }
        return false;
    }

    OpenRCT2::Guest* GetPeep(Rct3DOpenRCT2Context* context, uint16_t entityId)
    {
        if (context->peepEntityId != entityId)
        {
            return nullptr;
        }
        return OpenRCT2::getGameState().entities.tryGetEntity<OpenRCT2::Guest>(EntityId::FromUnderlying(entityId));
    }

    template<typename TCallback>
    void ForEachPositionedVehicle(TCallback&& callback)
    {
        for (auto* vehicle : OpenRCT2::EntityList<OpenRCT2::Vehicle>())
        {
            if (vehicle->x == kLocationNull || vehicle->y == kLocationNull || vehicle->z == kLocationNull)
            {
                continue;
            }
            callback(MakeVehicleData(*vehicle));
        }
    }

    int32_t SetError(Rct3DOpenRCT2Status status, const char* message)
    {
        gLastError = message;
        return static_cast<int32_t>(status);
    }

    void RestoreProcessSettings(const Rct3DOpenRCT2Context& context)
    {
        OpenRCT2::gOpenRCT2Headless = context.previousHeadless;
        OpenRCT2::gOpenRCT2NoGraphics = context.previousNoGraphics;
        OpenRCT2::gCustomOpenRCT2DataPath = context.previousDataPath;
    }

    int32_t ValidateContext(Rct3DOpenRCT2Context* context)
    {
        if (context == nullptr || context != gActiveContext || context->openrct2 == nullptr)
        {
            return SetError(RCT3D_OPENRCT2_INVALID_STATE, "OpenRCT2 context is not initialized.");
        }

        if (context->ownerThread != std::this_thread::get_id())
        {
            return SetError(RCT3D_OPENRCT2_WRONG_THREAD, "OpenRCT2 context calls must use its initialization thread.");
        }

        return RCT3D_OPENRCT2_OK;
    }

    int32_t ValidateAudioCall(Rct3DOpenRCT2Context* context)
    {
        const auto state = ValidateContext(context);
        if (state != RCT3D_OPENRCT2_OK) return state;
        if (!context->parkLoaded) return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
        return RCT3D_OPENRCT2_OK;
    }

    bool IsRenderablePeepSprite(uint32_t id)
    {
        const auto* sprite = GfxGetG1Element(id);
        return sprite != nullptr && sprite->offset != nullptr && sprite->width > 0 && sprite->height > 0
            && !sprite->flags.has(OpenRCT2::G1Flag::isPalette)
            && (sprite->flags.has(OpenRCT2::G1Flag::hasRLECompression) || !sprite->flags.has(OpenRCT2::G1Flag::one));
    }

    bool IsPeepAccessory(uint32_t id)
    {
        for (const uint32_t start : { OpenRCT2::kPeepSpriteHatItemStart, OpenRCT2::kPeepSpriteBalloonItemStart,
                OpenRCT2::kPeepSpriteUmbrellaItemStart })
            if (id >= start && id < start + 32) return true;
        return false;
    }

    void RefreshPeepRenderCatalog(Rct3DOpenRCT2Context& context)
    {
        std::vector<std::string> objects;
        std::vector<OpenRCT2::PeepAnimationsObject*> loaded;
        auto& manager = OpenRCT2::GetContext()->GetObjectManager();
        for (size_t slot = 0; slot < OpenRCT2::kMaxPeepAnimationsObjects; ++slot)
        {
            auto* object = manager.GetLoadedObject<OpenRCT2::PeepAnimationsObject>(slot);
            if (object == nullptr) continue;
            loaded.push_back(object);
            objects.push_back(std::to_string(slot) + ":" + std::string(object->GetIdentifier()) + ":"
                + std::to_string(reinterpret_cast<uintptr_t>(object)) + ":"
                + std::to_string(object->GetBaseImageId()) + ":" + std::to_string(object->GetNumImages()));
        }
        if (context.peepRenderCatalogVersion == 0 || context.peepRenderCatalogObjects != objects)
        {
            std::set<uint32_t> ids;
            for (const auto* object : loaded)
            {
                const auto base = object->GetBaseImageId();
                for (uint32_t i = 0; i < object->GetNumImages(); ++i)
                {
                    const auto* sprite = GfxGetG1Element(base + i);
                    if (sprite != nullptr && sprite->offset != nullptr && sprite->width > 0 && sprite->height > 0
                        && !sprite->flags.has(OpenRCT2::G1Flag::isPalette)
                        && (sprite->flags.has(OpenRCT2::G1Flag::hasRLECompression) || !sprite->flags.has(OpenRCT2::G1Flag::one)))
                        ids.insert(base + i);
                }
            }
            for (const uint32_t start : { OpenRCT2::kPeepSpriteHatItemStart, OpenRCT2::kPeepSpriteBalloonItemStart,
                    OpenRCT2::kPeepSpriteUmbrellaItemStart })
                for (uint32_t i = 0; i < 32; ++i)
                    if (IsRenderablePeepSprite(start + i)) ids.insert(start + i);
            context.peepRenderCatalogObjects = std::move(objects);
            context.peepRenderSpriteIds = std::move(ids);
            ++context.peepRenderCatalogVersion;
        }
    }

    Rct3DOpenRCT2RideAudio MakeRideAudio(const OpenRCT2::Ride& ride)
    {
        Rct3DOpenRCT2RideAudio result{};
        result.ride_id = ride.id.ToUnderlying();
        result.music_object_index = ride.music;
        result.music_position = ride.musicPosition;
        result.status = static_cast<uint8_t>(ride.status);
        result.music_enabled = ride.flags.has(OpenRCT2::RideFlag::music);
        result.tune_id = ride.musicTuneId;
        result.breakdown_pending = ride.flags.has(OpenRCT2::RideFlag::breakdownPending);
        result.broken_down = ride.flags.has(OpenRCT2::RideFlag::brokenDown);
        result.breakdown_sound_modifier = ride.breakdownSoundModifier;
        result.music_stopped_by_breakdown = (result.breakdown_pending || result.broken_down)
            && ride.breakdownReasonPending != OpenRCT2::Breakdown::controlFailure && ride.breakdownSoundModifier == 255;
        result.sample_rate = 22050;
        if (result.breakdown_pending || result.broken_down)
        {
            auto adjustment = static_cast<int32_t>(ride.breakdownSoundModifier) * 70;
            result.sample_rate += ride.breakdownReasonPending == OpenRCT2::Breakdown::controlFailure ? adjustment : -adjustment;
        }
        const auto& station = ride.getStation();
        if (!station.start.isNull())
        {
            const auto position = station.getStart().toTileCentre();
            result.station_valid = 1;
            result.station_x = position.x; result.station_y = position.y; result.station_z = position.z;
        }
        auto* music = OpenRCT2::GetContext()->GetObjectManager().GetLoadedObject<OpenRCT2::MusicObject>(ride.music);
        if (music != nullptr)
        {
            result.music_object_id_hash = HashObjectIdentifier(music->GetIdentifier());
            result.track_count = static_cast<uint32_t>(music->GetTrackCount());
            const auto* track = music->GetTrack(ride.musicTuneId);
            if (track != nullptr)
            {
                result.track_length = track->Size;
                result.bytes_per_tick = track->BytesPerTick;
            }
        }
        return result;
    }

    int32_t ValidateCssAsset(CapturedAudioSource& source)
    {
        auto& stream = *source.stream;
        const auto length = stream.GetLength();
        if (length < 4) return SetError(RCT3D_OPENRCT2_INVALID_STATE, "CSS sound asset has a truncated header.");
        auto read32 = [&stream]() {
            uint8_t b[4];
            stream.Read(b, sizeof(b));
            return uint32_t(b[0]) | (uint32_t(b[1]) << 8) | (uint32_t(b[2]) << 16) | (uint32_t(b[3]) << 24);
        };
        stream.SetPosition(0);
        const auto count = read32();
        if (static_cast<uint64_t>(count) > (length - 4) / 4)
            return SetError(RCT3D_OPENRCT2_INVALID_STATE, "CSS sound asset has a truncated offset table.");
        if (source.index >= count)
            return SetError(RCT3D_OPENRCT2_INVALID_STATE, "CSS sound sample index exceeds the offset table.");
        stream.SetPosition(4 + static_cast<uint64_t>(source.index) * 4);
        const auto sampleOffset = read32();
        if (sampleOffset > length || length - sampleOffset < 22)
            return SetError(RCT3D_OPENRCT2_INVALID_STATE, "CSS sound sample header is truncated.");
        stream.SetPosition(sampleOffset);
        const auto pcmLength = read32();
        if (pcmLength > length - sampleOffset - 22)
            return SetError(RCT3D_OPENRCT2_INVALID_STATE, "CSS sound sample data is truncated.");
        return RCT3D_OPENRCT2_OK;
    }

    int32_t ReadAudioStream(OpenRCT2::IStream& stream, uint64_t offset, uint8_t* output, uint64_t capacity,
        uint64_t* totalSize, uint64_t* bytesRead)
    {
        if (totalSize == nullptr || bytesRead == nullptr || (capacity != 0 && output == nullptr))
            return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Invalid audio stream output pointer.");
        *totalSize = stream.GetLength();
        *bytesRead = 0;
        if (offset > *totalSize)
            return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Audio stream offset exceeds its length.");
        const auto length = std::min(capacity, *totalSize - offset);
        if (length > static_cast<uint64_t>(std::numeric_limits<size_t>::max()))
            return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Audio stream read exceeds addressable memory.");
        if (length != 0)
        {
            stream.SetPosition(offset);
            stream.Read(output, length);
        }
        *bytesRead = length;
        return RCT3D_OPENRCT2_OK;
    }

    void ReleaseContextResources(Rct3DOpenRCT2Context* context)
    {
        if (context == nullptr)
        {
            return;
        }

        if (context->processSettingsCaptured)
        {
            OpenRCT2::gOpenRCT2NoGraphics = false;
        }
        context->openrct2.reset();
        if (context->processSettingsCaptured)
        {
            RestoreProcessSettings(*context);
        }
        if (gActiveContext == context)
        {
            gActiveContext = nullptr;
        }
    }

    void DisposeContext(Rct3DOpenRCT2Context* context)
    {
        if (context == nullptr)
        {
            return;
        }

        ReleaseContextResources(context);
        delete context;
    }
}

extern "C"
{
    uint32_t rct3d_openrct2_get_abi_version(void)
    {
        return RCT3D_OPENRCT2_ABI_VERSION;
    }

    int32_t rct3d_openrct2_initialize(const char* openrct2_path_utf8, Rct3DOpenRCT2Context** out_context)
    {
        std::unique_ptr<Rct3DOpenRCT2Context> context;
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            if (out_context == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The output context pointer is null.");
            }
            *out_context = nullptr;

            if (openrct2_path_utf8 == nullptr || openrct2_path_utf8[0] == '\0')
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The OpenRCT2 data path is required.");
            }

            if (gActiveContext != nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "Only one OpenRCT2 context can be active in this process.");
            }

            if (!std::filesystem::is_directory(std::filesystem::u8path(openrct2_path_utf8)))
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The OpenRCT2 data directory does not exist.");
            }
            context = std::make_unique<Rct3DOpenRCT2Context>();
            context->ownerThread = std::this_thread::get_id();
            context->previousHeadless = OpenRCT2::gOpenRCT2Headless;
            context->previousNoGraphics = OpenRCT2::gOpenRCT2NoGraphics;
            context->previousDataPath = OpenRCT2::gCustomOpenRCT2DataPath;
            context->processSettingsCaptured = true;

            OpenRCT2::gOpenRCT2Headless = true;
            OpenRCT2::gOpenRCT2NoGraphics = false;
            OpenRCT2::gCustomOpenRCT2DataPath = openrct2_path_utf8;

            context->openrct2 = OpenRCT2::CreateContext(
                OpenRCT2::CreatePlatformEnvironment(), std::make_unique<CaptureAudioContext>(),
                OpenRCT2::Ui::CreateDummyUiContext());
            context->openrct2->GetPlatformEnvironment().SetBasePath(OpenRCT2::DirBase::openrct2, openrct2_path_utf8);
            gActiveContext = context.get();

            if (!context->openrct2->Initialise())
            {
                ReleaseContextResources(context.get());
                return SetError(RCT3D_OPENRCT2_INITIALIZATION_FAILED, "OpenRCT2 context initialization failed.");
            }

            *out_context = context.release();
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            if (context != nullptr)
            {
                ReleaseContextResources(context.get());
                context.reset();
            }
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INITIALIZATION_FAILED);
        }
        catch (...)
        {
            if (context != nullptr)
            {
                ReleaseContextResources(context.get());
                context.reset();
            }
            return SetError(RCT3D_OPENRCT2_INITIALIZATION_FAILED, "OpenRCT2 context initialization raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_load_park(Rct3DOpenRCT2Context* context, const char* park_path_utf8)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (park_path_utf8 == nullptr || park_path_utf8[0] == '\0')
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The park file path is empty.");
            }

            context->parkLoaded = false;
            context->peepRenderSpriteIds.clear();
            context->peepRenderCatalogObjects.clear();
            context->peepRenderCatalogVersion = 0;
            const bool parkLoaded = context->openrct2->LoadParkFromFile(park_path_utf8);
            if (!parkLoaded)
            {
                context->parkLoaded = false;
                return SetError(RCT3D_OPENRCT2_PARK_LOAD_FAILED, "OpenRCT2 failed to load the park file.");
            }

            context->parkLoaded = true;
            context->peepEntityId = UINT16_MAX;
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_PARK_LOAD_FAILED);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_PARK_LOAD_FAILED, "OpenRCT2 park loading raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_map_dimensions(Rct3DOpenRCT2Context* context, int32_t* width, int32_t* height)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (width == nullptr || height == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Map dimension output pointer is null.");
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            const auto& mapSize = OpenRCT2::getGameState().mapSize;
            *width = mapSize.x;
            *height = mapSize.y;
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading map dimensions raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_surface_data(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2SurfaceData* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (output == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The surface data output pointer is null.");
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            const auto& mapSize = OpenRCT2::getGameState().mapSize;
            const uint64_t required = static_cast<uint64_t>(mapSize.x) * static_cast<uint64_t>(mapSize.y);
            if (mapSize.x <= 0 || mapSize.y <= 0 || capacity < required)
            {
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "The surface data buffer is smaller than the loaded map.");
            }

            {
                ScopedNoGraphicsOverride graphicsDataAccess;
                OpenRCT2::Drawing::initColourMaps();
            }

            for (int32_t y = 0; y < mapSize.y; ++y)
            {
                for (int32_t x = 0; x < mapSize.x; ++x)
                {
                    const auto* surface = OpenRCT2::MapGetSurfaceElementAt(TileCoordsXY{ x, y });
                    if (surface == nullptr)
                    {
                        return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A loaded map tile has no surface element.");
                    }

                    const auto index = static_cast<uint64_t>(y) * static_cast<uint64_t>(mapSize.x)
                        + static_cast<uint64_t>(x);
                    const auto cornerHeights = OpenRCT2::GetSlopeRelativeCornerHeights(surface->getSlope());
                    const auto* surfaceObject = OpenRCT2::TerrainSurfaceObject::GetById(surface->getSurfaceObjectIndex());
                    const auto surfaceIdHash = surfaceObject == nullptr ? 0u : HashTerrainSurfaceIdentifier(surfaceObject->GetIdentifier());
                    const auto* edgeObject = OpenRCT2::TerrainEdgeObject::GetById(surface->getEdgeObjectIndex());
                    const auto edgeIdHash = edgeObject == nullptr ? 0u : HashTerrainEdgeIdentifier(edgeObject->GetIdentifier());
                    const auto waterHeight = surface->getWaterHeight();
                    const auto grassState = static_cast<uint8_t>(surface->getGrassLength() & 0x7);
                    const auto primaryColour = surface->getPrimarySurfaceColour();
                    if (static_cast<uint8_t>(primaryColour) >= OpenRCT2::Drawing::kColourNumTotal)
                    {
                        return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A surface tile has an invalid primary colour.");
                    }
                    const auto paletteIndex = OpenRCT2::Drawing::getColourMapShade(primaryColour, 6);

                    output[index] = {
                        surfaceIdHash,
                        edgeIdHash,
                        surface->baseHeight,
                        surface->getSlope(),
                        cornerHeights.bottom,
                        cornerHeights.left,
                        cornerHeights.top,
                        cornerHeights.right,
                        static_cast<uint16_t>(waterHeight > surface->getBaseZ() ? waterHeight : 0),
                        grassState,
                        static_cast<uint8_t>(surface->canGrassGrow()),
                        static_cast<uint8_t>(paletteIndex),
                        surface->getParkFences(),
                    };
                }
            }

            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying map surface data raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_path_count(Rct3DOpenRCT2Context* context, uint64_t* count)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (count == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The path count output pointer is null.");
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            *count = 0;
            if (!ForEachPath([&count](const Rct3DOpenRCT2PathData&) {
                    ++*count;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting paths.");
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Counting map paths raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_path_data(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2PathData* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            const auto& mapSize = OpenRCT2::getGameState().mapSize;
            if (mapSize.x <= 0 || mapSize.y <= 0)
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "The loaded map dimensions are invalid.");
            }

            uint64_t required = 0;
            if (!ForEachPath([&required](const Rct3DOpenRCT2PathData&) {
                    ++required;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting paths.");
            }
            if (capacity < required)
            {
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "The path data buffer is smaller than the loaded path count.");
            }
            if (required > 0 && output == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The path data output pointer is null.");
            }

            uint64_t index = 0;
            if (!ForEachPath([&](const Rct3DOpenRCT2PathData& path) {
                    output[index++] = path;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while copying paths.");
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying map path data raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_tree_count(Rct3DOpenRCT2Context* context, uint64_t* count)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (count == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The tree count output pointer is null.");
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            *count = 0;
            if (!ForEachTree([&count](const Rct3DOpenRCT2TreeData&) {
                    ++*count;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting trees.");
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Counting map trees raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_tree_data(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2TreeData* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            uint64_t required = 0;
            if (!ForEachTree([&required](const Rct3DOpenRCT2TreeData&) {
                    ++required;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting trees.");
            }
            if (capacity < required)
            {
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "The tree data buffer is smaller than the loaded tree count.");
            }
            if (required > 0 && output == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The tree data output pointer is null.");
            }

            uint64_t index = 0;
            if (!ForEachTree([&](const Rct3DOpenRCT2TreeData& tree) {
                    output[index++] = tree;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while copying trees.");
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying map tree data raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_small_scenery_count(Rct3DOpenRCT2Context* context, uint64_t* count)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (count == nullptr)
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The small scenery count output pointer is null.");
            if (!context->parkLoaded)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");

            *count = 0;
            if (!ForEachSmallScenery([&count](const Rct3DOpenRCT2SmallSceneryData&) {
                    ++*count;
                    return true;
                }))
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting small scenery.");
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Counting small scenery raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_small_scenery_data(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2SmallSceneryData* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (!context->parkLoaded)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");

            uint64_t required = 0;
            if (!ForEachSmallScenery([&required](const Rct3DOpenRCT2SmallSceneryData&) {
                    ++required;
                    return true;
                }))
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting small scenery.");
            if (capacity < required)
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "The small scenery data buffer is smaller than the loaded object count.");
            if (required > 0 && output == nullptr)
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The small scenery data output pointer is null.");

            uint64_t index = 0;
            if (!ForEachSmallScenery([&](const Rct3DOpenRCT2SmallSceneryData& scenery) {
                    output[index++] = scenery;
                    return true;
                }))
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while copying small scenery.");
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying small scenery raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_wall_scenery_count(Rct3DOpenRCT2Context* context, uint64_t* count)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (count == nullptr)
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The wall scenery count output pointer is null.");
            if (!context->parkLoaded)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");

            *count = 0;
            if (!ForEachWallScenery([&count](const Rct3DOpenRCT2WallSceneryData&) {
                    ++*count;
                    return true;
                }))
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting wall scenery.");
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Counting wall scenery raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_wall_scenery_data(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2WallSceneryData* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (!context->parkLoaded)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");

            uint64_t required = 0;
            if (!ForEachWallScenery([&required](const Rct3DOpenRCT2WallSceneryData&) {
                    ++required;
                    return true;
                }))
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting wall scenery.");
            if (capacity < required)
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "The wall scenery data buffer is smaller than the loaded wall count.");
            if (required > 0 && output == nullptr)
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The wall scenery data output pointer is null.");

            uint64_t index = 0;
            if (!ForEachWallScenery([&](const Rct3DOpenRCT2WallSceneryData& wall) {
                    output[index++] = wall;
                    return true;
                }))
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while copying wall scenery.");
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying wall scenery raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_obstacle_count(Rct3DOpenRCT2Context* context, uint64_t* count)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (count == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The obstacle count output pointer is null.");
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            *count = 0;
            if (!ForEachObstacle([&count](const Rct3DOpenRCT2ObstacleData&) {
                    ++*count;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting obstacles.");
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Counting map obstacles raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_obstacle_data(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2ObstacleData* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            uint64_t required = 0;
            if (!ForEachObstacle([&required](const Rct3DOpenRCT2ObstacleData&) {
                    ++required;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting obstacles.");
            }
            if (capacity < required)
            {
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "The obstacle data buffer is smaller than the loaded obstacle count.");
            }
            if (required > 0 && output == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The obstacle data output pointer is null.");
            }

            uint64_t index = 0;
            if (!ForEachObstacle([&](const Rct3DOpenRCT2ObstacleData& obstacle) {
                    output[index++] = obstacle;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while copying obstacles.");
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying map obstacle data raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_track_count(Rct3DOpenRCT2Context* context, uint64_t* count)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (count == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The track count output pointer is null.");
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            *count = 0;
            if (!ForEachTrack([&count](const Rct3DOpenRCT2TrackData&) {
                    ++*count;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting track.");
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Counting track raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_track_data(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2TrackData* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            uint64_t required = 0;
            if (!ForEachTrack([&required](const Rct3DOpenRCT2TrackData&) {
                    ++required;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting track.");
            }
            if (capacity < required)
            {
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "The track data buffer is smaller than the loaded track count.");
            }
            if (required > 0 && output == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The track data output pointer is null.");
            }

            uint64_t index = 0;
            if (!ForEachTrack([&](const Rct3DOpenRCT2TrackData& track) {
                    output[index++] = track;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while copying track.");
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying track raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_ride_entrance_count(Rct3DOpenRCT2Context* context, uint64_t* count)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (count == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The ride entrance count output pointer is null.");
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            *count = 0;
            if (!ForEachRideEntrance([&count](const Rct3DOpenRCT2RideEntranceData&) {
                    ++*count;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting ride entrances.");
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Counting ride entrances raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_ride_entrance_data(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2RideEntranceData* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            uint64_t required = 0;
            if (!ForEachRideEntrance([&required](const Rct3DOpenRCT2RideEntranceData&) {
                    ++required;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while counting ride entrances.");
            }
            if (capacity < required)
            {
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "The ride entrance data buffer is smaller than the loaded entrance count.");
            }
            if (required > 0 && output == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The ride entrance data output pointer is null.");
            }

            uint64_t index = 0;
            if (!ForEachRideEntrance([&](const Rct3DOpenRCT2RideEntranceData& entrance) {
                    output[index++] = entrance;
                    return true;
                }))
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "A map tile has no tile elements while copying ride entrances.");
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying ride entrance data raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_palette_data(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2PaletteEntry* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }
            if (capacity < 256)
            {
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "The palette buffer must contain 256 entries.");
            }
            if (output == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The palette output pointer is null.");
            }

            {
                ScopedNoGraphicsOverride graphicsDataAccess;
                OpenRCT2::Drawing::LoadPalette();
                const auto& palette = OpenRCT2::Drawing::gPalette;
                for (uint32_t index = 0; index < palette.size(); ++index)
                {
                    const auto& colour = palette[index];
                    output[index] = { colour.red, colour.green, colour.blue, 255 };
                }
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying the OpenRCT2 palette raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_water_colour(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2PaletteEntry* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
                return state;
            if (!context->parkLoaded)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            if (capacity < 1)
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "The water colour buffer must contain one entry.");
            if (output == nullptr)
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The water colour output pointer is null.");

            // Index 194 is the predominant base shade in the opaque water sprite.
            constexpr int32_t waterBaseIndex = 194;
            const auto* palette = GfxGetG1Palette(OpenRCT2::getActiveWaterEntry().mainPalette);
            if (palette == nullptr || palette->palette == nullptr || waterBaseIndex < palette->startIndex
                || waterBaseIndex >= palette->startIndex + palette->numColours)
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "The active water palette has no base shade.");
            const auto& colour = palette->palette[waterBaseIndex - palette->startIndex];
            *output = { colour.red, colour.green, colour.blue, 255 };
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading the water colour raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_advance_simulation(Rct3DOpenRCT2Context* context)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            const ScopedDisableAutosave disableAutosave;
            OpenRCT2::gameStateTick();
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Advancing the simulation raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_pause_state(Rct3DOpenRCT2Context* context, int32_t* is_paused)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }
            if (is_paused == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The pause state output pointer is null.");
            }

            *is_paused = GameIsPaused() ? 1 : 0;
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading the pause state raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_toggle_pause(Rct3DOpenRCT2Context* context, int32_t* is_paused)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }
            if (is_paused == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The pause state output pointer is null.");
            }

            PauseToggle();
            *is_paused = GameIsPaused() ? 1 : 0;
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Toggling the pause state raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_time_of_day_hours(Rct3DOpenRCT2Context* context, float* hours)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (hours == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The time-of-day output pointer is null.");
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            const auto& date = OpenRCT2::getGameState().date;
            *hours = static_cast<float>(date.monthTicks) * (24.0f / 65536.0f);
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading the simulated time of day raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_park_status(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2ParkStatus* output, char* date_text_utf8,
        uint32_t date_text_capacity, uint32_t* date_text_length, char* money_text_utf8, uint32_t money_text_capacity,
        uint32_t* money_text_length, char* temperature_text_utf8, uint32_t temperature_text_capacity,
        uint32_t* temperature_text_length)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
                return state;
            if (!context->parkLoaded)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            if (output == nullptr || date_text_utf8 == nullptr || date_text_length == nullptr || date_text_capacity == 0
                || date_text_capacity > RCT3D_OPENRCT2_DATE_TEXT_CAPACITY || money_text_utf8 == nullptr
                || money_text_length == nullptr || money_text_capacity == 0
                || money_text_capacity > RCT3D_OPENRCT2_STATUS_TEXT_CAPACITY || temperature_text_utf8 == nullptr
                || temperature_text_length == nullptr || temperature_text_capacity == 0
                || temperature_text_capacity > RCT3D_OPENRCT2_STATUS_TEXT_CAPACITY)
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Invalid park status text output buffer.");

            *date_text_length = 0;
            *money_text_length = 0;
            *temperature_text_length = 0;
            date_text_utf8[0] = '\0';
            money_text_utf8[0] = '\0';
            temperature_text_utf8[0] = '\0';
            const auto& game = OpenRCT2::getGameState();
            const auto& date = game.date;
            const auto format = OpenRCT2::Config::Get().general.dateFormat;
            const auto day = date.GetDay();
            if (format < DATE_FORMAT_DAY_MONTH_YEAR || format > DATE_FORMAT_YEAR_DAY_MONTH || day < 0 || day >= 31)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "Invalid configured date format or park day.");

            OpenRCT2::Formatter ft;
            ft.Add<::StringId>(OpenRCT2::DateDayNames[day]);
            ft.Add<int16_t>(date.GetMonth());
            ft.Add<int16_t>(date.GetYear() + 1);
            const auto length = OpenRCT2::FormatStringLegacy(
                date_text_utf8, date_text_capacity, OpenRCT2::DateFormatStringFormatIds[format], ft.Data());
            if (length >= date_text_capacity)
            {
                date_text_utf8[0] = '\0';
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "Localized park date exceeds the UTF-8 output buffer.");
            }
            if (length == 0)
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "OpenRCT2 returned an empty localized park date.");
            *date_text_length = static_cast<uint32_t>(length);

            const auto& config = OpenRCT2::Config::Get().general;
            if (config.currencyFormat >= OpenRCT2::CurrencyType::count)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "Invalid configured currency format.");
            if (config.temperatureFormat != OpenRCT2::TemperatureUnit::celsius
                && config.temperatureFormat != OpenRCT2::TemperatureUnit::fahrenheit)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "Invalid configured temperature format.");

            const auto moneyId = game.park.cash < 0 ? OpenRCT2::STR_CURRENCY2DP_NEGATIVE : OpenRCT2::STR_CURRENCY2DP;
            const auto money = OpenRCT2::FmtString(OpenRCT2::FormatStringID(moneyId, game.park.cash)).WithoutFormatTokens();
            const auto fahrenheit = config.temperatureFormat == OpenRCT2::TemperatureUnit::fahrenheit;
            const auto temperature = fahrenheit ? OpenRCT2::Weather::celsiusToFahrenheit(game.weatherCurrent.temperature)
                                                : game.weatherCurrent.temperature;
            const auto temperatureId = fahrenheit ? OpenRCT2::STR_FAHRENHEIT_VALUE : OpenRCT2::STR_CELSIUS_VALUE;
            const auto temperatureText = OpenRCT2::FmtString(
                OpenRCT2::FormatStringID(temperatureId, static_cast<int16_t>(temperature))).WithoutFormatTokens();
            if (money.empty() || temperatureText.empty())
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "OpenRCT2 returned empty park status text.");
            if (money.size() >= money_text_capacity || temperatureText.size() >= temperature_text_capacity)
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "Localized park status text exceeds the UTF-8 output buffer.");
            std::memcpy(money_text_utf8, money.c_str(), money.size() + 1);
            std::memcpy(temperature_text_utf8, temperatureText.c_str(), temperatureText.size() + 1);
            *money_text_length = static_cast<uint32_t>(money.size());
            *temperature_text_length = static_cast<uint32_t>(temperatureText.size());

            *output = { game.park.cash, game.park.numGuestsInPark, date.GetYear() + 1, date.GetMonth(), date.GetDay() + 1,
                game.weatherCurrent.temperature, game.park.rating, game.weatherUpdateTimer,
                static_cast<uint8_t>(game.park.flags.has(ParkFlag::noMoney)), game.park.guestChangeModifier,
                static_cast<uint8_t>(game.weatherCurrent.weatherType), static_cast<uint8_t>(game.weatherNext.weatherType),
                game.weatherCurrent.weatherGloom };
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading park status raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_peep_render_palette(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2PaletteEntry* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (output == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Null palette buffer.");
            if (capacity < 256) return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "Peep palette buffer is too small.");
            for (size_t i = 0; i < 256; ++i)
            {
                const auto& c = StandardPalette[i];
                output[i] = { c.red, c.green, c.blue, c.alpha };
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading peep palette failed."); }
    }

    int32_t rct3d_openrct2_get_peep_render_catalog(Rct3DOpenRCT2Context* context, uint32_t* ids,
        uint64_t capacity, uint64_t* count, uint64_t* version)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (count == nullptr || version == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Null catalog output.");
            RefreshPeepRenderCatalog(*context);
            *count = context->peepRenderSpriteIds.size();
            *version = context->peepRenderCatalogVersion;
            if (capacity == 0) return RCT3D_OPENRCT2_OK;
            if (ids == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Null catalog buffer.");
            if (capacity < *count) return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "Peep catalog buffer is too small.");
            std::copy(context->peepRenderSpriteIds.begin(), context->peepRenderSpriteIds.end(), ids);
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading peep catalog failed."); }
    }

    int32_t rct3d_openrct2_copy_peep_render_remaps(
        Rct3DOpenRCT2Context* context, uint8_t* output, uint64_t capacity, uint32_t* colour_count)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (colour_count == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Null colour count.");
            *colour_count = OpenRCT2::Drawing::kColourNumTotal;
            if (capacity == 0) return RCT3D_OPENRCT2_OK;
            if (output == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Null remap buffer.");
            if (capacity < uint64_t(*colour_count) * 256)
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "Peep remap buffer is too small.");
            for (uint32_t colour = 0; colour < *colour_count; ++colour)
            {
                auto map = GetPaletteMapForColour(static_cast<OpenRCT2::Drawing::FilterPaletteID>(colour));
                auto palette = map.value_or(OpenRCT2::Drawing::PaletteMap::GetDefault());
                for (uint32_t i = 0; i < 256; ++i)
                    output[colour * 256 + i] = static_cast<uint8_t>(palette[i]);
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading peep remaps failed."); }
    }

    int32_t rct3d_openrct2_copy_peep_render_secondary_base_remap(
        Rct3DOpenRCT2Context* context, uint8_t* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (output == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Null secondary remap buffer.");
            if (capacity < 256) return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "Secondary remap buffer is too small.");
            // Drawing.Sprite.cpp kSecondaryRemapPalette is identity except these three entries.
            for (uint32_t i = 0; i < 256; ++i) output[i] = static_cast<uint8_t>(i);
            output[1] = 0xf3; output[2] = 0xf4; output[3] = 0xf5;
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading secondary remap failed."); }
    }

    int32_t rct3d_openrct2_get_peep_render_count(Rct3DOpenRCT2Context* context, uint64_t* count)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (count == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Null peep count.");
            *count = 0;
            const auto countPeep = [&](const auto* peep) {
                if (peep->x != kLocationNull && peep->y != kLocationNull && peep->z != kLocationNull) ++*count;
            };
            for (auto* guest : OpenRCT2::EntityList<OpenRCT2::Guest>()) countPeep(guest);
            for (auto* staff : OpenRCT2::EntityList<OpenRCT2::Staff>()) countPeep(staff);
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Counting peeps failed."); }
    }

    int32_t rct3d_openrct2_copy_peep_render_data(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2PeepRenderData* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            uint64_t count = 0;
            const auto valid = [](const auto* peep) {
                return peep->x != kLocationNull && peep->y != kLocationNull && peep->z != kLocationNull;
            };
            for (auto* guest : OpenRCT2::EntityList<OpenRCT2::Guest>()) if (valid(guest)) ++count;
            for (auto* staff : OpenRCT2::EntityList<OpenRCT2::Staff>()) if (valid(staff)) ++count;
            if (capacity < count) return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "Peep buffer is too small.");
            if (count != 0 && output == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Null peep buffer.");
            uint64_t index = 0;
            const auto append = [&](const OpenRCT2::Peep& peep, const OpenRCT2::Guest* guest) {
                if (!valid(&peep)) return;
                uint32_t ids[4] = { kImageIndexUndefined, kImageIndexUndefined, kImageIndexUndefined, kImageIndexUndefined };
                uint32_t accessories[4] = { kImageIndexUndefined, kImageIndexUndefined, kImageIndexUndefined, kImageIndexUndefined };
                uint8_t accessoryColour = 255;
                uint32_t accessoryBase = kImageIndexUndefined;
                if (guest != nullptr && guest->action != OpenRCT2::PeepActionType::drowning
                    && guest->action != OpenRCT2::PeepActionType::clap && guest->action != OpenRCT2::PeepActionType::throwUp)
                {
                    switch (guest->animationGroup)
                    {
                        case OpenRCT2::PeepAnimationGroup::hat:
                            accessoryBase = OpenRCT2::kPeepSpriteHatItemStart; accessoryColour = static_cast<uint8_t>(guest->hatColour); break;
                        case OpenRCT2::PeepAnimationGroup::balloon:
                            accessoryBase = OpenRCT2::kPeepSpriteBalloonItemStart; accessoryColour = static_cast<uint8_t>(guest->balloonColour); break;
                        case OpenRCT2::PeepAnimationGroup::umbrella:
                            accessoryBase = OpenRCT2::kPeepSpriteUmbrellaItemStart; accessoryColour = static_cast<uint8_t>(guest->umbrellaColour); break;
                        default: break;
                    }
                }
                const auto* animation = OpenRCT2::GetContext()->GetObjectManager()
                    .GetLoadedObject<OpenRCT2::PeepAnimationsObject>(peep.animationObjectIndex);
                if (animation == nullptr || static_cast<size_t>(peep.animationGroup) >= animation->GetNumAnimationGroups())
                    throw std::runtime_error("Peep animation object or animation group is not loaded.");
                {
                    for (uint32_t rotation = 0; rotation < 4; ++rotation)
                    {
                        const auto direction = static_cast<uint8_t>(((peep.orientation + rotation * 8) & 31) >> 3);
                        const auto image = PaintPeepGetBaseImageAndOffset(peep, direction);
                        if (image.baseImageId >= animation->GetBaseImageId()
                            && image.baseImageId - animation->GetBaseImageId() < animation->GetNumImages()
                            && IsRenderablePeepSprite(image.baseImageId)) ids[rotation] = image.baseImageId;
                        if (accessoryBase != kImageIndexUndefined)
                        {
                            auto frame = image.offset % 6;
                            if (image.actionAnimationGroup == OpenRCT2::PeepAnimationType::watchRide) frame = 6;
                            else if (image.actionAnimationGroup == OpenRCT2::PeepAnimationType::sittingIdle) frame = 7;
                            const auto id = accessoryBase + direction + frame * 4;
                            if (IsRenderablePeepSprite(id)) accessories[rotation] = id;
                        }
                    }
                }
                output[index++] = { peep.id.ToUnderlying(), peep.x, peep.y, peep.z,
                    static_cast<uint8_t>(peep.tShirtColour), guest == nullptr ? uint8_t(255) : static_cast<uint8_t>(guest->trousersColour),
                    accessoryColour, static_cast<uint8_t>(guest != nullptr), ids[0], ids[1], ids[2], ids[3],
                    accessories[0], accessories[1], accessories[2], accessories[3] };
            };
            for (auto* guest : OpenRCT2::EntityList<OpenRCT2::Guest>()) append(*guest, guest);
            for (auto* staff : OpenRCT2::EntityList<OpenRCT2::Staff>()) append(*staff, nullptr);
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading peeps failed."); }
    }

    int32_t rct3d_openrct2_copy_peep_render_sprite(Rct3DOpenRCT2Context* context, uint32_t sprite_id,
        Rct3DOpenRCT2PeepRenderSpriteInfo* info, uint8_t* indices, uint8_t* coverage, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (info == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Null sprite info.");
            if (context->peepRenderSpriteIds.count(sprite_id) == 0)
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Sprite was not published for peeps in this park.");
            const auto* sprite = GfxGetG1Element(sprite_id);
            if (sprite == nullptr || sprite->offset == nullptr || sprite->width <= 0 || sprite->height <= 0
                || sprite->flags.has(OpenRCT2::G1Flag::isPalette)
                || (!sprite->flags.has(OpenRCT2::G1Flag::hasRLECompression) && sprite->flags.has(OpenRCT2::G1Flag::one)))
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "Peep sprite is missing or unsupported.");
            *info = { sprite->width, sprite->height, sprite->xOffset, sprite->yOffset, static_cast<uint8_t>(IsPeepAccessory(sprite_id)) };
            const auto size = static_cast<size_t>(sprite->width) * sprite->height;
            if (capacity == 0) return RCT3D_OPENRCT2_OK;
            if (indices == nullptr || coverage == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Null sprite buffer.");
            if (capacity < size) return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "Sprite buffer is too small.");
            std::memset(indices, 0, size);
            std::memset(coverage, 0, size);
            if (!sprite->flags.has(OpenRCT2::G1Flag::hasRLECompression))
            {
                std::memcpy(indices, sprite->offset, size);
                std::memset(coverage, 255, size);
            }
            else
            {
                for (int32_t y = 0; y < sprite->height; ++y)
                {
                    const auto* data = sprite->offset + (sprite->offset[y * 2] | (sprite->offset[y * 2 + 1] << 8));
                    bool last;
                    do
                    {
                        const uint8_t header = *data++;
                        const uint32_t x = *data++;
                        const uint32_t length = header & 0x7f;
                        last = (header & 0x80) != 0;
                        if (x + length > static_cast<uint32_t>(sprite->width))
                            return SetError(RCT3D_OPENRCT2_INVALID_STATE, "Peep sprite contains an invalid RLE run.");
                        const auto dest = static_cast<size_t>(y) * sprite->width + x;
                        std::memcpy(indices + dest, data, length);
                        std::memset(coverage + dest, 255, length);
                        data += length;
                    } while (!last);
                }
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Decoding peep sprite failed."); }
    }

    int32_t rct3d_openrct2_get_vehicle_count(Rct3DOpenRCT2Context* context, uint64_t* count)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (count == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The vehicle count output pointer is null.");
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            *count = 0;
            ForEachPositionedVehicle([&count](const Rct3DOpenRCT2VehicleData&) { ++*count; });
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Counting positioned ride vehicles raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_vehicle_data(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2VehicleData* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }

            uint64_t required = 0;
            ForEachPositionedVehicle([&required](const Rct3DOpenRCT2VehicleData&) { ++required; });
            if (capacity < required)
            {
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "The vehicle data buffer is smaller than the positioned vehicle count.");
            }
            if (required > 0 && output == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The vehicle data output pointer is null.");
            }

            uint64_t index = 0;
            ForEachPositionedVehicle([&](const Rct3DOpenRCT2VehicleData& vehicle) { output[index++] = vehicle; });
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying positioned ride vehicle data raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_vehicle_audio(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2VehicleAudio* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            uint64_t required = 0;
            for (const auto* v : OpenRCT2::EntityList<OpenRCT2::Vehicle>())
                if (v->x != kLocationNull && v->y != kLocationNull && v->z != kLocationNull) ++required;
            if (capacity < required) return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "Vehicle audio buffer is too small.");
            if (required != 0 && output == nullptr)
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Vehicle audio output is null.");
            uint64_t i = 0;
            for (const auto* v : OpenRCT2::EntityList<OpenRCT2::Vehicle>())
            {
                if (v->x == kLocationNull || v->y == kLocationNull || v->z == kLocationNull) continue;
                const auto* entry = v->GetRideEntry();
                const auto doubled = entry != nullptr && v->vehicle_type < std::size(entry->Cars)
                    && (entry->Cars[v->vehicle_type].doubleSoundFrequency & 1) != 0;
                output[i++] = { v->id.ToUnderlying(), v->ride.ToUnderlying(), v->x, v->y, v->z, v->velocity,
                    v->sound2_flags, static_cast<uint8_t>(v->sound1_id), v->sound1_volume,
                    ClassifyVehicleSound(v->sound1_id, false), static_cast<uint8_t>(v->sound2_id), v->sound2_volume,
                    ClassifyVehicleSound(v->sound2_id, true), v->dopplerShift, static_cast<uint8_t>(doubled) };
            }
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying vehicle audio failed."); }
    }

    int32_t rct3d_openrct2_get_ride_audio_count(Rct3DOpenRCT2Context* context, uint64_t* count)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (count == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Ride audio count is null.");
            *count = OpenRCT2::RideManager(OpenRCT2::getGameState()).size();
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Counting ride audio failed."); }
    }

    int32_t rct3d_openrct2_copy_ride_audio(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2RideAudio* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            auto rides = OpenRCT2::RideManager(OpenRCT2::getGameState());
            auto required = rides.size();
            if (capacity < required) return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "Ride audio buffer is too small.");
            if (required != 0 && output == nullptr)
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Ride audio output is null.");
            size_t i = 0;
            for (const auto& ride : rides) output[i++] = MakeRideAudio(ride);
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying ride audio failed."); }
    }

    int32_t rct3d_openrct2_copy_object_identities(
        Rct3DOpenRCT2Context* context, char* output, uint64_t capacity, uint64_t* required_capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (!context->parkLoaded) return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            if (required_capacity == nullptr || (capacity != 0 && output == nullptr))
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Invalid object identity output pointer.");
            *required_capacity = 0;
            const auto catalog = MakeObjectIdentityCatalog().dump();
            *required_capacity = static_cast<uint64_t>(catalog.size()) + 1;
            if (capacity == 0) return RCT3D_OPENRCT2_OK;
            if (capacity < *required_capacity)
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "Object identity buffer is too small.");
            std::memcpy(output, catalog.c_str(), catalog.size() + 1);
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying object identities failed."); }
    }

    int32_t rct3d_openrct2_copy_ride_music_identifier(
        Rct3DOpenRCT2Context* context, uint16_t ride_id, char* output, uint64_t capacity, uint64_t* required_capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (required_capacity == nullptr || (capacity != 0 && output == nullptr))
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Invalid music identifier output pointer.");
            *required_capacity = 0;
            const auto* ride = OpenRCT2::GetRide(RideId::FromUnderlying(ride_id));
            if (ride == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Ride ID is invalid.");
            auto* music = OpenRCT2::GetContext()->GetObjectManager().GetLoadedObject<OpenRCT2::MusicObject>(ride->music);
            if (music == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_STATE, "Ride music object is not loaded.");
            const auto identifier = music->GetIdentifier();
            *required_capacity = static_cast<uint64_t>(identifier.size()) + 1;
            if (capacity == 0) return RCT3D_OPENRCT2_OK;
            if (capacity < *required_capacity)
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "Music identifier buffer is too small.");
            std::memcpy(output, identifier.data(), identifier.size());
            output[identifier.size()] = '\0';
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying music identifier failed."); }
    }

    int32_t rct3d_openrct2_read_music_asset(
        Rct3DOpenRCT2Context* context, uint16_t ride_id, uint32_t track_index, uint64_t offset,
        uint8_t* output, uint64_t capacity, uint64_t* total_size, uint64_t* bytes_read)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (total_size == nullptr || bytes_read == nullptr || (capacity != 0 && output == nullptr))
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Invalid music asset output pointer.");
            *total_size = 0; *bytes_read = 0;
            const auto* ride = OpenRCT2::GetRide(RideId::FromUnderlying(ride_id));
            if (ride == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Ride ID is invalid.");
            auto* music = OpenRCT2::GetContext()->GetObjectManager().GetLoadedObject<OpenRCT2::MusicObject>(ride->music);
            if (music == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_STATE, "Ride music object is not loaded.");
            const auto* track = music->GetTrack(track_index);
            if (track == nullptr) return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Music track index is invalid.");
            auto stream = track->Asset.GetStream();
            if (!stream) return SetError(RCT3D_OPENRCT2_INVALID_STATE, "Music asset is unavailable.");
            return ReadAudioStream(*stream, offset, output, capacity, total_size, bytes_read);
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading music asset failed."); }
    }

    int32_t rct3d_openrct2_read_sound_asset(
        Rct3DOpenRCT2Context* context, uint8_t sound_id, uint64_t offset, uint8_t* output,
        uint64_t capacity, uint64_t* total_size, uint64_t* bytes_read, uint32_t* kind,
        uint32_t* sample_index, int32_t* modifier)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateAudioCall(context);
            if (state != RCT3D_OPENRCT2_OK) return state;
            if (total_size == nullptr || bytes_read == nullptr || kind == nullptr || sample_index == nullptr
                || modifier == nullptr || (capacity != 0 && output == nullptr))
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Invalid sound asset output pointer.");
            *total_size = 0; *bytes_read = 0; *kind = 0; *sample_index = RCT3D_AUDIO_NO_SAMPLE_INDEX; *modifier = 0;
            using namespace OpenRCT2::Audio;
            if (sound_id > static_cast<uint8_t>(SoundId::liftFlume))
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Sound ID is invalid.");
            auto& manager = OpenRCT2::GetContext()->GetObjectManager();
            OpenRCT2::ObjectEntryIndex entry;
            uint32_t index = sound_id;
            if (sound_id >= static_cast<uint8_t>(SoundId::liftRMC))
            {
                entry = manager.GetLoadedObjectEntryIndex(AudioObjectIdentifiers::kOpenRCT2Additional);
                index -= static_cast<uint8_t>(SoundId::liftRMC);
            }
            else
            {
                entry = manager.GetLoadedObjectEntryIndex(AudioObjectIdentifiers::kRCT2);
            }
            auto* object = manager.GetLoadedObject<OpenRCT2::AudioObject>(entry);
            auto* source = object == nullptr ? nullptr : dynamic_cast<CapturedAudioSource*>(object->GetSample(index));
            if (source == nullptr)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "Sound asset is unavailable.");
            if (source->kind == RCT3D_AUDIO_ASSET_CSS)
            {
                const auto validation = ValidateCssAsset(*source);
                if (validation != RCT3D_OPENRCT2_OK) return validation;
            }
            *kind = source->kind;
            *sample_index = source->index;
            *modifier = object->GetSampleModifier(index);
            return ReadAudioStream(*source->stream, offset, output, capacity, total_size, bytes_read);
        }
        catch (const std::exception& error) { gLastError = error.what(); return RCT3D_OPENRCT2_INTERNAL_ERROR; }
        catch (...) { return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading sound asset failed."); }
    }

    int32_t rct3d_openrct2_get_vehicle_look_ahead(
        Rct3DOpenRCT2Context* context, uint16_t entity_id, float distance,
        Rct3DOpenRCT2VehiclePathSample* start, Rct3DOpenRCT2VehiclePathSample* end, float* amount, int32_t* available)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
                return state;
            if (!context->parkLoaded)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            if (start == nullptr || end == nullptr || amount == nullptr || available == nullptr
                || !std::isfinite(distance) || distance <= 0.0f || distance > 128.0f)
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "Invalid vehicle look-ahead arguments.");
            *available = 0;
            const auto* vehicle = OpenRCT2::getGameState().entities.tryGetEntity<OpenRCT2::Vehicle>(
                EntityId::FromUnderlying(entity_id));
            if (vehicle != nullptr)
                *available = GetVehicleLookAheadSamples(*vehicle, distance, *start, *end, *amount) ? 1 : 0;
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, error.what());
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading vehicle look-ahead raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_vehicle_path_sample_count(Rct3DOpenRCT2Context* context, uint64_t* count)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
                return state;
            if (!context->parkLoaded)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            if (count == nullptr)
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The sample count output pointer is null.");
            *count = 0;
            if (!ForEachVehiclePathSample([&](const auto&) { ++*count; return true; }))
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Unable to enumerate vehicle paths.");
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, error.what());
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Counting vehicle path samples raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_copy_vehicle_path_samples(
        Rct3DOpenRCT2Context* context, Rct3DOpenRCT2VehiclePathSample* output, uint64_t capacity)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();
            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
                return state;
            if (!context->parkLoaded)
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            if (capacity > 0 && output == nullptr)
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The sample output pointer is null.");
            uint64_t index = 0;
            if (!ForEachVehiclePathSample([&](const auto& sample) {
                if (index >= capacity)
                    return false;
                output[index++] = sample;
                return true;
            }))
                return SetError(RCT3D_OPENRCT2_BUFFER_TOO_SMALL, "The vehicle path sample buffer is too small.");
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, error.what());
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Copying vehicle path samples raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_create_peep(
        Rct3DOpenRCT2Context* context, int32_t x, int32_t y, int32_t z, uint16_t* entity_id)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (!context->parkLoaded)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "No park is loaded.");
            }
            if (entity_id == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The peep entity output pointer is null.");
            }
            if (context->peepEntityId != UINT16_MAX)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "A Peep Mode guest already exists.");
            }

            auto* peep = OpenRCT2::Guest::generate(CoordsXYZ{ x, y, z });
            if (peep == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "OpenRCT2 could not create a guest for Peep Mode.");
            }

            peep->outsideOfPark = false;
            peep->setState(OpenRCT2::PeepState::picked);
            peep->subState = 0;
            peep->moveTo(CoordsXYZ{ x, y, z });
            context->peepEntityId = peep->id.ToUnderlying();
            *entity_id = context->peepEntityId;
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Creating a Peep Mode guest raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_move_peep(
        Rct3DOpenRCT2Context* context, uint16_t entity_id, int32_t x, int32_t y, int32_t z, uint8_t direction)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            auto* peep = GetPeep(context, entity_id);
            if (peep == nullptr || peep->state != OpenRCT2::PeepState::picked)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "The Peep Mode guest is not available for walking.");
            }

            const auto& mapSize = OpenRCT2::getGameState().mapSize;
            if (x < 0 || y < 0 || x >= mapSize.x * kCoordsXYStep
                || y >= mapSize.y * kCoordsXYStep)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The Peep Mode guest position is outside the map.");
            }

            peep->moveTo(CoordsXYZ{ x, y, z });
            peep->orientation = static_cast<uint8_t>((direction & 0x3) << 3);
            peep->peepDirection = direction & 0x3;
            peep->updateSpriteBoundingBox();
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Moving the Peep Mode guest raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_enter_ride(
        Rct3DOpenRCT2Context* context, uint16_t entity_id, uint16_t ride_id, uint8_t station_index)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            auto* peep = GetPeep(context, entity_id);
            auto* ride = OpenRCT2::GetRide(RideId::FromUnderlying(ride_id));
            if (peep == nullptr || peep->state != OpenRCT2::PeepState::picked || ride == nullptr
                || ride->status != OpenRCT2::RideStatus::open || station_index >= ride->numStations)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "The guest or requested open ride station is unavailable.");
            }

            const auto stationId = StationIndex::FromUnderlying(station_index);
            auto& station = ride->getStation(stationId);
            if (station.entrance.isNull())
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "The requested ride station has no entrance.");
            }

            peep->currentRide = ride->id;
            peep->currentRideStation = stationId;
            peep->guestHeadingToRideId = ride->id;
            peep->giveItem(ShopItem::voucher);
            peep->voucherType = VOUCHER_TYPE_RIDE_FREE;
            peep->voucherRideId = ride->id;
            peep->daysInQueue = 0;
            peep->timeInQueue = 0;
            peep->rideSubState = OpenRCT2::PeepRideSubState::atQueueFront;
            peep->setState(OpenRCT2::PeepState::queuing);
            ride->queueInsertGuestAtFront(stationId, peep);
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Entering a ride queue raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_get_peep_data(
        Rct3DOpenRCT2Context* context, uint16_t entity_id, Rct3DOpenRCT2PeepData* output)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            if (output == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_ARGUMENT, "The peep data output pointer is null.");
            }
            auto* peep = GetPeep(context, entity_id);
            if (peep == nullptr)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "The Peep Mode guest no longer exists.");
            }

            auto trainHeadId = EntityId::GetNull();
            const OpenRCT2::Vehicle* vehicle = nullptr;
            const auto* ride = OpenRCT2::GetRide(peep->currentRide);
            if (ride != nullptr && peep->currentTrain < std::size(ride->vehicles))
            {
                trainHeadId = ride->vehicles[peep->currentTrain];
                if (peep->state == OpenRCT2::PeepState::onRide)
                {
                    const auto* train = OpenRCT2::TryGetVehicle(trainHeadId);
                    if (train != nullptr)
                    {
                        vehicle = train->GetCar(peep->currentCar);
                    }
                }
            }

            *output = {
                peep->id.ToUnderlying(),
                peep->x,
                peep->y,
                peep->z,
                static_cast<uint8_t>(peep->state),
                peep->currentRide.ToUnderlying(),
                peep->currentRideStation.ToUnderlying(),
                peep->currentTrain,
                peep->currentCar,
                peep->currentSeat,
                trainHeadId.ToUnderlying(),
                vehicle == nullptr ? EntityId::GetNull().ToUnderlying() : vehicle->id.ToUnderlying(),
                0,
            };
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Reading Peep Mode guest data raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_take_control_peep(
        Rct3DOpenRCT2Context* context, uint16_t entity_id, int32_t x, int32_t y, int32_t z, uint8_t direction)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            auto* peep = GetPeep(context, entity_id);
            if (peep == nullptr || peep->state != OpenRCT2::PeepState::walking)
            {
                return SetError(RCT3D_OPENRCT2_INVALID_STATE, "The guest has not completed the ride exit.");
            }

            peep->setState(OpenRCT2::PeepState::picked);
            peep->subState = 0;
            peep->guestHeadingToRideId = RideId::GetNull();
            peep->resetPathfindGoal();
            peep->moveTo(CoordsXYZ{ x, y, z });
            peep->orientation = static_cast<uint8_t>((direction & 0x3) << 3);
            peep->peepDirection = direction & 0x3;
            peep->updateSpriteBoundingBox();
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Taking control of the Peep Mode guest raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_release_peep(Rct3DOpenRCT2Context* context, uint16_t entity_id)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            auto* peep = GetPeep(context, entity_id);
            if (peep == nullptr)
            {
                context->peepEntityId = UINT16_MAX;
                return RCT3D_OPENRCT2_OK;
            }

            if (peep->state == OpenRCT2::PeepState::picked)
            {
                peep->setState(OpenRCT2::PeepState::walking);
                peep->action = OpenRCT2::PeepActionType::walking;
                peep->subState = 0;
                peep->resetPathfindGoal();
            }
            context->peepEntityId = UINT16_MAX;
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Releasing the Peep Mode guest raised an unknown error.");
        }
    }

    int32_t rct3d_openrct2_remove_peep(Rct3DOpenRCT2Context* context, uint16_t entity_id)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }
            auto* peep = GetPeep(context, entity_id);
            if (peep != nullptr)
            {
                peep->remove();
            }
            context->peepEntityId = UINT16_MAX;
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Removing the Peep Mode guest raised an unknown error.");
        }
    }

    const char* rct3d_openrct2_get_last_error(void)
    {
        return gLastError.c_str();
    }

    int32_t rct3d_openrct2_shutdown(Rct3DOpenRCT2Context* context)
    {
        try
        {
            std::lock_guard<std::mutex> lock(gAdapterMutex);
            gLastError.clear();

            if (context == nullptr)
            {
                return RCT3D_OPENRCT2_OK;
            }

            const auto state = ValidateContext(context);
            if (state != RCT3D_OPENRCT2_OK)
            {
                return state;
            }

            DisposeContext(context);
            return RCT3D_OPENRCT2_OK;
        }
        catch (const std::exception& error)
        {
            gLastError = error.what();
            return static_cast<int32_t>(RCT3D_OPENRCT2_INTERNAL_ERROR);
        }
        catch (...)
        {
            return SetError(RCT3D_OPENRCT2_INTERNAL_ERROR, "Shutting down OpenRCT2 raised an unknown error.");
        }
    }
}
