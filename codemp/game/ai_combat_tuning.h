#ifndef AI_COMBAT_TUNING_H
#define AI_COMBAT_TUNING_H

#include <math.h>
#include "g_bot_learning.h"
#include "../qcommon/q_fakeclients.h"

enum
{
	NEWBOTAI_CORNER_NONE = 0,
	NEWBOTAI_CORNER_APPROACH,
	NEWBOTAI_CORNER_DRAIN,
	NEWBOTAI_CORNER_RETURN,
	NEWBOTAI_CORNER_HIDE,
	NEWBOTAI_CORNER_OFFENSE,
	NEWBOTAI_CORNER_THROW_FOLLOWUP,
	NEWBOTAI_CORNER_TAKE_COVER
};

static inline int NewBotAI_CornerCoverPhase(int visible, int expired, int arrived, int next)
{
	if (visible || expired)
		return NEWBOTAI_CORNER_NONE;
	return arrived ? next : NEWBOTAI_CORNER_TAKE_COVER;
}

static inline int NewBotAI_CornerOffenseChance(float aggression)
{
	if (!isfinite(aggression) || aggression <= 0.0f)
		return 0;
	if (aggression > 1.0f)
		aggression = 1.0f;
	return (int)(15.0f + 65.0f * aggression);
}

static inline int NewBotAI_CornerOffenseChoice(int canThrow, int canLightning, int roll)
{
	if (canThrow && (!canLightning || roll < 50))
		return 1;
	return canLightning ? 2 : 0;
}

static inline int NewBotAI_CornerLightningHold(int visible, float range, float maxRange,
	int active, int forcePower, int absorbed)
{
	return visible && range >= 800.0f && range <= maxRange && !absorbed &&
		(active ? forcePower > 0 : forcePower > 25);
}

static inline int NewBotAI_CornerNextPhase(int phase, int visible, int expired)
{
	if (phase == NEWBOTAI_CORNER_APPROACH)
		return visible ? NEWBOTAI_CORNER_DRAIN :
			(expired ? NEWBOTAI_CORNER_RETURN : phase);
	if (phase == NEWBOTAI_CORNER_DRAIN && expired)
		return NEWBOTAI_CORNER_RETURN;
	if (phase == NEWBOTAI_CORNER_RETURN && expired)
		return NEWBOTAI_CORNER_NONE;
	if (phase == NEWBOTAI_CORNER_HIDE && (visible || expired))
		return NEWBOTAI_CORNER_NONE;
	return phase;
}

static inline int NewBotAI_CornerShouldHide(int health, int maxHealth,
	int enemyHasDrain, int enemyForce)
{
	return maxHealth > 0 && health > 0 && health * 100 <= maxHealth * 35 &&
		enemyHasDrain && enemyForce > 0;
}

/* Recovery needs a resource source, not unbounded separation from it. */
static inline int NewBotAI_RecoveryDrainMovement(int needsHealth, int drainAvailable,
	float distance, float drainRange)
{
	if (!needsHealth || !drainAvailable || !isfinite(distance) ||
		!isfinite(drainRange) || distance < 0.0f || drainRange <= 0.0f)
		return 0;
	if (distance > drainRange * 0.8f)
		return 1;
	if (distance < drainRange * 0.45f)
		return -1;
	return 2;
}

static inline int NewBotAI_RouteAwareEnemy(float distance, float targetLimit)
{
	return isfinite(distance) && distance >= 0.0f && distance <= 512.0f &&
		(!(targetLimit > 0.0f) || distance <= targetLimit);
}

static inline int NewBotAI_RecoveryFleeMayYield(int ready, int objective,
	int movementLocked, int danger, int recentlyHurt)
{
	return ready && !objective && !movementLocked && !danger && !recentlyHurt;
}

static inline int NewBotAI_SevereRecoveryDisadvantage(int health, int armor,
	int enemyHealth, int enemyArmor, int force, int enemyForce)
{
	return (health > 0 && health < 40 &&
		enemyHealth + enemyArmor >= health + armor + 40) ||
		(force < 30 && enemyForce > force);
}

static inline int NewBotAI_GripChokeRageWindow(float skill, int health, int force,
	int gripLevel, int elapsedMs)
{
	return skill >= 8.0f && health >= 10 && health <= 40 && force >= 75 &&
		gripLevel >= 3 && elapsedMs >= 2200 && elapsedMs < 3000;
}

static inline int NewBotAI_RageRecoveryWanted(int rageActive, int recoveryUntil,
	int now, int saberOnly)
{
	return !saberOnly && (rageActive || recoveryUntil > now);
}

static inline int NewBotAI_DefenseReserve(float aggression)
{
	if (aggression < -1.0f) aggression = -1.0f;
	if (aggression > 1.0f) aggression = 1.0f;
	return 50 - (int)(aggression * 10.0f);
}

static inline int NewBotAI_DefenseCanStart(int force, int cost, int health,
	float aggression)
{
	return force >= cost &&
		(health <= 20 || force - cost >= NewBotAI_DefenseReserve(aggression));
}

static inline int NewBotAI_AbsorbCanStart(int force, int cost)
{
	return force >= cost;
}

static inline int NewBotAI_ShouldStopProtect(int force, int health,
	float aggression, int threat)
{
	return !threat || (health > 20 && force < NewBotAI_DefenseReserve(aggression));
}

static inline int NewBotAI_ProtectCanPair(int darkEnemy, int comboEnabled, int absorbActive,
	int absorbAvailable, int force, int protectCost, int absorbCost)
{
	return !darkEnemy || (comboEnabled && (absorbActive ||
		(absorbAvailable && force >= protectCost + absorbCost)));
}

static inline int NewBotAI_LightKnockdownProtect(int lightSide, int darkEnemy,
	int knockedDown, int imminentThreat)
{
	return lightSide && darkEnemy && (knockedDown || imminentThreat);
}

static inline int NewBotAI_LightHealWhileTrapped(int lightSide, int health,
	int maxHealth, int force, int canHeal, int healthAdvantage,
	int forceAdvantage, int immediateThreat)
{
	(void)force;
	if (!lightSide || !canHeal || maxHealth <= 0 || health <= 0)
		return 0;
	if (health * 100 > maxHealth * 80)
		return 0;
	if (immediateThreat || healthAdvantage > 15 || forceAdvantage > 20)
		return 0;
	return 1;
}

static inline int NewBotAI_DarkVsLightBide(int darkSide, int lightEnemy,
	float distance, int enemyForce, int enemyPullAvailable, int enemyAbsorbActive,
	int ownForce, int ownHealth, int enemyHealth)
{
	(void)enemyAbsorbActive;
	if (!darkSide || !lightEnemy || !isfinite(distance) ||
		distance < 90.0f || distance > 220.0f)
		return 0;
	if (!enemyPullAvailable || enemyForce < 20)
		return 0;
	if (ownForce > enemyForce + 35)
		return 0;
	if (ownHealth >= enemyHealth + 20)
		return 0;
	return 1;
}

/* First intersection of the relative horizontal trajectory and the kick setup radius. */
static inline float NewBotAI_KickArrivalMs(float dx, float dy, float vx, float vy,
	float pullSpeed, float radius)
{
	float distance, a, b, c, discriminant, seconds;
	if (!isfinite(dx) || !isfinite(dy) || !isfinite(vx) || !isfinite(vy) ||
		!isfinite(pullSpeed) || !isfinite(radius) || pullSpeed < 0.0f || radius <= 0.0f)
		return -1.0f;
	distance = sqrtf(dx * dx + dy * dy);
	if (distance <= radius)
		return 0.0f;
	vx -= pullSpeed * dx / distance;
	vy -= pullSpeed * dy / distance;
	a = vx * vx + vy * vy;
	b = 2.0f * (dx * vx + dy * vy);
	c = distance * distance - radius * radius;
	discriminant = b * b - 4.0f * a * c;
	if (a < 0.001f || b >= 0.0f || discriminant < 0.0f)
		return -1.0f;
	seconds = (-b - sqrtf(discriminant)) / (2.0f * a);
	return seconds >= 0.0f && seconds <= 2.0f ? seconds * 1000.0f : -1.0f;
}

static inline int NewBotAI_AbsorbRetreatForce(int setting, float aggression)
{
	if (setting < 0) setting = 0;
	if (setting > 100) setting = 100;
	return (setting + NewBotAI_DefenseReserve(aggression)) / 2;
}

static inline int NewBotAI_AbsorbDrainThreat(float distance, float drainRange,
	int darkSide, int drainAvailable)
{
	return darkSide && drainAvailable && isfinite(distance) && distance >= 0.0f &&
		isfinite(drainRange) && drainRange >= 0.0f && distance <= drainRange;
}

static inline int NewBotAI_AbsorbNeedsRecovery(int force, int absorbActive,
	int absorbRemainingMs, int draining, int inDrainRange, int retreatForce)
{
	if (!inDrainRange)
		return 0;
	return (absorbActive && (force <= retreatForce ||
		(absorbRemainingMs > 0 && absorbRemainingMs <= 1000))) ||
		(!absorbActive && (force <= retreatForce || (draining && force < 40)));
}

static inline int NewBotAI_LightHealthNeedsRecovery(int health, int maxHealth, int canHeal)
{
	return canHeal && maxHealth > 0 && health > 0 && health * 100 <= maxHealth * 80;
}

static inline int NewBotAI_AbsorbRecoveryRelease(int active, int deactivationAllowed,
	int imminentThreat, int force, int maxForce, int health, int maxHealth, int canHeal)
{
	if (!active || !deactivationAllowed || imminentThreat)
		return 0;
	if (maxForce <= 0)
		maxForce = 100;
	return force * 100 < maxForce * 75 ||
		NewBotAI_LightHealthNeedsRecovery(health, maxHealth, canHeal);
}

static inline int NewBotAI_LightRecoveryHealthReady(int health, int maxHealth, int canHeal)
{
	if (maxHealth <= 0)
		maxHealth = 100;
	return !canHeal || health * 100 >= maxHealth * 90;
}

static inline int NewBotAI_ForceRecoveryReady(int force, int absorbCost,
	int health, int canHeal, int maxForce, int maxHealth, int separated, int elapsedMs)
{
	(void)elapsedMs;
	if (absorbCost < 0)
		return 0;
	if (separated)
		return force >= maxForce && (!canHeal || health >= maxHealth);
	return force >= absorbCost + 40 &&
		NewBotAI_LightRecoveryHealthReady(health, maxHealth, canHeal);
}

static inline int NewBotAI_LightRecoveryFinished(int ready, int imminentThreat,
	int canAbsorb, int absorbActive, int absorbRemainingMs)
{
	return ready && (!imminentThreat || !canAbsorb || absorbActive) &&
		(absorbRemainingMs <= 0 || absorbRemainingMs > 1000);
}

static inline int NewBotAI_DenyRecoveryEscape(int health, int force, int absorbActive,
	float distance, float fleeingSpeed)
{
	return (health < 75 || force < 40 || (absorbActive && distance > 320.0f)) &&
		distance > 160.0f &&
		distance < 900.0f && fleeingSpeed > 100.0f;
}

static inline float NewBotAI_AggressionBias(float base, float flagBase, int carrying,
	float healthAdjustment, float forceAdjustment, float personality)
{
	float bias = carrying ? flagBase : base;

	if (bias < -1.0f) bias = -1.0f;
	if (bias > 1.0f) bias = 1.0f;
	bias += healthAdjustment;
	bias += forceAdjustment;
	bias += personality;
	if (bias < -1.0f) bias = -1.0f;
	if (bias > 1.0f) bias = 1.0f;
	return bias;
}

/* Disposition: combined aggression below this keeps the bot at range. At and above
 * it the older combat logic is unchanged. */
#define NEWBOTAI_DISPOSITION_KITE_START -0.15f

/* Range a negative-disposition bot tries to hold: 0 when not kiting, about 210u at
 * -0.25, 340u at -0.5 and 600u at -1. */
static inline float NewBotAI_DispositionKiteRange(float aggression)
{
	float t;

	if (!isfinite(aggression) || aggression >= NEWBOTAI_DISPOSITION_KITE_START)
		return 0.0f;
	if (aggression < -1.0f) aggression = -1.0f;
	t = (NEWBOTAI_DISPOSITION_KITE_START - aggression) /
		(1.0f + NEWBOTAI_DISPOSITION_KITE_START);
	return 160.0f + t * 440.0f;
}

/* Percent chance, rolled every few seconds, that a kiting bot commits to a short
 * engagement anyway: 10% at -1, rising to 100% at the kite threshold. */
static inline int NewBotAI_DispositionEngageChance(float aggression)
{
	float t;

	if (!isfinite(aggression) || aggression >= NEWBOTAI_DISPOSITION_KITE_START)
		return 100;
	if (aggression < -1.0f) aggression = -1.0f;
	t = (NEWBOTAI_DISPOSITION_KITE_START - aggression) /
		(1.0f + NEWBOTAI_DISPOSITION_KITE_START);
	return (int)(100.0f - t * 90.0f + 0.5f);
}

/* Back off when inside the kite range, unless the enemy is open to punishment,
 * the bot is cornered at melee range, or an engagement window is active. */
static inline int NewBotAI_DispositionShouldDisengage(float aggression, float distance,
	int enemyOpen, int cornered, int engaging)
{
	const float range = NewBotAI_DispositionKiteRange(aggression);

	if (range <= 0.0f || enemyOpen || cornered || engaging || !isfinite(distance))
		return 0;
	return distance < range;
}

/* Just outside the kite range the bot circles instead of walking back in. */
static inline int NewBotAI_DispositionShouldHoldRange(float aggression, float distance,
	int enemyOpen, int engaging)
{
	const float range = NewBotAI_DispositionKiteRange(aggression);

	if (range <= 0.0f || enemyOpen || engaging || !isfinite(distance))
		return 0;
	return distance >= range && distance < range + 200.0f;
}

static inline float NewBotAI_CombatAimScale(float skill, float aimSpeed)
{
	float skillScale;

	if (skill < 1.0f) skill = 1.0f;
	if (skill > 10.0f) skill = 10.0f;
	if (aimSpeed < 0.0f) aimSpeed = 0.0f;
	if (aimSpeed > 10.0f) aimSpeed = 10.0f;
	if (skill >= 8.0f)
		return 1.0f;
	aimSpeed = BotFakeClientEffectiveAimSpeed(skill, aimSpeed);
	skillScale = skill >= 10.0f ? 1.0f : 0.20f + skill * 0.08f;
	if (aimSpeed > 0.0f)
	{
		const float t = aimSpeed / 10.0f;
		const float speedScale = 0.20f + 0.80f * (t + 0.12f * t * (1.0f - t));
		skillScale = (skillScale + speedScale) * 0.5f;
	}
	return skillScale > 1.0f ? 1.0f : skillScale;
}

static inline float NewBotAI_GripMistakeScale(float skill)
{
	float scale;

	if (skill >= 10.0f)
		return 0.0f;
	if (skill < 1.0f)
		skill = 1.0f;
	if (skill <= 6.0f)
	{
		scale = 1.0f + ((5.0f - skill) * 0.08f);
	}
	else
	{
		scale = 1.0f + ((skill - 7.0f) * 0.10f);
	}
	if (scale < 0.6f)
		scale = 0.6f;
	else if (scale > 1.2f)
		scale = 1.2f;
	return scale;
}

static inline float NewBotAI_AimSpeedCurve(float level)
{
	float t;

	if (level <= 0.0f)
		return 0.0f;
	if (level > 10.0f)
		level = 10.0f;
	t = (level - 1.0f) / 9.0f;
	return 0.10f + 0.90f * (t + 0.12f * t * (1.0f - t));
}

static inline int NewBotAI_PTKReadinessBonus(int force, int aggressionWeight,
	int msSinceConfirmedHit)
{
	int bonus;

	if (force < 40)
		return 0;
	if (aggressionWeight < 0) aggressionWeight = 0;
	if (aggressionWeight > 100) aggressionWeight = 100;
	bonus = 20 + aggressionWeight / 2;
	if (msSinceConfirmedHit >= 0 && msSinceConfirmedHit <= 800)
		bonus += 20 + aggressionWeight / 4;
	return bonus;
}

/* These are preference thresholds, not minimum resource leads required to pull. */
static inline int NewBotAI_PTKDifferenceBonus(int forceLead, int healthLead,
	int forceThreshold, int healthThreshold, int aggressionWeight)
{
	int bonus = 0;
	if (aggressionWeight < 0) aggressionWeight = 0;
	if (aggressionWeight > 100) aggressionWeight = 100;
	if (forceLead >= forceThreshold) bonus += aggressionWeight * 40 / 100;
	if (healthLead >= healthThreshold) bonus += aggressionWeight * 35 / 100;
	return bonus;
}

static inline int NewBotAI_PTKExposedOpportunity(int enemyHealth, int recentlyHit,
	int knockedDown, int brokenDefense, int attacking, int antiDrain, int aggressionWeight)
{
	return enemyHealth < 90 || recentlyHit || knockedDown || brokenDefense ||
		attacking || antiDrain || aggressionWeight >= 50;
}

static inline int NewBotAI_PTKAllowsGuardedOpportunity(float distance,
	int enemyCanCounter)
{
	return enemyCanCounter && isfinite(distance) && distance >= 0.0f &&
		distance <= 384.0f;
}

static inline int NewBotAI_PTKThrowPriority(int throwWeight, int pullWeight,
	int ptkWeight, int available, int recentCombo)
{
	int priority;
	if (!available || pullWeight <= 0 || ptkWeight <= 0)
		return throwWeight;
	if (ptkWeight > 100)
		ptkWeight = 100;
	priority = pullWeight + ptkWeight + 40 + (recentCombo ? 25 : 0);
	return throwWeight > priority ? throwWeight : priority;
}

static inline int NewBotAI_LightPullkickPriority(int weight, int available, float bias)
{
	if (weight <= 0 || !available)
		return weight;
	if (bias < -100.0f) bias = -100.0f;
	if (bias > 100.0f) bias = 100.0f;
	return weight + (int)(80.0f * (1.0f + bias / 100.0f));
}

static inline int NewBotAI_PreferredPTKReady(int throwWeight, int pullWeight,
	int ptkWeight, float bias, int launchLegal)
{
	return bias >= 50.0f && throwWeight > 0 && pullWeight > 0 &&
		ptkWeight > 0 && launchLegal;
}

static inline int NewBotAI_ClosePullBlocked(float distance, float kickRange,
	int flipkickAvailable, int ptkSetup, int pendingThrowPull)
{
	if (distance < 50.0f && !pendingThrowPull && !ptkSetup)
		return 1;
	return !pendingThrowPull && !ptkSetup && flipkickAvailable && distance <= kickRange;
}

static inline int NewBotAI_ThrowBreakPreferPull(int enemyHealth, float outwardSpeed,
	int skill, float aggression)
{
	return (enemyHealth > 0 && enemyHealth <= 50) || outwardSpeed > 40.0f ||
		(outwardSpeed >= -40.0f && (skill >= 7 || aggression > 0.0f));
}

enum
{
	NEWBOTAI_THROW_COMBO_CANCEL,
	NEWBOTAI_THROW_COMBO_WAIT,
	NEWBOTAI_THROW_COMBO_FIRE
};

static inline int NewBotAI_ThrowComboTiming(int now, int requestedAt, int deadline,
	int inFlight, int throwTime, int saberValid, float enemyDistance, float saberDistance)
{
	if (now < requestedAt || now > deadline)
		return NEWBOTAI_THROW_COMBO_CANCEL;
	if (!inFlight)
		return throwTime >= requestedAt ? NEWBOTAI_THROW_COMBO_CANCEL :
			NEWBOTAI_THROW_COMBO_WAIT;
	if (throwTime < requestedAt || !saberValid)
		return NEWBOTAI_THROW_COMBO_WAIT;
	if (!isfinite(enemyDistance) || !isfinite(saberDistance) ||
		enemyDistance < 0.0f || saberDistance < 0.0f)
		return NEWBOTAI_THROW_COMBO_CANCEL;
	if (enemyDistance <= 220.0f || saberDistance <= 220.0f)
		return NEWBOTAI_THROW_COMBO_FIRE;
	return NEWBOTAI_THROW_COMBO_WAIT;
}

static inline float NewBotAI_PTKStunKickRange(float baseRange, int ptkWeight,
	float kickRange, float closingSpeed)
{
	float range;
	if (!isfinite(baseRange) || baseRange < 0.0f || !isfinite(kickRange) ||
		kickRange < 0.0f || !isfinite(closingSpeed))
		return 0.0f;
	if (ptkWeight < 0)
		ptkWeight = 0;
	if (ptkWeight > 96)
		ptkWeight = 96;
	range = baseRange + ptkWeight / 3.0f;
	if (closingSpeed < 0.0f)
		closingSpeed = 0.0f;
	return fminf(range, kickRange + closingSpeed * 0.4f);
}

static inline int NewBotAI_StunKickScheduleAllowed(int now, int kickTime, int stunUntil)
{
	return kickTime >= now && stunUntil >= kickTime;
}

static inline int NewBotAI_DarkDrainLightRecovery(int darkSide, int lightEnemy,
	int enemyAbsorbing, int ourForce, int enemyForce)
{
	return darkSide && lightEnemy && !enemyAbsorbing && ourForce >= 35 &&
		enemyForce >= 20 && ourForce >= enemyForce;
}

static inline int NewBotAI_ConserveThrowForce(int ourForce, int enemyForce,
	int healthLead, int absorbActive, int enemyKnockedDown, int ptkWeight,
	int ptkAvailable, int antiDrainDump)
{
	int forceDifference = ourForce - enemyForce;
	if (forceDifference < 0)
		forceDifference = -forceDifference;
	return forceDifference <= 10 && healthLead < 20 && !absorbActive &&
		!enemyKnockedDown && !(ptkAvailable && ptkWeight > 0) && !antiDrainDump;
}

static inline int NewBotAI_PTKExposureBonus(int enemyHealth, int recentlyHit,
	int knockedDown, int brokenDefense, int attacking, int antiDrain)
{
	int bonus = enemyHealth < 90 ? 20 : 0;
	if (recentlyHit) bonus += 20;
	if (knockedDown) bonus += 20;
	if (brokenDefense) bonus += 35;
	if (attacking) bonus += 20;
	if (antiDrain) bonus += 20;
	return bonus;
}

enum
{
	NEWBOTAI_EXCHANGE_PTK,
	NEWBOTAI_EXCHANGE_PK,
	NEWBOTAI_EXCHANGE_FLIPKICK,
	NEWBOTAI_EXCHANGE_THROW,
	NEWBOTAI_EXCHANGE_SWING
};

/* A conditional preference, never a change to the actual health or safety state. */
static inline int NewBotAI_ExchangeProjectionBonus(int action, int ourTotal, int enemyHealth,
	int enemyArmor, float range, int visible, int opening)
{
	int kickDamage = 0, saberDamage = 0, damage, lead, bonus;

	if (!visible || !opening || enemyHealth <= 0 || !isfinite(range) || range < 0.0f)
		return 0;
	if (enemyArmor < 0)
		enemyArmor = 0;
	switch (action)
	{
	case NEWBOTAI_EXCHANGE_PTK:
		if (range > 384.0f) return 0;
		kickDamage = 20;
		saberDamage = 20;
		break;
	case NEWBOTAI_EXCHANGE_PK:
		if (range > 384.0f) return 0;
		kickDamage = 20;
		break;
	case NEWBOTAI_EXCHANGE_FLIPKICK:
		if (range > 120.0f) return 0;
		kickDamage = 20;
		break;
	case NEWBOTAI_EXCHANGE_THROW:
		if (range > 640.0f) return 0;
		saberDamage = 20;
		break;
	case NEWBOTAI_EXCHANGE_SWING:
		if (range > 120.0f) return 0;
		saberDamage = 20;
		break;
	default:
		return 0;
	}
	if (kickDamage > enemyHealth)
		kickDamage = enemyHealth;
	if (saberDamage > enemyHealth - kickDamage + enemyArmor)
		saberDamage = enemyHealth - kickDamage + enemyArmor;
	damage = kickDamage + saberDamage;
	lead = ourTotal - enemyHealth - enemyArmor;
	bonus = damage;
	if (lead < 0 && lead + damage >= 0)
		bonus += 20;
	if (enemyHealth < 51)
		bonus += 20;
	if (action == NEWBOTAI_EXCHANGE_PTK)
		bonus = bonus * (range <= 256.0f ? 3 : 2) / 4;
	else if (action == NEWBOTAI_EXCHANGE_THROW)
		bonus = bonus / (range <= 256.0f ? 2 : 4);
	else if (action == NEWBOTAI_EXCHANGE_SWING)
		bonus /= 3;
	return bonus;
}

static inline int NewBotAI_PTKUrgentSpend(int force, int enemyHealth, int drainThreat,
	int antiDrainBias, int opening, int stable)
{
	return force >= 26 && enemyHealth > 0 && opening && stable &&
		(enemyHealth < 51 || (drainThreat && antiDrainBias > 0));
}

static inline int NewBotAI_PTKUrgentThrowWeight(int throwWeight, int pullWeight,
	int force, int comboBudget, int urgent)
{
	return urgent && pullWeight > 0 && force < comboBudget ? 0 : throwWeight;
}

static inline int NewBotAI_LateJumpFlipkickWindow(int enemyAirborne, float enemyVerticalSpeed,
	float closingSpeed, float distance, float heightDifference)
{
	return enemyAirborne && enemyVerticalSpeed <= 0.0f && closingSpeed > 0.0f &&
		distance <= 110.0f && heightDifference >= -48.0f && heightDifference <= 48.0f;
}

static inline int NewBotAI_LateJumpAttackCompatible(int attack, int altAttack, int staff,
	int activeSwing, int weaponTime, int continuing, int kickWindow, int frameTime)
{
	if (altAttack && staff)
		return 0;
	if (attack && (!activeSwing || weaponTime <= (continuing ? frameTime : kickWindow + frameTime)))
		return 0;
	return 1;
}

static inline int NewBotAI_RecoveryPriorityBonus(int healthDeficit, float aggression)
{
	if (healthDeficit < 0)
		healthDeficit = 0;
	if (healthDeficit > 60)
		healthDeficit = 60;
	if (aggression < -1.0f)
		aggression = -1.0f;
	if (aggression > 1.0f)
		aggression = 1.0f;
	return (int)(healthDeficit * (1.0f - aggression) * 0.25f);
}

static inline int BotNav_LedgeOffenseAllowed(int exposed, float enemyDistance,
	int hasSafeReposition, int imminentThreat)
{
	return !exposed || (!hasSafeReposition && imminentThreat && enemyDistance <= 96.0f);
}

/* Exposed with no safer floor: freezing does not reduce exposure and deadlocks
 * duels, so fight on unless the bot's own movement leads into a hazard. */
static inline int BotNav_ExposedStranded(int exposed, int hasSafeReposition, int moveHazard)
{
	return exposed && !hasSafeReposition && !moveHazard;
}

static inline int BotNav_RouteDrainAllowed(int recordedRoute, int grounded,
	int objectiveCritical, int visible, int inDrainRange, int noImmediateThreat,
	int canDrain, int needsHealth, int enemyHasForce)
{
	return recordedRoute && grounded && !objectiveCritical && visible && inDrainRange &&
		noImmediateThreat && canDrain && needsHealth && enemyHasForce;
}

/*
 * Preference never supplies permission: callers first compute a legal base score.
 * The category bias is the operator's word: it amplifies the prior and positive
 * learned evidence, but shrinks negative learned evidence instead of amplifying
 * it (bias 100 keeps 30% of the bias-0 penalty), so a high bias is never
 * overruled by learned dislike. Bias 0 is unchanged (50% of each).
 */
static inline int NewBotAI_PreferenceBonus(int prior, int learned, float category, float aggression,
	int defensive)
{
	float scale, lean, negScale;
	int learnedBonus;
	/* -100 removes the preference; 0 is the historical half weight. */
	if (category < -100.0f) category = -100.0f;
	if (category > 100.0f) category = 100.0f;
	if (aggression < -1.0f) aggression = -1.0f;
	if (aggression > 1.0f) aggression = 1.0f;
	if (learned > BOTLEARN_BONUS_CAP) learned = BOTLEARN_BONUS_CAP;
	if (learned < -BOTLEARN_BONUS_CAP) learned = -BOTLEARN_BONUS_CAP;
	lean = defensive ? -aggression : aggression;
	scale = (0.5f + category * 0.005f) * (1.0f + lean * 0.35f);
	negScale = (0.5f - category * 0.0035f) * (1.0f - lean * 0.35f);
	learnedBonus = (int)(learned * (learned >= 0 ? scale : negScale));
	if (learnedBonus > BOTLEARN_BONUS_CAP) learnedBonus = BOTLEARN_BONUS_CAP;
	if (learnedBonus < -BOTLEARN_BONUS_CAP) learnedBonus = -BOTLEARN_BONUS_CAP;
	return (int)(prior * scale) + learnedBonus;
}

static inline int NewBotAI_DiscretionaryWeight(int base, int bonus, float category,
	float aggression, int defensive)
{
	float scale;
	int weight;
	if (base <= 0)
		return 0;
	if (category < -100.0f) category = -100.0f;
	if (category > 100.0f) category = 100.0f;
	if (aggression < -1.0f) aggression = -1.0f;
	if (aggression > 1.0f) aggression = 1.0f;
	scale = (0.75f + category * 0.005f) *
		(1.0f + (defensive ? -aggression : aggression) * 0.35f);
	weight = (int)(base * scale) + bonus;
	return weight < 1 ? 1 : weight;
}

typedef enum {
	NEWBOTAI_TRADE_PUSH,
	NEWBOTAI_TRADE_PULL,
	NEWBOTAI_TRADE_GRIP,
	NEWBOTAI_TRADE_LIGHTNING,
	NEWBOTAI_TRADE_THROW,
	NEWBOTAI_TRADE_DRAIN
} newbotai_resource_trade_t;

static inline float NewBotAI_ForceChoiceBiasScale(float skill)
{
	if (skill < 8.0f)
		return 1.0f;
	if (skill >= 10.0f)
		return 0.4f;
	return 1.0f - (skill - 7.0f) * 0.2f;
}

static inline float NewBotAI_SaberDuelAggressionScale(float skill)
{
	if (skill < 8.0f)
		return 1.0f;
	if (skill >= 10.0f)
		return 0.25f;
	return 1.0f - (skill - 7.0f) * 0.25f;
}

static inline int NewBotAI_SaberSkillFanBias(float skill, int configured)
{
	(void)skill;
	if (configured < 0) configured = 0;
	if (configured > 100) configured = 100;
	return configured;
}

static inline int NewBotAI_ResourceTradeWeight(int base, newbotai_resource_trade_t action,
	float skill, int health, int armor, int force, int enemyHealth, int enemyArmor,
	int enemyForce)
{
	int scale, adjustment = 0, forceDeficit, healthDeficit;

	if (base <= 0 || skill < 8.0f)
		return base;
	scale = skill >= 10.0f ? 3 : (int)skill - 7;
	forceDeficit = enemyForce - force;
	healthDeficit = enemyHealth + enemyArmor - health - armor;
	if (action == NEWBOTAI_TRADE_DRAIN)
	{
		if (enemyForce > 0 && health < 100)
			adjustment = health <= 40 ? 30 : health <= 70 ? 18 : 8;
	}
	else
	{
		if (forceDeficit >= 15)
			adjustment -= action == NEWBOTAI_TRADE_THROW ? 30 :
				action == NEWBOTAI_TRADE_PULL ? 10 : 20;
		if (healthDeficit >= 40 &&
			(action == NEWBOTAI_TRADE_THROW || action == NEWBOTAI_TRADE_GRIP))
			adjustment -= 15;
		if (enemyHealth + enemyArmor <= 40 && health > enemyHealth)
			adjustment /= 2;
	}
	base = base * (100 + adjustment * scale / 3) / 100;
	return base < 1 ? 1 : base;
}

