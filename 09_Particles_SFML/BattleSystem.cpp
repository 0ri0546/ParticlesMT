
#include "BattleSystem.h"

#include <algorithm>
#include <random>

void BattleSystem::Start()
{
    srand(time(nullptr));
    maxHealthA = rand() % 20 + maxHealth - 10.0f; // random entre 90 et 110
    maxHealthB = rand() % 20 + maxHealth - 10.0f;

    healthA = maxHealthA;
    healthB = maxHealthB;

    attaqueDamageA = rand() % 4 + ATTACK_DAMAGE - 2.0f;  // random entre 8 et 12
    attaqueDamageB = rand() % 4 + ATTACK_DAMAGE - 2.0f;
    
    attackerA = rand() % 2;

    phase = Phase::AttackOut;
    phaseElapsed = 0.f;
    attackProgress = 0.f;
}

void BattleSystem::Update(const float _deltaTime)
{
    if (phase == Phase::Finished)
        return;

    phaseElapsed += _deltaTime;

    switch (phase)
    {
    case Phase::AttackOut:
    {
        attackProgress = std::clamp(phaseElapsed / ATTACK_DURATION, 0.f, 1.f);

        if (attackProgress >= 1.f)
        {
            ApplyDamage();

            if (healthA <= 0 || healthB <= 0)
            {
                phase = Phase::Finished;
                break;
            }

            phase = Phase::AttackBack;
            phaseElapsed = 0.f;
        }
        break;
    }

    case Phase::AttackBack:
    {
        attackProgress = 1.f - std::clamp(phaseElapsed / ATTACK_DURATION, 0.f, 1.f);

        if (phaseElapsed >= ATTACK_DURATION)
        {
            attackProgress = 0.f;
            phase = Phase::TurnPause;
            phaseElapsed = 0.f;
        }
        break;
    }

    case Phase::TurnPause:
    {
        if (phaseElapsed >= TURN_PAUSE)
        {
            attackerA = !attackerA;

            phase = Phase::AttackOut;
            phaseElapsed = 0.f;
            attackProgress = 0.f;
        }
        break;
    }

    case Phase::Finished:
        break;
    }
}

void BattleSystem::ApplyDamage()
{
    if (attackerA)
    {
        healthB = std::max(0.0f, healthB - attaqueDamageA);
    }
    else
    {
        healthA = std::max(0.0f, healthA - attaqueDamageB);
    }
}