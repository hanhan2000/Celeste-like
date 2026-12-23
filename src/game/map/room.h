#pragma once

#include "engine/entity/entity2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/map/room_entity.h"
#include "game/map/room_terrain.h"
#include "game/map/surface.h"
#include "game/render/level_painter.h"

#include <array>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace celeste::game {

class Player;
class Trigger;

class Room {
private:
  struct ScheduledEntity {
    entity::Entity2D *entity;
    RoomEntity *roomEntity;
  };

  const LevelAsset &asset;

  scene::Scene &scene;

  RoomTerrain terrain;

  LevelPainter levelPainter;
  std::unique_ptr<LevelPainterLayer> backgroundPainter;
  std::unique_ptr<LevelPainterLayer> foregroundPainter;

  std::vector<entity::Entity2D *> entities;
  std::array<std::vector<ScheduledEntity>,
             static_cast<std::size_t>(RoomEntityPhase::Count)>
      scheduled;
  // 在本帧实体更新结束后统一销毁，避免打断正在进行的实体遍历
  std::vector<entity::Entity2D *> pendingDespawns;
  std::vector<std::unique_ptr<Trigger>> triggers;

  math::Vec2 respawnPoint;
  math::Vec2 cameraOffset;

  int renderOrder = 0;

  bool active = false;
  bool entitiesLoaded = false;

  void clipEntity(entity::Entity2D &entity);

  void schedule(entity::Entity2D &entity);

  void unschedule(entity::Entity2D &entity);

  bool isPendingDespawn(const entity::Entity2D &entity) const;

  void flushDespawns();

  void activateEntities();

  void deactivateEntities();

public:
  Room(const LevelAsset &asset, scene::Scene &scene);
  ~Room();

  template <typename T, typename... Args> T &spawn(Args &&...args) {
    static_assert(std::is_base_of_v<entity::Entity2D, T>);

    T &entity = this->scene.createEntity<T>(std::forward<Args>(args)...);

    this->clipEntity(entity);
    this->entities.push_back(&entity);
    this->schedule(entity);

    return entity;
  }

  template <typename T> std::vector<T *> getEntities() const {
    std::vector<T *> result;

    for (entity::Entity2D *entity : this->entities) {
      if (auto *typed = dynamic_cast<T *>(entity))
        result.push_back(typed);
    }

    return result;
  }

  void activate();

  void deactivate();

  void loadEntities();

  void unloadEntities();

  void reload();

  void despawn(entity::Entity2D &entity);

  void addTrigger(std::unique_ptr<Trigger> trigger);

  void addTerrainNeighbor(const LevelAsset &neighbor);

  void update(float dt, Player &player);

  void updateVisuals(float dt);

  void present(float alpha);

  void setVisible(bool visible);

  void setRenderOrder(int order);

  int getRenderOrder() const { return this->renderOrder; }

  scene::Scene &getScene() const { return this->scene; }

  const LevelAsset &getAsset() const;

  math::Vec2 getSpawnPoint(const math::Vec2 &from) const;
  void updateRespawnPoint(const math::Vec2 &from);
  const math::Vec2 &getRespawnPoint() const { return this->respawnPoint; }

  float getBottom() const;

  math::Vec2 getCameraOffset() const;
  void setCameraOffset(const math::Vec2 &offset);

  float getCameraBoundsHeight() const;

  bool isSolid(int col, int row) const;

  bool isSolidAt(int worldX, int worldY) const;

  SurfaceType getSurfaceAt(const math::Vec2 &point) const;

  SurfaceType getStepSurface(const math::Vec2 &foot, float halfWidth) const;
};

} // namespace celeste::game
