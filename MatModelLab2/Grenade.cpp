#include "Grenade.h"
#include "PhysicsEngine.h"
#include "Enemy.h"
#include "ShooterConstants.h"

#include "snippetrender/SnippetRender.h"

#include <iostream>
#include <cmath>

using namespace physx;

static constexpr float PI = 3.14159265f;

Grenade::Grenade(
    PhysicsEngine* engine,
    const PxVec3& position,
    const PxVec3& velocity,
    Enemy* enemy)
    : engine(engine)
    , enemy(enemy)
    , actor(nullptr)
    , fuseTimer(Const::Grenade::FUSE)
    , exploded(false)
    , blastCenter(0.0f)
    , blastAnimTime(-1.0f)
{
    PxMaterial* material =
        engine->GetMaterial(0.5f, 0.4f, 0.4f);

    PxShape* shape =
        engine->CreateSphereShape(
            Const::Grenade::RADIUS,
            material,
            CustomFilterData::eDYNAMIC,
            true);

    actor =
        engine->AddDynamicActor(
            shape,
            position,
            PxQuat(PxIdentity),
            Const::Grenade::DENSITY);

    actor->setLinearVelocity(velocity);
    actor->setAngularDamping(0.5f);
}

Grenade::~Grenade()
{
    if (!exploded && actor)
        actor->release();
}

bool Grenade::Update(float dt)
{
    if (!exploded)
    {
        fuseTimer -= dt;
        if (fuseTimer <= 0.0f)
            Explode();
    }
    else
    {
        blastAnimTime += dt;
    }

    // Удаляем объект только после завершения анимации
    return exploded && (blastAnimTime > BLAST_ANIM_DURATION);
}

void Grenade::Explode()
{
    exploded = true;
    blastAnimTime = 0.0f;
    blastCenter = actor->getGlobalPose().p;

    std::cout
        << "[Grenade] BOOM at ("
        << blastCenter.x << ", "
        << blastCenter.y << ", "
        << blastCenter.z << ")"
        << std::endl;

    actor->release();
    actor = nullptr;

    if (!enemy || !enemy->IsAlive())
        return;

    PxVec3 enemyPos = enemy->GetPosition();
    PxVec3 toEnemy = enemyPos - blastCenter;
    float  dist = toEnemy.magnitude();

    if (dist > Const::Grenade::BLAST_RADIUS)
    {
        std::cout
            << "[Grenade] Enemy out of blast radius ("
            << dist << " > " << Const::Grenade::BLAST_RADIUS << ")"
            << std::endl;
        return;
    }

    // Проверка линии видимости: стена между взрывом и врагом
    PxVec3      dir = toEnemy.getNormalized();
    float       rayLen = dist - 0.05f;
    PxRaycastBuffer hit;

    if (engine->Raycast(blastCenter, dir, rayLen, hit))
    {
        if (hit.hasBlock && hit.block.actor != enemy->GetActor())
        {
            std::cout
                << "[Grenade] Line of sight blocked — no damage"
                << std::endl;
            return;
        }
    }

    float t = 1.0f - (dist / Const::Grenade::BLAST_RADIUS);
    float damage = Const::Grenade::MAX_DAMAGE * t;
    float impulse = Const::Grenade::MAX_IMPULSE * t;

    std::cout
        << "[Grenade] Enemy hit! Distance: " << dist
        << ", Damage: " << damage
        << ", Impulse: " << impulse
        << std::endl;

    enemy->TakeDamage(damage, dir, impulse);
}

// ----------------------------------------------------------------
// Рисуем расширяющийся полупрозрачный шар из окружностей
// ----------------------------------------------------------------
void Grenade::DrawBlastWave() const
{
    if (blastAnimTime < 0.0f)
        return;

    float progress = blastAnimTime / BLAST_ANIM_DURATION; // 0..1
    if (progress > 1.0f) return;

    // Радиус волны растёт от 0 до BLAST_RADIUS
    float radius = Const::Grenade::BLAST_RADIUS * progress;

    // Прозрачность: яркая в начале, гаснет к концу
    float alpha = 1.0f - progress;

    GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean lightingWasEnabled = glIsEnabled(GL_LIGHTING);
    GLfloat   prevLineWidth = 1.0f;
    glGetFloatv(GL_LINE_WIDTH, &prevLineWidth);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glLineWidth(2.0f);

    // Оранжево-красный цвет взрывной волны
    glColor4f(1.0f, 0.4f + 0.4f * alpha, 0.0f, alpha);

    const int SEGMENTS = 48;

    // Три окружности в плоскостях XZ, XY, YZ
    const PxVec3 axes[3][2] = {
        { PxVec3(1,0,0), PxVec3(0,0,1) }, // горизонталь XZ
        { PxVec3(1,0,0), PxVec3(0,1,0) }, // XY
        { PxVec3(0,0,1), PxVec3(0,1,0) }, // YZ
    };

    for (int c = 0; c < 3; ++c)
    {
        PxVec3 a1 = axes[c][0];
        PxVec3 a2 = axes[c][1];

        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < SEGMENTS; ++i)
        {
            float angle = 2.0f * PI * float(i) / float(SEGMENTS);
            PxVec3 p =
                blastCenter +
                a1 * (cosf(angle) * radius) +
                a2 * (sinf(angle) * radius);
            glVertex3f(p.x, p.y, p.z);
        }
        glEnd();
    }

    // Дополнительно: несколько диагональных окружностей для объёма
    const float tilts[] = { 0.4f, -0.4f, 0.9f, -0.9f };
    for (float tilt : tilts)
    {
        PxVec3 a1(cosf(tilt), sinf(tilt), 0.0f);
        PxVec3 a2(0.0f, 0.0f, 1.0f);

        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < SEGMENTS; ++i)
        {
            float angle = 2.0f * PI * float(i) / float(SEGMENTS);
            PxVec3 p =
                blastCenter +
                a1 * (cosf(angle) * radius) +
                a2 * (sinf(angle) * radius);
            glVertex3f(p.x, p.y, p.z);
        }
        glEnd();
    }

    glColor3f(1.0f, 1.0f, 1.0f);
    glLineWidth(prevLineWidth);

    if (depthWasEnabled)    glEnable(GL_DEPTH_TEST);
    if (lightingWasEnabled) glEnable(GL_LIGHTING);
}

void Grenade::Draw()
{
    if (exploded)
    {
        DrawBlastWave();
    }
    // Физическое тело гранаты рисуется автоматически через renderActors()
}
