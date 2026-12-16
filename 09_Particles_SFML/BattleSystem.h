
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

    int GetHealthA() const { return healthA; }
    int GetHealthB() const { return healthB; }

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

    static constexpr int MAX_HEALTH = 100;
    static constexpr int ATTACK_DAMAGE = 10;

    static constexpr float ATTACK_DURATION = 1.0f;
    static constexpr float TURN_PAUSE = 1.5f;

    int maxHealth = MAX_HEALTH;
    int healthA = MAX_HEALTH;
    int healthB = MAX_HEALTH;

    bool attackerA = true;

    Phase phase = Phase::Finished;

    float phaseElapsed = 0.f;
    float attackProgress = 0.f;
};