static inline int NewBotAI_SituationalCounterWeight(int base, newbotai_resource_trade_t action,
	float skill, int enemyAction, int enemyAbsorb, int enemyHealing,
	int health, int force, int enemyForce, float range, int immediateDanger)
{
	int scale, adjustment = 0;

	if (base <= 0 || skill < 8.0f)
		return base;
	scale = skill >= 10.0f ? 3 : (int)skill - 7;
	if (enemyAbsorb && (action == NEWBOTAI_TRADE_PUSH || action == NEWBOTAI_TRADE_PULL))
		adjustment -= 40;
	if (!immediateDanger)
	{
		if (enemyHealing && (action == NEWBOTAI_TRADE_PULL || action == NEWBOTAI_TRADE_THROW))
			adjustment += 25;
		switch (enemyAction)
		{
		case BOTLEARN_TOK_SWING:
			if (action == NEWBOTAI_TRADE_THROW && health > 45 && force >= 40 &&
				range >= 120.0f && range <= 400.0f)
				adjustment += 35;
			break;
		case BOTLEARN_TOK_THROW:
			if (action == NEWBOTAI_TRADE_PULL && force >= 40 && health > 40)
				adjustment += 35;
			else if (action == NEWBOTAI_TRADE_DRAIN && health < 75 && enemyForce > 0)
				adjustment += 30;
			else if (action == NEWBOTAI_TRADE_GRIP)
				adjustment -= 30;
			break;
		case BOTLEARN_TOK_DRAIN:
			if (force >= 40 && health > 35 && action == NEWBOTAI_TRADE_PULL)
				adjustment += 35;
			else if (force >= 45 && health > 45 && action == NEWBOTAI_TRADE_THROW)
				adjustment += 20;
			break;
		case BOTLEARN_TOK_GRIP:
			if (force >= 40 && health > 40 &&
				(action == NEWBOTAI_TRADE_PULL || action == NEWBOTAI_TRADE_THROW))
				adjustment += 25;
			break;
		default:
			break;
		}
	}
	base = base * (100 + adjustment * scale / 3) / 100;
	return base < 1 ? 1 : base;
}

static inline int NewBotAI_PatternCounterWeight(int base, float skill, int repetitions,
	int possibleMirrors, float strength)
{
	int adjustment, scale;
	if (base <= 0 || skill < 8.0f || repetitions < 3 || strength <= 0.0f)
		return base;
	if (strength > 1.0f)
		strength = 1.0f;
	scale = skill >= 10.0f ? 3 : (int)skill - 7;
	adjustment = possibleMirrors >= 2 ? 20 : 10;
	return base + (int)(adjustment * scale * strength / 3.0f);
}

static inline int NewBotAI_PreferSaberVsPullThrow(float skill, int health, int armor,
	int enemyHealth, int enemyArmor, int force, float range, int recentPullThrow,
	int safeAndReady)
{
	return skill >= 8.0f && health >= 75 && health + armor + 35 >= enemyHealth + enemyArmor &&
		force <= 35 && range >= 60.0f && range <= 112.0f && recentPullThrow && safeAndReady;
}

static inline int NewBotAI_CredibleChoiceWeight(int score, int best, int skill)
{
	int floor, weight;
	if (score <= 0 || best <= 0)
		return 0;
	if (best > 10000) best = 10000;
	if (score > best) score = best;
	floor = best * (skill >= 7 ? 75 : 60) / 100;
	if (score < floor)
		return 0;
	weight = 1 + (score - floor) * 100 / (best - floor + 1);
	weight *= weight;
	if (score == best && skill >= 7)
		weight *= skill >= 10 ? 5 : 3;
	return weight;
}

/* roll is uniform in [0,999999]; independent of the mistake roll, including skill 10. */
static inline int NewBotAI_WeightedChoice(const int *scores, int count, int skill, int roll)
{
	int i, best = 0, total = 0, draw;
	for (i = 0; i < count; i++)
		if (scores[i] > best) best = scores[i];
	for (i = 0; i < count; i++)
		total += NewBotAI_CredibleChoiceWeight(scores[i], best, skill);
	if (total <= 0)
		return -1;
	if (roll < 0) roll = 0;
	if (roll > 999999) roll = 999999;
	draw = (int)((double)roll * total / 1000000.0);
	for (i = 0; i < count; i++)
	{
		draw -= NewBotAI_CredibleChoiceWeight(scores[i], best, skill);
		if (draw < 0) return i;
	}
	return -1;
}

static inline int NewBotAI_ChoiceCommitted(int now, int until, int sameEnemy,
	int selected, const int *scores, int count, int skill)
{
	int i, best = 0;
	if (!sameEnemy || now < 0 || until - now > 1000 || now >= until ||
		selected < 0 || selected >= count)
		return 0;
	for (i = 0; i < count; i++)
		if (scores[i] > best) best = scores[i];
	return NewBotAI_CredibleChoiceWeight(scores[selected], best, skill) > 0;
}

#define NEWBOTAI_TUNING_ESCAPE_YAW_SPEED 333.0f

static inline int BotCombat_ModeUsable(int owned, int ammo, int cost, int forcedMode, int alt)
{
	return owned && ammo >= cost && !(forcedMode == 1 && alt) &&
		!(forcedMode == 2 && !alt);
}

static inline float BotCombat_WeaponScore(int skill, float dps, float effectiveness,
	int legacyWeight, int closeRange, int splash)
{
	float score;
	if (skill <= 2)
		score = (float)legacyWeight;
	else if (skill <= 6)
		score = 200.0f - fabsf(dps - (45.0f + skill * 7.5f));
	else
		score = dps;
	score *= effectiveness;
	/* Safety beats preference, but never makes an owned ranged weapon unavailable. */
	if (closeRange && splash)
		score -= 10000.0f;
	return score;
}

static inline int BotCombat_LongRangeWeaponPreferred(int hasRangedWeapon,
	int closeRangeWeapon, float distance)
{
	return hasRangedWeapon && !closeRangeWeapon && distance >= 600.0f;
}

static inline int BotCombat_PickupPriority(int needsRanged, int weaponPickup,
	int ammoPickup, int replenishesOwned)
{
	if (!needsRanged)
		return 0;
	if (weaponPickup)
		return 100;
	return ammoPickup && replenishesOwned ? 120 : 0;
}

static inline int BotCombat_UsefulPickupPriority(int healthNeeded, int armorNeeded,
	int weaponNeeded, int ammoNeeded, int holdableNeeded, int powerupNeeded)
{
	if (healthNeeded)
		return 50;
	if (armorNeeded)
		return 45;
	if (weaponNeeded)
		return 35;
	if (ammoNeeded)
		return 30;
	if (holdableNeeded)
		return 20;
	return powerupNeeded ? 15 : 0;
}

static inline int BotCombat_RefreshIdleFooting(int idle, int defensive, int recovering,
	float distance, int plannedForward, int cachedForward)
{
	return idle && !defensive && !recovering && distance > 100.0f &&
		plannedForward > 0 && cachedForward <= 0;
}

static inline int BotCombat_FootingFallbackForward(int advancing, int defensive, int lane)
{
	if (lane < 2)
		return advancing && !defensive ? 1 : -1;
	return lane < 4 ? 0 : -1;
}

static inline int BotNav_PreserveValidatedStrafe(int enabled, int fresh, int safe,
	int active, int ownsInput, int corridor, int requiredWaypoint, int combat)
{
	return enabled && fresh && safe && active && ownsInput && corridor &&
		!requiredWaypoint && !combat;
}

static inline void BotCombat_SplashTraceEnd(const float *start, const float *direction,
	float distance, float *end)
{
	end[0] = start[0] + direction[0] * distance;
	end[1] = start[1] + direction[1] * distance;
	end[2] = start[2] + direction[2] * distance;
}

static inline int BotNav_FloorAllows(int found, int solid, float normalZ, float drop,
	float maxDrop, int validatedJump, int hazard)
{
	if (hazard)
		return 0;
	if (validatedJump)
		return 1;
	if (solid)
		return 0;
	return found && isfinite(drop) && normalZ >= 0.7f && drop <= maxDrop;
}

static inline int BotNav_GapDispatchAllows(int grounded, int ownsInput, int fresh,
	int arcSafe, int jumpPressed, int jumpReleased)
{
	return !grounded || (ownsInput && fresh && arcSafe && jumpPressed && jumpReleased);
}

typedef enum
{
	NEWBOTAI_DRAINLOCK_FORCE_NONE = 0,
	NEWBOTAI_DRAINLOCK_FORCE_PULL,
	NEWBOTAI_DRAINLOCK_FORCE_DRAIN
} newbotai_drainlock_force_choice_t;

typedef enum
{
	NEWBOTAI_SABER_TACTIC_HOLD = 0,
	NEWBOTAI_SABER_TACTIC_ADVANCE,
	NEWBOTAI_SABER_TACTIC_ATTACK,
	NEWBOTAI_SABER_TACTIC_CHAIN,
	NEWBOTAI_SABER_TACTIC_COUNTER,
	NEWBOTAI_SABER_TACTIC_RESET,
	NEWBOTAI_SABER_TACTIC_STEP_IN,		// close from 96-160u, swing once inside reach
	NEWBOTAI_SABER_TACTIC_REPOSITION,	// "good": controlled lateral reset without swinging
	NEWBOTAI_SABER_TACTIC_STAND_SWING,	// "mediocre": swing in place without footwork
	NEWBOTAI_SABER_TACTIC_BACK_SWING,	// "mistake": back away while swinging
	NEWBOTAI_SABER_TACTIC_LONG_SWING	// "mistake": swing from outside reach (>150u)
} newbotai_saber_tactic_t;

// Grades describe timing/position errors, not permissions to bypass engine guards.
typedef enum
{
	NEWBOTAI_SABER_GRADE_CORRECT = 0,
	NEWBOTAI_SABER_GRADE_GOOD,
	NEWBOTAI_SABER_GRADE_MEDIOCRE,
	NEWBOTAI_SABER_GRADE_BAD,
	NEWBOTAI_SABER_GRADE_MISTAKE
} newbotai_saber_grade_t;

// 2D origin distances. Human hits cluster at 41-53u; bots started most swings from 100u+.
#define NEWBOTAI_SABER_ATTACK_RANGE 85.0f
#define NEWBOTAI_SABER_STEP_IN_RANGE 160.0f
#define NEWBOTAI_SABER_SWING_START_MAX_RANGE 85.0f
#define NEWBOTAI_SABER_LONG_SWING_RANGE 150.0f
#define NEWBOTAI_SABER_CRITICAL_TOTAL_HEALTH 30
#define NEWBOTAI_SABER_COUNTER_WINDOW_MS 600
#define NEWBOTAI_SABER_LANDED_HIT_WINDOW_MS 700
#define NEWBOTAI_SABER_GOOD_CHAIN_LENGTH 2
// Dueltracks2 (1c34db989): humans hit at ~54u still closing at +137-184u/s, so a swing
// started inside ~100u of predicted peak range lands when the bot steps in with it. The
// band around the threshold stops the reach decision flickering frame to frame.
#define NEWBOTAI_SABER_STEP_IN_SWING_RANGE 100.0f
#define NEWBOTAI_SABER_RANGE_HYSTERESIS 10.0f
#define NEWBOTAI_SABER_COMMIT_PEAK_RANGE 45.0f
#define NEWBOTAI_SABER_STAND_COMMIT_PEAK_RANGE 55.0f
#define NEWBOTAI_SABER_BACKPEDAL_SWING_MAX_SKILL 7
// Choice grades are held until the current swing finishes (or the cap), not re-rolled.
#define NEWBOTAI_SABER_GRADE_HOLD_MS 500
#define NEWBOTAI_SABER_GRADE_HOLD_MAX_MS 1000
// Movement intent carried across controller <-> force/fan code ownership changes.
#define NEWBOTAI_SABER_HANDOVER_MS 200

// Saber advance footwork (dueltracks3, capture 15a44a555): human saber hits landed at a
// median 73u while still closing at +170-250u/s (jundon: windup hits 101u at +249u/s, apex
// 44u at +42u/s, cooldown 75u at +358u/s); failed human swings started at 120-140u closing
// only ~+30u/s. Current bots released swings while backing off (-57u/s) and their damage per
// duel fell 204 -> 131. Bots therefore keep walking in through windup, apex and cooldown and
// between swings, and only hand the stick back to the planned direction in the last
// NEWBOTAI_SABER_ADVANCE_RELINK_MS before a chained swing is chosen, so the next swing's
// direction (which the engine reads from the movement keys) is not corrupted.
#define NEWBOTAI_SABER_ADVANCE_RELINK_MS 150
#define NEWBOTAI_SABER_ADVANCE_WINDUP_MIN_RANGE 40.0f
#define NEWBOTAI_SABER_ADVANCE_APEX_MIN_RANGE 25.0f
#define NEWBOTAI_SABER_ADVANCE_COOLDOWN_MIN_RANGE 25.0f
#define NEWBOTAI_SABER_ADVANCE_IDLE_MIN_RANGE 70.0f
#define NEWBOTAI_SABER_ADVANCE_MAX_RANGE 400.0f

typedef enum
{
	NEWBOTAI_SABER_PHASE_IDLE = 0,	// ready, between swings
	NEWBOTAI_SABER_PHASE_WINDUP,	// start move
	NEWBOTAI_SABER_PHASE_APEX,		// attack move
	NEWBOTAI_SABER_PHASE_COOLDOWN	// return / transition move
} newbotai_saber_phase_t;

// Longitudinal input (-1/0/1) for the final saber-duel input. plannedForward is what the
// planner already chose; chaining is set while attack is held for the next swing and
// msToChain is the time until the engine picks that swing (weaponTime).
static inline int NewBotAI_SaberAdvanceForward(newbotai_saber_phase_t phase, float range,
	int plannedForward, int chaining, int msToChain, int startingSwing, int enemyAttacking,
	int deliberateEscape)
{
	float minRange;

	if (deliberateEscape || plannedForward > 0 || startingSwing)
		return plannedForward;
	if (range > NEWBOTAI_SABER_ADVANCE_MAX_RANGE)
		return plannedForward;
	if (chaining && phase != NEWBOTAI_SABER_PHASE_IDLE && msToChain <= NEWBOTAI_SABER_ADVANCE_RELINK_MS)
		return plannedForward;
	switch (phase)
	{
	case NEWBOTAI_SABER_PHASE_WINDUP:
		minRange = NEWBOTAI_SABER_ADVANCE_WINDUP_MIN_RANGE;
		break;
	case NEWBOTAI_SABER_PHASE_APEX:
		minRange = NEWBOTAI_SABER_ADVANCE_APEX_MIN_RANGE;
		break;
	case NEWBOTAI_SABER_PHASE_COOLDOWN:
		minRange = NEWBOTAI_SABER_ADVANCE_COOLDOWN_MIN_RANGE;
		break;
	default:
		//Between swings humans advanced on ~64% of enemy swings and dodged back otherwise:
		//keep a planned dodge back from an incoming swing, otherwise close to swing range.
		if (enemyAttacking && plannedForward < 0)
			return plannedForward;
		minRange = NEWBOTAI_SABER_ADVANCE_IDLE_MIN_RANGE;
		break;
	}
	return range > minRange ? 1 : plannedForward;
}

// jundon swing ends (dueltracks3) usually stepped back and aside (radial -58u/s, rightmove
// +/-127) when the swing had not landed and no chain followed. One short sidestep-back per
// unproductive swing return; a landed hit or a held chain keeps advancing instead.
#define NEWBOTAI_SABER_SIDESTEP_MS 200

static inline int NewBotAI_ShouldSidestepAfterSwing(int inReturn, int chaining, int msSinceHit,
	int deliberateEscape)
{
	if (!inReturn || chaining || deliberateEscape)
		return 0;
	return (msSinceHit < 0 || msSinceHit > NEWBOTAI_SABER_LANDED_HIT_WINDOW_MS) ? 1 : 0;
}

// Reaction to an enemy swing (humans within 700ms: advance 240 + dodge-advance 59 vs retreat
// 137 + dodge-retreat 53, ~61-65% advance): roll once per enemy swing.
#define NEWBOTAI_ENEMY_SWING_ADVANCE_PERCENT 65
// Counter-swings (jundon 34) started a median ~100ms after the enemy swing began, inside 90u.
#define NEWBOTAI_COUNTER_SWING_DELAY_MS 100
#define NEWBOTAI_COUNTER_SWING_WINDOW_MS 250
#define NEWBOTAI_COUNTER_SWING_RANGE 90.0f

static inline int NewBotAI_EnemySwingAdvances(int roll)
{
	return (roll > 0 && roll <= NEWBOTAI_ENEMY_SWING_ADVANCE_PERCENT) ? 1 : 0;
}

static inline int NewBotAI_CounterSwingReady(int msSinceEnemySwingStart, float range2D,
	int alreadyCountered)
{
	if (alreadyCountered || range2D > NEWBOTAI_COUNTER_SWING_RANGE)
		return 0;
	return (msSinceEnemySwingStart >= NEWBOTAI_COUNTER_SWING_DELAY_MS &&
		msSinceEnemySwingStart <= NEWBOTAI_COUNTER_SWING_DELAY_MS + NEWBOTAI_COUNTER_SWING_WINDOW_MS) ? 1 : 0;
}

// Range with a buffer: once inside `threshold`, the bot stays inside until the range
// exceeds threshold + band. Returns the range to plan with (clamped to the threshold).
static inline float NewBotAI_SaberRangeWithHysteresis(float range, float threshold, float band, int wasInside)
{
	if (wasInside && range > threshold && range <= threshold + band)
		return threshold;
	return range;
}

// Re-roll the saber choice grade only once the hold time passed and no swing is running,
// or once the hard cap passed.
static inline int NewBotAI_SaberGradeShouldReroll(int now, int rolledAt, int swingActive)
{
	const int elapsed = now - rolledAt;

	if (rolledAt <= 0 || elapsed < 0 || elapsed >= NEWBOTAI_SABER_GRADE_HOLD_MAX_MS)
		return 1;
	if (elapsed < NEWBOTAI_SABER_GRADE_HOLD_MS)
		return 0;
	return swingActive ? 0 : 1;
}

// Forward intent while handing movement between owners: within the handover window a
// previous forward intent is kept unless the new owner is in a deliberate escape.
static inline int NewBotAI_SaberHandoverForward(int previousForward, int newForward,
	int elapsedMs, int deliberateEscape)
{
	if (deliberateEscape || elapsedMs < 0 || elapsedMs > NEWBOTAI_SABER_HANDOVER_MS)
		return newForward;
	return (previousForward > 0 && newForward <= 0) ? previousForward : newForward;
}

// Humans never started a swing while backpedalling (0% vs 23% for bots): above the low
// skill band a swing start that is not a deliberate escape steps toward the opponent.
static inline int NewBotAI_SaberSwingStartForward(int skill, int startingSwing, int forward,
	int deliberateEscape)
{
	if (startingSwing && forward < 0 && !deliberateEscape &&
		skill >= NEWBOTAI_SABER_BACKPEDAL_SWING_MAX_SKILL)
		return 1;
	return forward;
}

typedef struct
{
	int saberOnlyDuel;
	int skill;
	int mistakeBias;
	int mistakeRoll;
	int ourTotalHealth;
	int enemyTotalHealth;
	int recentlyHurt;	// we took damage within NEWBOTAI_SABER_COUNTER_WINDOW_MS
	int enemyAttacking;
	int enemyKicking;
	int enemyVulnerable;
	int selfAttacking;
	int chainLength;
	int landedHit;		// we damaged the enemy within the last ~700ms
	int productivePressure;
	float enemyDistance;
	int enemyRecovering;
	int selfBlocked;
	int counterReady;
	int saberCombat;
	int closingKnown;	// closingSpeed/currentDistance are valid (zero-initialized: unknown)
	float closingSpeed;	// 2D radial speed, > 0 while closing on the enemy
	float currentDistance;	// 2D range now (enemyDistance is the predicted peak range)
	int fanStance;		// yellow/staff: favour R2L<->L2R, T2B only as a finisher
	int weakVerticalStance;	// blue/yellow: never select T2B (see NewBotAI_SaberAvoidWeakVertical)
	int enemySwingTimingKnown;	// msSinceEnemySwingStart is valid (zero-initialized: unknown)
	int msSinceEnemySwingStart;
	int enemySwingChain;	// enemy swings linked within NEWBOTAI_SWEEP_CHAIN_LINK_MS (0: unknown)
	int enemyHorizontalFan;
} newbotai_saber_tactic_context_t;

typedef struct
{
	int minWeight;
	int drainlockAdvantage;
	int pullkickDrainWindow;
	int drainWeight;
	int pullWeight;
	int enemyForce;
} newbotai_drainlock_force_context_t;

#define NEWBOTAI_PTK_ADVANTAGE_LEAD 20

enum
{
	NEWBOTAI_PTK_ARMOR_NO_LEAD_PENALTY = 60,
	NEWBOTAI_PTK_ARMOR_SMALL_LEAD_PENALTY = 35,
	NEWBOTAI_PTK_ARMOR_STRONG_LEAD_BONUS = 10
};

static inline int NewBotAI_GetEffectiveMoveInput(int cmdMove, int forcedMove)
{
	return forcedMove ? forcedMove : cmdMove;
}

// Skill gradient: skill 7+ takes the best choice except for a small mistake-bias roll that
// reaches zero at skill 10; lower skills keep the full mistake band.
static inline int NewBotAI_GetHighSkillMistakeChance(int skill, int mistakeBias)
{
	if (skill >= 10)
		return 0;
	if (mistakeBias < 0)
		mistakeBias = 0;
	else if (mistakeBias > 100)
		mistakeBias = 100;
	return (mistakeBias * (10 - skill)) / 30;
}

static inline int NewBotAI_GetSaberTacticMistakeChance(int skill, int mistakeBias)
{
	int clampedSkill = skill;
	int clampedBias = mistakeBias;
	int chance;

	if (clampedSkill < 1)
		clampedSkill = 1;
	else if (clampedSkill > 10)
		clampedSkill = 10;
	if (clampedBias < 0)
		clampedBias = 0;
	else if (clampedBias > 100)
		clampedBias = 100;
	if (clampedSkill >= 10)
		return 0;
	// Skill 7+ plays the best known choice apart from a small bias roll (see
	// NewBotAI_GetHighSkillMistakeChance); the full mistake band is for skills 1-6.
	if (clampedSkill >= 7)
		return NewBotAI_GetHighSkillMistakeChance(clampedSkill, clampedBias);

	chance = (10 - clampedSkill) * 4;
	chance += (clampedBias * (150 - clampedSkill * 5)) / 100;
	return chance > 95 ? 95 : chance;
}

// Rolls how good the bot's next saber-duel choice is. Skill 10 (or a roll outside the
// mistake band) is always CORRECT; inside the band, lower skill draws deeper errors.
static inline newbotai_saber_grade_t NewBotAI_GetSaberChoiceGrade(int skill, int mistakeBias, int roll)
{
	const int chance = NewBotAI_GetSaberTacticMistakeChance(skill, mistakeBias);
	int clampedSkill = skill;
	int depth;

	if (chance <= 0 || roll <= 0 || roll > chance)
		return NEWBOTAI_SABER_GRADE_CORRECT;

	if (clampedSkill < 1)
		clampedSkill = 1;
	else if (clampedSkill > 10)
		clampedSkill = 10;

	depth = (roll * 100) / chance + clampedSkill * 3;
	if (depth <= 20)
		return NEWBOTAI_SABER_GRADE_MISTAKE;
	if (depth <= 40)
		return NEWBOTAI_SABER_GRADE_BAD;
	if (depth <= 70)
		return NEWBOTAI_SABER_GRADE_MEDIOCRE;
	return NEWBOTAI_SABER_GRADE_GOOD;
}

static inline int NewBotAI_SaberMayFinishFanCounter(newbotai_saber_tactic_context_t context)
{
	return context.saberOnlyDuel && context.fanStance && context.enemyHorizontalFan &&
		context.enemySwingChain >= 2 && context.selfAttacking && context.chainLength < 4 &&
		context.enemyDistance <= NEWBOTAI_SABER_SWING_START_MAX_RANGE &&
		!context.recentlyHurt && !context.selfBlocked;
}

static inline int NewBotAI_SaberNeedsSafetyExit(newbotai_saber_tactic_context_t context)
{
	if (context.productivePressure && context.selfAttacking && !context.selfBlocked)
		return 0;
	if (context.enemyKicking && context.selfAttacking && !context.selfBlocked &&
		!context.recentlyHurt &&
		(context.closingKnown ? context.currentDistance : context.enemyDistance) >
			NEWBOTAI_SABER_SWING_START_MAX_RANGE)
		return 0;
	// Saber-only: health does not change play; exit only from a live enemy chain.
	if (context.saberOnlyDuel)
		return context.selfBlocked || (!context.enemyVulnerable && context.enemyAttacking &&
			context.chainLength >= 2 && !NewBotAI_SaberMayFinishFanCounter(context));
	return context.selfBlocked || (!context.enemyVulnerable &&
		((context.ourTotalHealth <= NEWBOTAI_SABER_CRITICAL_TOTAL_HEALTH &&
		  context.enemyTotalHealth > context.ourTotalHealth &&
		  (context.recentlyHurt || context.enemyAttacking)) ||
		 (context.enemyAttacking && (context.chainLength >= 2 ||
		  (context.recentlyHurt && context.ourTotalHealth < context.enemyTotalHealth)))));
}

static inline int NewBotAI_ProductiveSaberPressure(int dealt, int taken, int elapsed)
{
	return dealt > 30 && taken < 60 && elapsed >= 0 && elapsed <= 1800;
}

static inline int NewBotAI_ShouldStepIntoKick(int kicking, int defense, int blocked,
	int safetyExit, float range)
{
	return kicking && !defense && !blocked && !safetyExit &&
		range > NEWBOTAI_SABER_SWING_START_MAX_RANGE;
}

// A landed hit is not permission to trade indefinitely (BK duel563); exits are
// useful even above critical health when a continuation becomes exposed.
#define NEWBOTAI_SABER_WHIFF_BAIT_RANGE 160.0f

static inline int NewBotAI_SaberIsWhiffBait(newbotai_saber_tactic_context_t context)
{
	return context.enemyAttacking && !context.landedHit && !context.enemyVulnerable &&
		context.enemyDistance > NEWBOTAI_SABER_SWING_START_MAX_RANGE &&
		context.enemyDistance <= NEWBOTAI_SABER_WHIFF_BAIT_RANGE;
}

// Grounded exits used to back straight off (S + strafe) anywhere inside 176u: bots held S in
// ~34% of close grounded samples and moved diagonally (mostly backward) 53% of the time,
// while humans held S 2-3% and pure A/D 41-43%. Back off only inside real swing reach or
// against a live swing; otherwise circle with pure A/D (backing also walks bots into walls).
#define NEWBOTAI_SABER_RESET_BACKOFF_RANGE 96.0f
#define NEWBOTAI_SABER_RESET_THREAT_BACKOFF_RANGE 140.0f

static inline int NewBotAI_SaberResetBacksOff(int grounded, int escaping, float enemyDistance,
	int enemyAttacking, int recentlyHurt, int safetyExit)
{
	if (!grounded)
		return escaping || enemyDistance < 176.0f;
	if (safetyExit)
		return enemyDistance < 176.0f;
	if (enemyDistance < NEWBOTAI_SABER_RESET_BACKOFF_RANGE)
		return 1;
	return (enemyAttacking || recentlyHurt) &&
		enemyDistance < NEWBOTAI_SABER_RESET_THREAT_BACKOFF_RANGE;
}

static inline int NewBotAI_SaberPressureCounterReady(newbotai_saber_tactic_context_t context)
{
	return context.saberOnlyDuel && context.enemyAttacking &&
		!context.selfBlocked && !context.selfAttacking && context.chainLength < 2 &&
		context.counterReady && context.enemySwingTimingKnown &&
		context.msSinceEnemySwingStart >= 0 && context.msSinceEnemySwingStart <= 700 &&
		(context.msSinceEnemySwingStart >= 400 || context.currentDistance <= 64.0f) &&
		context.closingKnown && context.currentDistance <= 120.0f &&
		context.enemyDistance <= NEWBOTAI_SABER_SWING_START_MAX_RANGE &&
		(context.closingSpeed > 0.0f || context.currentDistance < 80.0f);
}

// Continuous sweeps: the dueltracks (chained swing = starts <400ms after the attacker's
// previous swing ended) show defenders who counter-swing 0-150ms after a chained swing
// starts hit 81.2% (n=5649) vs 61% at 150-300ms and ~55% later; endless retreat only
// feeds the chain. Counter early in the swing once the enemy has linked two or more.
#define NEWBOTAI_CHAIN_COUNTER_MIN_CHAIN 2
#define NEWBOTAI_CHAIN_COUNTER_WINDOW_MS 150
#define NEWBOTAI_CHAIN_COUNTER_RANGE 120.0f

static inline int NewBotAI_SweepChainCounterReady(newbotai_saber_tactic_context_t context)
{
	const float range = context.closingKnown ? context.currentDistance : context.enemyDistance;
	return (context.saberOnlyDuel || context.saberCombat) && context.enemyAttacking &&
		context.enemySwingChain >= NEWBOTAI_CHAIN_COUNTER_MIN_CHAIN &&
		!context.selfBlocked && !context.selfAttacking && context.counterReady &&
		context.enemySwingTimingKnown && context.msSinceEnemySwingStart >= 0 &&
		context.msSinceEnemySwingStart <= NEWBOTAI_CHAIN_COUNTER_WINDOW_MS &&
		range <= NEWBOTAI_CHAIN_COUNTER_RANGE;
}

/* A linked attack's start and return are bounded openings, not permission to
 * override a block, a recent hit, or an active safety exit. */
static inline int NewBotAI_SweepOpeningCounterReady(newbotai_saber_tactic_context_t context,
	int phase, int elapsed)
{
	return (context.saberOnlyDuel || context.saberCombat) && context.enemySwingChain >= 2 &&
		(phase == 0 || phase == 2) && elapsed >= 0 && elapsed <= 150 &&
		context.closingKnown && context.currentDistance <= NEWBOTAI_CHAIN_COUNTER_RANGE &&
		(context.closingSpeed > 0.0f || context.currentDistance < 80.0f) &&
		context.enemyDistance <= NEWBOTAI_SABER_SWING_START_MAX_RANGE &&
		context.counterReady && !context.recentlyHurt && !context.selfAttacking &&
		!context.selfBlocked && !NewBotAI_SaberNeedsSafetyExit(context);
}

static inline int NewBotAI_RushCounterReady(newbotai_saber_tactic_context_t context,
	float enemyClosingSpeed)
{
	return context.saberOnlyDuel && context.skill >= 7 && context.enemyAttacking &&
		context.enemySwingTimingKnown && context.msSinceEnemySwingStart >= 0 &&
		context.msSinceEnemySwingStart <= 150 && context.closingKnown &&
		context.currentDistance <= 100.0f && context.enemyDistance <= NEWBOTAI_SABER_SWING_START_MAX_RANGE &&
		enemyClosingSpeed >= 150.0f && context.counterReady && !context.recentlyHurt &&
		!context.selfAttacking && !context.selfBlocked && !NewBotAI_SaberNeedsSafetyExit(context);
}

static inline int NewBotAI_RushEscapeWanted(int skill, int enemyAttacking, float range,
	float enemyClosingSpeed)
{
	return skill >= 7 && enemyAttacking && range >= 0.0f && range <= 160.0f &&
		enemyClosingSpeed >= 150.0f;
}

static inline int NewBotAI_CrouchDuringSwing(int attacking, int grounded, int blocked,
	int defense, int recovering, float range, float speedSquared, int elapsed)
{
	return attacking && grounded && !blocked && !defense && !recovering &&
		range >= 0.0f && range <= 75.0f && speedSquared < 30000.0f &&
		elapsed >= 0 && elapsed <= 150;
}

static inline int NewBotAI_CrouchSwingChoice(int preference, unsigned int swingSeed)
{
	if (preference < -5) preference = -5;
	if (preference > 5) preference = 5;
	return (int)(swingSeed % 100U) < 10 + preference;
}

// Saber-only dodge against a sweep chain: from the third linked swing on, step in rather
// than keep backing away (the chain otherwise pushes the bot across the arena).
static inline int NewBotAI_SweepChainStepsIn(int enemyChain, float enemyDistance2D)
{
	return enemyChain >= NEWBOTAI_CHAIN_COUNTER_MIN_CHAIN + 1 &&
		enemyDistance2D <= NEWBOTAI_CHAIN_COUNTER_RANGE;
}

