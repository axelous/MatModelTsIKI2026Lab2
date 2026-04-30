#pragma once

#include "PxPhysicsAPI.h"

namespace Const
{
    constexpr float FIXED_DT = 1.0f / 60.0f;

    struct ObstacleDef
    {
        physx::PxVec3 size;
        physx::PxVec3 position;
    };

    const ObstacleDef OBSTACLES[] =
    {
        { physx::PxVec3(2.0f,2.0f,0.5f), physx::PxVec3(-3.0f,1.0f,4.0f) },
        { physx::PxVec3(0.5f,3.0f,4.0f), physx::PxVec3(4.0f,1.5f,6.0f) },
        { physx::PxVec3(3.0f,1.5f,0.5f), physx::PxVec3(0.0f,0.75f,10.0f) }
    };

    namespace Enemy
    {
        constexpr float CAPSULE_RADIUS = 0.4f;
        constexpr float CAPSULE_HEIGHT = 1.2f;

        constexpr float DENSITY = 80.0f;

        const physx::PxVec3 SPAWN_POINT =
            physx::PxVec3(0.0f, 1.4f, 18.0f);

        constexpr float MAX_HEALTH = 100.0f;
    }

    namespace Shooting
    {
        constexpr float DAMAGE = 10.0f;
        constexpr float RANGE = 500.0f;
        constexpr float SPREAD_HALF_ANGLE = 0.025f;
        constexpr float HIT_IMPULSE = 400.0f;

        constexpr int TRACE_FRAMES = 120;
    }

    namespace Grenade
    {
        constexpr float RADIUS = 0.15f;
        constexpr float DENSITY = 1200.0f;

        constexpr float THROW_SPEED = 18.0f;
        constexpr float THROW_UP = 4.0f;

        constexpr float FUSE = 2.0f;

        constexpr float BLAST_RADIUS = 6.0f;
        constexpr float MAX_DAMAGE = 100.0f;
        constexpr float MAX_IMPULSE = 1500.0f;
    }
}