#pragma once

#include "PxPhysicsAPI.h"

class PhysicsEngine;

class Enemy
{
public:

    Enemy(
        PhysicsEngine* engine,
        physx::PxVec3 position);

    physx::PxRigidDynamic* GetActor() const;

    physx::PxVec3 GetPosition() const;

    bool IsAlive() const;

    void TakeDamage(
        float damage,
        const physx::PxVec3& direction,
        float impulse);

private:

    physx::PxRigidDynamic* actor;
    float health;
};