static inline int NewBotAI_SaberFanCounterChain(newbotai_saber_tactic_context_t context)
{
	return context.saberOnlyDuel && context.fanStance && context.enemySwingChain >= 2 &&
		context.enemyHorizontalFan &&
		context.selfAttacking && context.chainLength > 0 && context.chainLength < 4 &&
		context.enemyDistance <= NEWBOTAI_SABER_SWING_START_MAX_RANGE &&
		!context.recentlyHurt && !NewBotAI_SaberNeedsSafetyExit(context);
}

static inline newbotai_saber_tactic_t NewBotAI_GetCorrectSaberTactic(
	newbotai_saber_tactic_context_t context)
{
	const float dist = context.enemyDistance;
	const int inSwingReach = (dist <= NEWBOTAI_SABER_SWING_START_MAX_RANGE) ? 1 : 0;

	if (!context.saberOnlyDuel && !context.saberCombat)
		return NEWBOTAI_SABER_TACTIC_HOLD;

	if (NewBotAI_SaberNeedsSafetyExit(context))
		return NEWBOTAI_SABER_TACTIC_RESET;

	if (context.enemyVulnerable)
		return inSwingReach ? NEWBOTAI_SABER_TACTIC_COUNTER : NEWBOTAI_SABER_TACTIC_ADVANCE;

	if (context.recentlyHurt && !context.counterReady && inSwingReach)
		return NEWBOTAI_SABER_TACTIC_REPOSITION;

	if ((context.recentlyHurt || (context.saberOnlyDuel && !context.selfAttacking)) &&
		context.counterReady && context.enemyRecovering)
	{
		return inSwingReach ? NEWBOTAI_SABER_TACTIC_COUNTER : NEWBOTAI_SABER_TACTIC_STEP_IN;
	}

	if (NewBotAI_SaberPressureCounterReady(context) || NewBotAI_SweepChainCounterReady(context))
		return NEWBOTAI_SABER_TACTIC_COUNTER;
	if (context.saberOnlyDuel && context.selfAttacking && context.landedHit && inSwingReach)
		return NEWBOTAI_SABER_TACTIC_CHAIN;
	if (NewBotAI_SaberFanCounterChain(context))
		return NEWBOTAI_SABER_TACTIC_CHAIN;

	if (context.enemyAttacking && inSwingReach)
		return NEWBOTAI_SABER_TACTIC_REPOSITION;

	// Whiff bait: a swing thrown just outside our reach is the human lure to draw a W
	// lunge into the follow-up (bots got hit within 1s after such a whiff 24% of the time vs
	// 7-17% for humans). Circle at range until the swing ends, then punish the recovery.
	if (NewBotAI_SaberIsWhiffBait(context))
		return NEWBOTAI_SABER_TACTIC_REPOSITION;

	// Exit unproductive pressure, not a still-safe sequence that is landing hits.
	if (context.chainLength >= 3 && !context.landedHit && !context.enemyRecovering)
		return NEWBOTAI_SABER_TACTIC_RESET;

	if (context.landedHit || (context.selfAttacking && context.enemyRecovering))
	{
		if (inSwingReach)
			return NEWBOTAI_SABER_TACTIC_CHAIN;
		return (dist <= NEWBOTAI_SABER_STEP_IN_RANGE) ?
			NEWBOTAI_SABER_TACTIC_STEP_IN : NEWBOTAI_SABER_TACTIC_ADVANCE;
	}

	if (dist > NEWBOTAI_SABER_STEP_IN_RANGE)
		return NEWBOTAI_SABER_TACTIC_ADVANCE;
	if (dist > NEWBOTAI_SABER_ATTACK_RANGE)
		return NEWBOTAI_SABER_TACTIC_STEP_IN;
	return NEWBOTAI_SABER_TACTIC_ATTACK;
}

static inline newbotai_saber_tactic_t NewBotAI_ApplySaberChoiceGrade(
	newbotai_saber_tactic_context_t context, newbotai_saber_tactic_t tactic,
	newbotai_saber_grade_t grade)
{
	const float dist = context.enemyDistance;

	switch (grade)
	{
	case NEWBOTAI_SABER_GRADE_GOOD:
		// A chain that is still landing hits keeps going (humans idle->swing x3:
		// 96% wins, +16.8 net per sample); only an unproductive chain resets early.
		if (tactic == NEWBOTAI_SABER_TACTIC_CHAIN &&
			context.chainLength >= NEWBOTAI_SABER_GOOD_CHAIN_LENGTH && !context.landedHit &&
			!NewBotAI_SaberFanCounterChain(context))
		{
			return NEWBOTAI_SABER_TACTIC_REPOSITION;
		}
		return tactic;
	case NEWBOTAI_SABER_GRADE_MEDIOCRE:
		switch (tactic)
		{
		case NEWBOTAI_SABER_TACTIC_COUNTER:
		case NEWBOTAI_SABER_TACTIC_CHAIN:
		case NEWBOTAI_SABER_TACTIC_ATTACK:
		case NEWBOTAI_SABER_TACTIC_STEP_IN:
			return (dist <= NEWBOTAI_SABER_SWING_START_MAX_RANGE) ?
				NEWBOTAI_SABER_TACTIC_STAND_SWING : NEWBOTAI_SABER_TACTIC_STEP_IN;
		default:
			return tactic;
		}
	case NEWBOTAI_SABER_GRADE_BAD:
		if (dist > NEWBOTAI_SABER_SWING_START_MAX_RANGE)
			return NEWBOTAI_SABER_TACTIC_STEP_IN;
		return (tactic == NEWBOTAI_SABER_TACTIC_CHAIN) ?
			NEWBOTAI_SABER_TACTIC_RESET : NEWBOTAI_SABER_TACTIC_REPOSITION;
	case NEWBOTAI_SABER_GRADE_MISTAKE:
		// Backpedal swings are a low-skill mistake only (humans: 0% of swing starts).
		if (context.skill >= NEWBOTAI_SABER_BACKPEDAL_SWING_MAX_SKILL &&
			dist <= NEWBOTAI_SABER_LONG_SWING_RANGE)
			return (dist <= NEWBOTAI_SABER_SWING_START_MAX_RANGE) ?
				NEWBOTAI_SABER_TACTIC_STAND_SWING : NEWBOTAI_SABER_TACTIC_STEP_IN;
		return (dist > NEWBOTAI_SABER_LONG_SWING_RANGE) ?
			NEWBOTAI_SABER_TACTIC_LONG_SWING : NEWBOTAI_SABER_TACTIC_BACK_SWING;
	case NEWBOTAI_SABER_GRADE_CORRECT:
	default:
		return tactic;
	}
}

static inline newbotai_saber_tactic_t NewBotAI_SelectSaberTactic(
	newbotai_saber_tactic_context_t context)
{
	if (!context.saberOnlyDuel && !context.saberCombat)
		return NEWBOTAI_SABER_TACTIC_HOLD;

	// Timing errors must never turn a necessary escape into an exposed swing.
	if (NewBotAI_GetCorrectSaberTactic(context) == NEWBOTAI_SABER_TACTIC_RESET)
		return NEWBOTAI_SABER_TACTIC_RESET;

	return NewBotAI_ApplySaberChoiceGrade(context,
		NewBotAI_GetCorrectSaberTactic(context),
		NewBotAI_GetSaberChoiceGrade(context.skill, context.mistakeBias, context.mistakeRoll));
}

typedef enum
{
	NEWBOTAI_SABER_BASIC = 0,
	NEWBOTAI_SABER_HORIZONTAL,
	NEWBOTAI_SABER_DIAGONAL_VERTICAL,
	NEWBOTAI_SABER_COUNTER_ENTRY,
	NEWBOTAI_SABER_FINISH,
	NEWBOTAI_SABER_BURST,
	NEWBOTAI_SABER_SEQUENCE_FIRST,
	NEWBOTAI_SABER_SEQUENCE_LAST = NEWBOTAI_SABER_SEQUENCE_FIRST + BOTLEARN_SABER_SEQUENCE_COUNT - 1
} newbotai_saber_family_t;

static inline int NewBotAI_SaberFamilyMaySelectRecipe(newbotai_saber_family_t family)
{
	/* Finish/counter/burst retain their dedicated context and exit behavior. */
	return family == NEWBOTAI_SABER_HORIZONTAL || family == NEWBOTAI_SABER_DIAGONAL_VERTICAL;
}

static inline int NewBotAI_SaberRecipeStance(int fanStance, int stance)
{
	return fanStance || stance == 3;
}

static inline int NewBotAI_SaberSequenceId(newbotai_saber_family_t family)
{
	return family >= NEWBOTAI_SABER_SEQUENCE_FIRST && family <= NEWBOTAI_SABER_SEQUENCE_LAST ?
		family - NEWBOTAI_SABER_SEQUENCE_FIRST : -1;
}

static inline int NewBotAI_SaberSequenceBoundary(int acceptedAttacks)
{
	return acceptedAttacks >= 0 && acceptedAttacks % BOTLEARN_SABER_SEQUENCE_LENGTH == 0;
}

static inline int NewBotAI_SaberSequenceAllowed(newbotai_saber_tactic_context_t context, int sequence)
{
	int stage;
	if (sequence < 0 || sequence >= BOTLEARN_SABER_SEQUENCE_COUNT)
		return 0;
	/* Blue/yellow recipes never include T2B (attack 6); see NewBotAI_SaberAvoidWeakVertical. */
	if (context.weakVerticalStance)
	{
		for (stage = 0; stage < BOTLEARN_SABER_SEQUENCE_LENGTH; stage++)
		{
			if (BotLearn_SaberSequenceAttack(sequence, stage) == 6)
				return 0;
		}
	}
	/* Experimental mixed recipes need an exposed opponent, not a defense override. */
	return sequence < 2 || (!context.enemyAttacking && !context.recentlyHurt &&
		(context.enemyRecovering || context.enemyVulnerable));
}

static inline int NewBotAI_SaberBurstComplete(newbotai_saber_family_t family, int acceptedAttacks, int exposed)
{
	return family == NEWBOTAI_SABER_BURST && acceptedAttacks >= 2 && exposed;
}

typedef struct
{
	int forward;
	int right;
	int jump;
	int attack;
} newbotai_saber_command_t;

static inline int NewBotAI_SaberMoveAccepted(int move, int lastMove, int basicAttack)
{
	// Starts, transitions, returns and a held input do not advance a sequence.
	return basicAttack && move != lastMove;
}

static inline int NewBotAI_SaberCommittedLearningDecision(int accepted, int requestedAttack,
	int defenseActive)
{
	return accepted && requestedAttack && !defenseActive;
}

static inline int NewBotAI_SaberHorizontalDirection(int move, int leftToRight, int rightToLeft)
{
	return move == leftToRight ? 1 : move == rightToLeft ? -1 : 0;
}

static inline int NewBotAI_SaberNextHorizontalDirection(int actualDirection, int desiredDirection)
{
	return actualDirection ? -actualDirection : desiredDirection;
}

typedef enum
{
	NEWBOTAI_SABER_YAW_PREPARE = 0,
	NEWBOTAI_SABER_YAW_ACTIVE,
	NEWBOTAI_SABER_YAW_RECOVER,
	NEWBOTAI_SABER_YAW_NEXT
} newbotai_saber_yaw_phase_t;

#define NEWBOTAI_SABER_BROKEN_RECOVERY_MS 250
#define NEWBOTAI_SABER_FOLLOWUP_CLEAR_MS 180

typedef enum
{
	NEWBOTAI_SABER_DEFENSE_NONE = 0,
	NEWBOTAI_SABER_DEFENSE_PARRY,
	NEWBOTAI_SABER_DEFENSE_BOUNCE,
	NEWBOTAI_SABER_DEFENSE_BROKEN,
	NEWBOTAI_SABER_DEFENSE_KNOCKDOWN,
	NEWBOTAI_SABER_DEFENSE_LOST
} newbotai_saber_defense_t;

static inline newbotai_saber_defense_t NewBotAI_SaberDefenseState(
	int brokenParry, int attackBounce, int ordinaryParry, int knockedDown, int saberLost)
{
	if (saberLost) return NEWBOTAI_SABER_DEFENSE_LOST;
	if (knockedDown) return NEWBOTAI_SABER_DEFENSE_KNOCKDOWN;
	if (brokenParry) return NEWBOTAI_SABER_DEFENSE_BROKEN;
	if (attackBounce) return NEWBOTAI_SABER_DEFENSE_BOUNCE;
	return ordinaryParry ? NEWBOTAI_SABER_DEFENSE_PARRY : NEWBOTAI_SABER_DEFENSE_NONE;
}

static inline newbotai_saber_defense_t NewBotAI_SaberDefenseCategory(
	int brokenParry, int attackBounce, int ordinaryParry)
{
	return NewBotAI_SaberDefenseState(brokenParry, attackBounce, ordinaryParry, 0, 0);
}

static inline int NewBotAI_SaberDefenseReady(int now, int recoveryUntil, int followupUntil,
	int brokenParry, int weaponTime)
{
	return !brokenParry && weaponTime <= 0 && now >= recoveryUntil && now >= followupUntil;
}

static inline int NewBotAI_SaberCounterDelay(int responseDelay, int skill)
{
	if (skill < 1) skill = 1;
	if (skill > 10) skill = 10;
	if (responseDelay < 0) responseDelay = 0;
	return responseDelay + (120 * (10 - skill)) / 9 + (10 - skill) * 20;
}

static inline int NewBotAI_SaberBufferReady(int skill, int weaponTime, int commandMs,
	int idle, int defenseActive, int blocked)
{
	if (commandMs < 1) commandMs = 1;
	if (commandMs > 100) commandMs = 100;
	return skill >= 10 && idle && !defenseActive && !blocked &&
		weaponTime > 0 && weaponTime <= commandMs;
}

static inline int NewBotAI_DrainConeScore(int enemies, int allies, int urgent, int allyOnly)
{
	if (enemies <= 0)
		return allyOnly ? allies * 60 : -1;
	return enemies * 100 + allies * (urgent ? 60 : -120);
}

enum
{
	NEWBOTAI_LOST_SIGHT_NONE,
	NEWBOTAI_LOST_SIGHT_CHASE,
	NEWBOTAI_LOST_SIGHT_WAIT,
	NEWBOTAI_LOST_SIGHT_ROAM
};

static inline int NewBotAI_ImmediateLostSightChase(float aggression, int advantage,
	int lowHealth, int drainlocked, int observationAgeMs)
{
	return isfinite(aggression) && aggression > 0.0f && advantage &&
		(lowHealth || drainlocked) && observationAgeMs >= 0 && observationAgeMs <= 500;
}

static inline int NewBotAI_LightningDamageCharge(float aggression, int health, float distance,
	int drainReady)
{
	return isfinite(aggression) && aggression > 0.0f && health > 50 &&
		isfinite(distance) && distance >= 0.0f && distance < 900.0f && drainReady;
}

static inline int NewBotAI_LightningDrainMovement(int needsHealth, int wantsResponse,
	int activeLightning, int drainReady, float distance, float drainRange)
{
	return NewBotAI_RecoveryDrainMovement(needsHealth || wantsResponse,
		drainReady || (wantsResponse && activeLightning), distance, drainRange);
}

static inline int NewBotAI_AvoidLightningTrade(int observed, int enemyLightning,
	int ourHealthArmor, int enemyHealthArmor, int ourForce, int enemyForce)
{
	return observed && enemyLightning &&
		(ourHealthArmor < enemyHealthArmor || ourForce < enemyForce);
}

static inline int NewBotAI_LostSightChoice(float aggression, int advantage, int allowWait, int roll)
{
	int chase;

	if (!isfinite(aggression)) aggression = 0.0f;
	if (aggression < -1.0f) aggression = -1.0f;
	if (aggression > 1.0f) aggression = 1.0f;
	if (roll < 0) roll = 0;
	if (roll > 99) roll = 99;
	chase = 40 + (int)(aggression * 25.0f) + (advantage ? 15 : 0);
	if (chase < 10) chase = 10;
	if (chase > 85) chase = 85;
	if (roll < chase) return NEWBOTAI_LOST_SIGHT_CHASE;
	return allowWait && roll < chase + (100 - chase) / 2 ?
		NEWBOTAI_LOST_SIGHT_WAIT : NEWBOTAI_LOST_SIGHT_ROAM;
}

static inline int NewBotAI_SaberDefenseFollowupThreat(int attacking, float range, float predictedRange)
{
	return attacking && (range <= NEWBOTAI_SABER_LONG_SWING_RANGE ||
		predictedRange <= NEWBOTAI_SABER_LONG_SWING_RANGE);
}

static inline void NewBotAI_SaberWorldDirection(float yaw, int forward, int right,
	float *x, float *y)
{
	const float radians = yaw * 0.017453292519943295f;
	const float length = sqrtf((float)(forward * forward + right * right));
	*x = length > 0.0f ? (cosf(radians) * forward + sinf(radians) * right) / length : 0.0f;
	*y = length > 0.0f ? (sinf(radians) * forward - cosf(radians) * right) / length : 0.0f;
}

static inline void NewBotAI_ProjectWorldMovement(float x, float y, float finalYaw,
	float *forward, float *right)
{
	const float radians = finalYaw * 0.017453292519943295f;
	*forward = cosf(radians) * x + sinf(radians) * y;
	*right = sinf(radians) * x - cosf(radians) * y;
}

static inline int NewBotAI_ThrowWalkSteering(int walking, int grounded,
	int jumping, int combatHold, int visible)
{
	return walking && grounded && !jumping && !combatHold && !visible;
}

static inline void NewBotAI_ThrowMovementWorld(float x, float y, float speed, float yaw,
	int forwardKey, int rightKey, float *outX, float *outY, float *outSpeed)
{
	float forward, right, largest, radians;

	NewBotAI_ProjectWorldMovement(x, y, yaw, &forward, &right);
	largest = fmaxf(fabsf(forward), fabsf(right));
	if (largest > 0.0f)
	{
		forward *= speed / largest;
		right *= speed / largest;
	}
	if (forwardKey) forward = forwardKey * 400.0f;
	if (rightKey) right = rightKey * 400.0f;
	largest = fmaxf(fabsf(forward), fabsf(right));
	radians = yaw * 0.017453292519943295f;
	*outX = largest > 0.0f ? (cosf(radians) * forward + sinf(radians) * right) / largest : 0.0f;
	*outY = largest > 0.0f ? (sinf(radians) * forward - cosf(radians) * right) / largest : 0.0f;
	*outSpeed = largest;
}

static inline int NewBotAI_SaberFootingNeedsUpdate(int valid, int previousPhase, int phase,
	int previousMove, int move, int previousTactic, int tactic)
{
	return !valid || previousPhase != phase || previousMove != move || previousTactic != tactic;
}

static inline int NewBotAI_SaberIdleFootingChanged(int idle, int defensive, int recovering,
	int forward, int right, int cachedForward, int cachedRight)
{
	return idle && !defensive && !recovering &&
		(forward != cachedForward || right != cachedRight);
}

static inline float NewBotAI_SaberPokeCounterYaw(newbotai_saber_yaw_phase_t phase,
	float progress, int swingDirection)
{
	float envelope;
	if (phase != NEWBOTAI_SABER_YAW_ACTIVE || !swingDirection)
		return 0.0f;
	envelope = 1.0f - fabsf((progress - 0.475f) / 0.325f);
	if (envelope < 0.0f) envelope = 0.0f;
	// L2R (+1) sweeps toward decreasing yaw; counter-yaw goes the other way.
	return (swingDirection < 0 ? -1.0f : 1.0f) * 6.0f * envelope;
}

static inline float NewBotAI_SaberContactCounterYaw(newbotai_saber_yaw_phase_t phase,
	float progress, int actualDirection, float range, float skill)
{
	float scale;
	if (range < 0.0f || range > NEWBOTAI_SABER_LONG_SWING_RANGE)
		return 0.0f;
	if (skill < 1.0f) skill = 1.0f;
	if (skill > 10.0f) skill = 10.0f;
	scale = 0.25f + 0.75f * (skill - 1.0f) / 9.0f;
	/* A bounded local correction near contact, not a second full sweep. */
	if (range > NEWBOTAI_SABER_SWING_START_MAX_RANGE)
		scale *= (NEWBOTAI_SABER_LONG_SWING_RANGE - range) /
			(NEWBOTAI_SABER_LONG_SWING_RANGE - NEWBOTAI_SABER_SWING_START_MAX_RANGE);
	return NewBotAI_SaberPokeCounterYaw(phase, progress, actualDirection) * scale * 1.5f;
}

static inline float NewBotAI_ConfirmedPokeYaw(float startYaw, int sweepDirection, int elapsedMs, float skill)
{
	float degrees;
	if (!sweepDirection || elapsedMs <= 0)
		return startYaw;
	if (elapsedMs > 150) elapsedMs = 150;
	if (skill < 1.0f) skill = 1.0f;
	if (skill > 10.0f) skill = 10.0f;
	degrees = 12.0f * elapsedMs / 150.0f * (0.25f + 0.75f * (skill - 1.0f) / 9.0f);
	return startYaw + (sweepDirection < 0 ? degrees : -degrees);
}

static inline float NewBotAI_GroundedSweepOffset(int direction, float progress)
{
	if (progress < 0.0f) progress = 0.0f;
	if (progress > 1.0f) progress = 1.0f;
	return (direction < 0 ? -1.0f : 1.0f) * (90.0f - 135.0f * progress * progress);
}

// Conservative control envelopes, not measured human animation templates.
#define NEWBOTAI_SABER_SWEEP_DEGREES 18.0f
#define NEWBOTAI_SABER_SWEEP_RATE 240.0f

static inline float NewBotAI_SaberAnimationProgress(int remaining, int duration)
{
	float progress;
	if (duration <= 0)
		return 0.0f;
	progress = 1.0f - (float)remaining / duration;
	return progress < 0.0f ? 0.0f : progress > 1.0f ? 1.0f : progress;
}

static inline newbotai_saber_yaw_phase_t NewBotAI_SaberYawPhase(
	int basicAttack, int preparing, int remaining, int duration)
{
	const float progress = NewBotAI_SaberAnimationProgress(remaining, duration);
	if (!basicAttack)
		return preparing ? NEWBOTAI_SABER_YAW_PREPARE : NEWBOTAI_SABER_YAW_RECOVER;
	if (remaining <= 0 || progress >= 0.8f)
		return NEWBOTAI_SABER_YAW_NEXT;
	return progress < 0.15f ? NEWBOTAI_SABER_YAW_PREPARE : NEWBOTAI_SABER_YAW_ACTIVE;
}

static inline int NewBotAI_SaberCanApplyPressure(newbotai_saber_yaw_phase_t phase,
	int acceptedAttack, int weaponTime)
{
	return phase == NEWBOTAI_SABER_YAW_ACTIVE && acceptedAttack && weaponTime > 0;
}

static inline float NewBotAI_SaberYawOffset(newbotai_saber_yaw_phase_t phase,
	float progress, int actualDirection, int desiredDirection, int sweep)
{
	const float amplitude = sweep ? NEWBOTAI_SABER_SWEEP_DEGREES : 0.0f;
	if (phase == NEWBOTAI_SABER_YAW_RECOVER)
		return 0.0f;
	if (phase == NEWBOTAI_SABER_YAW_NEXT)
		return desiredDirection * amplitude;
	if (phase == NEWBOTAI_SABER_YAW_PREPARE)
		return (actualDirection ? actualDirection : desiredDirection) * amplitude;
	progress = (progress - 0.15f) / 0.65f;
	if (progress < 0.0f) progress = 0.0f;
	if (progress > 1.0f) progress = 1.0f;
	// Conservative sign convention, not a universal human curve: L2R biases
	// yaw downward and R2L upward; recorded full-force variants can differ.
	return actualDirection * amplitude * (1.0f - 2.0f * progress);
}

static inline float NewBotAI_SaberApplyYawOffset(float baseYaw, float offset)
{
	baseYaw += offset;
	while (baseYaw >= 360.0f) baseYaw -= 360.0f;
	while (baseYaw < 0.0f) baseYaw += 360.0f;
	return baseYaw;
}

static inline float NewBotAI_SaberFootingYaw(float baseYaw, float sweepYaw, float wiggleYaw,
	float aimScale)
{
	float offset = (sweepYaw + wiggleYaw) * aimScale;
	if (offset > 60.0f) offset = 60.0f;
	if (offset < -60.0f) offset = -60.0f;
	return NewBotAI_SaberApplyYawOffset(baseYaw, offset);
}

static inline float NewBotAI_SaberStepYawOffset(float current, float target, int elapsedMs)
{
	float delta;
	float step;
	if (target > NEWBOTAI_SABER_SWEEP_DEGREES) target = NEWBOTAI_SABER_SWEEP_DEGREES;
	if (target < -NEWBOTAI_SABER_SWEEP_DEGREES) target = -NEWBOTAI_SABER_SWEEP_DEGREES;
	if (elapsedMs < 0) elapsedMs = 0;
	if (elapsedMs > 100) elapsedMs = 100;
	delta = target - current;
	step = NEWBOTAI_SABER_SWEEP_RATE * elapsedMs / 1000.0f;
	if (delta > step) delta = step;
	if (delta < -step) delta = -step;
	return current + delta;
}

static inline int NewBotAI_SaberCanOwnInputs(int holdingSaber, int visibleEnemy,
	int engineBusy, int forceMovement, int navigationMovement)
{
	return holdingSaber && visibleEnemy && !engineBusy && !forceMovement && !navigationMovement;
}

// Force lightning releases the moment the button is let go, then debounces 1.5-3s, and
// only deals 1-2 damage per tick: short bursts waste the cast. Hold 2-3s per burst.
#define NEWBOTAI_LIGHTNING_HOLD_MIN_MS 2000
#define NEWBOTAI_LIGHTNING_HOLD_MAX_MS 3000
// ForceShootLightning traces from the caster's origin (waist), not the eye, along the view
// direction. Aiming the eye slightly above the enemy's head puts that parallel bolt line
// through the upper body; the level 3 cone is measured from the same origin.
#define NEWBOTAI_LIGHTNING_AIM_ABOVE_HEAD 8.0f

static inline float NewBotAI_LightningAimHeight(float enemyViewheight)
{
	return enemyViewheight + NEWBOTAI_LIGHTNING_AIM_ABOVE_HEAD;
}

// Once lightning is running the engine keeps it going until force runs out, so the
// 25-force start requirement must not cut an active burst short.
static inline int NewBotAI_LightningForceAllows(int lightningActive, int forcePower)
{
	return lightningActive ? forcePower > 0 : forcePower > 25;
}

#define NEWBOTAI_SABER_IGNITE_RANGE 768.0f
#define NEWBOTAI_SABER_IGNITE_RETRY_MS 750

static inline int NewBotAI_ShouldIgniteSaberForCombat(int holdingSaber, int holstered,
	int inFlight, int enemyVisible, float enemyDistance, int weaponTime, int offeringDuel,
	int msSinceLastIgnite)
{
	return holdingSaber && holstered >= 2 && !inFlight && enemyVisible &&
		enemyDistance < NEWBOTAI_SABER_IGNITE_RANGE && weaponTime < 1 && !offeringDuel &&
		msSinceLastIgnite >= NEWBOTAI_SABER_IGNITE_RETRY_MS;
}

static inline int NewBotAI_SaberPrimaryBladeAvailable(int holstered)
{
	// Staff/dual partial holster (1) disables the second blade, not primary attacks.
	return holstered >= 0 && holstered < 2;
}

static inline int NewBotAI_SaberOrdinaryAttackSafe(int ducked, int rising, int redDfaBoundary)
{
	return !ducked && !rising && !redDfaBoundary;
}

static inline int NewBotAI_ShouldAnticipateSaberThrow(int saberOnlyDuel, int saberInFlight, int otherSaberAction)
{
	return !saberOnlyDuel && !saberInFlight && !otherSaberAction;
}

static inline newbotai_saber_family_t NewBotAI_SelectSaberFamily(
	newbotai_saber_tactic_context_t context, int fanBias, int roll)
{
	// Zero bias keeps a legal basic attack. Bias weights learned complexity,
	// never attack permission or an old fan hold/dwell package.
	if (fanBias <= 0 || roll > (fanBias > 100 ? 100 : fanBias))
		return NEWBOTAI_SABER_BASIC;
	if (context.enemyTotalHealth <= 40 && (context.landedHit || context.enemyVulnerable))
		return NEWBOTAI_SABER_FINISH;
	if (context.recentlyHurt && context.counterReady &&
		(context.enemyRecovering || context.enemyVulnerable))
		return NEWBOTAI_SABER_COUNTER_ENTRY;
	if (context.ourTotalHealth < context.enemyTotalHealth || context.enemyAttacking)
		return NEWBOTAI_SABER_BURST;
	if (!context.recentlyHurt && (context.enemyRecovering || context.enemyVulnerable) && roll % 10 == 0)
		return NEWBOTAI_SABER_DIAGONAL_VERTICAL;
	return NEWBOTAI_SABER_HORIZONTAL;
}

static inline newbotai_saber_family_t NewBotAI_WeightedSaberFamily(
	newbotai_saber_tactic_context_t context, int fanBias, float aggression,
	int learned, int roll)
{
	int scores[6] = { 60, 0, 0, 0, 0, 0 };
	int selected;
	if (fanBias <= 0 || NewBotAI_SaberNeedsSafetyExit(context))
		return NEWBOTAI_SABER_BASIC;
	scores[NEWBOTAI_SABER_HORIZONTAL] = NewBotAI_DiscretionaryWeight(65,
		NewBotAI_PreferenceBonus(0, learned, fanBias, aggression, 0), fanBias, aggression, 0);
	if (!context.recentlyHurt && (context.enemyRecovering || context.enemyVulnerable))
		scores[NEWBOTAI_SABER_DIAGONAL_VERTICAL] = scores[NEWBOTAI_SABER_HORIZONTAL] - 8;
	if (context.recentlyHurt && context.counterReady &&
		(context.enemyRecovering || context.enemyVulnerable))
		scores[NEWBOTAI_SABER_COUNTER_ENTRY] = NewBotAI_DiscretionaryWeight(95, 0,
			fanBias, aggression, 1);
	if (context.enemyTotalHealth <= 40 && (context.landedHit || context.enemyVulnerable))
		scores[NEWBOTAI_SABER_FINISH] = NewBotAI_DiscretionaryWeight(100, 0,
			fanBias, aggression, 0);
	if (context.ourTotalHealth < context.enemyTotalHealth || context.enemyAttacking || aggression < 0.0f)
		scores[NEWBOTAI_SABER_BURST] = NewBotAI_DiscretionaryWeight(80, 0,
			fanBias, aggression, 1);
	selected = NewBotAI_WeightedChoice(scores, 6, context.skill, roll);
	return selected < 0 ? NEWBOTAI_SABER_BASIC : (newbotai_saber_family_t)selected;
}

static inline int NewBotAI_SaberDefensiveReset(newbotai_saber_tactic_context_t context,
	float aggression)
{
	return aggression < -0.25f && context.chainLength >= 2 &&
		!context.enemyVulnerable && !context.enemyRecovering && !context.landedHit;
}

/* Saber-only duels: a kiting disposition exits instead of pressing and circles at
 * range instead of walking back in. Counters against an opening are kept. */
static inline newbotai_saber_tactic_t NewBotAI_DispositionSaberTactic(
	newbotai_saber_tactic_t tactic, int disengage, int holdRange)
{
	if (disengage && tactic != NEWBOTAI_SABER_TACTIC_COUNTER)
		return NEWBOTAI_SABER_TACTIC_RESET;
	if (holdRange && (tactic == NEWBOTAI_SABER_TACTIC_ADVANCE ||
		tactic == NEWBOTAI_SABER_TACTIC_STEP_IN))
		return NEWBOTAI_SABER_TACTIC_REPOSITION;
	return tactic;
}

