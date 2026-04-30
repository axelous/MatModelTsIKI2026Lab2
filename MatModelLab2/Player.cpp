#include "Player.h"
#include "PhysicsEngine.h"
#include "ShooterConstants.h"

#include "snippetrender/SnippetRender.h"

using namespace physx;

Player::Player(
    PhysicsEngine* engine,
    const PxVec3& position)
    : engine(engine)
    , forward(0.0f, 0.0f, 1.0f)
{
    PxMaterial* material =
        engine->GetMaterial(0.7f, 0.6f, 0.1f);

    // Вертикальная капсула: ось капсулы в PhysX — X,
    // поворачиваем на 90 вокруг Z, чтобы она стояла вертикально
    PxShape* shape =
        engine->CreateCapsuleShape(
            0.3f,
            0.6f,
            PxVec3(0.0f),
            PxQuat(PxHalfPi, PxVec3(0.0f, 0.0f, 1.0f)),
            material,
            CustomFilterData::eDYNAMIC,
            true);

    actor =
        engine->AddDynamicActor(
            shape,
            position,
            PxQuat(PxIdentity),
            80.0f);

    actor->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC, true);

    actor->setRigidDynamicLockFlags(
        PxRigidDynamicLockFlag::eLOCK_ANGULAR_X |
        PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y |
        PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z);
}

Player::~Player()
{
}

void Player::TryMove(const PxVec3& delta)
{
    if (delta.isZero())
        return;

    PxTransform pose = actor->getGlobalPose();
    const float SKIN = 0.02f;

    // Попытка полного движения
    {
        PxSweepBuffer hit;
        bool blocked = engine->Sweep(
            actor, pose, delta.getNormalized(),
            delta.magnitude() + SKIN, hit);

        if (!blocked || !hit.hasBlock)
        {
            actor->setKinematicTarget(
                PxTransform(pose.p + delta, pose.q));
            return;
        }

        float safeDist = PxMax(hit.block.distance - SKIN, 0.0f);
        if (safeDist > 0.001f)
        {
            actor->setKinematicTarget(
                PxTransform(
                    pose.p + delta.getNormalized() * safeDist,
                    pose.q));
            pose = actor->getGlobalPose();
        }
    }

    // Скольжение по X
    {
        PxVec3 slideX(delta.x, 0.0f, 0.0f);
        if (!slideX.isZero())
        {
            PxSweepBuffer hit;
            bool blocked = engine->Sweep(
                actor, pose, slideX.getNormalized(),
                slideX.magnitude() + SKIN, hit);

            if (!blocked || !hit.hasBlock)
            {
                actor->setKinematicTarget(
                    PxTransform(pose.p + slideX, pose.q));
                return;
            }
        }
    }

    // Скольжение по Z
    {
        PxVec3 slideZ(0.0f, 0.0f, delta.z);
        if (!slideZ.isZero())
        {
            PxSweepBuffer hit;
            bool blocked = engine->Sweep(
                actor, pose, slideZ.getNormalized(),
                slideZ.magnitude() + SKIN, hit);

            if (!blocked || !hit.hasBlock)
            {
                actor->setKinematicTarget(
                    PxTransform(pose.p + slideZ, pose.q));
                return;
            }
        }
    }
}

void Player::MoveForward(float distance)
{
    PxVec3 move(forward.x * distance, 0.0f, forward.z * distance);
    TryMove(move);
}

void Player::MoveRight(float distance)
{
    PxVec3 right =
        forward.cross(PxVec3(0.0f, 1.0f, 0.0f)).getNormalized();
    PxVec3 move(right.x * distance, 0.0f, right.z * distance);
    TryMove(move);
}

void Player::Rotate(float radians)
{
    float cosA = cosf(radians);
    float sinA = sinf(radians);
    PxVec3 newForward(
        forward.x * cosA + forward.z * sinA,
        0.0f,
        -forward.x * sinA + forward.z * cosA);
    forward = newForward.getNormalized();
}

PxVec3 Player::GetPosition() const
{
    return actor->getGlobalPose().p;
}

PxVec3 Player::GetForward() const
{
    return forward;
}

PxRigidDynamic* Player::GetActor() const
{
    return actor;
}

void Player::Draw()
{
    PxVec3 pos = GetPosition();
    PxVec3 tip = pos + forward * 1.2f;

    GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean lightingWasEnabled = glIsEnabled(GL_LIGHTING);
    GLfloat   prevLineWidth = 1.0f;
    glGetFloatv(GL_LINE_WIDTH, &prevLineWidth);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glLineWidth(2.0f);

    glBegin(GL_LINES);
    glColor3f(0.0f, 0.5f, 1.0f);
    glVertex3f(pos.x, pos.y, pos.z);
    glVertex3f(tip.x, tip.y, tip.z);
    glEnd();

    glColor3f(1.0f, 1.0f, 1.0f);
    glLineWidth(prevLineWidth);

    if (depthWasEnabled)    glEnable(GL_DEPTH_TEST);
    if (lightingWasEnabled) glEnable(GL_LIGHTING);
}
