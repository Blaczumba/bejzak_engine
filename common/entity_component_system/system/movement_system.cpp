#include "movement_system.h"

#include "common/entity_component_system/registry/registry.h"

MovementSystem::MovementSystem(Registry* reg) : registry(reg) {}

void MovementSystem::update(float deltaTime) {
  //    registry->updateComponents<PositionComponent, VelocityComponent>(
  //        [deltaTime](PositionComponent& pos, VelocityComponent& vel) {
  //            pos.x += vel.dx * deltaTime;
  //            pos.y += vel.dy * deltaTime;
  //        }
  //    );
}