static inline void NewBotAI_SaberSelectionInputs(newbotai_saber_family_t family,
	int stage, int direction, int *forward, int *right)
{
	const int attack = BotLearn_SaberSequenceAttack(NewBotAI_SaberSequenceId(family), stage);
	if (attack >= 0)
	{
		/* All catalog recipes use upper diagonals/horizontals/verticals. No
		 * backward selection, jump, roll, special or stance change is requested. */
		*forward = attack == 0 || attack == 5 || attack == 6 ? 1 : 0;
		*right = attack == 0 || attack == 1 ? 1 : attack == 4 || attack == 5 ? -1 : 0;
		return;
	}
	*forward = 0;
	*right = direction < 0 ? -1 : 1;
	if (family == NEWBOTAI_SABER_DIAGONAL_VERTICAL)
	{
		if (stage % 3 == 0)
			*forward = 1;
		else if (stage % 3 == 1)
		{
			*forward = 1;
			*right = 0;
		}
	}
	else if (family == NEWBOTAI_SABER_BASIC)
	{
		if (stage % 3 == 1)
		{
			*forward = 1;
			*right = 0;
		}
		else if (stage % 3 == 2)
			*forward = 1;
	}
}

// jundon (dueltracks3) yellow/staff swings: R2L 271, L2R 225, T2B 41; chained
// R2L->L2R 101, L2R->R2L 67. Yellow/staff alternate horizontals and keep T2B for the
// finisher (stage >= NEWBOTAI_SABER_FAN_FINISH_STAGE of a FINISH sequence).
#define NEWBOTAI_JUNDON_R2L_SWINGS 271
#define NEWBOTAI_JUNDON_L2R_SWINGS 225
#define NEWBOTAI_JUNDON_R2L_TO_L2R 101
#define NEWBOTAI_JUNDON_L2R_TO_R2L 67
#define NEWBOTAI_SABER_FAN_FINISH_STAGE 2

static inline void NewBotAI_SaberFanStanceInputs(int fanStance, newbotai_saber_family_t family,
	int stage, int direction, int *forward, int *right)
{
	if (!fanStance)
		return;
	if (NewBotAI_SaberSequenceId(family) >= 0)
		return;
	if (family == NEWBOTAI_SABER_FINISH)
	{
		if (stage >= NEWBOTAI_SABER_FAN_FINISH_STAGE)
		{
			*forward = 1;
			*right = 0;
		}
		return;
	}
	if (*forward > 0 && !*right)
	{
		*forward = 0;
		*right = direction < 0 ? -1 : 1;
	}
}

// Chain start direction (1 = L2R, -1 = R2L) weighted by jundon's swing counts; roll 1-100.
static inline int NewBotAI_FanStartDirection(int roll)
{
	const int r2lPercent = (NEWBOTAI_JUNDON_R2L_SWINGS * 100) /
		(NEWBOTAI_JUNDON_R2L_SWINGS + NEWBOTAI_JUNDON_L2R_SWINGS);
	return roll <= r2lPercent ? -1 : 1;
}

static inline int NewBotAI_RedOpeningDirection(int roll)
{
	return roll <= 14 ? -1 : 1;
}

static inline int NewBotAI_RedOpeningWeight(int weight, int red, int opening, int attack)
{
	if (weight > 0 && red && opening && attack == 4)
		return (weight + 3) / 4;
	return weight;
}

// Chance (percent) to link the next opposite horizontal when the chain is not landing hits,
// relative to jundon's most common link (R2L->L2R = 100%). finishedDir: 1 = L2R, -1 = R2L.
static inline int NewBotAI_FanLinkChance(int finishedDir)
{
	if (finishedDir > 0)
		return (NEWBOTAI_JUNDON_L2R_TO_R2L * 100) / NEWBOTAI_JUNDON_R2L_TO_L2R;
	return 100;
}

static inline int NewBotAI_SaberPreparationInputs(int attackIndex, int *forward, int *right)
{
	// Basic attack order: TL2BR, L2R, BL2TR, BR2TL, R2L, TR2BL, T2B.
	static const int forwardInputs[7] = { 1, 0, -1, -1, 0, 1, 1 };
	static const int rightInputs[7] = { 1, 1, 1, -1, -1, -1, 0 };
	if (attackIndex < 0 || attackIndex >= 7)
		return 0;
	*forward = forwardInputs[attackIndex];
	*right = rightInputs[attackIndex];
	return 1;
}

// Blue/yellow T2B is a weak attack. Latest dueltracks (ordinary attacks, swing_start
// LS_A_TL2BR..LS_A_T2B joined to damage_dealt by saber_move): yellow T2B was 27.0% of bot
// yellow swings (523/1936) vs 1.0% for void and 1.9% for other humans, and dealt 2.95
// damage per swing vs 8.45 for the other bot yellow attacks; blue T2B was 46.5% of bot blue
// swings vs 0-11.5% for humans. Red T2B stays: humans use it 22.6% at a 61% hit rate.
// A forward-only selection becomes the forward diagonal (TL2BR/TR2BL) on the planned side.
static inline int NewBotAI_SaberAvoidWeakVertical(int weakStance, int side, int *forward, int *right)
{
	if (!weakStance || *forward <= 0 || *right)
		return 0;
	*right = side < 0 ? -1 : 1;
	return 1;
}

// Final usercmd guard for blue/yellow when a new attack can be selected. The engine
// (PM_SaberAttackForMovement) also picks T2B for S-only presses without a backstab and
// for presses with no movement from LS_READY, so every such press gets the planned side:
// W+side is a forward diagonal, S+side a lower diagonal, side alone a horizontal.
// Returns 1 when the movement was changed.
static inline int NewBotAI_SaberWeakVerticalGuard(int weakStance, int enemyBehind, int side,
	int *forward, int *right)
{
	if (!weakStance || *right)
		return 0;
	if (*forward < 0 && enemyBehind)
		return 0;	// keep the backstab
	*right = side < 0 ? -1 : 1;
	return 1;
}

static inline void NewBotAI_SaberNoStrafeFallback(int suppressed, int preparing, int *forward, int *right)
{
	if (suppressed && !preparing && *right)
	{
		// Choose an ordinary grounded vertical attack explicitly at a free boundary.
		// A committed horizontal start must finish before its selection can change.
		*forward = 1;
		*right = 0;
	}
}

#define NEWBOTAI_SABER_EXIT_MS 350
#define NEWBOTAI_SABER_REENTRY_MS 650
#define NEWBOTAI_SABER_AIR_EXIT_MAX_MS 1400

static inline int NewBotAI_SaberEscapePhase(int now, int exitUntil, int reentryUntil,
	int airborne, int airExitUntil)
{
	if (exitUntil > now || (exitUntil > 0 && airborne && airExitUntil > now))
		return -1;
	if (reentryUntil > now)
		return 1;
	return 0;
}

static inline int NewBotAI_SaberCanEscapeJump(int grounded, int jumpReleased,
	int engineReady, int resourceReady, int safePath, int cooldownReady)
{
	return grounded && jumpReleased && engineReady && resourceReady && safePath && cooldownReady;
}

static inline int NewBotAI_SaberTacticAllowsSwingStart(newbotai_saber_tactic_t tactic, float enemyDistance);
static inline int NewBotAI_SaberFreshSwingWindowAllows(newbotai_saber_tactic_context_t context,
	newbotai_saber_tactic_t tactic);

// Forward input while attacking: commit toward ~40-55u at the swing peak. STAND_SWING
// (mediocre timing) commits less deep; BACK_SWING is the low-skill backpedal mistake.
static inline int NewBotAI_SaberAttackForward(newbotai_saber_tactic_t tactic, float enemyDistance)
{
	if (tactic == NEWBOTAI_SABER_TACTIC_BACK_SWING)
		return -1;
	if (tactic == NEWBOTAI_SABER_TACTIC_STAND_SWING)
		return enemyDistance > NEWBOTAI_SABER_STAND_COMMIT_PEAK_RANGE ? 1 : 0;
	return enemyDistance > NEWBOTAI_SABER_COMMIT_PEAK_RANGE ? 1 : 0;
}

// Saber-length freeze: an attacking tactic that cannot swing yet (window not open, own
// swing still recovering) used to plan no movement at all. Bots stood still in 37.7% of
// close-range samples vs 22.8-32.1% for humans, who mostly advanced (50-57%) or strafed.
// Keep closing to the swing-peak range and circle on the planned side meanwhile.
static inline void NewBotAI_SaberWaitingFooting(newbotai_saber_tactic_t tactic,
	float enemyDistance, int side, int *forward, int *right)
{
	if (*forward || *right)
		return;
	switch (tactic)
	{
	case NEWBOTAI_SABER_TACTIC_ATTACK:
	case NEWBOTAI_SABER_TACTIC_CHAIN:
	case NEWBOTAI_SABER_TACTIC_COUNTER:
		*forward = enemyDistance > NEWBOTAI_SABER_COMMIT_PEAK_RANGE ? 1 : 0;
		*right = side < 0 ? -1 : 1;
		break;
	default:
		break;
	}
}

// Humans almost never backpedal once their swing is committed (start, attack or chain
// transition: 19 of 4,225 account-human close swing starts vs 404 of 1,406 for bots,
// mostly from RESET/REPOSITION footing chosen mid-swing). Above the low-skill band the
// backward part of the footing is dropped until the swing ends; real defense keeps it.
static inline int NewBotAI_SaberCommittedSwingDropsBackpedal(int skill, int committedSwing,
	int defenseActive)
{
	return committedSwing && !defenseActive && skill >= NEWBOTAI_SABER_BACKPEDAL_SWING_MAX_SKILL;
}

static inline void NewBotAI_SaberAimAlignedFooting(float yawError, float range,
	int fallbackSide, int *forward, int *right)
{
	const float radians = yawError * 0.0174532925f;
	const float lateral = sinf(radians);
	*forward = range > NEWBOTAI_SABER_COMMIT_PEAK_RANGE && cosf(radians) > 0.3827f ? 1 : 0;
	*right = lateral > 0.3827f ? 1 : lateral < -0.3827f ? -1 : 0;
	if (!*forward && !*right)
		*right = lateral > 0.0f ? 1 : lateral < 0.0f ? -1 : fallbackSide;
}

static inline void NewBotAI_SaberHorizontalPressureFooting(int stance, int direction,
	float progress, int remainingMs, int *forward, int *right)
{
	if (!direction || (stance != 2 && stance != 3))
		return;
	*forward = 1;
	*right = 0;
	if (stance == 3 || progress >= 0.35f)
		*right = -direction;
	if (remainingMs > 0 && remainingMs <= 60)
	{
		*forward = 0;
		*right = -direction;
	}
}

static inline int NewBotAI_SaberParryCounterReady(int weaponTime, int elapsed,
	int skill, int chance, int roll, int forbiddenTop)
{
	if (skill < 1) skill = 1;
	if (skill > 10) skill = 10;
	if (chance < 0) chance = 0;
	if (chance > 100) chance = 100;
	return !forbiddenTop && weaponTime <= 200 && elapsed >= (10 - skill) * 8 &&
		roll > 0 && roll <= chance;
}

// Remove the component of (x, y) that points away from the enemy (enemy direction
// (ex, ey), unit length). Lateral and forward parts are kept. Returns 1 when changed.
static inline int NewBotAI_StripBackwardComponent(float *x, float *y, float ex, float ey)
{
	const float along = *x * ex + *y * ey;

	if (along >= 0.0f)
		return 0;
	*x -= along * ex;
	*y -= along * ey;
	return 1;
}

static inline newbotai_saber_command_t NewBotAI_PlanSaberCommand(
	newbotai_saber_tactic_context_t context, newbotai_saber_tactic_t tactic,
	newbotai_saber_family_t family, int stage, int direction, int grounded,
	int choosingMove, int attackLegal, int escapePhase)
{
	newbotai_saber_command_t command = { 0, 0, 0, 0 };
	const int side = direction < 0 ? -1 : 1;

	if (escapePhase > 0 && !context.enemyAttacking && !NewBotAI_SaberNeedsSafetyExit(context))
		tactic = context.enemyDistance <= NEWBOTAI_SABER_SWING_START_MAX_RANGE ?
			NEWBOTAI_SABER_TACTIC_ATTACK : NEWBOTAI_SABER_TACTIC_STEP_IN;
	if (escapePhase < 0 || tactic == NEWBOTAI_SABER_TACTIC_RESET)
	{
		command.forward = NewBotAI_SaberResetBacksOff(grounded, escapePhase < 0,
			context.enemyDistance, context.enemyAttacking, context.recentlyHurt,
			NewBotAI_SaberNeedsSafetyExit(context)) ? -1 : 0;
		command.right = side;
		return command;
	}
	if (tactic == NEWBOTAI_SABER_TACTIC_REPOSITION)
	{
		command.forward = context.enemyDistance < 80.0f ? -1 : 0;
		command.right = side;
		return command;
	}
	if (tactic == NEWBOTAI_SABER_TACTIC_ADVANCE || tactic == NEWBOTAI_SABER_TACTIC_STEP_IN)
		command.forward = 1;
	else if (tactic == NEWBOTAI_SABER_TACTIC_BACK_SWING)
		command.forward = -1;

	command.attack = grounded && attackLegal &&
		NewBotAI_SaberTacticAllowsSwingStart(tactic, context.enemyDistance) &&
		NewBotAI_SaberFreshSwingWindowAllows(context, tactic);
	if (grounded && !command.attack)
		NewBotAI_SaberWaitingFooting(tactic, context.enemyDistance, side,
			&command.forward, &command.right);
	if (command.attack)
	{
		command.right = side;
		command.forward = NewBotAI_SaberAttackForward(tactic, context.enemyDistance);
		// Starts and transitions can be much longer than 100ms (especially red).
		// Hold the deliberate family/stage selection until an accepted attack owns pressure.
		if (choosingMove)
		{
			NewBotAI_SaberSelectionInputs(family, stage, side, &command.forward, &command.right);
			NewBotAI_SaberFanStanceInputs(context.fanStance, family, stage, side,
				&command.forward, &command.right);
			NewBotAI_SaberAvoidWeakVertical(context.weakVerticalStance, side,
				&command.forward, &command.right);
		}
	}
	// Airborne footwork stays deliberate, but cannot accidentally start aerial specials.
	if (!grounded)
	{
		command.forward = escapePhase > 0 && !context.enemyAttacking &&
			!NewBotAI_SaberNeedsSafetyExit(context) ? 1 :
			context.enemyDistance > 96.0f ? 1 : -1;
		command.right = side;
	}
	return command;
}

// Humans circle with alternating A/D (close grounded lateral segments: median 175-198ms,
// p75 330ms); bots held one side until the next accepted swing, which made them easy to
// read. Interval before switching sides while circling without a swing; lower skills switch
// more slowly.
static inline int NewBotAI_SaberIdleStrafeFlipMs(int skill, int roll)
{
	if (skill < 1)
		skill = 1;
	else if (skill > 10)
		skill = 10;
	if (roll < 0)
		roll = -roll;
	return 280 + (10 - skill) * 45 + roll % 360;
}

static inline int NewBotAI_SaberFootingStrafeMs(int skill, int frequency, int durationMs, int roll)
{
	int interval = NewBotAI_SaberIdleStrafeFlipMs(skill, roll);
	if (frequency < 0)
		frequency = 0;
	else if (frequency > 100)
		frequency = 100;
	if (durationMs < 80)
		durationMs = 80;
	else if (durationMs > 900)
		durationMs = 900;
	interval += (durationMs - interval) * frequency / 200;
	return interval * (100 - frequency / 3) / 100;
}

static inline int NewBotAI_SaberIdleStrafeFlipDue(int now, int flipTime, int grounded,
	int attacking, int right)
{
	return grounded && !attacking && right && flipTime > 0 && now >= flipTime;
}

static inline int NewBotAI_SaberRandomStrafeSide(int frequency, int roll, int sideRoll)
{
	if (frequency <= 0 || roll < 1 || roll > frequency)
		return 0;
	return sideRoll ? 1 : -1;
}

static inline void NewBotAI_SaberSuppressStrafe(newbotai_saber_command_t *command, int suppressed)
{
	if (suppressed)
		command->right = 0;
}

static inline void NewBotAI_SaberGuardSelection(newbotai_saber_command_t *command, int selecting,
	int selectedForward, int selectedRight)
{
	if (command->attack && selecting)
	{
		if (command->right != selectedRight || command->forward != selectedForward ||
			(!command->forward && !command->right))
			command->attack = 0;
		command->forward = selectedForward && command->attack ? selectedForward : 0;
	}
}

typedef struct
{
	int selecting;
	int selectedForward;
	int selectedRight;
	int pressureForward;
	int pressureRight;
	int strafeSuppressed;
	int attackSafe;
} newbotai_saber_final_context_t;

static inline newbotai_saber_command_t NewBotAI_FinalizeSaberCommand(
	newbotai_saber_command_t command, newbotai_saber_final_context_t context)
{
	if (!context.attackSafe)
		command.attack = 0;
	if (command.attack && (command.forward || command.right))
	{
		command.forward = context.selecting ? context.selectedForward : context.pressureForward;
		command.right = context.selecting ? context.selectedRight : context.pressureRight;
	}
	NewBotAI_SaberSuppressStrafe(&command, context.strafeSuppressed);
	NewBotAI_SaberGuardSelection(&command, context.selecting, context.selectedForward, context.selectedRight);
	return command;
}

static inline void NewBotAI_SaberApplyMovementSafety(newbotai_saber_command_t *command, int safe)
{
	if (!safe)
	{
		command->forward = 0;
		command->right = 0;
		command->jump = 0;
		// A blocked directional selection must not fall through to a different swing.
		command->attack = 0;
	}
}

static inline void NewBotAI_SaberBlockedSelectionFooting(newbotai_saber_command_t *command, int side)
{
	/* Try a traced approach/side lane without attacking; never substitute a new
	 * attack for the directional selection that failed its live safety trace. */
	command->attack = command->jump = 0;
	command->forward = 1;
	command->right = side < 0 ? -1 : 1;
}

static inline int NewBotAI_SaberOwnedActionFlags(int flags, int ownedMask, int plannedFlags)
{
	return (flags & ~ownedMask) | plannedFlags;
}

static inline int NewBotAI_SaberDuelActionFlags(int flags, int altAttackMask, int saberOnlyDuel)
{
	return saberOnlyDuel ? flags & ~altAttackMask : flags;
}

// Saber-only footwork: tactics that may start a new swing this frame. Swing starts are
// limited to NEWBOTAI_SABER_SWING_START_MAX_RANGE (STEP_IN: NEWBOTAI_SABER_STEP_IN_SWING_RANGE)
// except for the LONG_SWING mistake.
static inline int NewBotAI_SaberTacticAllowsSwingStart(newbotai_saber_tactic_t tactic, float enemyDistance)
{
	switch (tactic)
	{
	case NEWBOTAI_SABER_TACTIC_LONG_SWING:
		return 1;
	case NEWBOTAI_SABER_TACTIC_ATTACK:
	case NEWBOTAI_SABER_TACTIC_CHAIN:
	case NEWBOTAI_SABER_TACTIC_COUNTER:
	case NEWBOTAI_SABER_TACTIC_STAND_SWING:
	case NEWBOTAI_SABER_TACTIC_BACK_SWING:
		return (enemyDistance <= NEWBOTAI_SABER_SWING_START_MAX_RANGE) ? 1 : 0;
	case NEWBOTAI_SABER_TACTIC_STEP_IN:
		// Step in and swing together instead of waiting out the 85-100u band.
		return (enemyDistance <= NEWBOTAI_SABER_STEP_IN_SWING_RANGE) ? 1 : 0;
	default:
		return 0;
	}
}

// Tactics that keep attack held through swing transitions so chains link.
static inline int NewBotAI_SaberTacticHoldsChain(newbotai_saber_tactic_t tactic)
{
	return (tactic == NEWBOTAI_SABER_TACTIC_ATTACK ||
		tactic == NEWBOTAI_SABER_TACTIC_CHAIN ||
		tactic == NEWBOTAI_SABER_TACTIC_COUNTER ||
		tactic == NEWBOTAI_SABER_TACTIC_STEP_IN ||
		tactic == NEWBOTAI_SABER_TACTIC_STAND_SWING ||
		tactic == NEWBOTAI_SABER_TACTIC_BACK_SWING ||
		tactic == NEWBOTAI_SABER_TACTIC_LONG_SWING) ? 1 : 0;
}

// Health deficit (HP+armor) a bot tolerates before it stops starting saber attacks in
// force duels. Higher skill keeps countering from further behind, matching duel winners.
static inline int NewBotAI_GetSaberAttackSuppressDeficit(int skill)
{
	int clampedSkill = skill;

	if (clampedSkill < 1)
		clampedSkill = 1;
	else if (clampedSkill > 10)
		clampedSkill = 10;
	return 15 + clampedSkill * 5;
}

static inline int NewBotAI_ShouldSuppressSaberAttackForDeficit(int totalHealthDelta, int skill)
{
	return (totalHealthDelta < -NewBotAI_GetSaberAttackSuppressDeficit(skill)) ? 1 : 0;
}

// Red/strong stance may start a normal swing once the enemy is within reach or about to be.
static inline int NewBotAI_ShouldStartRedStanceSwing(float enemyDistance, int timeToInRangeMs, int ourHealth)
{
	if (ourHealth <= 25)
		return 0;
	return (enemyDistance < NEWBOTAI_SABER_ATTACK_RANGE || timeToInRangeMs < 300) ? 1 : 0;
}

// Fan entry spacing used by human horizontal swings (L2R/R2L landed mostly under 110u).
#define NEWBOTAI_FAN_ENTRY_MIN_RANGE 48.0f
#define NEWBOTAI_FAN_ENTRY_MAX_RANGE 110.0f

static inline int NewBotAI_IsFanEntrySpacing(float enemyDistance)
{
	return (enemyDistance >= NEWBOTAI_FAN_ENTRY_MIN_RANGE &&
		enemyDistance <= NEWBOTAI_FAN_ENTRY_MAX_RANGE) ? 1 : 0;
}

// Saber-only duels scale fan bias by the HP+armor difference instead of zeroing it at
// medium health.
static inline float NewBotAI_ScaleSaberDuelFanBias(float fanBias, int healthDelta)
{
	float scale = 1.0f + (float)healthDelta / 100.0f;

	if (fanBias <= 0.0f)
		return 0.0f;
	if (scale < 0.75f)
		scale = 0.75f;
	else if (scale > 1.25f)
		scale = 1.25f;
	fanBias *= scale;
	return (fanBias > 100.0f) ? 100.0f : fanBias;
}

// Fan HOLD footwork: the engine picks a horizontal L2R/R2L swing only from pure strafe input,
// so the swing-start frame strafes alone; once the swing is running, forward is added so the
// bot closes like human winners did while their horizontal swings landed.
static inline int NewBotAI_FanHoldUsesForward(int swingStarted, float enemyDistance)
{
	return (swingStarted && enemyDistance > NEWBOTAI_FAN_ENTRY_MIN_RANGE) ? 1 : 0;
}

//Saber-duel routing: private saber-only duels always use the saber-duel (NF) path, the same
//as a no-force/no-flipkick server holding a saber, regardless of g_forcePowerDisable/g_flipKick.
static inline int NewBotAI_UsesSaberDuelPath(int saberOnlyDuel, int forcePowerDisable, int flipKick, int holdingSaber)
{
	if (saberOnlyDuel)
		return 1;
	return ((forcePowerDisable == 163837 || forcePowerDisable == 163839) && !flipKick && holdingSaber) ? 1 : 0;
}

static inline int NewBotAI_AdjustPTKWeightForArmor(int weight, int enemyArmor, int forceLead)
{
	if (enemyArmor <= 0)
	{
		return weight;
	}

	if (forceLead < 1)
	{
		return weight - NEWBOTAI_PTK_ARMOR_NO_LEAD_PENALTY;
	}

	if (forceLead < 20)
	{
		return weight - NEWBOTAI_PTK_ARMOR_SMALL_LEAD_PENALTY;
	}

	return weight + NEWBOTAI_PTK_ARMOR_STRONG_LEAD_BONUS;
}

// PTK while ahead with 40+ FP (force duels, latest dueltracks, exchange outcome = HP+AP
// edge 6s after the pull; PTK = pull with a takeoff within 900ms):
//   lead 20-39, FP>=40: humans PTK +19.3 (n=85, 16% kills) - their best option, ahead of
//     throw +16.6 and drain +13.7; bots PTK +9.3 vs drain +20.0.
//   lead 40+, FP>=40: drain wins for both (humans +13.0 vs PTK -1.3; bots +14.4 vs +8.1),
//     so the bonus there is small and drain keeps its edge.
//   FP band: humans PTK at 60+ FP +12.9 vs +2.1 at 40-59; bots +9.6 vs +7.2.
// Additive and scaled by bot_ptk_aggressionbias (aggressionWeight 0-100).
#define NEWBOTAI_PTK_ADVANTAGE_MIN_FORCE 40
#define NEWBOTAI_PTK_ADVANTAGE_FULL_FORCE 60

static inline int NewBotAI_PTKAdvantageBonus(int ourForce, int healthArmorLead, int aggressionWeight)
{
	int bonus;

	if (ourForce < NEWBOTAI_PTK_ADVANTAGE_MIN_FORCE || healthArmorLead < NEWBOTAI_PTK_ADVANTAGE_LEAD)
		return 0;
	if (aggressionWeight < 0)
		aggressionWeight = 0;
	if (healthArmorLead < 2 * NEWBOTAI_PTK_ADVANTAGE_LEAD)
		bonus = 25 + aggressionWeight / 2;
	else
		bonus = 10 + aggressionWeight / 5;
	if (ourForce < NEWBOTAI_PTK_ADVANTAGE_FULL_FORCE)
		bonus = bonus * 2 / 3;
	return bonus;
}

static inline int NewBotAI_GetSaberThrowPTKBonus(
	int freePullkickWindow, int enemySaberReturning, int ourHealth, int ourForce, int hisForce)
{
	if (freePullkickWindow)
	{
		if (enemySaberReturning)
		{
			return (ourHealth > 30 && ourForce > hisForce) ? 120 : 75;
		}

		return (ourHealth > 30 && ourForce > hisForce) ? 80 : 40;
	}

	return enemySaberReturning ? 20 : 10;
}

static inline int NewBotAI_ReturnSaberCounterBonus(float skill, int confirmedReturning)
{
	if (!confirmedReturning || skill < 7.0f)
		return 0;
	if (skill > 10.0f)
		skill = 10.0f;
	return 40 + (int)((skill - 7.0f) * 20.0f);
}

// Counter-PTK (force duels, release dueltracks, pull -> puller takeoff): humans pulled the
// airborne puller back 800-1000ms after the enemy pull and knocked them 31% of the time (self
// knocked 8%); bots countered at 400-800ms for 13-16% (self 12-15%). Human counters
// 500-1000ms after the puller's jump reached 35-40%.
#define NEWBOTAI_COUNTER_PTK_MIN_MS 750
#define NEWBOTAI_COUNTER_PTK_MAX_MS 1100
#define NEWBOTAI_COUNTER_PTK_RANGE 400.0f

static inline int NewBotAI_CounterPTKPullReady(int msSinceEnemyPull, int enemyAirborne,
	float range, int alreadyCountered)
{
	if (alreadyCountered || !enemyAirborne || range > NEWBOTAI_COUNTER_PTK_RANGE)
		return 0;
	return msSinceEnemyPull >= NEWBOTAI_COUNTER_PTK_MIN_MS &&
		msSinceEnemyPull <= NEWBOTAI_COUNTER_PTK_MAX_MS;
}

static inline int NewBotAI_DisplacementCounterWindow(float skill, int health, int force,
	float range, int effectRemaining, int sameAttacker, int recentPushOrPull,
	int freeToAct, int alreadyCountered)
{
	return skill >= 8.0f && health > 40 && force >= 40 &&
		range >= 70.0f && range <= 400.0f &&
		effectRemaining >= 250 && effectRemaining <= 600 &&
		sameAttacker && recentPushOrPull && freeToAct && !alreadyCountered;
}

// After our flipkick lands with a force lead of 20+ (human net HP+AP over the next exchange):
// an immediate pull (median -33..132ms from landing) +15..+20, straight back +13.5, forward
// +8.8; draining first was the worst option (bots -5). Back off straight and pull, no drain.
#define NEWBOTAI_POSTKICK_FORCE_LEAD 20
#define NEWBOTAI_POSTKICK_LANDING_WINDOW_MS 1500
#define NEWBOTAI_POSTKICK_ESCAPE_MS 450
#define NEWBOTAI_POSTKICK_PULL_WINDOW_MS 250
#define NEWBOTAI_POSTKICK_RANGE 300.0f

static inline int NewBotAI_PostKickEscapeApplies(int msSinceKickAttempt, int forceLead, float range)
{
	if (msSinceKickAttempt < 0 || msSinceKickAttempt > NEWBOTAI_POSTKICK_LANDING_WINDOW_MS)
		return 0;
	return forceLead >= NEWBOTAI_POSTKICK_FORCE_LEAD && range <= NEWBOTAI_POSTKICK_RANGE;
}

// Victim's first answer to an enemy saber throw (force duels): bots drained 45% of the time
// for a net -19 HP+AP; humans pulled the saber-less thrower (-5) or counter-threw (-0.9).
// Pull first whenever pull is usable; drain stays the fallback.
static inline int NewBotAI_PreferPullVsSaberThrow(int pullUsable, int enemyPullable, float range)
{
	return pullUsable && enemyPullable && range <= NEWBOTAI_COUNTER_PTK_RANGE;
}

static inline int NewBotAI_GetPulledTowardEnemyPTKBonus(
	int freePullkickWindow, float enemyDistance)
{
	if (enemyDistance > 220.0f)
	{
		return 0;
	}

	return freePullkickWindow ? 140 : 90;
}

static inline int NewBotAI_IsAbsorbBaitWindow(
	int airborne, int recentFlipkickWindow, float enemyDistance,
	float immediateFlipkickRange, float pullkickRange)
{
	if (!airborne && !recentFlipkickWindow)
	{
		return 0;
	}

	return (enemyDistance > immediateFlipkickRange &&
		enemyDistance <= pullkickRange) ? 1 : 0;
}

static inline int NewBotAI_GetAbsorbBiasBonus(
	int biasPercent, int airborne, int recentFlipkickWindow, float enemyDistance,
	float immediateFlipkickRange, float pullkickRange)
{
	int clampedBias = biasPercent;
	int bonus;

	if (!NewBotAI_IsAbsorbBaitWindow(
		airborne, recentFlipkickWindow, enemyDistance, immediateFlipkickRange, pullkickRange))
	{
		return 0;
	}

	if (clampedBias < 0)
	{
		clampedBias = 0;
	}
	else if (clampedBias > 100)
	{
		clampedBias = 100;
	}

	bonus = 20 + (clampedBias * 45) / 100;
	if (airborne)
	{
		bonus += 10;
	}
	if (recentFlipkickWindow)
	{
		bonus += 5;
	}

	return bonus;
}

static inline int NewBotAI_GetAntiDarkPushBonus(
	int enemyDarkSide, int absorbAboutToEnd, int healthLead, float enemyDistance, float maxDistance)
{
	int bonus;

	if (!enemyDarkSide || !absorbAboutToEnd || healthLead <= 0 || enemyDistance > maxDistance)
	{
		return 0;
	}

	bonus = 65 + ((healthLead < 25) ? healthLead : 25);
	if (enemyDistance <= 160.0f)
	{
		bonus += 10;
	}

	return bonus;
}

static inline int NewBotAI_GetAntiDarkDrainBonus(
	int enemyDarkSide, int enemyCanHeal, int healthLead, int enemyDamaged)
{
	int bonus;

	if (!enemyDarkSide || !enemyCanHeal || healthLead <= 0)
	{
		return 0;
	}

	bonus = 60 + ((healthLead < 25) ? healthLead : 25);
	if (enemyDamaged)
	{
		bonus += 15;
	}

	return bonus;
}

static inline int NewBotAI_ShouldQueueLoginReminder(
	int duelsSeen, int startAtDuel, int repeatInterval, int lastPromptDuel)
{
	if (duelsSeen < startAtDuel || repeatInterval <= 0)
	{
		return 0;
	}

	if (lastPromptDuel >= duelsSeen)
	{
		return 0;
	}

	return ((duelsSeen - startAtDuel) % repeatInterval) == 0 ? 1 : 0;
}

static inline float NewBotAI_GetImmediateFlipkickYawTolerance(int immediateContact)
{
	return immediateContact ? 60.0f : 35.0f;
}

