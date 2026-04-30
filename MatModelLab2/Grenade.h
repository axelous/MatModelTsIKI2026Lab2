#pragma once

#include "PxPhysicsAPI.h"

class PhysicsEngine;
class Enemy;

class Grenade
{
public:

    Grenade(
        PhysicsEngine* engine,
        const physx::PxVec3& position,
        const physx::PxVec3& velocity,
        Enemy* enemy);

    ~Grenade();

    // Обновление каждый кадр. Возвращает true когда можно удалять объект.
    bool Update(float dt);

    bool HasExploded() const { return exploded; }

    // Рисует след полёта и взрывную волну (вызывать между startRender/finishRender)
    void Draw();

private:

    void Explode();

    // --- Рисование взрывной волны ---
    // Рисуем расширяющийся wireframe-сфероид из двух окружностей (XZ и XY)
    void DrawBlastWave() const;

    PhysicsEngine* engine;
    Enemy* enemy;
    physx::PxRigidDynamic* actor;

    float fuseTimer;
    bool  exploded;

    // Состояние анимации взрыва
    physx::PxVec3 blastCenter;
    float         blastAnimTime;          // секунд с момента взрыва
    static constexpr float BLAST_ANIM_DURATION = 0.4f; // сколько длится анимация
};
