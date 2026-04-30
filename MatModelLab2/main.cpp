#include <iostream>
#include <vector>

#include "PhysicsEngine.h"
#include "Enemy.h"
#include "Player.h"
#include "Grenade.h"
#include "ShooterConstants.h"

#include "snippetrender/SnippetRender.h"
#include "snippetrender/SnippetCamera.h"

using namespace physx;

////////////////////////////////////////////////////////////
// Globals
////////////////////////////////////////////////////////////

PhysicsEngine* physicsEngine = nullptr;
Snippets::Camera* camera = nullptr;

Player* player = nullptr;
Enemy* enemy = nullptr;

std::vector<Grenade*> grenades;

struct BulletTrace
{
    PxVec3 start;
    PxVec3 end;
    int    framesLeft;
};

BulletTrace trace;

////////////////////////////////////////////////////////////
// Helpers
////////////////////////////////////////////////////////////

float RandomRange(float min, float max)
{
    return min + (max - min) * (float(rand()) / float(RAND_MAX));
}

void CreateObstacles()
{
    PxMaterial* material =
        physicsEngine->GetMaterial(0.7f, 0.6f, 0.1f);

    for (const auto& obstacle : Const::OBSTACLES)
    {
        PxShape* shape =
            physicsEngine->CreateBoxShape(
                obstacle.size,
                material,
                CustomFilterData::eOBSTACLE);

        physicsEngine->AddStaticActor(
            shape,
            obstacle.position,
            PxQuat(PxIdentity));
    }
}

PxVec3 ApplySpread(const PxVec3& direction)
{
    PxVec3 dir = direction.getNormalized();
    PxVec3 up(0.0f, 1.0f, 0.0f);
    if (fabsf(dir.dot(up)) > 0.99f)
        up = PxVec3(1.0f, 0.0f, 0.0f);

    PxVec3 right = dir.cross(up).getNormalized();
    PxVec3 trueUp = right.cross(dir).getNormalized();

    float yaw = RandomRange(-Const::Shooting::SPREAD_HALF_ANGLE,
        Const::Shooting::SPREAD_HALF_ANGLE);
    float pitch = RandomRange(-Const::Shooting::SPREAD_HALF_ANGLE,
        Const::Shooting::SPREAD_HALF_ANGLE);

    return (dir + right * tanf(yaw) + trueUp * tanf(pitch)).getNormalized();
}

////////////////////////////////////////////////////////////
// Scene
////////////////////////////////////////////////////////////

void SetupScene()
{
    PxMaterial* groundMat =
        physicsEngine->GetMaterial(0.7f, 0.6f, 0.1f);

    physicsEngine->AddGround(
        PxVec3(0.0f, 1.0f, 0.0f), 0.0f, groundMat);

    CreateObstacles();

    enemy = new Enemy(physicsEngine, Const::Enemy::SPAWN_POINT);
    player = new Player(physicsEngine, PxVec3(0.0f, 1.0f, 0.0f));
}

////////////////////////////////////////////////////////////
// Actions
////////////////////////////////////////////////////////////

void Shoot()
{
    std::cout << "Shoot!" << std::endl;

    PxVec3 origin =
        player->GetPosition()
        + player->GetForward() * 0.5f
        + PxVec3(0.0f, 0.4f, 0.0f);

    PxVec3 direction = ApplySpread(player->GetForward());

    trace.start = origin;
    trace.end = origin + direction * Const::Shooting::RANGE;
    trace.framesLeft = Const::Shooting::TRACE_FRAMES;

    PxRaycastBuffer hit;
    bool result =
        physicsEngine->Raycast(
            origin, direction, Const::Shooting::RANGE, hit);

    if (!result || !hit.hasBlock)
        return;

    trace.end = hit.block.position;

    if (hit.block.actor == enemy->GetActor())
    {
        std::cout << "Enemy hit!" << std::endl;
        enemy->TakeDamage(
            Const::Shooting::DAMAGE,
            direction,
            Const::Shooting::HIT_IMPULSE);
    }
}