static inline int NewBotAI_ShouldAbortSpeedAttack(
	int beingGripped, int enemyGripActive, int enemyDrainActive,
	int ourForce, int forceLead, float enemyDistance, float maxDrainDistance)
{
	if (beingGripped)
	{
		return 1;
	}

	if (enemyGripActive && enemyDistance < 512.0f)
	{
		return 1;
	}

	if (enemyDrainActive &&
		(ourForce <= 35 || forceLead <= 0) &&
		enemyDistance < maxDrainDistance)
	{
		return 1;
	}

	return 0;
}

static const int NEWBOTAI_TUNING_SPEED_FINISHER_NO_ARMOR_HP_MAX = 30;
static const int NEWBOTAI_TUNING_SPEED_FINISHER_TOTAL_HP_AP_MAX = 50;
static const int NEWBOTAI_TUNING_SPEED_FINISHER_ARMORED_HP_MAX = 35;

static inline int NewBotAI_IsSpeedFinisherWindow(int enemyHealth, int enemyArmor)
{
	const int enemyTotalHealth = enemyHealth + enemyArmor;
	const int exposedNoArmorFinish =
		(enemyHealth <= NEWBOTAI_TUNING_SPEED_FINISHER_NO_ARMOR_HP_MAX && enemyArmor <= 0);
	const int lowPoolArmoredFinish =
		(enemyHealth <= NEWBOTAI_TUNING_SPEED_FINISHER_ARMORED_HP_MAX &&
		 enemyTotalHealth < NEWBOTAI_TUNING_SPEED_FINISHER_TOTAL_HP_AP_MAX);

	return (exposedNoArmorFinish || lowPoolArmoredFinish) ? 1 : 0;
}

static inline int NewBotAI_PassesSpeedAttackResourceLeadGate(
	int ourHealth, int ourArmor, int enemyHealth, int enemyArmor,
	float aggressionBias, int ourForce, int enemyForce)
{
	const int ourTotalHealth = ourHealth + ourArmor;
	const int enemyTotalHealth = enemyHealth + enemyArmor;
	const int healthLead = ourTotalHealth - enemyTotalHealth;
	const int forceLead = ourForce - enemyForce;

	if (ourTotalHealth <= 70 || aggressionBias < 0.35f)
	{
		return 0;
	}
	if (healthLead < 25 || forceLead < 15)
	{
		return 0;
	}

	return 1;
}

static inline float NewBotAI_GetViewAngleAxisFactor(float factor, int isYawAxis, int escapeYawOverrideActive)
{
	if (isYawAxis && escapeYawOverrideActive)
	{
		return 1.0f;
	}

	return factor;
}

static inline float NewBotAI_GetViewAngleAxisMaxChange(
	float defaultAxisMaxchange, float thinktime, int isYawAxis, int escapeYawOverrideActive)
{
	if (isYawAxis && escapeYawOverrideActive)
	{
		return NEWBOTAI_TUNING_ESCAPE_YAW_SPEED * thinktime;
	}

	return defaultAxisMaxchange;
}

// Drainlock policy: the "drain" half comes first. Before the enemy is actually below the
// free-pull threshold, a pullkick-drain window keeps choosing drain. Once the free-pull
// finisher is live, preserve the existing pull-vs-drain weight comparison so the chosen
// action still reflects the computed scores.
static inline newbotai_drainlock_force_choice_t NewBotAI_GetDrainlockForceChoice(
	newbotai_drainlock_force_context_t context)
{
	if (!context.drainlockAdvantage && !context.pullkickDrainWindow)
	{
		return NEWBOTAI_DRAINLOCK_FORCE_NONE;
	}

	// Pull whenever it matches or beats drain (jundon pulls while the enemy still has force
	// and saves drain for when they are low): equal weights resolve to pull.
	if (context.pullWeight > context.minWeight &&
		context.pullWeight >= context.drainWeight)
	{
		return NEWBOTAI_DRAINLOCK_FORCE_PULL;
	}

	if ((context.drainlockAdvantage || context.pullkickDrainWindow) &&
		context.drainWeight > context.minWeight)
	{
		return NEWBOTAI_DRAINLOCK_FORCE_DRAIN;
	}

	return NEWBOTAI_DRAINLOCK_FORCE_NONE;
}

static inline int NewBotAI_ShouldBlockOrthogonalSaberSpecialInput(
	int upmove, int rightmove, int hasForwardMove, int isGrounded, int saberBusy, int attackPressed)
{
	if (upmove <= 0 || rightmove == 0 || hasForwardMove)
	{
		return 0;
	}

	if (!isGrounded || saberBusy || !attackPressed)
	{
		return 0;
	}

	return 1;
}

static inline int NewBotAI_IsJumpAttackSuppressionWindowActive(
	int currentTime, int jumpEventTime, int windowMs)
{
	if (jumpEventTime <= 0 || windowMs < 0)
	{
		return 0;
	}

	return (currentTime >= jumpEventTime &&
		currentTime <= jumpEventTime + windowMs) ? 1 : 0;
}

static inline void NewBotAI_ApplyJumpAttackSuppression(
	int suppressionActive, int *doAttack, int *doAltAttack)
{
	if (!suppressionActive)
	{
		return;
	}

	if (doAttack)
	{
		*doAttack = 0;
	}
	if (doAltAttack)
	{
		*doAltAttack = 0;
	}
}

static inline int NewBotAI_GetContextualStrafeFrequency(
	int baseFrequency, int conservingForce, int saberWeapon, int attacking, int nonSpeedForceActive)
{
	int frequency = baseFrequency;

	if (frequency < 0)
	{
		frequency = 0;
	}
	else if (frequency > 100)
	{
		frequency = 100;
	}

	if (conservingForce)
	{
		frequency += 30;
	}

	if (saberWeapon)
	{
		frequency += 10;
	}
	else
	{
		frequency -= 20;
	}

	if (attacking)
	{
		frequency -= 15;
	}

	if (nonSpeedForceActive)
	{
		frequency -= 30;
	}

	if (frequency < 0)
	{
		frequency = 0;
	}
	else if (frequency > 100)
	{
		frequency = 100;
	}

	return frequency;
}

static inline int NewBotAI_FreeStrafeInputAllowed(int hasSide, int defending,
	int attacking, int forcedMovement, int queuedMovement)
{
	return hasSide && !defending && !attacking && !forcedMovement && !queuedMovement;
}

static inline int NewBotAI_RouteRetreatPushInRange(float distance, int powerLevel)
{
	static const float radius[] = { 0.0f, 384.0f, 448.0f, 512.0f };
	return isfinite(distance) && distance >= 0.0f && powerLevel >= 1 &&
		powerLevel <= 3 && distance < radius[powerLevel] && distance <= 512.0f;
}

static inline int NewBotAI_RetreatPushTakeoff(int airborne, int airSince, int now,
	int healthLead, int forceLead)
{
	return airborne && airSince > 0 && now >= airSince && now - airSince <= 500 &&
		!(healthLead >= 20 && forceLead >= 0);
}

static inline float NewBotAI_FreeStrafeYawOffset(int side, int mode, float aggression)
{
	float lean;
	if (!side || !mode || !isfinite(aggression))
		return 0.0f;
	if (aggression < -1.0f) aggression = -1.0f;
	if (aggression > 1.0f) aggression = 1.0f;
	lean = 12.0f + (mode > 0 ? aggression : -aggression) * 6.0f;
	return (side > 0 ? 1.0f : -1.0f) * (mode > 0 ? lean : -lean);
}

static inline int NewBotAI_ShouldSkipPullForNaturalFlipkick(
	int pullUsable, int pullkickOpportunity, int canAttemptFlipkick, int flipkickSetupReady,
	float enemyDistance, float timeToRangeMs)
{
	if (!pullUsable || !pullkickOpportunity || !canAttemptFlipkick)
	{
		return 0;
	}

	if (flipkickSetupReady)
	{
		return 1;
	}

	if (enemyDistance <= 220.0f &&
		timeToRangeMs >= 0.0f &&
		timeToRangeMs <= 350.0f)
	{
		return 1;
	}

	return 0;
}

static inline int NewBotAI_GetDuelRequestCooldownMs(
	int defaultCooldownMs, int botVsBotCooldownMs, int extendedModeEnabled,
	int challengerIsBot, int targetIsBot)
{
	if (defaultCooldownMs < 1000)
	{
		defaultCooldownMs = 1000;
	}
	if (botVsBotCooldownMs < 1000)
	{
		botVsBotCooldownMs = 1000;
	}

	if (extendedModeEnabled && challengerIsBot && targetIsBot)
	{
		return botVsBotCooldownMs;
	}

	return defaultCooldownMs;
}

static inline int NewBotAI_ShouldIgnoreBotSaberLoss(int isBot, int noSaberDropEnabled)
{
	return (isBot && noSaberDropEnabled) ? 1 : 0;
}

static inline int NewBotAI_ShouldApplyFanWobble(
	int fanActive, int attackHeld, int elapsedMs, int delayMs,
	float yawAmplitude, float pitchAmplitude, float speed)
{
	if (!fanActive || !attackHeld)
	{
		return 0;
	}

	if (elapsedMs < delayMs)
	{
		return 0;
	}

	if (speed <= 0.0f || (yawAmplitude <= 0.0f && pitchAmplitude <= 0.0f))
	{
		return 0;
	}

	return 1;
}

static inline void NewBotAI_GetFanWobbleOffsets(
	float elapsedMsAfterDelay, float yawAmplitude, float pitchAmplitude, float speed,
	float *yawOffset, float *pitchOffset)
{
	float phase = (elapsedMsAfterDelay * 0.001f) * speed * 6.28318530718f;

	if (yawOffset)
	{
		*yawOffset = (yawAmplitude > 0.0f) ? cosf(phase) * yawAmplitude : 0.0f;
	}

	if (pitchOffset)
	{
		*pitchOffset = (pitchAmplitude > 0.0f) ? -sinf(phase) * pitchAmplitude : 0.0f;
	}
}

static inline void NewBotAI_GetSaberActiveWiggle(newbotai_saber_yaw_phase_t phase,
	int elapsedMs, int delayMs, float yawAmplitude, float pitchAmplitude, float speed,
	float *yaw, float *pitch)
{
	*yaw = *pitch = 0.0f;
	if (phase != NEWBOTAI_SABER_YAW_ACTIVE || elapsedMs < delayMs || speed <= 0.0f)
		return;
	if (yawAmplitude < 0.0f) yawAmplitude = 0.0f;
	if (yawAmplitude > 8.0f) yawAmplitude = 8.0f;
	if (pitchAmplitude < 0.0f) pitchAmplitude = 0.0f;
	if (pitchAmplitude > 4.0f) pitchAmplitude = 4.0f;
	if (speed > 20.0f) speed = 20.0f;
	NewBotAI_GetFanWobbleOffsets((float)(elapsedMs - delayMs),
		yawAmplitude, pitchAmplitude, speed, yaw, pitch);
}

static inline void NewBotAI_GetSaberAnimationWiggle(newbotai_saber_yaw_phase_t phase,
	float progress, int attackIndex, int elapsedMs, int delayMs,
	float yawAmplitude, float pitchAmplitude, float speed, float *yaw, float *pitch)
{
	float envelope, angle;
	*yaw = *pitch = 0.0f;
	if (phase != NEWBOTAI_SABER_YAW_ACTIVE || attackIndex < 0 || attackIndex >= 7 ||
		progress <= 0.15f || progress >= 0.8f || elapsedMs <= delayMs || speed <= 0.0f)
		return;
	envelope = sinf((progress - 0.15f) / 0.65f * 3.14159265359f);
	/* Fade from zero at the delay boundary as well as at both animation edges.
	 * This is an experimental oscillation, not inferred from net yaw_sweep. */
	if (elapsedMs - delayMs < 100)
		envelope *= (elapsedMs - delayMs) / 100.0f;
	NewBotAI_GetSaberActiveWiggle(phase, elapsedMs, delayMs,
		yawAmplitude, pitchAmplitude, speed, yaw, pitch);
	if (speed > 20.0f) speed = 20.0f;
	angle = (elapsedMs - delayMs) * 0.001f * speed * 6.28318530718f;
	if (yawAmplitude < 0.0f) yawAmplitude = 0.0f;
	if (yawAmplitude > 8.0f) yawAmplitude = 8.0f;
	*yaw = yawAmplitude * sinf(angle) * envelope;
	*pitch *= envelope;
	if (attackIndex == 6)
		*yaw *= 0.35f;
	else if (attackIndex == 1 || attackIndex == 4)
		*pitch *= 0.5f;
	else
	{
		*yaw *= 0.7f;
		*pitch *= 0.7f;
	}
}

static inline int NewBotAI_ShouldForceImmediateSaberThrowHop(
	float timeToImpactMs, float forwardDist, int isReturning, float skill)
{
	if (timeToImpactMs <= 60.0f ||
		forwardDist <= (isReturning ? 12.0f : 18.0f))
	{
		return 1;
	}

	if (skill >= 6.0f &&
		(timeToImpactMs <= 80.0f ||
		 forwardDist <= (isReturning ? 16.0f : 24.0f)))
	{
		return 1;
	}

	return 0;
}

/* ------------------------------------------------------------------------------------
 * Dueltracks2 data-driven tuning (fan chain, footing, dodges, combos, reactions).
 * ------------------------------------------------------------------------------------ */

// Fan chain (sessions 34-48): human L2R/R2L chains link on the frame the previous swing
// ends (no dwell), sweep 100-160 degrees per ~300ms swing, and keep running while hits land.
#define NEWBOTAI_FAN_SWEEP_SWING_MS 300
#define NEWBOTAI_FAN_SWEEP_MAX_HALF_ARC 80.0f
#define NEWBOTAI_FAN_SWEEP_FULL_RANGE 110.0f
#define NEWBOTAI_FAN_SWEEP_FADE_RANGE 200.0f
#define NEWBOTAI_FAN_CHAIN_BASE_MS 3000
#define NEWBOTAI_FAN_CHAIN_EXTENDED_MS 6000
#define NEWBOTAI_FAN_CHAIN_HIT_WINDOW_MS 700
#define NEWBOTAI_FAN_LINK_SKILL 7.0f

// Gap between fan swings: zero at skill 7+, otherwise the configured dwell shrunk by skill
// and by fan bias (a bot told to fan hard also links faster).
static inline int NewBotAI_GetFanDwellMs(int baseDwellMs, float skill, float fanBiasPercent)
{
	float scale;

	if (baseDwellMs <= 0 || skill >= NEWBOTAI_FAN_LINK_SKILL)
		return 0;
	if (skill < 1.0f)
		skill = 1.0f;
	if (fanBiasPercent < 0.0f)
		fanBiasPercent = 0.0f;
	else if (fanBiasPercent > 100.0f)
		fanBiasPercent = 100.0f;
	scale = (NEWBOTAI_FAN_LINK_SKILL - skill) / (NEWBOTAI_FAN_LINK_SKILL - 1.0f);
	scale *= 1.0f - 0.5f * (fanBiasPercent / 100.0f);
	return (int)((float)baseDwellMs * scale);
}

// Half of the yaw arc swept during one horizontal swing. High-skill bots approach the human
// 55-80 degree half arc; the arc fades with range so the aim stays on a distant target.
static inline float NewBotAI_GetFanSweepHalfArc(float skill, float fanBiasPercent, float enemyDistance2D)
{
	float skillT;
	float arc;

	if (skill < 1.0f)
		skill = 1.0f;
	skillT = (skill - 1.0f) / (NEWBOTAI_FAN_LINK_SKILL - 1.0f);
	if (skillT > 1.0f)
		skillT = 1.0f;
	if (fanBiasPercent < 0.0f)
		fanBiasPercent = 0.0f;
	else if (fanBiasPercent > 100.0f)
		fanBiasPercent = 100.0f;
	arc = 20.0f + 50.0f * skillT + 10.0f * (fanBiasPercent / 100.0f);
	if (enemyDistance2D > NEWBOTAI_FAN_SWEEP_FULL_RANGE)
	{
		float fade = 1.0f - 0.5f * (enemyDistance2D - NEWBOTAI_FAN_SWEEP_FULL_RANGE) /
			(NEWBOTAI_FAN_SWEEP_FADE_RANGE - NEWBOTAI_FAN_SWEEP_FULL_RANGE);
		if (fade < 0.5f)
			fade = 0.5f;
		arc *= fade;
	}
	return (arc > NEWBOTAI_FAN_SWEEP_MAX_HALF_ARC) ? NEWBOTAI_FAN_SWEEP_MAX_HALF_ARC : arc;
}

// Absolute yaw offset from the enemy direction during a horizontal swing. sweepDir follows
// BG_SaberHorizontalSweepDir (L2R = +1 turns right / yaw decreasing). The swing starts on
// the far side (+halfArc for L2R), crosses the target mid-swing (when hits land, 150ms in)
// and ends on the other side, matching the human yaw sweep.
static inline float NewBotAI_GetFanSweepOffset(float halfArc, int sweepDir, int elapsedMs, int swingMs)
{
	float progress;

	if (!sweepDir || halfArc <= 0.0f || swingMs <= 0)
		return 0.0f;
	progress = (float)elapsedMs / (float)swingMs;
	if (progress < 0.0f)
		progress = 0.0f;
	else if (progress > 1.0f)
		progress = 1.0f;
	return (float)sweepDir * halfArc * (1.0f - 2.0f * progress);
}

// Chains end at the base 3 seconds unless the last hit landed within the hit window, in
// which case they may run on up to the extended cap.
static inline int NewBotAI_FanChainMayContinue(int chainElapsedMs, int msSinceLastHit)
{
	if (chainElapsedMs <= NEWBOTAI_FAN_CHAIN_BASE_MS)
		return 1;
	if (chainElapsedMs > NEWBOTAI_FAN_CHAIN_EXTENDED_MS)
		return 0;
	return (msSinceLastHit >= 0 && msSinceLastHit <= NEWBOTAI_FAN_CHAIN_HIT_WINDOW_MS) ? 1 : 0;
}

// A fan chain that is still landing hits links straight into the next swing and keeps
// driving forward instead of resetting to a dwell.
static inline int NewBotAI_FanChainIsLanding(int msSinceLastHit)
{
	return (msSinceLastHit >= 0 && msSinceLastHit <= NEWBOTAI_FAN_CHAIN_HIT_WINDOW_MS) ? 1 : 0;
}

static inline int NewBotAI_GetFanLinkDwellMs(int dwellMs, int msSinceLastHit)
{
	return NewBotAI_FanChainIsLanding(msSinceLastHit) ? 0 : dwellMs;
}

// Saber-only planner sweep: humans swept ~60-70 degrees per swing at 200-450 deg/s
// (dueltracks2 1c34db989), starting ~20 degrees off the target on the swing's starting
// side. Amplitude is half the swept arc and scales with skill and fan bias.
#define NEWBOTAI_SABER_SWEEP_MIN_HALF_ARC 25.0f
#define NEWBOTAI_SABER_SWEEP_MAX_HALF_ARC 35.0f
#define NEWBOTAI_SABER_SWEEP_MIN_RATE 200.0f
#define NEWBOTAI_SABER_SWEEP_MAX_RATE 450.0f
#define NEWBOTAI_SABER_SWING_START_OFFSET 20.0f

static inline float NewBotAI_GetSaberSweepScale(float skill, float fanBiasPercent)
{
	float skillT;

	if (skill < 1.0f)
		skill = 1.0f;
	skillT = (skill - 1.0f) / (NEWBOTAI_FAN_LINK_SKILL - 1.0f);
	if (skillT > 1.0f)
		skillT = 1.0f;
	if (fanBiasPercent < 0.0f)
		fanBiasPercent = 0.0f;
	else if (fanBiasPercent > 100.0f)
		fanBiasPercent = 100.0f;
	return skillT * (0.5f + 0.5f * fanBiasPercent / 100.0f);
}

static inline float NewBotAI_GetSaberSweepAmplitude(float skill, float fanBiasPercent)
{
	return NEWBOTAI_SABER_SWEEP_MIN_HALF_ARC + (NEWBOTAI_SABER_SWEEP_MAX_HALF_ARC -
		NEWBOTAI_SABER_SWEEP_MIN_HALF_ARC) * NewBotAI_GetSaberSweepScale(skill, fanBiasPercent);
}

static inline float NewBotAI_GetSaberSweepRateScaled(float skill, float fanBiasPercent)
{
	return NEWBOTAI_SABER_SWEEP_MIN_RATE + (NEWBOTAI_SABER_SWEEP_MAX_RATE -
		NEWBOTAI_SABER_SWEEP_MIN_RATE) * NewBotAI_GetSaberSweepScale(skill, fanBiasPercent);
}

// Rate needed to cover the full arc in one swing, kept inside the human envelope.
static inline float NewBotAI_GetSaberSweepRate(float amplitude)
{
	const float rate = amplitude * 2.0f * 1000.0f / (float)NEWBOTAI_FAN_SWEEP_SWING_MS;
	return (rate < NEWBOTAI_SABER_SWEEP_MIN_RATE) ? NEWBOTAI_SABER_SWEEP_MIN_RATE :
		(rate > NEWBOTAI_SABER_SWEEP_MAX_RATE) ? NEWBOTAI_SABER_SWEEP_MAX_RATE : rate;
}

// Approaching without attacking, humans held aim ~13 degrees off the target (bots ~8).
#define NEWBOTAI_APPROACH_AIM_MIN_OFFSET 10.0f
#define NEWBOTAI_APPROACH_AIM_MAX_OFFSET 15.0f
#define NEWBOTAI_APPROACH_AIM_MIN_RANGE 60.0f
#define NEWBOTAI_APPROACH_AIM_MAX_RANGE 400.0f

static inline float NewBotAI_GetApproachAimOffset(float skill, float enemyDistance2D, int side)
{
	float skillT;

	if (!side || enemyDistance2D <= NEWBOTAI_APPROACH_AIM_MIN_RANGE ||
		enemyDistance2D > NEWBOTAI_APPROACH_AIM_MAX_RANGE)
		return 0.0f;
	if (skill < 1.0f)
		skill = 1.0f;
	skillT = (skill - 1.0f) / 9.0f;
	if (skillT > 1.0f)
		skillT = 1.0f;
	return (side < 0 ? -1.0f : 1.0f) * (NEWBOTAI_APPROACH_AIM_MIN_OFFSET +
		(NEWBOTAI_APPROACH_AIM_MAX_OFFSET - NEWBOTAI_APPROACH_AIM_MIN_OFFSET) * skillT);
}

static inline float NewBotAI_GetDuelApproachAimOffset(int duelInProgress, float skill,
	float enemyDistance2D, int side)
{
	return duelInProgress ? NewBotAI_GetApproachAimOffset(skill, enemyDistance2D, side) : 0.0f;
}

// Yaw offset from the target: prepare ~20 degrees off on the starting side, then sweep the
// full 2*amplitude arc across the target during the active part of the swing.
static inline float NewBotAI_SaberYawOffsetScaled(newbotai_saber_yaw_phase_t phase,
	float progress, int actualDirection, int desiredDirection, int sweep, float amplitude)
{
	const float start = (amplitude < NEWBOTAI_SABER_SWING_START_OFFSET) ?
		amplitude : NEWBOTAI_SABER_SWING_START_OFFSET;
	if (!sweep || phase == NEWBOTAI_SABER_YAW_RECOVER)
		return 0.0f;
	if (phase == NEWBOTAI_SABER_YAW_NEXT)
		return desiredDirection * start;
	if (phase == NEWBOTAI_SABER_YAW_PREPARE)
		return (actualDirection ? actualDirection : desiredDirection) * start;
	progress = (progress - 0.15f) / 0.65f;
	if (progress < 0.0f) progress = 0.0f;
	if (progress > 1.0f) progress = 1.0f;
	return actualDirection * (start - 2.0f * amplitude * progress);
}

static inline float NewBotAI_SaberStartYawOffset(int stance, int direction)
{
	float degrees;
	if (!direction || (stance != 2 && stance != 3))
		return 0.0f;
	degrees = stance == 3 ? (direction > 0 ? 15.0f : 12.0f) :
		(direction > 0 ? 12.0f : 8.0f);
	return direction > 0 ? degrees : -degrees;
}

// Grounded human horizontal yaw profiles cross the target late in L2R, rather than
// converging to center. Red uses a smaller arc; staffs/duals retain their wider sweep.
#define NEWBOTAI_SABER_HUMAN_YAW_POINTS 5
#define NEWBOTAI_SABER_HUMAN_YAW_STEP_MS 66
#define NEWBOTAI_SABER_LAG_CORRECTION_MAX 30.0f

static inline int NewBotAI_SaberUsesHumanYawProfile(int stance)
{
	return stance >= 1 && stance <= 3; // SS_FAST, SS_MEDIUM, SS_STRONG
}

static inline float NewBotAI_SaberHumanYawProfile(int actualDirection, int stance, int elapsedMs)
{
	static const float r2l[NEWBOTAI_SABER_HUMAN_YAW_POINTS] = { 0.0f, 10.0f, 17.0f, 20.0f, 15.0f };
	static const float l2r[NEWBOTAI_SABER_HUMAN_YAW_POINTS] = { -2.0f, -5.0f, -6.0f, -0.5f, 9.0f };
	const float *curve;
	float scale, t, a, b;
	int i;

	if (!actualDirection || !NewBotAI_SaberUsesHumanYawProfile(stance))
		return 0.0f;
	curve = actualDirection < 0 ? r2l : l2r;
	scale = stance == 3 ? 0.3f : 1.0f;
	if (elapsedMs <= 0)
		return curve[0] * scale;
	i = elapsedMs / NEWBOTAI_SABER_HUMAN_YAW_STEP_MS;
	if (i >= NEWBOTAI_SABER_HUMAN_YAW_POINTS - 1)
		return curve[NEWBOTAI_SABER_HUMAN_YAW_POINTS - 1] * scale;
	t = (float)(elapsedMs - i * NEWBOTAI_SABER_HUMAN_YAW_STEP_MS) / NEWBOTAI_SABER_HUMAN_YAW_STEP_MS;
	a = curve[i];
	b = curve[i + 1];
	return (a + (b - a) * t) * scale;
}

// Offset to add to the (lagging) view yaw so the final yaw lands on enemyYaw + profileOffset.
// lagError is view yaw minus the enemy direction (degrees, -180..180).
static inline float NewBotAI_SaberLagCorrectedOffset(float profileOffset, float lagError)
{
	float correction = -lagError;
	if (correction > NEWBOTAI_SABER_LAG_CORRECTION_MAX) correction = NEWBOTAI_SABER_LAG_CORRECTION_MAX;
	if (correction < -NEWBOTAI_SABER_LAG_CORRECTION_MAX) correction = -NEWBOTAI_SABER_LAG_CORRECTION_MAX;
	return profileOffset + correction;
}

static inline float NewBotAI_SaberStepYawOffsetScaled(float current, float target, int elapsedMs,
	float amplitude, float rate)
{
	float delta;
	float step;

	// The active sweep ends 2*amplitude - start past the target.
	if (target > 2.0f * amplitude) target = 2.0f * amplitude;
	if (target < -2.0f * amplitude) target = -2.0f * amplitude;
	if (elapsedMs < 0) elapsedMs = 0;
	step = rate * (float)elapsedMs / 1000.0f;
	delta = target - current;
	if (delta > step) delta = step;
	if (delta < -step) delta = -step;
	return current + delta;
}

// Footing (dueltracks3: human hits start at a median 71u predicted range, p25-75 50-99u,
// while closing at +170-250u/s; failed human swings started from 120-140u closing ~+30u/s):
// start when the predicted distance ~150ms in is inside reach, or inside 70-100u while
// closing faster than ~150u/s. Beyond ~130u keep stepping in (bait) rather than swing, and
// never swing while backing away from 100u+.
#define NEWBOTAI_SWING_PEAK_LEAD_MS 150
#define NEWBOTAI_SWING_PEAK_RANGE 70.0f
#define NEWBOTAI_SWING_PEAK_RANGE_STAFF 70.0f
#define NEWBOTAI_SWING_LINK_RANGE 85.0f
#define NEWBOTAI_SWING_STEP_IN_RANGE 85.0f
#define NEWBOTAI_SWING_BACKING_BLOCK_RANGE 100.0f
#define NEWBOTAI_SWING_BACKING_SPEED 40.0f
#define NEWBOTAI_SWING_START_WINDOW_MAX 100.0f
#define NEWBOTAI_SWING_START_CLOSING_SPEED 150.0f
#define NEWBOTAI_SWING_BAIT_RANGE 130.0f

typedef enum
{
	NEWBOTAI_SWING_FOOTING_START = 0,
	NEWBOTAI_SWING_FOOTING_STEP_IN,
	NEWBOTAI_SWING_FOOTING_HOLD
} newbotai_swing_footing_t;

// 2D distance after leadMs given the 2D offset to the enemy and the relative velocity
// (enemy velocity minus ours).
static inline float NewBotAI_PredictRange2D(float dx, float dy, float relVx, float relVy, int leadMs)
{
	const float t = (float)leadMs / 1000.0f;
	const float px = dx + relVx * t;
	const float py = dy + relVy * t;
	return sqrtf(px * px + py * py);
}

// Fresh (non-linked) swing start window: inside the peak range always, 70-100u only while
// closing faster than NEWBOTAI_SWING_START_CLOSING_SPEED, never from beyond ~130u.
static inline int NewBotAI_SwingStartWindowAllows(float currentRange, float predictedRange,
	float radialSpeed, float peakRange)
{
	if (currentRange > NEWBOTAI_SWING_BAIT_RANGE)
		return 0;
	if (predictedRange <= peakRange)
		return 1;
	return (predictedRange <= NEWBOTAI_SWING_START_WINDOW_MAX &&
		radialSpeed >= NEWBOTAI_SWING_START_CLOSING_SPEED) ? 1 : 0;
}

// radialSpeed > 0 means we are closing on the enemy. linkedSwing relaxes the peak range for
// a chain continuation that is already committed.
static inline newbotai_swing_footing_t NewBotAI_GetSwingFooting(float currentRange, float predictedRange,
	float radialSpeed, int linkedSwing, int staff)
{
	const float peakRange = linkedSwing ? NEWBOTAI_SWING_LINK_RANGE :
		(staff ? NEWBOTAI_SWING_PEAK_RANGE_STAFF : NEWBOTAI_SWING_PEAK_RANGE);

	if (currentRange >= NEWBOTAI_SWING_BACKING_BLOCK_RANGE && radialSpeed < -NEWBOTAI_SWING_BACKING_SPEED)
		return NEWBOTAI_SWING_FOOTING_HOLD;
	if (linkedSwing)
		return predictedRange <= peakRange ? NEWBOTAI_SWING_FOOTING_START : NEWBOTAI_SWING_FOOTING_STEP_IN;
	// Otherwise keep stepping in (the caller adds forward input) until the window opens.
	return NewBotAI_SwingStartWindowAllows(currentRange, predictedRange, radialSpeed, peakRange) ?
		NEWBOTAI_SWING_FOOTING_START : NEWBOTAI_SWING_FOOTING_STEP_IN;
}

// Fresh swing starts (ATTACK/STAND_SWING/STEP_IN) follow the human start window when the
// closing speed is known: inside 70u, or 70-100u while closing >150u/s, never beyond 130u.
// Chains, counters and deliberate mistakes keep their own range limits.
// Saber-only dueltracks (release data, own swing start minus the opponent's previous swing
// start, 48-96u): bots starting 0-350ms after the enemy swing hit 16-35% but were hurt
// 32-50%; starting 400-700ms in hit 19-24% and were hurt 3-7%. Inside 48u the trade still
// happens anyway, so only fresh starts from beyond that range wait for the punish window.
#define NEWBOTAI_SABER_ENEMY_SWING_HOLD_MS 350
#define NEWBOTAI_SABER_ENEMY_SWING_HOLD_MIN_RANGE 48.0f

static inline int NewBotAI_SaberEnemySwingTimingBlocksStart(int msSinceEnemySwingStart, float range)
{
	if (msSinceEnemySwingStart < 0 || msSinceEnemySwingStart >= NEWBOTAI_SABER_ENEMY_SWING_HOLD_MS)
		return 0;
	return range > NEWBOTAI_SABER_ENEMY_SWING_HOLD_MIN_RANGE ? 1 : 0;
}

