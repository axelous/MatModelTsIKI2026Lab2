#include "Enemy.h"

#include <iostream>

#include "PhysicsEngine.h"
#include "ShooterConstants.h"

using namespace physx;

//////////////////////////////////////////////////////////////////
// Constructor
//////////////////////////////////////////////////////////////////

Enemy::Enemy(
    PhysicsEngine* engine,
    PxVec3 position)
{
    health = Const::Enemy::MAX_HEALTH;

    //////////////////////////////////////////////////
    // Material
    //////////////////////////////////////////////////

    PxMaterial* material =
        engine->GetMaterial(
            0.6f,
            0.5f,
            0.1f);

    //////////////////////////////////////////////////
    // Vertical capsule
    //////////////////////////////////////////////////

    PxQuat capsuleRotation(
        PxHalfPi,
        PxVec3(0.0f, 0.0f, 1.0f));

    PxQuat verticalRotation(
        PxHalfPi,
        PxVec3(0.0f, 0.0f, 1.0f));

    PxShape* shape =
        engine->CreateCapsuleShape(
            Const::Enemy::CAPSULE_RADIUS,
            Const::Enemy::CAPSULE_HEIGHT,
            PxVec3(0.0f),
            verticalRotation,
            material,
            CustomFilterData::eDYNAMIC);

    shape->setLocalPose(
        PxTransform(
            PxVec3(0.0f),
            capsuleRotation));

    //////////////////////////////////////////////////
    // Dynamic actor
    //////////////////////////////////////////////////

    actor =
        engine->AddDynamicActor(
            shape,
            position,
            PxQuat(PxIdentity),
            Const::Enemy::DENSITY);

    //////////////////////////////////////////////////
    // Stabilization
    //////////////////////////////////////////////////

    actor->setLinearDamping(0.2f);
    actor->setAngularDamping(0.2f);

    // „тобы враг не крутилс€
    actor->setRigidDynamicLockFlags(
        PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y);
}

//////////////////////////////////////////////////////////////////
// GetActor
//////////////////////////////////////////////////////////////////

PxRigidDynamic* Enemy::GetActor() const
{
    return actor;
}

//////////////////////////////////////////////////////////////////
// Position
//////////////////////////////////////////////////////////////////

PxVec3 Enemy::GetPosition() const
{
    return actor->getGlobalPose().p;
}

//////////////////////////////////////////////////////////////////
// Alive
//////////////////////////////////////////////////////////////////

bool Enemy::IsAlive() const
{
    return health > 0.0f;
}

//////////////////////////////////////////////////////////////////
// Damage
//////////////////////////////////////////////////////////////////

void Enemy::TakeDamage(
    float damage,
    const PxVec3& direction,
    float impulse)
{
    if (!actor)
        return;

    health -= damage;

    if (health < 0.0f)
        health = 0.0f;

    std::cout
        << "Enemy damaged. HP = "
        << health
        << std::endl;

    //////////////////////////////////////////////////
    // Push enemy
    //////////////////////////////////////////////////

    PxVec3 force =
        direction.getNormalized() *
        impulse;

    actor->addForce(
        force,
        PxForceMode::eIMPULSE);

    //////////////////////////////////////////////////
    // Dead
    //////////////////////////////////////////////////

    if (health <= 0.0f)
    {
        std::cout
            << "Enemy eliminated!"
            << std::endl;

        // снимаем блокировку вращени€
        actor->setRigidDynamicLockFlags(
            PxRigidDynamicLockFlags(0));
    }
}