void ThrowGrenade()
{
    std::cout << "Grenade thrown!" << std::endl;

    PxVec3 origin =
        player->GetPosition()
        + player->GetForward() * 0.6f
        + PxVec3(0.0f, 0.5f, 0.0f);

    PxVec3 velocity =
        player->GetForward() * Const::Grenade::THROW_SPEED
        + PxVec3(0.0f, Const::Grenade::THROW_UP, 0.0f);

    grenades.push_back(
        new Grenade(physicsEngine, origin, velocity, enemy));
}

////////////////////////////////////////////////////////////
// Render helpers
////////////////////////////////////////////////////////////

void DrawTrace()
{
    if (trace.framesLeft <= 0)
        return;

    trace.framesLeft--;

    GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean lightingWasEnabled = glIsEnabled(GL_LIGHTING);
    GLfloat   prevLineWidth = 1.0f;
    glGetFloatv(GL_LINE_WIDTH, &prevLineWidth);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glLineWidth(3.0f);

    glBegin(GL_LINES);
    glColor3f(0.0f, 1.0f, 0.0f);
    glVertex3f(trace.start.x, trace.start.y, trace.start.z);
    glVertex3f(trace.end.x, trace.end.y, trace.end.z);
    glEnd();

    glColor3f(1.0f, 1.0f, 1.0f);
    glLineWidth(prevLineWidth);

    if (depthWasEnabled)    glEnable(GL_DEPTH_TEST);
    if (lightingWasEnabled) glEnable(GL_LIGHTING);
}

////////////////////////////////////////////////////////////
// Input
////////////////////////////////////////////////////////////

void keyPressedCallback(
    unsigned char key,
    const PxTransform&)
{
    switch (toupper(key))
    {
    case ' ': Shoot();         break;
    case 'G': ThrowGrenade();  break;
    case 27:  exit(0);         break;
    case 'I': player->MoveForward(0.5f);  break;
    case 'K': player->MoveForward(-0.5f); break;
    case 'J': player->MoveRight(-0.5f);   break;
    case 'L': player->MoveRight(0.5f);    break;
    case 'Q': player->Rotate(0.15f);      break;
    case 'E': player->Rotate(-0.15f);     break;
    }
}

////////////////////////////////////////////////////////////
// Render loop
////////////////////////////////////////////////////////////

void renderCallback()
{
    physicsEngine->Simulate(Const::FIXED_DT);

    // ќбновл€ем гранаты; взорвавшиес€ и отыгравшие анимацию удал€ем
    for (int i = static_cast<int>(grenades.size()) - 1; i >= 0; --i)
    {
        bool done = grenades[i]->Update(Const::FIXED_DT);
        if (done)
        {
            delete grenades[i];
            grenades.erase(grenades.begin() + i);
        }
    }

    Snippets::startRender(camera, 0.1f, 10000.0f);

    auto actors = physicsEngine->GetActors();

    if (!actors.empty())
    {
        Snippets::renderActors(
            actors.data(),
            static_cast<PxU32>(actors.size()));

        player->Draw();
        DrawTrace();

        // –исуем взрывные волны всех активных гранат
        for (auto* g : grenades)
            g->Draw();
    }

    Snippets::finishRender();
}

////////////////////////////////////////////////////////////
// Exit
////////////////////////////////////////////////////////////

void exitCallback()
{
    for (auto* g : grenades)
        delete g;
    grenades.clear();

    delete enemy;
    delete player;
    delete camera;
    delete physicsEngine;
}

////////////////////////////////////////////////////////////
// Main
////////////////////////////////////////////////////////////

int main()
{
    camera =
        new Snippets::Camera(
            PxVec3(-5.0f, 8.0f, -5.0f),
            PxVec3(0.4f, -0.6f, 0.7f));

    Snippets::setupDefault(
        "Shooter Prototype",
        camera,
        keyPressedCallback,
        renderCallback,
        exitCallback);

    physicsEngine = new PhysicsEngine();

    SetupScene();

    std::cout << "Scene initialized" << std::endl;
    std::cout << "  IJKL   Ч move" << std::endl;
    std::cout << "  Q/E    Ч rotate" << std::endl;
    std::cout << "  SPACE  Ч shoot" << std::endl;
    std::cout << "  G      Ч grenade" << std::endl;

    glutMainLoop();
    return 0;
}