// Post-swing recovery (saber-only release data, footing 250ms after the swing ended, hurt
// within 900ms): with the opponent swinging, straight back was hurt 23.7%, back-diagonal
// 10.5%, sideways 4%; with the opponent idle, a forward-diagonal re-entry landed the next hit
// 34% (hurt 6.5%). Recover sideways/back-diagonal from a swing, re-enter diagonally otherwise.
static inline int NewBotAI_SaberRecoveryForward(int enemySwinging)
{
	return enemySwinging ? -1 : 1;
}

static inline int NewBotAI_SaberFreshSwingWindowAllows(newbotai_saber_tactic_context_t context,
	newbotai_saber_tactic_t tactic)
{
	if (context.enemyVulnerable)
		return 1;
	if (context.enemySwingTimingKnown &&
		(tactic == NEWBOTAI_SABER_TACTIC_ATTACK || tactic == NEWBOTAI_SABER_TACTIC_STAND_SWING ||
		 tactic == NEWBOTAI_SABER_TACTIC_STEP_IN) &&
		NewBotAI_SaberEnemySwingTimingBlocksStart(context.msSinceEnemySwingStart,
			context.closingKnown ? context.currentDistance : context.enemyDistance))
		return 0;
	if (!context.closingKnown)
		return 1;
	switch (tactic)
	{
	case NEWBOTAI_SABER_TACTIC_ATTACK:
	case NEWBOTAI_SABER_TACTIC_STAND_SWING:
	case NEWBOTAI_SABER_TACTIC_STEP_IN:
		return NewBotAI_SwingStartWindowAllows(context.currentDistance, context.enemyDistance,
			context.closingSpeed, NEWBOTAI_SWING_PEAK_RANGE);
	default:
		return 1;
	}
}

// Dodging an enemy swing that starts within 130u: stationary/backpedal defenders were hit
// 28-36%, a fast lateral strafe 7-9%, airborne 3-5%. Backpedal is a low-skill mistake only.
#define NEWBOTAI_SWING_DODGE_RANGE 130.0f

typedef enum
{
	NEWBOTAI_SWING_DODGE_NONE = 0,
	NEWBOTAI_SWING_DODGE_LATERAL,
	NEWBOTAI_SWING_DODGE_JUMP,
	NEWBOTAI_SWING_DODGE_BACKPEDAL,
	NEWBOTAI_SWING_DODGE_ADVANCE	// step into the enemy swing (see NewBotAI_EnemySwingAdvances)
} newbotai_swing_dodge_t;

static inline newbotai_swing_dodge_t NewBotAI_GetSwingDodgeChoice(float enemyDistance2D, int grounded,
	int canJump, int mistakeChance, int mistakeRoll, int styleRoll)
{
	if (enemyDistance2D > NEWBOTAI_SWING_DODGE_RANGE)
		return NEWBOTAI_SWING_DODGE_NONE;
	if (mistakeChance > 0 && mistakeRoll > 0 && mistakeRoll <= mistakeChance)
		return NEWBOTAI_SWING_DODGE_BACKPEDAL;
	if (grounded && canJump && styleRoll > 0 && styleRoll <= 25)
		return NEWBOTAI_SWING_DODGE_JUMP;
	return NEWBOTAI_SWING_DODGE_LATERAL;
}

// Airborne swings hit 8% vs 17% grounded and bots landed 0 of 29: only allow jump attacks
// into a knocked-down/recovering enemy, or as a low-skill mistake.
static inline int NewBotAI_AllowAirborneSwingStart(int enemyKnockedOrRecovering, int mistakeChance, int roll)
{
	if (enemyKnockedOrRecovering)
		return 1;
	return (mistakeChance > 0 && roll > 0 && roll <= mistakeChance) ? 1 : 0;
}

enum {
	NEWBOTAI_TARGET_DEFAULT = -1,
	NEWBOTAI_TARGET_HUMANS_ONLY = -2,
	NEWBOTAI_TARGET_PREFER_HUMANS = -3,
	NEWBOTAI_TARGET_PREFER_HUMANS_DUEL = -4,
	NEWBOTAI_TARGET_PREFER_HUMANS_SABER_DUEL = -5
};

static inline int NewBotAI_TargetMode(int mode)
{
	return mode < NEWBOTAI_TARGET_PREFER_HUMANS_SABER_DUEL ?
		NEWBOTAI_TARGET_HUMANS_ONLY : mode;
}

static inline int NewBotAI_TargetModeDuelOnly(int mode)
{
	return mode == NEWBOTAI_TARGET_PREFER_HUMANS_DUEL ||
		mode == NEWBOTAI_TARGET_PREFER_HUMANS_SABER_DUEL;
}

static inline int NewBotAI_DuelStyleTarget(int currentStyle, int enemyStyle,
	int enemyComboEnding)
{
	/* Base styles are blue=1, yellow=2, red=3. */
	if (enemyStyle == 2)
		return enemyComboEnding ? 1 : 3;
	if (enemyStyle == 3)
		return enemyComboEnding ? 1 : 2;
	if (enemyStyle == 1)
		return 2;
	return currentStyle;
}

/* Motionless bots respawn after a minute on bot-only (soak) servers, but get
 * fifteen minutes while humans are on so waiting or idling bots stay put. */
#define BOTNAV_STUCK_RECOVERY_SOLO_MS 60000
#define BOTNAV_STUCK_RECOVERY_HUMANS_MS 900000

static inline int BotNav_StuckBotRecoveryDue(int now, int since, float distance, int humansPresent)
{
	const int limit = humansPresent ? BOTNAV_STUCK_RECOVERY_HUMANS_MS : BOTNAV_STUCK_RECOVERY_SOLO_MS;

	return since > 0 && now >= since && now - since >= limit && distance <= 32.0f;
}

static inline int NewBotAI_UnattendedSaberSoak(int soak, int mode, int humanConnected)
{
	return soak && mode == NEWBOTAI_TARGET_PREFER_HUMANS_SABER_DUEL && !humanConnected;
}

static inline int NewBotAI_DuelRequestCooldownBlocked(int now, int until,
	int unattendedSaberSoak, int targetIsBot, int normalCooldownMs)
{
	if (unattendedSaberSoak && targetIsBot && until - now > normalCooldownMs)
		return 0;
	return until > now;
}

static inline int NewBotAI_DuelBlacklistBlocks(int blacklistActive,
	int unattendedSaberSoak, int targetIsBot)
{
	return blacklistActive && !(unattendedSaberSoak && targetIsBot);
}

static inline int NewBotAI_RecentDuelAttempt(int target, int attemptTarget, int now, int attemptTime)
{
	return target > 0 && target == attemptTarget && now >= attemptTime &&
		now - attemptTime <= 5000;
}

static inline int NewBotAI_MutualOfferBlocksAcceptance(int ownTarget, int challenger,
	int ownUntil, int now)
{
	return ownTarget == challenger && ownUntil >= now;
}

static inline int NewBotAI_IncomingDuelOfferValid(int target, int bot, int offerTime,
	int now, int challengerDueling, int challengerIsBot, int modeAllowsBots,
	int offerType, int modeType)
{
	return !challengerDueling && target == bot && offerTime > 0 &&
		offerTime + 2000 >= now &&
		(!challengerIsBot || (modeAllowsBots && offerType == modeType));
}

static inline int NewBotAI_DuelOfferHoldValid(int now, int holdUntil,
	int ownTarget, int offerTarget, int offerTime, int health, int holdHealth,
	int damageCancel)
{
	return holdUntil > now && ownTarget == offerTarget && offerTime > 0 &&
		offerTime + 2000 >= now && health > holdHealth - damageCancel;
}

static inline int NewBotAI_CombatDebugFollower(int connected, int spectator,
	int following, int followFlag, int target, int bot)
{
	return connected && spectator && following && followFlag && target == bot;
}

/* Suppress hazards; return 2 when the next decision should summarize them. */
static inline int NewBotAI_CombatDebugHazard(int hazard, int now,
	int *active, int *start, int *last, int *repeats)
{
	int summary;

	if (*active && now < *start)
		*active = 0;
	if (hazard)
	{
		if (!*active)
		{
			*active = 1;
			*start = now;
			*repeats = 0;
		}
		*last = now;
		++*repeats;
		return 0;
	}
	summary = *active;
	*active = 0;
	return summary ? 2 : 1;
}

static inline int NewBotAI_DuelPreparationReady(int elapsed, float yawError, float pitchError)
{
	return elapsed >= 100 && fabsf(yawError) < 5.0f && fabsf(pitchError) < 5.0f;
}

static inline int NewBotAI_PPKChance(float pkBias, int antiDrain, int finisher)
{
	int chance;
	if (!antiDrain && !finisher) return 0;
	if (pkBias < 0.0f) pkBias = 0.0f;
	if (pkBias > 100.0f) pkBias = 100.0f;
	chance = 5 + (int)(pkBias * 0.2f) + (antiDrain ? 5 : 0) + (finisher ? 10 : 0);
	if (chance < 0) return 0;
	if (chance > 45) return 45;
	return chance;
}

static inline int NewBotAI_LightPPKChance(int chance, int lightVsDark,
	int airborne, int absorbActive, float pkBias)
{
	int baseline;
	if (!lightVsDark)
		return chance;
	if (pkBias < 0.0f) pkBias = 0.0f;
	if (pkBias > 100.0f) pkBias = 100.0f;
	baseline = 35 + (int)(pkBias * 0.2f) + (airborne ? 15 : 0) +
		(absorbActive ? 15 : 0);
	return chance > baseline ? chance : baseline;
}

static inline int NewBotAI_PPKAirborneAllowed(int lightVsDark, int airborne,
	float verticalSpeed, float msToGround)
{
	return !airborne || lightVsDark || (verticalSpeed < 0.0f &&
		msToGround >= 0.0f && msToGround <= 800.0f);
}

static inline int NewBotAI_PPKCastConfirmed(int oldCooldown, int cooldown,
	int pullCooldown, int pull)
{
	return cooldown > oldCooldown && (pull ? pullCooldown == cooldown : pullCooldown == 0);
}

static inline int NewBotAI_PPKContinueAntiDrain(int antiDrain, int pulls,
	float distance, int force, int pullCost)
{
	return antiDrain && pulls >= 1 && pulls < 6 && isfinite(distance) &&
		distance > 220.0f && pullCost > 0 && force >= pullCost;
}

static inline int NewBotAI_PPKFinishForKick(int pulls, float distance, float closing,
	float kickRange, float stunRange)
{
	return pulls >= 1 && isfinite(distance) && isfinite(closing) &&
		(distance <= kickRange || (pulls >= 2 && distance <= stunRange && closing > 0.0f));
}

static inline int NewBotAI_PPKFinalPush(int antiDrain, int pulls, float distance,
	int grounded, int canCounter, int defenseLevel, int pushLevel)
{
	return antiDrain && pulls >= 2 && isfinite(distance) && distance > 0.0f &&
		distance <= 220.0f && grounded && canCounter && pushLevel > 0 &&
		defenseLevel >= pushLevel;
}

static inline int NewBotAI_PPKPullInRange(float distance, int powerLevel)
{
	return isfinite(distance) && distance >= 0.0f && powerLevel >= 1 && powerLevel <= 3 &&
		distance < (powerLevel == 1 ? 512.0f : 1024.0f);
}

static inline int NewBotAI_PPKThrownKickAllowed(int stage, int targetMatches, int deadline, int now)
{
	return stage == 5 && targetMatches && deadline >= now;
}

static inline int NewBotAI_DuelOpeningChoice(int roll, float aggression)
{
	int attack = 25 + (int)(aggression * 15.0f);
	if (attack < 10) attack = 10;
	if (attack > 40) attack = 40;
	if (roll < attack) return 0;
	if (roll < attack + 25) return 1;
	if (roll < attack + 55) return 2;
	return 3;
}

static inline int NewBotAI_PassiveDuelMode(int mode, int duelInProgress)
{
	return NewBotAI_TargetModeDuelOnly(mode) && !duelInProgress;
}

static inline int NewBotAI_PassiveSaberDefense(int damage, int otherPlayer)
{
	return otherPlayer && damage > 9;
}

static inline int NewBotAI_DuelOnlyInputFlags(int flags, int attackMask, int forceMask,
	int passive, int saberOnly, int defensivePower, int movementPower)
{
	if (passive)
		flags &= ~attackMask;
	if ((saberOnly && !movementPower) ||
		(passive && !defensivePower && !movementPower))
		flags &= ~forceMask;
	return flags;
}

/* Passive -4/-5 etiquette: walk near the target and answer meditation in kind. */
#define NEWBOTAI_PASSIVE_MEDITATE_RANGE 512.0f
#define NEWBOTAI_PASSIVE_MEDITATE_REACTION_MIN_MS 1200
#define NEWBOTAI_PASSIVE_MEDITATE_REACTION_MAX_MS 3300

static inline int NewBotAI_WalkMove(int move)
{
	if (move > 64) return 64;
	if (move < -64) return -64;
	return move;
}

static inline void NewBotAI_PassiveMeditateReaction(int passive, int hurt, int partner,
	int now, int delay, int *present, int *startUntil, int *lingerUntil)
{
	if (!passive || hurt)
	{
		*present = *startUntil = *lingerUntil = 0;
	}
	else if (partner && !*present)
	{
		*startUntil = now + delay;
		*lingerUntil = 0;
		*present = 1;
	}
	else if (!partner && *present)
	{
		*startUntil = 0;
		*lingerUntil = now + delay;
		*present = 0;
	}
}

enum
{
	NEWBOTAI_MEDITATE_NONE,
	NEWBOTAI_MEDITATE_START,
	NEWBOTAI_MEDITATE_HOLD,
	NEWBOTAI_MEDITATE_STOP
};

static inline int NewBotAI_PassiveWalk(int passive, int grounded, float targetDistance,
	int recentlyHurt, int human, float walkRange)
{
	return passive && human && grounded && !recentlyHurt && targetDistance >= 0.0f &&
		targetDistance <= walkRange;
}

/* Meditate while a nearby target meditates, linger briefly after it stops, and
 * break off at once when the duel starts or the bot is hurt. */
static inline int NewBotAI_PassiveMeditateAction(int passive, int targetMeditating,
	float targetDistance, int selfMeditating, int lingerActive, int recentlyHurt)
{
	int want = passive && !recentlyHurt &&
		((targetMeditating && targetDistance >= 0.0f &&
			targetDistance <= NEWBOTAI_PASSIVE_MEDITATE_RANGE) ||
		(selfMeditating && lingerActive));

	if (want)
		return selfMeditating ? NEWBOTAI_MEDITATE_HOLD : NEWBOTAI_MEDITATE_START;
	return selfMeditating ? NEWBOTAI_MEDITATE_STOP : NEWBOTAI_MEDITATE_NONE;
}

static inline int NewBotAI_DuelOfferType(int targetMode, int targetIsBot, int humanPreference)
{
	if (!targetIsBot && humanPreference)
		return humanPreference == 1 ? 0 : 1;
	return targetMode == NEWBOTAI_TARGET_PREFER_HUMANS_SABER_DUEL ? 0 : 1;
}

// Elevators and crushers. A mover only threatens while it is moving down (activated):
// a player hull overlapping its footprint, currently below it, is crushed if the mover's
// remaining travel brings its underside below the top of that hull.
#define BOTNAV_CRUSHER_LETHAL_DAMAGE 20
#define BOTNAV_CRUSHER_MAX_GAP 768.0f

static inline int BotNav_ElevatorMover(int platform, int train, int door, int crusher)
{
	return platform || train || (door && crusher);
}

static inline float BotNav_RemainingDownTravel(float currentZ, float destinationZ)
{
	return currentZ > destinationZ ? currentZ - destinationZ : 0.0f;
}

static inline int BotNav_BeneathElevator(const float point[3], float halfWidth,
	float height, const float moverMins[3], const float moverMaxs[3])
{
	const float top = point[2] + height;
	return point[0] + halfWidth > moverMins[0] && point[0] - halfWidth < moverMaxs[0] &&
		point[1] + halfWidth > moverMins[1] && point[1] - halfWidth < moverMaxs[1] &&
		point[2] < moverMaxs[2] && moverMins[2] >= point[2] - 24.0f &&
		moverMins[2] - top <= BOTNAV_CRUSHER_MAX_GAP;
}

static inline int BotNav_CrusherThreatensPoint(const float point[3], float halfWidth,
	float height, const float moverMins[3], const float moverMaxs[3], float travelDown)
{
	const float top = point[2] + height;

	if (travelDown <= 0.0f || !BotNav_BeneathElevator(point, halfWidth, height, moverMins, moverMaxs))
		return 0;
	return moverMins[2] - travelDown < top;
}

static inline float BotNav_ElevatorExitDistance(const float point[3], float halfWidth,
	const float moverMins[3], const float moverMaxs[3])
{
	float distance = point[0] + halfWidth - moverMins[0];
	float candidate = moverMaxs[0] - point[0] + halfWidth;
	if (candidate < distance) distance = candidate;
	candidate = point[1] + halfWidth - moverMins[1];
	if (candidate < distance) distance = candidate;
	candidate = moverMaxs[1] - point[1] + halfWidth;
	if (candidate < distance) distance = candidate;
	return distance;
}

// Offensive use needs a mover that kills (crusher flag or heavy damage), not a 2-damage plat
// that just reverses.
static inline int BotNav_CrusherLethal(int damage, int crusherFlag)
{
	return damage > 0 && (crusherFlag || damage >= BOTNAV_CRUSHER_LETHAL_DAMAGE);
}

// Gun bots fire while their movement is owned by a route or strafe jump: shots do not
// change the world-space wish, which is kept through the aim turn.
#define BOTCOMBAT_GUN_MOVEFIRE_MAX_RANGE 2048.0f

static inline int BotCombat_RangedFireAllowed(int targetAlive, int targetEligible,
	int targetVisible, float yawError, float pitchError)
{
	return targetAlive && targetEligible && targetVisible &&
		fabsf(yawError) <= 45.0f && fabsf(pitchError) <= 45.0f;
}

static inline int BotCombat_GunMoveFireAllowed(int enabled, int holdingGun, int hasAmmo,
	int enemyVisible, int enemyAlive, float enemyDistance)
{
	return enabled && holdingGun && hasAmmo && enemyVisible && enemyAlive &&
		enemyDistance < BOTCOMBAT_GUN_MOVEFIRE_MAX_RANGE;
}

// Kite saber and force users: keep out of saber and short force range while shooting.
static inline int BotCombat_GunKiteWanted(float kiteDistance, int gunMoveFire,
	int enemyMeleeThreat, float enemyDistance)
{
	return kiteDistance > 0.0f && gunMoveFire && enemyMeleeThreat &&
		enemyDistance < kiteDistance;
}

// Disruptor sniping: zoom (alt tap), then hold attack still to charge. A full charge is
// maxCount/2 * 50ms (1500ms by default). Release on a head trace, or at the timeout.
#define BOTCOMBAT_SNIPE_TIMEOUT_MS 4000
#define BOTCOMBAT_SNIPE_ZOOM_PRESS_MS 150
#define BOTCOMBAT_SNIPE_HEAD_BAND 14.0f

typedef enum
{
	BOTCOMBAT_SNIPE_OFF = 0,
	BOTCOMBAT_SNIPE_ZOOM,	// alt held to zoom in
	BOTCOMBAT_SNIPE_LOCK,	// alt released so the zoom locks
	BOTCOMBAT_SNIPE_CHARGE,	// attack held, standing still
	BOTCOMBAT_SNIPE_UNZOOM	// alt tap to leave the scope
} botcombat_snipe_stage_t;

static inline int BotCombat_SnipeWanted(float sniperange, int holdingDisruptor, int hasAltAmmo,
	int enemyVisible, int grounded, int movementOwned, float enemyDistance)
{
	return sniperange > 0.0f && holdingDisruptor && hasAltAmmo && enemyVisible && grounded &&
		!movementOwned && enemyDistance >= sniperange;
}

static inline int BotCombat_AirSnipeAllowed(int grounded, float verticalSpeed,
	int alreadyStarted, int targetInView, int safeLanding, int movementOwned)
{
	return !movementOwned && (grounded || (safeLanding &&
		(alreadyStarted ? verticalSpeed <= 40.0f :
		(targetInView && verticalSpeed >= -80.0f && verticalSpeed <= 40.0f))));
}

static inline int BotCombat_DisruptorFullChargeMs(int tribes, int damageTweak)
{
	const int maxCount = tribes ? 50 : (damageTweak ? 40 : 60);
	return (maxCount / 2) * 50;
}

// Release the charged shot when the aim trace ends within the head band (top of the hull).
static inline int BotCombat_SnipeRelease(int charged, int traceHitsEnemy, float hitZ,
	float enemyHeadZ, int heldMs)
{
	if (heldMs >= BOTCOMBAT_SNIPE_TIMEOUT_MS)
		return 1;
	if (!charged || !traceHitsEnemy)
		return 0;
	return hitZ >= enemyHeadZ - BOTCOMBAT_SNIPE_HEAD_BAND;
}

// Human jump attacks (dueltracks, swing_start with grounded=0 joined to damage_dealt in the
// swing window): airborne L2R hit 75.6% (n=496), R2L 73.8% (n=435) vs bots 64.5%/61.6%;
// most at 128-384u (73%). Bots never DFA: every DFA variant needs forward with no strafe
// and attack while rising (velocity z > 100) within 32u of the ground. Jump-swings press
// attack with a strafe and no forward either before takeoff or once the rise has slowed.
#define NEWBOTAI_JUMP_SWING_MIN_RANGE 64.0f
#define NEWBOTAI_JUMP_SWING_MAX_RANGE 200.0f
#define NEWBOTAI_JUMP_SWING_CHANCE 15
#define NEWBOTAI_JUMP_SWING_ROLL_MS 600
#define NEWBOTAI_JUMP_SWING_MIN_COOLDOWN_MS 3000
#define NEWBOTAI_JUMP_SWING_MAX_COOLDOWN_MS 6000
#define NEWBOTAI_JUMP_SWING_PRESS_MS 60
#define NEWBOTAI_JUMP_SWING_JUMP_MS 250
#define NEWBOTAI_JUMP_SWING_AIR_TIMEOUT_MS 900
#define NEWBOTAI_DFA_RISE_SPEED 100.0f

typedef enum
{
	NEWBOTAI_JUMP_SWING_NONE = 0,
	NEWBOTAI_JUMP_SWING_ATTACK_FIRST,	// grounded strafe+attack, then jump during the swing
	NEWBOTAI_JUMP_SWING_JUMP_AFTER,
	NEWBOTAI_JUMP_SWING_RISE,	// jump first (no attack) ...
	NEWBOTAI_JUMP_SWING_AIR_ATTACK	// ... then strafe+attack once the rise has slowed
} newbotai_jump_swing_stage_t;

static inline int NewBotAI_JumpSwingEligible(float enemyDistance2D, int grounded, int saberReady,
	int enemySwinging, int enemyDown)
{
	return grounded && saberReady && !enemySwinging && !enemyDown &&
		enemyDistance2D >= NEWBOTAI_JUMP_SWING_MIN_RANGE &&
		enemyDistance2D <= NEWBOTAI_JUMP_SWING_MAX_RANGE;
}

static inline int NewBotAI_JumpSwingPursuit(int duel, int enemyAirborne, float enemyVerticalSpeed,
	float enemyAwaySpeed, int alreadyAttempted)
{
	return duel && enemyAirborne && enemyVerticalSpeed > 80.0f &&
		enemyAwaySpeed > 100.0f && !alreadyAttempted;
}

static inline int NewBotAI_JumpSwingPursuitEligible(float distance, float height,
	int grounded, int saberReady, int enemySwinging, int enemyDown)
{
	return grounded && saberReady && !enemySwinging && !enemyDown &&
		distance >= NEWBOTAI_JUMP_SWING_MIN_RANGE && distance <= 260.0f &&
		height >= -96.0f && height <= 96.0f;
}

// The engine only picks a DFA from forward-only movement with attack while rising fast.
static inline int NewBotAI_InputCouldStartDFA(int strongStance, int forwardMove, int rightMove,
	int attackOrSwinging, int airborneOrJumping)
{
	return strongStance && forwardMove > 0 && rightMove == 0 && attackOrSwinging &&
		airborneOrJumping;
}

// Late-air attack is allowed once airborne and no longer rising fast enough for a DFA.
static inline int NewBotAI_JumpSwingAirAttackReady(int airborne, float verticalSpeed)
{
	return airborne && verticalSpeed <= NEWBOTAI_DFA_RISE_SPEED;
}

static inline int NewBotAI_JumpSwingAirPressReady(int airborne, float verticalSpeed, int jumpHeld)
{
	return !jumpHeld && NewBotAI_JumpSwingAirAttackReady(airborne, verticalSpeed);
}

static inline void NewBotAI_JumpSwingArc(int stage, int side, int retreat, int vertical,
	int elapsedMs, int *forward, int *right, float *yawOffset)
{
	float angle, f, r;
	side = side < 0 ? -1 : 1;
	if (stage == NEWBOTAI_JUMP_SWING_ATTACK_FIRST)
	{
		*forward = vertical ? 127 : 0;
		*right = vertical ? 0 : side * 127;
		*yawOffset = side * (vertical ? 45.0f : 90.0f);
		return;
	}
	if (retreat)
	{
		*forward = -127;
		*right = side * 127;
		*yawOffset = 0.0f;
		return;
	}
	if (elapsedMs < 0) elapsedMs = 0;
	if (elapsedMs > NEWBOTAI_JUMP_SWING_JUMP_MS) elapsedMs = NEWBOTAI_JUMP_SWING_JUMP_MS;
	angle = (vertical ? 45.0f : 90.0f) -
		(vertical ? 90.0f : 135.0f) * elapsedMs / NEWBOTAI_JUMP_SWING_JUMP_MS;
	f = cosf(angle * 0.017453292519943295f);
	r = sinf(angle * 0.017453292519943295f);
	if (f >= fabsf(r))
	{
		*forward = 127;
		*right = (int)(127.0f * r / f) * side;
	}
	else
	{
		*forward = (int)(127.0f * f / fabsf(r));
		*right = (r < 0.0f ? -127 : 127) * side;
	}
	*yawOffset = side * angle;
}

// Combo gaps measured from jundon/void: pull->kick 0ms, throw->pull ~66ms, grip->throw
// ~100ms, drain->pull/throw ~66ms. Skill 7+ uses those directly; lower skills add 100-250ms
// plus the configured extra delay and a mistake-bias delay.
typedef enum
{
	NEWBOTAI_COMBO_PULL_KICK = 0,
	NEWBOTAI_COMBO_THROW_PULL,
	NEWBOTAI_COMBO_GRIP_THROW,
	NEWBOTAI_COMBO_DRAIN_FOLLOWUP,
	NEWBOTAI_COMBO_COUNT
} newbotai_combo_t;

static inline int NewBotAI_GetComboBaseGapMs(newbotai_combo_t combo)
{
	switch (combo)
	{
	case NEWBOTAI_COMBO_THROW_PULL:
		return 66;
	case NEWBOTAI_COMBO_GRIP_THROW:
		return 100;
	case NEWBOTAI_COMBO_DRAIN_FOLLOWUP:
		return 66;
	case NEWBOTAI_COMBO_PULL_KICK:
	default:
		return 0;
	}
}

static inline int NewBotAI_GetComboGapMs(newbotai_combo_t combo, float skill, int extraDelayMs, int mistakeChance)
{
	int gap = NewBotAI_GetComboBaseGapMs(combo);

	if (skill >= NEWBOTAI_FAN_LINK_SKILL)
		return gap;
	if (skill < 1.0f)
		skill = 1.0f;
	gap += 100 + (int)((6.0f - (skill > 6.0f ? 6.0f : skill)) * 30.0f);
	if (extraDelayMs > 0)
		gap += extraDelayMs;
	if (mistakeChance > 0)
		gap += (mistakeChance > 100 ? 100 : mistakeChance) * 2;
	return gap;
}

// Reaction re-weighting from the stimulus -> response outcomes (net damage over 2s):
// enemy drain -> pull (+20) / throw (+8..11), push -11; enemy grip -> throw/pull, late push -5;
// enemy throw -> counter-throw (+14..27), push -17; enemy pull -> throw/pull back;
// enemy push -> instant drain (+11).
// Latest dueltracks, humans answering a bot action within 700ms (force duels, HP+AP edge 2s
// after the answer; void / other humans):
//   bot drain -> drain +15.3 / +3.8, grip -8.9 (other, n=31); bots answering drain with grip
//     -7.8 (n=240).
//   bot grip  -> drain +5.7 / +5.8, grip -11.8 (other, n=62).
//   bot throw -> pull +18.9, drain +13.3 / +2.6, grip -17.9 (other, n=26), swing -8.6 / -7.7;
//     bots answering a throw with grip -5.7 and -20.8 FP.
//   bot pull  -> drain +3.7 / +1.6 (the old -20 penalty no longer holds), grip -6.4,
//     swing -11.6 / -10.2.
//   bot push  -> drain +11.6, throw +4.7 / +5.9, push -20.0 (other, n=20).
static inline int NewBotAI_GetReactionBonus(int enemyAction, int response)
{
	switch (enemyAction)
	{
	case BOTLEARN_TOK_DRAIN:
		if (response == BOTLEARN_TOK_PULL) return 35;
		if (response == BOTLEARN_TOK_THROW) return 20;
		if (response == BOTLEARN_TOK_DRAIN) return 10;
		if (response == BOTLEARN_TOK_PUSH) return -25;
		if (response == BOTLEARN_TOK_GRIP) return -20;
		return 0;
	case BOTLEARN_TOK_GRIP:
		if (response == BOTLEARN_TOK_THROW) return 30;
		if (response == BOTLEARN_TOK_PULL) return 25;
		if (response == BOTLEARN_TOK_DRAIN) return 10;
		if (response == BOTLEARN_TOK_PUSH) return -20;
		if (response == BOTLEARN_TOK_GRIP) return -20;
		return 0;
	case BOTLEARN_TOK_THROW:
		if (response == BOTLEARN_TOK_THROW) return 30;
		if (response == BOTLEARN_TOK_PULL) return 25;
		if (response == BOTLEARN_TOK_DRAIN) return 15;
		if (response == BOTLEARN_TOK_PUSH) return -20;
		if (response == BOTLEARN_TOK_JUMP) return -20;
		if (response == BOTLEARN_TOK_GRIP) return -25;
		return 0;
	case BOTLEARN_TOK_PULL:
		if (response == BOTLEARN_TOK_THROW) return 25;
		if (response == BOTLEARN_TOK_PULL) return 25;
		if (response == BOTLEARN_TOK_JUMP) return -20;
		if (response == BOTLEARN_TOK_GRIP) return -15;
		return 0;
	case BOTLEARN_TOK_PUSH:
		if (response == BOTLEARN_TOK_DRAIN) return 35;
		if (response == BOTLEARN_TOK_THROW) return 10;
		if (response == BOTLEARN_TOK_PUSH) return -20;
		return 0;
	default:
		return 0;
	}
}

// Force economy (jundon pulls at enemy FP ~65, drains at enemy FP ~18): pull while the enemy
// still has force, save drain for when they are low.
static inline int NewBotAI_GetForceEconomyBonus(int response, int enemyForce)
{
	if (response == BOTLEARN_TOK_PULL)
		return (enemyForce >= 50) ? 15 : 0;
	if (response == BOTLEARN_TOK_DRAIN)
	{
		if (enemyForce <= 30)
			return 15;
		return (enemyForce >= 60) ? -10 : 0;
	}
	return 0;
}

// Saber-throw situational bias. Human throws hit 46-61% at every force level, bots 27-30%;
// the differences are the target state and what came right before: throws into a jumping
// target hit 18-27%, throws right after our own pull/grip/swing/kick 6-22%, throws at an
// idle or committed target 57-71%. Bots at high force from mid range were net negative.
static inline int NewBotAI_GetSaberThrowSituationBonus(int ourForce, float enemyDistance,
	int enemyAirborne, int enemyKnockedDown, int ownActionRecent, int enemyCommitted)
{
	int bonus = 0;

	if (enemyAirborne && !enemyKnockedDown)
		bonus -= 25;
	if (ownActionRecent)
		bonus -= 20;
	if (enemyCommitted)
		bonus += 15;
	if (ourForce <= 50)
		bonus += 10;
	else if (ourForce > 75 && enemyDistance >= 130.0f && enemyDistance <= 260.0f && !enemyCommitted)
		bonus -= 10;
	return bonus;
}

