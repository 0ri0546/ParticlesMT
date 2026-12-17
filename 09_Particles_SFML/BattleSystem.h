
#pragma once

class BattleSystem
{
public:
    enum class Phase
    {
        AttackOut,
        AttackBack,
        TurnPause,
        Finished
    };

    void Start();
    void Update(float _deltaTime);

    float GetHealthA() const { return healthA; }
    float GetHealthB() const { return healthB; }

    float GetMaxHealthA() const { return maxHealthA; }
    float GetMaxHealthB() const { return maxHealthB; }

    float GetAttaqueDamageA() const { return attaqueDamageA; }
    float GetAttaqueDamageB() const { return attaqueDamageB; }

    int GetMaxHealth() const { return maxHealth; }

    bool IsFinished() const { return phase == Phase::Finished; }
    bool IsAttacking() const
    {
        return phase == Phase::AttackOut || phase == Phase::AttackBack;
    }

    bool IsAttackerA() const { return attackerA; }
    Phase GetPhase() const { return phase; }

    float GetAttackProgress() const { return attackProgress; }

    bool IsWinnerA() const
    {
        return healthA > 0;
    }

private:
    void ApplyDamage();

    int ATTACK_DAMAGE = 10.0f;
    float attaqueDamageA;
    float attaqueDamageB;

    static constexpr float ATTACK_DURATION = 1.0f;
    static constexpr float TURN_PAUSE = 1.5f;

    float maxHealth = 100.0f;
    float maxHealthA;
    float maxHealthB;
    float healthA;
    float healthB;

    bool attackerA = true;

    Phase phase = Phase::Finished;

    float phaseElapsed = 0.f;
    float attackProgress = 0.f;
};
