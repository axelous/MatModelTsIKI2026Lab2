#pragma once

#include "PxPhysicsAPI.h"

class PhysicsEngine;

class Player
{
public:

    Player(
        PhysicsEngine* engine,
        const physx::PxVec3& position);

    ~Player();

    void MoveForward(float distance);
    void MoveRight(float distance);
    void Rotate(float radians);

    physx::PxVec3 GetPosition() const;
    physx::PxVec3 GetForward() const;

    physx::PxRigidDynamic* GetActor() const;

    void Draw();

private:

    // Sweep-based движение: проверяет коллизии до перемещения,
    // поддерживает скольжение вдоль стен по осям X/Z
    void TryMove(const physx::PxVec3& delta);

    PhysicsEngine* engine;
    physx::PxRigidDynamic* actor;
    physx::PxVec3          forward;
};