// Longest range the bot will start a throw from. Human throws from >= 400u (held 1.4-2.4s)
// still hit ~35% of the time; bots never threw past 400u. bot_saberthrowbias (0-100) opens
// the long-range band up to 640u, so the cvar decides how willing bots are to throw from range.
#define NEWBOTAI_THROW_BASE_MAX_RANGE 400.0f
#define NEWBOTAI_THROW_LONG_MAX_RANGE 640.0f

static inline float NewBotAI_SaberThrowMaxRange(float throwBiasPercent, int throwLevel)
{
	if (throwLevel < 2 || throwBiasPercent <= 0.0f)
		return NEWBOTAI_THROW_BASE_MAX_RANGE;
	if (throwBiasPercent > 100.0f)
		throwBiasPercent = 100.0f;
	return NEWBOTAI_THROW_BASE_MAX_RANGE +
		(NEWBOTAI_THROW_LONG_MAX_RANGE - NEWBOTAI_THROW_BASE_MAX_RANGE) * throwBiasPercent * 0.01f;
}

// Throw-hit reads from the target's motion relative to us (radial > 0 = moving away).
// Throws landed on targets closing in (radial -35..-60u/s, lateral ~45u/s): humans hit 63%
// overall and 75% at 256-400u. Bot misses came on targets moving away (+23u/s) and strafing
// hard sideways (~108u/s).
static inline int NewBotAI_SaberThrowTargetMotionBonus(float radialSpeed, float lateralSpeed)
{
	int bonus = 0;

	if (lateralSpeed < 0.0f)
		lateralSpeed = -lateralSpeed;
	if (radialSpeed <= -20.0f)
		bonus += 10;
	else if (radialSpeed >= 15.0f)
		bonus -= 10;
	if (lateralSpeed >= 90.0f)
		bonus -= 10;
	else if (lateralSpeed <= 60.0f)
		bonus += 5;
	return bonus;
}

// Anti-drain dump throw (Shades FF manual): spending our force on a throw only denies the
// enemy's drain heal when it takes most of what we have, leaving < 10 FP to drain. Humans
// threw at < 10 FP in 26-39% of throws vs ~3% for bots. Only an aggression-leaning bot
// (aggression > defence) against a hurt, drain-capable enemy in drain range dumps its force
// this way, and never while the enemy is an immediate threat (then the saber stays home).
#define NEWBOTAI_ANTIDRAIN_DUMP_MIN_FORCE 20
#define NEWBOTAI_ANTIDRAIN_DUMP_LEFTOVER 10

// Not while we already lead by NEWBOTAI_PTK_ADVANTAGE_LEAD HP+AP: force duels, PTK/throw
// from >=25 FP at an enemy under 100 HP+AP, bots that ended under 10 FP while ahead netted
// -20.5 HP+AP over 6s (n=66) vs -3.7 keeping 25+ (n=443); humans +0.5 vs +1.4. Even or
// behind, dumping and keeping were within a few points of each other.
static inline int NewBotAI_SaberThrowAntiDrainDump(int ourForce, int throwBudget,
	int enemyCanDrain, int enemyInDrainRange, int enemyHurt, float aggression,
	int immediateThreat, int healthArmorLead)
{
	return healthArmorLead < NEWBOTAI_PTK_ADVANTAGE_LEAD &&
		enemyCanDrain && enemyInDrainRange && enemyHurt && aggression > 0.0f &&
		!immediateThreat && ourForce >= NEWBOTAI_ANTIDRAIN_DUMP_MIN_FORCE &&
		ourForce - throwBudget < NEWBOTAI_ANTIDRAIN_DUMP_LEFTOVER;
}

static inline int NewBotAI_ShouldUseAntiDrainPressure(int enemyCanDrain,
	int enemyHealthArmorLead, int forceLead, int ourForce, float distance,
	float drainRange)
{
	if (!enemyCanDrain || enemyHealthArmorLead < 30 ||
		!isfinite(distance) || !isfinite(drainRange))
		return 0;
	if (distance > drainRange)
		return forceLead >= 20;
	return forceLead >= 40 && ourForce >= 60;
}

// While our own saber is out, give ground diagonally (humans threw while backing off and
// kept the distance) unless the enemy is down and we should press. A drain-capable enemy
// inside drain range or anyone closing to melee range is what the retreat is for.
#define NEWBOTAI_THROW_RETREAT_RANGE 320.0f
#define NEWBOTAI_THROW_RETREAT_MELEE 160.0f

static inline int NewBotAI_SaberThrowShouldRetreat(int saberInFlight, float range,
	int enemyCanDrain, int enemyKnockedDown)
{
	if (!saberInFlight || enemyKnockedDown || range >= NEWBOTAI_THROW_RETREAT_RANGE)
		return 0;
	return enemyCanDrain || range < NEWBOTAI_THROW_RETREAT_MELEE;
}

// Conservative control budgets, not inferred human hold durations or spin counts.
#define NEWBOTAI_THROW_MIN_HOLD_MS 600
#define NEWBOTAI_THROW_MAX_PASS_HOLD_MS 1500
#define NEWBOTAI_THROW_REAR_MAX_MS 900
#define NEWBOTAI_THROW_TRAIL_MIN_DEG 5.0f
#define NEWBOTAI_THROW_TRAIL_MAX_DEG 10.0f
#define NEWBOTAI_THROW_PASS_SWITCH_DEG 9.0f
#define NEWBOTAI_THROW_TRAIL_RANGE 400.0f

typedef struct
{
	int health, maxHealth, armor, damage, followupDamage;
	int force, enemyForce, forcePerTick, healPerTick;
	int impactMs, firstDrainTickMs;
	int canDrain, canBlock;
} newbotai_throw_survival_t;

enum
{
	NEWBOTAI_THROW_DEFENSE_NONE,
	NEWBOTAI_THROW_DEFENSE_BLOCK,
	NEWBOTAI_THROW_DEFENSE_DRAIN,
	NEWBOTAI_THROW_DEFENSE_EVADE
};

static inline int NewBotAI_FlipkickThreatDamage(int mode, float scale, float speed)
{
	float damage = speed * 0.05f;
	if (!mode || scale <= 0.0f)
		return 0;
	if (mode >= 3)
		return 20;
	if (damage < 20.0f || mode == 2)
		damage = 20.0f;
	return (int)ceilf(damage * scale);
}

static inline int NewBotAI_ThrowDrainHealth(newbotai_throw_survival_t c)
{
	int ticks, budget, gain;
	if (!c.canDrain || c.force < 25 || c.enemyForce <= 0 ||
		c.forcePerTick <= 0 || c.healPerTick <= 0 || c.impactMs <= c.firstDrainTickMs)
		return c.health;
	/* ForceShootDrain spends 5 FP every 50ms, and stops below 25 FP.
	 * Only credit whole successful ticks strictly before the predicted hit. */
	ticks = (c.impactMs - c.firstDrainTickMs - 1) / 50 + 1;
	budget = (c.force - 25) / 5 + 1;
	if (ticks > budget)
		ticks = budget;
	budget = c.enemyForce / c.forcePerTick;
	if (ticks > budget)
		ticks = budget;
	gain = c.health + ticks * c.healPerTick;
	return gain > c.maxHealth ? c.maxHealth : gain;
}

static inline int NewBotAI_ThrowSurvivalDefense(newbotai_throw_survival_t c)
{
	int healed = NewBotAI_ThrowDrainHealth(c);
	int healthDamage = c.damage > c.armor ? c.damage - c.armor : 0;
	if (c.canBlock && c.impactMs <= 150 && c.health > c.followupDamage + 5)
		return NEWBOTAI_THROW_DEFENSE_BLOCK;
	if (c.canDrain && healed > healthDamage + c.followupDamage + 5)
		return NEWBOTAI_THROW_DEFENSE_DRAIN;
	if (c.canBlock)
		return NEWBOTAI_THROW_DEFENSE_BLOCK;
	return NEWBOTAI_THROW_DEFENSE_EVADE;
}

typedef enum
{
	NEWBOTAI_THROW_LAUNCH = 0,
	NEWBOTAI_THROW_BYPASS,
	NEWBOTAI_THROW_REAR,
	NEWBOTAI_THROW_CUT_THROUGH,
	NEWBOTAI_THROW_RECALL
} newbotai_throw_phase_t;

static inline int NewBotAI_SaberThrowSteerCadence(int throwLevel)
{
	return throwLevel >= 3 ? 100 : throwLevel == 2 ? 400 : 0;
}

/* Lost-sight throw steering learned by the throw soak (botsoak_throw.csv, ~43k trials): in
 * corridors of 192 u or more the blade stays out longest when the view flips 180 degrees along
 * the corridor every 400 ms (score 0.66 against 0.44-0.55 for sweeps, triangles and holds);
 * offsets of 25+ degrees scored 0.38-0.45. In narrower ones a plain hold along the line won. */
#define NEWBOTAI_THROW_SOAK_FLIP_MS 400
#define NEWBOTAI_THROW_SOAK_NARROW_WIDTH 192.0f

static inline int NewBotAI_ThrowSoakNarrow(float corridorWidth)
{
	return corridorWidth < NEWBOTAI_THROW_SOAK_NARROW_WIDTH;
}

static inline float NewBotAI_ThrowSoakAimYaw(float corridorWidth, int elapsedMs, float axisYaw)
{
	if (NewBotAI_ThrowSoakNarrow(corridorWidth) || elapsedMs < 0)
		return axisYaw;
	return axisYaw + (((elapsedMs / NEWBOTAI_THROW_SOAK_FLIP_MS) & 1) ? 180.0f : 0.0f);
}

/* Flipkick soak (botsoak_flipkick.csv): kicking while still advancing and straight away won
 * 54% (W, 0 ms) and each 100 ms of hesitation lowered that to 24% at 300 ms; a late back-step
 * (W>S at 200+ ms) won only 5-11%, and S>W or standing still won 6-17%. A bot that is backing
 * away from an enemy who is not rushing it should keep advancing first; it kicks at once when
 * the enemy is already in contact range or is closing the gap itself. */
static inline int NewBotAI_FlipkickShouldRegainApproach(float ownClosing, float relativeClosing,
	int immediateContact)
{
	return !immediateContact && ownClosing < -60.0f && relativeClosing < 60.0f;
}

static inline int NewBotAI_SaberThrowConfiguredLevel(float skill, int configuredLevel,
	int disabled, int forceAllowed)
{
	return !disabled && forceAllowed ? (skill <= 3.0f ? 2 : 3) : configuredLevel;
}

static inline int NewBotAI_SaberThrowLaunchReady(int now, int clearSince)
{
	return clearSince > 0 && now >= clearSince && now - clearSince >= 150;
}

static inline int NewBotAI_SaberThrowParallelWall(float distance, float normalDot)
{
	return isfinite(distance) && isfinite(normalDot) &&
		distance >= 0.0f && distance <= 96.0f && fabsf(normalDot) <= 0.35f;
}

static inline int NewBotAI_SaberThrowCanReacquire(int visible, int now, int lastVisible,
	int throwLevel)
{
	return visible || (throwLevel >= 2 && lastVisible > 0 &&
		now >= lastVisible && now - lastVisible <= 600);
}

static inline int NewBotAI_SaberThrowCornerReacquire(int visible, int now, int lastVisible,
	int throwLevel, int healthLead, int forceLead, int force)
{
	if (NewBotAI_SaberThrowCanReacquire(visible, now, lastVisible, throwLevel))
		return 1;
	return throwLevel >= 2 && lastVisible > 0 && now >= lastVisible &&
		now - lastVisible <= 2000 && healthLead >= 0 && forceLead >= 0 && force >= 40;
}

static inline int NewBotAI_SaberThrowFinishHold(int throwLevel, int heldMs, int safety,
	int enemyHealth, int heading, int kick, int progress)
{
	return !safety && throwLevel >= 2 && heldMs >= 0 && heldMs < 2200 &&
		enemyHealth > 0 && enemyHealth <= 50 && (heading || kick || progress);
}

static inline int NewBotAI_SaberThrowFreshObservation(int target, int observedTarget,
	int connectTime, int observedConnectTime, int now, int observedTime, int maxAge)
{
	return target == observedTarget && connectTime == observedConnectTime &&
		observedTime > 0 && now >= observedTime && now - observedTime <= maxAge;
}

static inline int NewBotAI_SaberThrowFinishAdvance(int enemyHealth, int ourHealth,
	int heldMs, int safety)
{
	return !safety && enemyHealth > 0 && enemyHealth <= 50 && ourHealth >= 50 &&
		heldMs >= 0 && heldMs < 2200;
}

static inline int NewBotAI_SaberThrowHiddenResources(int force, int cost,
	int enemyForce, int drain, int draining, int inRange, int absorb, int dump)
{
	if (force < cost || (force < 30 && !dump))
		return 0;
	if (!dump && drain && inRange && !absorb &&
		((draining && force < 40) || (enemyForce >= 25 && force < 50)))
		return 0;
	return 1;
}

static inline int NewBotAI_SaberThrowHiddenContext(int enemyHealth, int enemyTotal,
	int enemyForce, int health, int armor, int force, float throwBias)
{
	if (enemyHealth <= 0 || health < 50)
		return 0;
	if (enemyHealth <= 50)
		return 1;
	return throwBias > 0.0f && force >= 40 && force >= enemyForce &&
		health + armor >= enemyTotal;
}

static inline int NewBotAI_SaberThrowCornerRiseMs(float clearance)
{
	if (!isfinite(clearance) || clearance < 200.0f)
		return 0;
	return clearance < 400.0f ? 400 : 600;
}

/* Paired hull probes describe an axis only when both directions are open and
 * appreciably wider than the perpendicular axis. */
static inline int NewBotAI_SaberThrowCorridorAxis(const float *distances)
{
	int axis, best = -1;
	float width = 0.0f;
	for (axis = 0; axis < 4; axis++)
	{
		float open = distances[axis] < distances[axis + 4] ?
			distances[axis] : distances[axis + 4];
		float across = distances[(axis + 2) % 8] < distances[(axis + 6) % 8] ?
			distances[(axis + 2) % 8] : distances[(axis + 6) % 8];
		if (isfinite(open) && isfinite(across) && open >= 96.0f &&
			across < open * 0.65f && open > width)
		{
			best = axis;
			width = open;
		}
	}
	return best;
}

static inline float NewBotAI_SaberThrowLeadSeconds(float saberDistance, int cadenceMs)
{
	float lead = saberDistance / 500.0f;
	const float minimum = cadenceMs * 0.001f;
	if (lead < minimum)
		lead = minimum;
	return lead > 0.45f ? 0.45f : lead;
}

static inline int NewBotAI_SaberThrowSteeringRay(const float *eye, const float *saber,
	const float *waypoint, float *direction)
{
	float tangent[3], offset[3], length = 0.0f, projection = 0.0f, offsetSq = 0.0f;
	float discriminant, travel;
	int i;
	for (i = 0; i < 3; i++)
	{
		tangent[i] = waypoint[i] - saber[i];
		offset[i] = saber[i] - eye[i];
		length += tangent[i] * tangent[i];
		offsetSq += offset[i] * offset[i];
	}
	if (length < 1.0f || offsetSq >= 4096.0f * 4096.0f)
		return 0;
	length = sqrtf(length);
	for (i = 0; i < 3; i++)
	{
		tangent[i] /= length;
		projection += offset[i] * tangent[i];
	}
	/* Intersect the saber's desired flight line with the engine's 4096u eye-ray sphere. */
	discriminant = projection * projection + 4096.0f * 4096.0f - offsetSq;
	travel = -projection + sqrtf(discriminant);
	for (i = 0; i < 3; i++)
		direction[i] = offset[i] + travel * tangent[i];
	return 1;
}

static inline void NewBotAI_SaberThrowIsolationWaypoint(const float *center, const float *saber,
	const float *eye, int lane, float *waypoint)
{
	float x = saber[0] - center[0], y = saber[1] - center[1];
	float length = sqrtf(x * x + y * y);
	const float side = lane < 0 ? -1.0f : 1.0f;
	if (length < 0.01f)
	{
		x = saber[0] - eye[0];
		y = saber[1] - eye[1];
		length = sqrtf(x * x + y * y);
	}
	if (length < 0.01f)
	{
		x = 1.0f;
		y = 0.0f;
		length = 1.0f;
	}
	waypoint[0] = center[0] - y / length * 80.0f * side;
	waypoint[1] = center[1] + x / length * 80.0f * side;
	waypoint[2] = center[2];
}

static inline float NewBotAI_SaberThrowTravelCenter(const float *initial, const float *ownerStart,
	const float *owner, const float *direction, float previous, float limit, int advancing, float *center)
{
	float progress = (owner[0] - ownerStart[0]) * direction[0] +
		(owner[1] - ownerStart[1]) * direction[1];
	if (!advancing || progress < previous)
		progress = previous;
	if (progress > limit)
		progress = limit;
	if (progress < 0.0f)
		progress = 0.0f;
	center[0] = initial[0] + direction[0] * progress;
	center[1] = initial[1] + direction[1] * progress;
	center[2] = initial[2];
	return progress;
}

static inline int NewBotAI_SaberThrowAdvanceToLastSeen(float distance)
{
	return isfinite(distance) && distance > 32.0f;
}

static inline void NewBotAI_SaberThrowLineWaypoint(const float *center, const float *saber,
	const float *direction, float *waypoint)
{
	const float along = (saber[0] - center[0]) * direction[0] +
		(saber[1] - center[1]) * direction[1];
	const float offset = along > 0.0f ? -80.0f : 80.0f;
	waypoint[0] = center[0] + direction[0] * offset;
	waypoint[1] = center[1] + direction[1] * offset;
	waypoint[2] = center[2];
}

static inline int NewBotAI_SaberThrowIsolationChoice(int fixedAttempts, int fixedHits,
	int lineAttempts, int lineHits, int roll)
{
	int fixedScore, lineScore;
	if (fixedAttempts < 2 || lineAttempts < 2)
		return fixedAttempts == lineAttempts ? roll % 2 : fixedAttempts < lineAttempts ? 0 : 1;
	fixedScore = (fixedHits + 1) * (lineAttempts + 2);
	lineScore = (lineHits + 1) * (fixedAttempts + 2);
	if (fixedScore == lineScore)
		return roll % 2;
	if (roll < 20)
		return fixedScore > lineScore ? 1 : 0;
	return fixedScore > lineScore ? 0 : 1;
}

static inline int NewBotAI_SaberThrowIsolationSuccess(int hit, int dealt, int taken)
{
	return hit && dealt > 0 && dealt >= taken;
}

static inline int NewBotAI_SaberThrowIsolationAccepted(int candidate, int emitted, int held,
	float yawError, float pitchError)
{
	return candidate && emitted && held && isfinite(yawError) && isfinite(pitchError) &&
		fabsf(yawError) <= 0.1f && fabsf(pitchError) <= 0.1f;
}

static inline int NewBotAI_SaberThrowTargetGuarded(int saberEquipped, int bladeAvailable,
	int saberInFlight, int brokenParry, int knockedDown, int committed)
{
	return saberEquipped && bladeAvailable && !saberInFlight && !brokenParry && !knockedDown && !committed;
}

static inline newbotai_throw_phase_t NewBotAI_SaberThrowTargetPhase(
	newbotai_throw_phase_t phase, int guarded, int steerable)
{
	if (!steerable || phase == NEWBOTAI_THROW_RECALL)
		return phase;
	if (!guarded)
		return NEWBOTAI_THROW_CUT_THROUGH;
	return phase == NEWBOTAI_THROW_LAUNCH ? NEWBOTAI_THROW_BYPASS : phase;
}

static inline void NewBotAI_SaberThrowLaneOffsets(newbotai_throw_phase_t phase,
	int lane, int overhead, float *rear, float *side, float *height)
{
	*rear = *side = *height = 0.0f;
	if (phase == NEWBOTAI_THROW_BYPASS || phase == NEWBOTAI_THROW_REAR)
	{
		*rear = phase == NEWBOTAI_THROW_BYPASS ? -48.0f : -128.0f;
		*side = (lane < 0 ? -1.0f : 1.0f) *
			(overhead ? 32.0f : phase == NEWBOTAI_THROW_BYPASS ? 112.0f : 72.0f);
		*height = overhead ? (phase == NEWBOTAI_THROW_BYPASS ? 12.0f : 8.0f) : 0.0f;
	}
}

static inline float NewBotAI_SaberThrowAimDrop(float range)
{
	float drop = range * 0.1051f;
	if (drop < 8.0f)
		drop = 8.0f;
	return drop > 32.0f ? 32.0f : drop;
}

static inline float NewBotAI_SaberThrowLaunchPitch(float targetPitch)
{
	float launch = targetPitch - 15.0f;
	return launch < -89.0f ? -89.0f : launch;
}

static inline int NewBotAI_AntiDrainPushInRange(float distance, int powerLevel)
{
	float maximum;

	if (!isfinite(distance) || powerLevel < 1 || powerLevel > 3)
		return 0;
	/* Drain reaches 512 units; pushing beyond its edge can actually deny it. */
	maximum = 512.0f;
	return distance >= maximum - 100.0f && distance < maximum;
}

static inline int NewBotAI_AntiDrainPushWorthwhile(int drainKnown, int enemyForce,
	int enemyHealth, int enemyMaxHealth, int ourForce, int healthLead)
{
	return drainKnown && enemyForce >= 25 && enemyHealth > 0 &&
		enemyMaxHealth > 0 && enemyHealth < enemyMaxHealth && ourForce > 0 &&
		!(healthLead >= 20 && ourForce >= enemyForce);
}

static inline int NewBotAI_EscapingPullWeight(float distance, int powerLevel, float radialSpeed)
{
	return isfinite(distance) && isfinite(radialSpeed) && powerLevel >= 2 &&
		powerLevel <= 3 && distance > 640.0f && distance < 1024.0f &&
		radialSpeed >= 80.0f ? 60 : 0;
}

static inline int NewBotAI_CounterThrowAllowed(float skill, int totalHealth, int mistake)
{
	if (skill >= 7.0f && totalHealth <= 60)
		return mistake;
	return !mistake;
}

static inline int NewBotAI_ThrowPushAllowed(int airborne, int enemyForce,
	int saberBehind, int activeDrain, int ownForce)
{
	return !airborne || enemyForce >= 20 || saberBehind ||
		(activeDrain && ownForce >= 60);
}

static inline newbotai_throw_phase_t NewBotAI_SaberThrowNextPhase(newbotai_throw_phase_t phase,
	int elapsedMs, int cadenceMs, float targetFacingProjection)
{
	if (!cadenceMs || phase == NEWBOTAI_THROW_RECALL)
		return phase;
	if (phase == NEWBOTAI_THROW_LAUNCH && elapsedMs >= cadenceMs)
		return NEWBOTAI_THROW_BYPASS;
	if (phase == NEWBOTAI_THROW_BYPASS && targetFacingProjection < 24.0f)
		return NEWBOTAI_THROW_REAR;
	/* Cut in once the saber is 72u behind (REAR aims 128u back), or after
	 * NEWBOTAI_THROW_REAR_MAX_MS so a blocked lane cannot orbit forever. */
	if (phase == NEWBOTAI_THROW_REAR && (targetFacingProjection < -72.0f ||
		elapsedMs >= NEWBOTAI_THROW_REAR_MAX_MS))
		return NEWBOTAI_THROW_CUT_THROUGH;
	return phase;
}

/* Match CheckThrownSaberDamaged's outbound 50u contact radius in w_saber.c.
 * Relative position/velocity include target motion; a passing lane is not a hit. */
static inline float NewBotAI_SaberThrowContactMs(const float *relative,
	const float *velocity)
{
	float a = 0.0f, b = 0.0f, c = -50.0f * 50.0f;
	float discriminant;
	int i;

	for (i = 0; i < 3; i++)
	{
		if (!isfinite(relative[i]) || !isfinite(velocity[i]))
			return -1.0f;
		a += velocity[i] * velocity[i];
		b += relative[i] * velocity[i];
		c += relative[i] * relative[i];
	}
	if (c <= 0.0f)
		return 0.0f;
	if (a <= 1.0f || b >= 0.0f)
		return -1.0f;
	discriminant = b * b - a * c;
	if (discriminant < 0.0f)
		return -1.0f;
	return 1000.0f * c / (-b + sqrtf(discriminant));
}

static inline int NewBotAI_SaberThrowBreakDue(float contactMs, int commandMsec,
	int guarded)
{
	const float minimum = 100.0f + commandMsec;

	return guarded && commandMsec >= 0 && isfinite(contactMs) &&
		contactMs >= minimum && contactMs <= minimum + 200.0f;
}

static inline int NewBotAI_SaberThrowBreakRange(float distance, int powerLevel)
{
	return isfinite(distance) && distance >= 96.0f &&
		powerLevel > 0 && powerLevel <= 3 &&
		distance < (powerLevel == 1 ? 512.0f : 1024.0f);
}

// Dueltracks throw_start/throw_end pairs: humans held a median 990ms (p90 2930ms) and hit
// 59.7%; long human throws (1.5s+) still hit 54-56%. Bots held a median 759ms (p90 1075ms)
// partly because a stale start time from a previous throw recalled the next one at once.
#define NEWBOTAI_SABER_THROW_HOLD_MAX_MS 2200
#define NEWBOTAI_SABER_THROW_HOLD_L1_MS 750
#define NEWBOTAI_SABER_THROW_EXTEND_L3_MS 3200
#define NEWBOTAI_SABER_THROW_EXTEND_L2_MS 2800

static inline int NewBotAI_SaberThrowFollowThroughHold(int throwLevel, int heldMs,
	int remainingMs, int safetyRecall)
{
	const int maximum = throwLevel >= 2 ? 5200 : NEWBOTAI_SABER_THROW_HOLD_L1_MS;

	return throwLevel > 0 && !safetyRecall && heldMs >= 0 &&
		remainingMs > 0 && remainingMs <= 900 &&
		heldMs <= maximum - remainingMs;
}

/* Launch budget is not charged a second time after launch. A live continuation
 * reserves one more engine drain tick and an escape, unless absorb protects it. */
static inline int NewBotAI_ThrowLiveDrainThreat(int capable, int inRange, int absorb,
	int active, int enemyForce, int force, int nextTick)
{
	if (!capable || !inRange || absorb)
		return 0;
	if (active && force < 40)
		return 1;
	return enemyForce >= 25 && force - nextTick < 10;
}

static inline int NewBotAI_ThrowProgressHold(int level, int held, int safety,
	int visible, int recentProgress, int startHealthLead, int healthLead,
	int startForceLead, int forceLead)
{
	/* Below engine's six-second maximum; level 1 remains an unguided throw. */
	return level >= 2 && held >= 0 && held < 5200 && !safety && visible &&
		recentProgress && healthLead >= startHealthLead - 20 &&
		forceLead >= startForceLead - 30;
}

static inline int NewBotAI_ThrowDrainProgressHold(int level, int held, int safety,
	int drainThreat, int visible, int recentProgress)
{
	return level >= 2 && held >= 0 && held < 5200 && !safety &&
		drainThreat && visible && recentProgress;
}

static inline int NewBotAI_ThrowAntiDrainAdvanceHold(int level, int held, int safety,
	int visible, int drainableThreat, float distance, float closingSpeed)
{
	return level >= 2 && held >= 0 && held < 5200 && !safety && visible &&
		drainableThreat && isfinite(distance) && distance > 90.0f && distance <= 512.0f &&
		isfinite(closingSpeed) && closingSpeed > 40.0f;
}

static inline int NewBotAI_SafePullAgainstThrow(float skill, int enemyFlight,
	int imminent, int lethal, int force, int health)
{
	return skill >= 8.0f && enemyFlight && !imminent && !lethal &&
		force > 30 && health > 50;
}

static inline int NewBotAI_ExposedSwingThrowWeight(float skill, int enemySwing,
	float range, int force, int enemyForce, int health)
{
	int weight;

	if (skill < 8.0f || !enemySwing || !isfinite(range) ||
		range <= 120.0f || range > 400.0f || force < 50 || health <= 35)
		return 0;
	weight = 55;
	if (force >= enemyForce)
		weight += 10;
	if (health >= 70)
		weight += 5;
	return weight;
}

static inline int NewBotAI_RawSwingThrowCounter(float skill, int enemySwing,
	float range, int force, int enemyForce, int health, int immediateDanger, int enemyChanneling)
{
	return !immediateDanger && !enemyChanneling &&
		NewBotAI_ExposedSwingThrowWeight(skill, enemySwing, range,
			force, enemyForce, health) > 0;
}

static inline int NewBotAI_AntiDrainThrowNeedsFootwork(float skill, int enemyDraining,
	int enemyVisible, float range, float drainRange)
{
	return skill >= 8.0f && enemyDraining && enemyVisible &&
		isfinite(range) && range >= 0.0f && range <= drainRange + 32.0f;
}

static inline int NewBotAI_SaberThrowRecallDue(int throwLevel, int heldMs, int unsafe,
	int returning, int forceAllowed)
{
	const int maximum = throwLevel >= 2 ? NEWBOTAI_SABER_THROW_HOLD_MAX_MS :
		NEWBOTAI_SABER_THROW_HOLD_L1_MS;
	return unsafe || returning || !forceAllowed || heldMs < 0 || heldMs >= maximum;
}

static inline int NewBotAI_SaberThrowExtensionRecallDue(int throwLevel, int heldMs)
{
	const int maximum = throwLevel >= 3 ? NEWBOTAI_SABER_THROW_EXTEND_L3_MS :
		throwLevel == 2 ? NEWBOTAI_SABER_THROW_EXTEND_L2_MS : NEWBOTAI_SABER_THROW_HOLD_L1_MS;
	return heldMs < 0 || heldMs >= maximum;
}

static inline int NewBotAI_SaberThrowCornerHold(int throwLevel, int heldMs, int safety,
	int force, int healthLead, int forceLead, float contactMs)
{
	if (safety || force < 30 || NewBotAI_SaberThrowExtensionRecallDue(throwLevel, heldMs))
		return 0;
	if (healthLead >= 0 && forceLead >= 0 && force >= 40)
		return 1;
	return isfinite(contactMs) && contactMs >= 0.0f && contactMs <= 900.0f;
}

/* Pmove sets saberInFlight before the next saber update stamps saberDidThrowTime.
 * Start a newly observed flight now; never adopt the previous flight's stamp. */
static inline int NewBotAI_SaberThrowSyncedStart(int inFlight, int trackedStart,
	int didThrowTime, int now)
{
	if (!inFlight)
		return 0;
	if (trackedStart <= 0)
		return now;
	if (didThrowTime > trackedStart && didThrowTime <= now)
		return didThrowTime;
	return trackedStart;
}

static inline int NewBotAI_SaberThrowRoutingHold(int throwLevel, newbotai_throw_phase_t phase,
	int heldMs)
{
	return throwLevel >= 2 && (phase == NEWBOTAI_THROW_BYPASS || phase == NEWBOTAI_THROW_REAR) &&
		!NewBotAI_SaberThrowRecallDue(throwLevel, heldMs, 0, 0, 1);
}

static inline int NewBotAI_SaberThrowMayMarkPass(newbotai_throw_phase_t phase,
	int heldMs, int phaseMs, int cadenceMs)
{
	return heldMs >= 150 && (phase == NEWBOTAI_THROW_LAUNCH ||
		(phase == NEWBOTAI_THROW_CUT_THROUGH && phaseMs >= cadenceMs));
}

static inline int NewBotAI_SaberThrowTraceSafe(int viewSolid, int flightSolid,
	int flightBlocked, int flightHitTarget, newbotai_throw_phase_t phase)
{
	if (viewSolid || flightSolid || phase == NEWBOTAI_THROW_RECALL)
		return 0;
	if (!flightBlocked)
		return 1;
	return flightHitTarget && (phase == NEWBOTAI_THROW_LAUNCH ||
		phase == NEWBOTAI_THROW_CUT_THROUGH);
}

static inline int NewBotAI_SaberThrowHoldProtected(int heldMs, int passedTarget, int headingToTarget)
{
	if (heldMs < NEWBOTAI_THROW_MIN_HOLD_MS)
		return 1;
	return (!passedTarget && headingToTarget && heldMs < NEWBOTAI_THROW_MAX_PASS_HOLD_MS) ? 1 : 0;
}

// Early-release rules only apply after the hold; drain-lock and lethal danger always may.
static inline int NewBotAI_SaberThrowMayRelease(int heldMs, int passedTarget, int headingToTarget,
	int drainlockRule, int lethalDanger)
{
	if (drainlockRule || lethalDanger)
		return 1;
	return !NewBotAI_SaberThrowHoldProtected(heldMs, passedTarget, headingToTarget);
}

static inline int NewBotAI_SaberThrowFinalHoldProtected(int heldMs, int passedTarget,
	int headingToTarget, int drainlockRule, int lethalDanger, int returning, int forceAllowed,
	int hardRecall)
{
	return !hardRecall && !returning && forceAllowed &&
		!NewBotAI_SaberThrowMayRelease(heldMs, passedTarget, headingToTarget, drainlockRule, lethalDanger);
}

// Existing THROW outcomes describe context, not duration or trajectory. A positive
// learned weight may favor one bounded continuation, never weaken safety or the minimum.
static inline int NewBotAI_SaberThrowLearnedHold(int heldMs, int learnedWeight, int safeContext)
{
	return safeContext && learnedWeight >= 8 &&
		heldMs >= NEWBOTAI_THROW_MIN_HOLD_MS && heldMs < 900;
}

static inline int NewBotAI_SaberThrowDecisionSampleDue(int sameThrow, int sameNote, int elapsedMs)
{
	return !sameThrow || !sameNote || elapsedMs < 0 || elapsedMs >= 250;
}

static inline int NewBotAI_SaberThrowWantsHold(int throwLevel, newbotai_throw_phase_t phase,
	int heldMs, int passedTarget, int headingToTarget, int safetyRecall, int softRecall,
	int learnedWeight, int safeLearnedContext)
{
	if (safetyRecall || phase == NEWBOTAI_THROW_RECALL ||
		NewBotAI_SaberThrowRecallDue(throwLevel, heldMs, 0, 0, 1))
		return 0;
	if (NewBotAI_SaberThrowHoldProtected(heldMs, passedTarget, headingToTarget) ||
		NewBotAI_SaberThrowRoutingHold(throwLevel, phase, heldMs))
		return 1;
	return !softRecall || NewBotAI_SaberThrowLearnedHold(heldMs, learnedWeight, safeLearnedContext);
}

static inline int NewBotAI_SaberThrowCompletionMs(float range, int force, int knockedDown, int committed)
{
	if (force < 30 || range < 0.0f)
		return 0;
	return knockedDown ? 1400 : range <= 180.0f && committed ? 1200 : 0;
}

static inline int NewBotAI_SaberThrowContextHoldCommitted(int throwLevel, newbotai_throw_phase_t phase,
	int heldMs, int passed, int heading, int safetyRecall, int softRecall,
	float range, int force, int knockedDown, int committed, int learnedWeight, int completionMs)
{
	int completion, budget;
	if (safetyRecall || phase == NEWBOTAI_THROW_RECALL ||
		NewBotAI_SaberThrowExtensionRecallDue(throwLevel, heldMs))
		return 0;
	/* Optional completion/continuation may add protection, never shorten the
	 * original first-pass, routing, or safe pressure budget. */
	if (NewBotAI_SaberThrowWantsHold(throwLevel, phase, heldMs, passed, heading,
		0, softRecall, 0, 0))
		return 1;
	if (throwLevel < 2)
		return 0;
	/* Completing a safe close punish must not depend on an aggressive personality. */
	completion = NEWBOTAI_THROW_MIN_HOLD_MS;
	if (force >= 30 && completionMs > completion)
		completion = completionMs > 1650 ? 1650 : completionMs;
	if (force >= 30 && range >= 0.0f)
	{
		if ((knockedDown || (range <= 180.0f && committed)) && completion < 1200)
			completion = 1200;
		/* Allow bounded travel completion on distant and post-pass intercepts. */
		if (heading && (!passed || phase == NEWBOTAI_THROW_CUT_THROUGH))
		{
			const int travelCompletion = range > 400.0f ? 2200 : range > 240.0f ? 1700 : 1400;
			if (travelCompletion > completion)
				completion = travelCompletion;
		}
		if (knockedDown && completion < 1400)
			completion = 1400;
	}
	budget = completion;
	if (force >= 45 && range >= 0.0f &&
		(heading || knockedDown || committed ||
			phase == NEWBOTAI_THROW_BYPASS || phase == NEWBOTAI_THROW_REAR))
		budget = (throwLevel >= 3 ? 2400 : 2100);
	if (heldMs < completion)
		return 1;
	if (heldMs >= budget)
		return 0;
	if (phase == NEWBOTAI_THROW_BYPASS || phase == NEWBOTAI_THROW_REAR)
		return 1;
	return !softRecall || (learnedWeight >= 8 && (knockedDown || committed) && force >= 50);
}

static inline int NewBotAI_SaberThrowContextHold(int throwLevel, newbotai_throw_phase_t phase,
	int heldMs, int passed, int heading, int safetyRecall, int softRecall,
	float range, int force, int knockedDown, int committed, int learnedWeight)
{
	return NewBotAI_SaberThrowContextHoldCommitted(throwLevel, phase, heldMs, passed, heading,
		safetyRecall, softRecall, range, force, knockedDown, committed, learnedWeight, 0);
}

// Yaw offset (degrees, positive toward the target's lateral motion) for a thrown saber:
// humans trail the moving target by 5-10 degrees until the saber passes it, then switch
// ~9 degrees to the other side so the homing return cuts back through the target.
static inline float NewBotAI_GetSaberThrowAimOffset(int lateralMotionSide, int passedTarget, float enemyDistance)
{
	float t;

	if (!lateralMotionSide)
		return 0.0f;
	if (passedTarget)
		return (lateralMotionSide < 0 ? -1.0f : 1.0f) * NEWBOTAI_THROW_PASS_SWITCH_DEG;
	t = (NEWBOTAI_THROW_TRAIL_RANGE - enemyDistance) / NEWBOTAI_THROW_TRAIL_RANGE;
	if (t < 0.0f)
		t = 0.0f;
	else if (t > 1.0f)
		t = 1.0f;
	return (lateralMotionSide < 0 ? 1.0f : -1.0f) * (NEWBOTAI_THROW_TRAIL_MIN_DEG +
		(NEWBOTAI_THROW_TRAIL_MAX_DEG - NEWBOTAI_THROW_TRAIL_MIN_DEG) * t);
}


// Footing smoother. Opposite movement commands from separate subsystems within a few
// frames make the legs twitch. A sign reversal on one axis is replaced with a stop until
// the current direction has been held for holdMs; stopping is always allowed at once.
#define BOT_FOOTING_HOLD_MIN_MS 150
#define BOT_FOOTING_HOLD_MAX_MS 250

static inline int BotFooting_HoldMs(int skill)
{
	if (skill < 1)
		skill = 1;
	else if (skill > 5)
		skill = 5;
	return BOT_FOOTING_HOLD_MAX_MS - (BOT_FOOTING_HOLD_MAX_MS - BOT_FOOTING_HOLD_MIN_MS) * (skill - 1) / 4;
}

// Returns the axis value to emit. *sign/*since/*lastActive hold the axis state;
// *reversed is set when a reversal was deferred.
static inline int BotFooting_FilterAxis(int desired, int *sign, int *since, int *lastActive,
	int now, int holdMs, int *reversed)
{
	const int d = desired > 0 ? 1 : (desired < 0 ? -1 : 0);

	*reversed = 0;
	if (!d)
	{
		if (*sign && now - *lastActive >= holdMs)
			*sign = 0;
		return 0;
	}
	if (*sign && d != *sign && now - *since < holdMs)
	{
		*reversed = 1;
		return 0;
	}
	if (d != *sign)
	{
		*sign = d;
		*since = now;
	}
	*lastActive = now;
	return desired;
}

// A held button (crouch/walk) may not be pressed again within holdMs of release.
static inline int BotFooting_FilterButton(int desired, int *held, int *releasedAt, int now, int holdMs)
{
	if (desired)
	{
		if (!*held && *releasedAt && now - *releasedAt < holdMs)
			return 0;
		*held = 1;
		return 1;
	}
	if (*held)
	{
		*held = 0;
		*releasedAt = now;
	}
	return 0;
}


// Pursuit jump: in saber-only duels humans followed 21.4% of jumps with a swing inside
// 0.9 s (bots 0.6%), and idle>jump won 91% of 98 human uses. Jump at an opponent who is
// opening the gap, then swing on landing. Full-force air swings hit far less often than
// ground swings (14.6% vs 37.3%), so the base rate there is lower.
#define NEWBOTAI_PURSUIT_FLEE_SPEED 100.0f
#define NEWBOTAI_PURSUIT_MIN_RANGE 96.0f
#define NEWBOTAI_PURSUIT_MAX_RANGE 260.0f
#define NEWBOTAI_PURSUIT_SWING_MS 900
#define NEWBOTAI_PURSUIT_SABER_CHANCE 20
#define NEWBOTAI_PURSUIT_FORCE_CHANCE 8
#define NEWBOTAI_PURSUIT_COOLDOWN_MIN_MS 2200
#define NEWBOTAI_PURSUIT_COOLDOWN_MAX_MS 4200

static inline int NewBotAI_PursuitJumpChance(int saberOnly, int learnedBonus)
{
	int chance = saberOnly ? NEWBOTAI_PURSUIT_SABER_CHANCE : NEWBOTAI_PURSUIT_FORCE_CHANCE;

	if (learnedBonus > BOTLEARN_BONUS_CAP)
		learnedBonus = BOTLEARN_BONUS_CAP;
	else if (learnedBonus < -BOTLEARN_BONUS_CAP)
		learnedBonus = -BOTLEARN_BONUS_CAP;
	chance += learnedBonus / 3;
	if (chance < 0)
		chance = 0;
	else if (chance > 35)
		chance = 35;
	return chance;
}

// enemyApproachSpeed is the enemy's own velocity toward us (negative when fleeing).
static inline int NewBotAI_ShouldPursuitJump(float enemyApproachSpeed, float range, int grounded,
	int enemyAttacking, int selfAttacking, int cooldownReady, int chance, int roll)
{
	if (!grounded || enemyAttacking || selfAttacking || !cooldownReady)
		return 0;
	if (enemyApproachSpeed > -NEWBOTAI_PURSUIT_FLEE_SPEED)
		return 0;
	if (range < NEWBOTAI_PURSUIT_MIN_RANGE || range > NEWBOTAI_PURSUIT_MAX_RANGE)
		return 0;
	return roll <= chance;
}

// Swing once back on the ground inside the human jump-to-swing window.
static inline int NewBotAI_PursuitLandingSwing(int now, int jumpTime, int grounded, float range, float swingRange)
{
	return jumpTime > 0 && grounded && now - jumpTime > 120 &&
		now - jumpTime <= NEWBOTAI_PURSUIT_SWING_MS && range <= swingRange;
}

// Burst length before a soft exposure (health behind, no landed hit) ends it. Humans'
// 3-4 swing chains won over 90%; bots chained 0.09 attacks per swing end vs 0.72.
static inline int NewBotAI_SaberBurstLimit(int skill, int learnedPreference)
{
	int limit = 2;

	if (skill >= 6)
		limit++;
	if (learnedPreference > 0)
		limit++;
	return limit > 4 ? 4 : limit;
}

static inline int NewBotAI_SaberBurstCompleteScaled(newbotai_saber_family_t family, int acceptedAttacks,
	int hardExposed, int softExposed, int limit)
{
	if (family != NEWBOTAI_SABER_BURST)
		return 0;
	if (acceptedAttacks >= 2 && hardExposed)
		return 1;
	return acceptedAttacks >= limit && softExposed;
}

// Low-health escape style. Bots back-pedalled 81% of the time at 40 HP or less (humans
// 23%) and only half as often opened 150+ units of distance.
typedef enum
{
	NEWBOTAI_ESCAPE_BACKPEDAL = 0,
	NEWBOTAI_ESCAPE_DIAGONAL,
	NEWBOTAI_ESCAPE_JUMP,
	NEWBOTAI_ESCAPE_CIRCLE_JUMP
} newbotai_escape_style_t;

#define NEWBOTAI_ESCAPE_LOW_HEALTH 40
// Circle-jump escape share while still healthy (saber-only duels always count as healthy).
#define NEWBOTAI_ESCAPE_HEALTHY_CIRCLE_PERCENT 35

// Circle jumps (A/D start, turn away, jump) opened 150u+ within ~0.7s in 76% of human
// takeoffs (n=21) vs 55% for straight backward jumps (n=314); bots that turned away before
// jumping managed 85% (n=46) vs 46% backward (n=207). Query: dueltrack geometry takeoffs
// (vz > 150 from ground, range < 200, moving away > 100u/s), style by facing and the lateral
// speed 2 samples earlier, gain = range 15 samples later minus takeoff range.
static inline newbotai_escape_style_t NewBotAI_ChooseEscapeStyle(int ourTotalHealth, int sideAllowed,
	int jumpReady, int learnedHopBonus, int roll)
{
	int diagonal, jumpWeight, circle, total;

	if (roll < 0)
		roll = -roll;
	if (learnedHopBonus > BOTLEARN_BONUS_CAP)
		learnedHopBonus = BOTLEARN_BONUS_CAP;
	else if (learnedHopBonus < -BOTLEARN_BONUS_CAP)
		learnedHopBonus = -BOTLEARN_BONUS_CAP;
	if (ourTotalHealth > NEWBOTAI_ESCAPE_LOW_HEALTH)
	{
		if (sideAllowed && jumpReady &&
			roll % 100 < NEWBOTAI_ESCAPE_HEALTHY_CIRCLE_PERCENT + learnedHopBonus / 3)
			return NEWBOTAI_ESCAPE_CIRCLE_JUMP;
		// Saber-only dueltracks, retreat 250ms after a swing ends (geometry radial/lateral
		// speed): with the opponent swinging, straight back was hit within 900ms 23.7% of
		// the time (n=393) vs 10.5% back-diagonal (n=124) and 4% sideways; without, 7.7% vs
		// 5.5%. Straight back-pedal is only kept when no side step is allowed.
		return sideAllowed ? NEWBOTAI_ESCAPE_DIAGONAL : NEWBOTAI_ESCAPE_BACKPEDAL;
	}
	diagonal = sideAllowed ? 45 : 0;
	jumpWeight = jumpReady ? 30 + learnedHopBonus / 2 : 0;
	if (jumpWeight < 0)
		jumpWeight = 0;
	circle = sideAllowed ? jumpWeight : 0;
	total = 25 + diagonal + jumpWeight + circle;
	roll = roll % total;
	if (roll < diagonal)
		return NEWBOTAI_ESCAPE_DIAGONAL;
	if (roll < diagonal + jumpWeight)
		return NEWBOTAI_ESCAPE_JUMP;
	if (roll < diagonal + jumpWeight + circle)
		return NEWBOTAI_ESCAPE_CIRCLE_JUMP;
	return NEWBOTAI_ESCAPE_BACKPEDAL;
}

// Circle-jump escape: strafe sideways (A or D) to build speed, turn the view toward that
// side while holding W + the same strafe so the run arcs away from the opponent, then jump
// at speed and turn back to face them in the air. Human A/D escape takeoffs (n=632, range
// ~58u, 260u/s: 157 away + 108 lateral) faced 37 degrees off the opponent (p75 69) and
// 22-32 degrees in the air; they chained another hop within 1.5s only ~10% of the time
// in force duels (6% saber-only) and gained ~120u over 1s.
#define NEWBOTAI_CIRCLE_SIDE_MS 120
#define NEWBOTAI_CIRCLE_TURN_DEG 70.0f
#define NEWBOTAI_CIRCLE_AIR_DEG 25.0f
#define NEWBOTAI_CIRCLE_ARC_DEG 20.0f
#define NEWBOTAI_CIRCLE_JUMP_DEG 40.0f
#define NEWBOTAI_CIRCLE_TAKEOFF_MAX_MS 900
#define NEWBOTAI_CIRCLE_AIR_MAX_MS 1400
#define NEWBOTAI_CIRCLE_LAND_MS 200
#define NEWBOTAI_CIRCLE_FORCE_CHAIN_HOPS 2
#define NEWBOTAI_CIRCLE_CHAIN_RANGE 250

// Yaw offset (degrees, added to the yaw toward the enemy) the view should turn to.
// D (side > 0) moves toward yaw - 90, so the turn follows the strafe direction. A chained
// retreat keeps the run heading; a final hop turns back toward the opponent in the air.
static inline float NewBotAI_CircleEscapeYawOffset(int elapsedMs, int side, int jumped,
	int chaining)
{
	const float sign = side < 0 ? 1.0f : -1.0f;

	if (elapsedMs < NEWBOTAI_CIRCLE_SIDE_MS)
		return 0.0f;
	if (jumped && !chaining)
		return sign * NEWBOTAI_CIRCLE_AIR_DEG;
	return sign * NEWBOTAI_CIRCLE_TURN_DEG;
}

// Inputs for the circle jump. turnedDeg is how far the view has actually turned toward the
// strafe side (0 = facing the enemy); jumpedMs is the time since the latest takeoff (-1
// before the first jump). Returns 0 when the escape is over, 1 while running, 2 when this
// frame starts another chained hop (the caller spends one of chainHopsLeft).
static inline int NewBotAI_CircleEscapeInputs(int elapsedMs, float turnedDeg, int grounded,
	int jumpedMs, int side, int chainHopsLeft, int enemyRange, int *forward, int *right, int *jump)
{
	const int chaining = chainHopsLeft > 0 && enemyRange < NEWBOTAI_CIRCLE_CHAIN_RANGE;

	side = side < 0 ? -1 : 1;
	*forward = *right = *jump = 0;
	if (jumpedMs < 0)
	{
		if (elapsedMs < 0 || elapsedMs >= NEWBOTAI_CIRCLE_TAKEOFF_MAX_MS || !grounded)
			return 0;
		*right = side;
		if (turnedDeg >= NEWBOTAI_CIRCLE_ARC_DEG)
			*forward = 1;
		*jump = turnedDeg >= NEWBOTAI_CIRCLE_JUMP_DEG;
		return 1;
	}
	if (jumpedMs >= NEWBOTAI_CIRCLE_AIR_MAX_MS)
		return 0;
	/* Facing back toward the opponent, W would carry us into them: air-strafe only. */
	*forward = chaining;
	*right = side;
	if (grounded && jumpedMs >= NEWBOTAI_CIRCLE_LAND_MS)
	{
		if (!chaining)
		{
			*forward = *right = 0;
			return 0;
		}
		*jump = 1;
		return 2;
	}
	return 1;
}

static inline int NewBotAI_CircleEscapeChainHops(int saberOnlyDuel, int ourForce)
{
	if (ourForce < 10)
		return 0;
	return saberOnlyDuel ? 1 : NEWBOTAI_CIRCLE_FORCE_CHAIN_HOPS;
}

// Planting: bots took 17.4% of hits standing still (humans 8.1%). Break a stall that
// lasts this long within this range when not attacking or locked.
#define NEWBOTAI_STALL_RANGE 150.0f
#define NEWBOTAI_STALL_SPEED 40.0f
#define NEWBOTAI_STALL_MS 600
#define NEWBOTAI_STALL_BREAK_MS 450

static inline int NewBotAI_StallBreakDue(int now, int *stillSince, float speed2D, float range,
	int grounded, int busy)
{
	if (!grounded || busy || speed2D >= NEWBOTAI_STALL_SPEED || range > NEWBOTAI_STALL_RANGE)
	{
		*stillSince = 0;
		return 0;
	}
	if (!*stillSince)
	{
		*stillSince = now;
		return 0;
	}
	if (now - *stillSince >= NEWBOTAI_STALL_MS)
	{
		*stillSince = 0;
		return 1;
	}
	return 0;
}

// Sweep chains (dueltrack (2) saber-only sessions): humans linked 70% of swings into
// another, bots 7.5%. Yellow chains ran 2-4 swings (1:52 2:54 3:46 4:11), staff chains
// averaged 2.75 with 45 of 3+; links alternate L2R/R2L ~300ms start to start. Chained
// swings landed at least once in 46% (yellow) / 37% (staff) of chains vs 25% / 14% for
// isolated swings, at 65-110u. Stance ids follow saberAnimLevel (SS_MEDIUM 2, SS_STAFF 7).
#define NEWBOTAI_STANCE_MEDIUM 2
#define NEWBOTAI_STANCE_STAFF 7
#define NEWBOTAI_SWEEP_CHAIN_MAX_RANGE 120.0f
#define NEWBOTAI_SWEEP_STANCE_FAN_SCALE 1.4f

static inline int NewBotAI_IsSweepStance(int stance)
{
	return stance == NEWBOTAI_STANCE_MEDIUM || stance == NEWBOTAI_STANCE_STAFF;
}

// Planned chain length rolled when a chain opens (roll 1-100); 0 = no planned length.
static inline int NewBotAI_SweepChainTarget(int stance, int roll)
{
	if (stance == NEWBOTAI_STANCE_MEDIUM)
		return roll <= 50 ? 2 : (roll <= 90 ? 3 : 4);
	if (stance == NEWBOTAI_STANCE_STAFF)
		return roll <= 35 ? 3 : (roll <= 70 ? 4 : (roll <= 90 ? 5 : 6));
	return 0;
}

// Link without the random link roll while short of the planned length and still in reach.
static inline int NewBotAI_SweepChainForceLink(int swingsDone, int target, float enemyDistance2D)
{
	return target > 0 && swingsDone < target && enemyDistance2D <= NEWBOTAI_SWEEP_CHAIN_MAX_RANGE;
}

static inline float NewBotAI_SweepStanceFanBias(float fanBias, int stance)
{
	if (fanBias <= 0.0f || !NewBotAI_IsSweepStance(stance))
		return fanBias;
	fanBias *= NEWBOTAI_SWEEP_STANCE_FAN_SCALE;
	return fanBias > 100.0f ? 100.0f : fanBias;
}

// Saber-only answer to an enemy swing starting within 120u (same sessions, bot movement
// over the next 250ms): from 90-120u backing off was hit 2% (holding 24%); from 60-90u
// stepping in was hit 4% vs retreating 24%; under 60u retreating was hit 51%. Counter-
// swinging into the live swing was the worst answer (38.5%), so it waits for the gap.
#define NEWBOTAI_SWEEP_BACKOFF_MAX_RANGE 120.0f
#define NEWBOTAI_SWEEP_BACKOFF_MIN_RANGE 90.0f
#define NEWBOTAI_SWEEP_STEPIN_MIN_RANGE 60.0f
#define NEWBOTAI_SWEEP_PUNISH_WINDOW_MS 300
#define NEWBOTAI_SWEEP_PUNISH_RANGE 110.0f
// An enemy linking swings within this gap is sweep-chaining; don't charge in from outside reach.
#define NEWBOTAI_SWEEP_CHAIN_LINK_MS 400
#define NEWBOTAI_SWEEP_NO_CHARGE_RANGE 170.0f

static inline newbotai_swing_dodge_t NewBotAI_GetSaberOnlySweepResponse(float enemyDistance2D,
	int mistakeChance, int mistakeRoll, int styleRoll)
{
	if (enemyDistance2D > NEWBOTAI_SWEEP_BACKOFF_MAX_RANGE)
		return NEWBOTAI_SWING_DODGE_NONE;
	if (mistakeChance > 0 && mistakeRoll > 0 && mistakeRoll <= mistakeChance)
		return NEWBOTAI_SWING_DODGE_BACKPEDAL;
	if (enemyDistance2D >= NEWBOTAI_SWEEP_BACKOFF_MIN_RANGE)
		return NEWBOTAI_SWING_DODGE_LATERAL;
	if (enemyDistance2D >= NEWBOTAI_SWEEP_STEPIN_MIN_RANGE)
		return styleRoll <= 60 ? NEWBOTAI_SWING_DODGE_ADVANCE : NEWBOTAI_SWING_DODGE_NONE;
	return styleRoll <= 70 ? NEWBOTAI_SWING_DODGE_ADVANCE : NEWBOTAI_SWING_DODGE_NONE;
}

static inline int NewBotAI_SweepPunishReady(int msSinceEnemySwingEnd, float range2D, int alreadyPunished)
{
	return !alreadyPunished && msSinceEnemySwingEnd >= 0 &&
		msSinceEnemySwingEnd <= NEWBOTAI_SWEEP_PUNISH_WINDOW_MS && range2D <= NEWBOTAI_SWEEP_PUNISH_RANGE;
}

static inline int NewBotAI_EnemySweepChainCount(int previousCount, int msSincePreviousEnd)
{
	return (msSincePreviousEnd >= 0 && msSincePreviousEnd <= NEWBOTAI_SWEEP_CHAIN_LINK_MS) ?
		previousCount + 1 : 1;
}

// Hold position (no forward) while an enemy sweep-chains just outside reach.
static inline int NewBotAI_ShouldHoldOffSweeper(int enemyChain, int enemySwinging, float enemyDistance2D)
{
	return enemySwinging && enemyChain >= 2 && enemyDistance2D > NEWBOTAI_SWEEP_BACKOFF_MAX_RANGE &&
		enemyDistance2D <= NEWBOTAI_SWEEP_NO_CHARGE_RANGE;
}

// Saber-only play cannot heal, so low health does not change it (the low-HP escape styles
// and health-based retreats apply to full-force play only).
static inline int NewBotAI_EscapeHealthFor(int ourTotalHealth, int saberOnly)
{
	return saberOnly ? 100 : ourTotalHealth;
}

/* Light-side vs dark-side burst economy. Bank FP between bursts instead of spending
 * the escape reserve just because the bot still holds a health or Force lead. */
static inline float NewBotAI_LightBurstAggression(int absorbActive, int force)
{
	if (!absorbActive || force < 40)
		return 0.0f;
	if (force >= 90) return 0.6f;
	if (force >= 80) return 0.45f;
	if (force >= 60) return 0.3f;
	return 0.15f;
}

static inline int NewBotAI_LightBurstSpent(int force, int healthLead, int forceLead)
{
	(void)healthLead;
	(void)forceLead;
	return force < 40;
}

static inline int NewBotAI_LightBurstCommitted(int force, int ppkStage,
	int throwCombo, int kickScheduled)
{
	return force >= 10 && (ppkStage || throwCombo || kickScheduled);
}

static inline int NewBotAI_FinishingPressure(int enemyHealth, int enemyArmor,
	float range, int visible, int kickDamage, int kickReady, int throwDamage,
	int throwReady, int swingReady, int defenseRequired)
{
	if (defenseRequired || !visible || enemyHealth <= 0 ||
		!isfinite(range) || range < 0.0f)
		return 0;
	if (enemyArmor < 0) enemyArmor = 0;
	return (kickReady && kickDamage > 0 && enemyHealth <= kickDamage && range <= 384.0f) ||
		(throwReady && throwDamage > 0 && enemyHealth + enemyArmor <= throwDamage && range <= 640.0f) ||
		(swingReady && enemyHealth + enemyArmor <= 20 && range <= 120.0f);
}

static inline int NewBotAI_LightBurstRecoveryReady(int force, int maxForce,
	int absorbCost, int health, int maxHealth, int canHeal, int absorbActive,
	int reentry)
{
	if (maxForce <= 0) maxForce = 100;
	if (absorbCost < 0) return 0;
	if (!NewBotAI_LightRecoveryHealthReady(health, maxHealth, canHeal))
		return 0;
	if (absorbActive && reentry)
		return force >= maxForce * 9 / 10 - absorbCost;
	return force >= maxForce * 9 / 10;
}

/* Health alone only ends a burst when it is critical or the burst edge is gone. */
static inline int NewBotAI_LightHealthRetreat(int needsRecovery, int health, int maxHealth,
	int burstSpent)
{
	if (!needsRecovery)
		return 0;
	if (maxHealth <= 0)
		maxHealth = 100;
	return burstSpent || health * 100 <= maxHealth * 40;
}

/* Absorb running out: with FP to spare, push-stun the opponent, drop Absorb and regenerate. */
static inline int NewBotAI_AbsorbResetWanted(int absorbActive, int remainingMs, int force)
{
	if (!absorbActive || force < 20)
		return 0;
	return (remainingMs > 0 && remainingMs <= 2500) || force <= 25;
}

/* Resetting Absorb must not shorten the recovery reserve. */
static inline int NewBotAI_LightRecoveryReserve(int resetHold)
{
	(void)resetHold;
	return 40;
}

static inline int NewBotAI_AbsorbResetReenterReady(int force, int absorbCost)
{
	return absorbCost >= 0 && force >= 90 && force >= absorbCost + 40;
}

/* Retreating light-side bots keep shoving a following opponent off every 600 ms. */
static inline int NewBotAI_RetreatPushSpam(int lightSide, int recovering, int now,
	int lastPush, int force, int absorbActive)
{
	return lightSide && recovering && now - lastPush >= 600 &&
		force >= (absorbActive ? 30 : 25);
}

/* A retreat can break the line of sight to the opponent for a few frames (sideways
 * footwork, a thin ray clipping the geometry). Keep treating the opponent as seen for a
 * short time while retreating inside the target distance; real cover outlasts it. */
#define NEWBOTAI_RETREAT_SIGHT_GRACE_MS 600
static inline int NewBotAI_RetreatSightGrace(int retreating, int sinceSeenMs, float distance,
	float targetDistance)
{
	return retreating && sinceSeenMs >= 0 && sinceSeenMs <= NEWBOTAI_RETREAT_SIGHT_GRACE_MS &&
		isfinite(distance) && (targetDistance <= 0.0f || distance <= targetDistance);
}

/* Known opponents inside the target distance stay reactive without line of sight. */
static inline int NewBotAI_EnemyAwareRange(int visible, int seenRecently, int engaged,
	float distance, float targetDistance)
{
	if (visible)
		return 1;
	return (seenRecently || engaged) && isfinite(distance) &&
		(targetDistance <= 0.0f || distance <= targetDistance);
}

/* A vertical wallrun needs a tall flat wall in front of a bot that is moving into it, and a
 * cooldown after a failed attempt so a bad wall is not retried every think. */
#define NEWBOTAI_WALLRUN_MIN_SPEED 120.0f
#define NEWBOTAI_WALLRUN_FAIL_COOLDOWN_MS 4000
static inline int NewBotAI_WallrunFeasible(int grounded, int levitation, float speed,
	int wallTallEnough, int sinceFailMs)
{
	return grounded && levitation >= 1 && speed >= NEWBOTAI_WALLRUN_MIN_SPEED &&
		wallTallEnough && (sinceFailMs < 0 || sinceFailMs >= NEWBOTAI_WALLRUN_FAIL_COOLDOWN_MS);
}

/* PTK is a commitment: the opponent may open up before the pull or throw lands, so a lane
 * that is merely "workable" (aware, in range, roughly facing) stays open. */
static inline int NewBotAI_PTKLaneOpen(int stable, int aware, float range, float facingError)
{
	return stable || (aware && isfinite(range) && range <= 512.0f &&
		isfinite(facingError) && facingError <= 70.0f);
}

/* Weight that keeps PTK in the mix whenever it is legal, scaled up with a full budget. */
static inline int NewBotAI_PTKBaselineBonus(int force, int budget, int aggressionWeight)
{
	if (aggressionWeight < 0) aggressionWeight = 0;
	if (aggressionWeight > 100) aggressionWeight = 100;
	return force >= budget ? 25 + aggressionWeight / 4 : 10;
}

/* Lanes that are not stable are discounted instead of vetoed. */
static inline int NewBotAI_PTKUnstableScale(int weight, int stable)
{
	return stable ? weight : (weight * 70) / 100;
}

/* A planned PTK below its budget keeps its FP: no plain throw spends the reserve. */
static inline int NewBotAI_PTKReserveBlocksThrow(int ptkWeight, int force, int budget,
	int holdingForPTK, int antiDrainDump)
{
	return ptkWeight > 0 && holdingForPTK && force < budget && !antiDrainDump;
}

/* A throw that follows a pull/push stun, a displacement or a PTK combo goes straight at the
 * opponent. Only a standalone flying throw plans a route around their defense. */
static inline int NewBotAI_SaberThrowDirectIntent(int ptkChain, int forceStunned,
	float enemySpeed)
{
	return ptkChain || forceStunned || (isfinite(enemySpeed) && enemySpeed >= 280.0f);
}

#endif
