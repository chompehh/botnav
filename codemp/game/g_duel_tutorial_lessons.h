#ifndef G_DUEL_TUTORIAL_LESSONS_H
#define G_DUEL_TUTORIAL_LESSONS_H

#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* These bit positions are the FP_* indices in q_shared.h. */
enum {
	DUEL_CURRICULUM_HEAL = 0, DUEL_CURRICULUM_JUMP = 1,
	DUEL_CURRICULUM_SPEED = 2, DUEL_CURRICULUM_PUSH = 3,
	DUEL_CURRICULUM_PULL = 4, DUEL_CURRICULUM_GRIP = 6,
	DUEL_CURRICULUM_LIGHTNING = 7, DUEL_CURRICULUM_RAGE = 8,
	DUEL_CURRICULUM_PROTECT = 9, DUEL_CURRICULUM_ABSORB = 10,
	DUEL_CURRICULUM_DRAIN = 13, DUEL_CURRICULUM_THROW = 17,
	DUEL_CURRICULUM_POWER_COUNT = 18
};

typedef enum {
	DUEL_CURRICULUM_LITERAL,
	DUEL_CURRICULUM_MINIMUM_FP,
	DUEL_CURRICULUM_THRESHOLD_AND_COST,
	DUEL_CURRICULUM_ACTION_COST,
	DUEL_CURRICULUM_TWO_COSTS_SUM,
	DUEL_CURRICULUM_VALUE,
	DUEL_CURRICULUM_TWO_VALUES,
	DUEL_CURRICULUM_TWO_VALUES_REVERSED,
	DUEL_CURRICULUM_COST_AND_VALUE,
	DUEL_CURRICULUM_PAIR_THROW_DAMAGE,
	DUEL_CURRICULUM_PTK_EXAMPLE,
	DUEL_CURRICULUM_DRAIN_EXCHANGE
} duel_curriculum_format_t;

typedef enum {
	DUEL_VALUE_HEAL_GAIN,
	DUEL_VALUE_GRIP_START_COST,
	DUEL_VALUE_GRIP_HOLD_COST,
	DUEL_VALUE_GRIP_HOLD_MS,
	DUEL_VALUE_DRAIN_SHOT_COST,
	DUEL_VALUE_DRAIN_SHOT_MS,
	DUEL_VALUE_DRAIN_TARGET_LOSS,
	DUEL_VALUE_DRAIN_HEAL_GAIN,
	DUEL_VALUE_DRAIN_TARGET_REGEN_DELAY_MS,
	DUEL_VALUE_DRAIN_SELF_REGEN_DELAY_MS,
	DUEL_VALUE_THROW_BASE_DAMAGE,
	DUEL_VALUE_FLIPKICK_BASE_DAMAGE,
	DUEL_VALUE_RAGE_HEALTH_DRAIN,
	DUEL_VALUE_RAGE_DRAIN_MS,
	DUEL_VALUE_LIGHTNING_SHOT_COST,
	DUEL_VALUE_LIGHTNING_SHOT_MS,
	DUEL_VALUE_LIGHTNING_BASE_MAX,
	DUEL_CURRICULUM_VALUE_COUNT
} duel_curriculum_value_t;

typedef struct {
	const char *text;
	int advanced;
	int fullForce;
	unsigned int requiredPowers;
	unsigned int level2Powers;
	unsigned int level3Powers;
	duel_curriculum_format_t format;
	int formatPower;
	int formatArg;
} duel_curriculum_lesson_t;

typedef struct {
	/* Only set a bit for an actual, current activation threshold. */
	unsigned int validMinimums;
	int minimumFP[DUEL_CURRICULUM_POWER_COUNT];
	/* Initial expenditure, distinct from activation threshold. */
	unsigned int validActionCosts;
	int actionCost[DUEL_CURRICULUM_POWER_COUNT];
	/* Values describe the current mechanics under the conditions in the text. */
	unsigned int validValues;
	int values[DUEL_CURRICULUM_VALUE_COUNT];
} duel_curriculum_inputs_t;

#define DC_POWER(p) (1u << DUEL_CURRICULUM_##p)
#define DC_LESSON(t,a,m,p,l2,l3) {t,a,m,p,l2,l3,DUEL_CURRICULUM_LITERAL,-1,-1}
#define DC_COST(t,p) {t,0,1,DC_POWER(p),0,0,DUEL_CURRICULUM_MINIMUM_FP,DUEL_CURRICULUM_##p,-1}
#define DC_START(t,p) {t,0,1,DC_POWER(p),0,0,DUEL_CURRICULUM_THRESHOLD_AND_COST,DUEL_CURRICULUM_##p,-1}
#define DC_STARTA(t,p) {t,1,1,DC_POWER(p),0,0,DUEL_CURRICULUM_THRESHOLD_AND_COST,DUEL_CURRICULUM_##p,-1}
#define DC_ACT(t,a,p) {t,a,1,DC_POWER(p),0,0,DUEL_CURRICULUM_ACTION_COST,DUEL_CURRICULUM_##p,-1}
#define DC_ACT2(t,a,p,q) {t,a,1,DC_POWER(p)|DC_POWER(q),0,0,DUEL_CURRICULUM_ACTION_COST,DUEL_CURRICULUM_##p,-1}
#define DC_PAIR(t,a,p,q) {t,a,1,DC_POWER(p)|DC_POWER(q),0,0,DUEL_CURRICULUM_TWO_COSTS_SUM,DUEL_CURRICULUM_##p,DUEL_CURRICULUM_##q}
#define DC_PULL_THROW(t,a) {t,a,1,DC_POWER(PULL)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_PAIR_THROW_DAMAGE,DUEL_CURRICULUM_PULL,DUEL_CURRICULUM_THROW}
#define DC_PTK_EXAMPLE(t,a) {t,a,1,DC_POWER(PULL)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_PTK_EXAMPLE,-1,-1}
#define DC_DRAIN_EXCHANGE(t) {t,0,1,DC_POWER(DRAIN),DC_POWER(DRAIN),0,DUEL_CURRICULUM_DRAIN_EXCHANGE,-1,-1}
#define DC_VALUE(t,a,p,v) {t,a,1,p,0,0,DUEL_CURRICULUM_VALUE,DUEL_VALUE_##v,-1}
#define DC_ANYVALUE(t,a,v) {t,a,0,0,0,0,DUEL_CURRICULUM_VALUE,DUEL_VALUE_##v,-1}
#define DC_VALUES(t,a,p,v,w) {t,a,1,p,0,0,DUEL_CURRICULUM_TWO_VALUES,DUEL_VALUE_##v,DUEL_VALUE_##w}
#define DC_ACT_VALUE(t,a,p,v) {t,a,1,DC_POWER(p),0,0,DUEL_CURRICULUM_COST_AND_VALUE,DUEL_CURRICULUM_##p,DUEL_VALUE_##v}
#define DC_B(t,p) DC_LESSON(t,0,1,p,0,0)
#define DC_A(t,p) DC_LESSON(t,1,1,p,0,0)
#define DC_BT(t) DC_LESSON(t,0,1,DC_POWER(THROW),DC_POWER(THROW),DC_POWER(THROW))
#define DC_AT(t) DC_LESSON(t,1,1,DC_POWER(THROW),DC_POWER(THROW),DC_POWER(THROW))

static const duel_curriculum_lesson_t g_duelCurriculumLessons[] = {
	/* Tier B: Foundation - B1 Controls, Loadout & Early Health Management */
	{"^7Bind Push, Pull, Throw, Grip, Drain, and Heal to keys near WASD so you never cycle powers mid-duel.",0,1,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Place Grip on a key that lets you keep fingers free for WASD and jump so you can steer and kick cleanly.",0,1,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Bind Drain to an accessible key like Shift so you can tap or hold Drain while moving and aiming smoothly.",0,1,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Run level 3 Push, Pull, and Saber Throw; take level 3 Drain on Dark Side, or Heal and Absorb on Light Side.",0,1,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Heal or Drain often in force duels: ^1damage^7 happens fast, so build toward 100 ^1HP^7 before spending heavy ^5FP^7 on attacks.",0,1,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Manage your ^1HP^7 lead: at 80 ^1HP^7 vs 40, press steadily while keeping 20+ ^5FP^7 for Pull; at 40 ^1HP^7 vs 80, make space to Drain.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* B2. Push & Pull Fundamentals */
	{"^7Push spends %d ^5FP^7 to knock opponents back, creating breathing room when you need space or an interrupt.",0,1,DC_POWER(PUSH),0,0,DUEL_CURRICULUM_ACTION_COST,DUEL_CURRICULUM_PUSH,-1},
	{"^7Pull spends %d ^5FP^7 to yank opponents toward you, setting up close-range kicks and saber attacks.",0,1,DC_POWER(PULL),0,0,DUEL_CURRICULUM_ACTION_COST,DUEL_CURRICULUM_PULL,-1},
	{"^7Pull executes faster than Push, letting you recover first and start follow-up attacks sooner.",0,1,DC_POWER(PUSH)|DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Push is slightly slower than Pull, and creates a ^3Grounded Stun^7 when a grounded defender counters it.",0,1,DC_POWER(PUSH)|DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Grounded Stun^7 happens on grounded targets with 20+ ^5FP^7; Push's slightly longer stun opens a clean saber throw.",0,1,DC_POWER(PUSH)|DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Displacement applies to airborne targets and grounded targets under 20 ^5FP^7; Push and Pull move them instead of stunning.",0,1,DC_POWER(PUSH)|DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Swinging your saber or channeling Force powers also leaves you open to displacement instead of a ^3Grounded Stun^7.",0,1,DC_POWER(PUSH)|DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Push toward open space rather than into a nearby wall so the opponent does not rebound right back into saber range.",0,1,DC_POWER(PUSH),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Avoid getting backed into walls and corners; bait a Push, Pull, and/or ^3flipkick^7 as a last resort.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Spam Pull to bring an escaping opponent back into range; if they are running, they have a disadvantage or want range.",0,1,DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Players below 20 ^5FP^7 lose their ^3Grounded Stun^7, leaving them wide open to displacement and follow-up kicks.",0,1,DC_POWER(PUSH)|DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* B3. Foundational Strafe Jumping */
	{"^7Strafe jump by holding W + A or W + D, jumping, and turning smoothly toward your strafe side to build speed.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Aim roughly 20 to 30 degrees off your travel direction while strafe jumping; widening slightly as your speed builds.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Keep your yaw turn slow and steady in the air; jerking your view too fast overshoots the angle and loses speed.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Keep hopping during duels: chaining strafe jumps accelerates your speed and keeps your landing spot hard to read.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* B4. Flipkick & Sidekick Mechanics */
	{"^7^3Flipkick^7 is a wall-flip off your opponent: get close, hold forward, and double-tap jump as you rise into them.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Flipkick^7 deals %d base ^1damage^7, bypasses ^1armor^7 completely, and knocks opponents flat onto the ground.",0,0,0,0,0,DUEL_CURRICULUM_VALUE,DUEL_VALUE_FLIPKICK_BASE_DAMAGE,-1},
	{"^7You only need to hold forward during the two jump taps of a ^3flipkick^7; once airborne, steer freely with WASD.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Hold backward after triggering a ^3flipkick^7 to bounce up to ten feet away from close-range saber retaliation.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Keep holding forward through a ^3flipkick^7 to land directly on top of your target for an immediate second kick.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7You can trigger Force powers like Pull mid-^3flipkick^7, and your Force pool continues regenerating while you are airborne.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Sidekick^7 (hold A or D and tap jump once) executes faster than ^3flipkick^7 and delivers strong horizontal knockback.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Sidekick^7 halts your Force regeneration until your feet touch the ground; strafe away immediately after landing the kick.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7In TaystJK, you can bind ^3flipkick^7 directly in the JAPro controls menu instead of timing double-jumps manually.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Approach at a slight angle before flipkicking so a missed kick leaves you beside their swing arc rather than in front.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* B5. Pullkick (PK) Execution */
	{"^7^3Pullkick^7 (^3PK^7) is your bread and butter: spend %d ^5FP^7 to Pull a displaced or vulnerable target, then ^3flipkick^7 on arrival.",0,1,DC_POWER(PULL),0,0,DUEL_CURRICULUM_ACTION_COST,DUEL_CURRICULUM_PULL,-1},
	{"^7Look directly at your target when pulling for a ^3PK^7 and press ^3flipkick^7 roughly half a second after the Pull connects.",0,1,DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Pull opponents for a ^3PK^7 while they are jumping, knocked down, swinging their saber, or using Drain, Grip, or Speed.",0,1,DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7When pulling a knocked-down opponent, pause briefly before kicking so they do not slide underneath you.",0,1,DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Pulling an airborne target into a ^3flipkick^7 knocks them flat; follow immediately with a second ^3PK^7 while they are down.",0,1,DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7If they push you away after a knockdown ^3PK^7, Pull again right away to bring them back into range.",0,1,DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Chain PKs rapidly by pressing Pull while still airborne in your ^3flipkick^7 to close the gap before they stand up.",0,1,DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7When a knocked-down opponent stays flat, they are 40% harder to hit with a raw ^3flipkick^7; Pull them first to line up the kick.",0,1,DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Pulling an opponent near a wall shortens their travel distance; trigger your ^3flipkick^7 earlier than you would in open space.",0,1,DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Confirm that your Pull actually displaced the target before committing to the ^3flipkick^7 so you do not jump into a swing.",0,1,DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* B6. Grip Defense & Gripkick (GK) Basics */
	{"^7Grip requires %d ^5FP^7 to start and spends %d ^5FP^7 on grab, plus 1 ^5FP^7 per hold tick; save enough ^5FP^7 to kick or escape.",0,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_THRESHOLD_AND_COST,DUEL_CURRICULUM_GRIP,-1},
	{"^7A gripped target naturally hovers ten feet in front of your crosshair, and you run and jump faster than they drift.",0,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Look downward while holding Grip; since your target cannot pass through the floor, they slide right next to your feet.",0,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Gripkick^7 (^3GK^7): Grip your target, look down to pull them close, and ^3flipkick^7 while holding them in place.",0,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Level 3 Grip deals 40 choke ^1damage^7 after 3 seconds; three 20-^1damage^7 kicks plus choke equals 100 ^1HP^7.",0,1,DC_POWER(GRIP),DC_POWER(GRIP),DC_POWER(GRIP),DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7To break an enemy Grip, read the backdrop to spot where they stand, snap your aim to them, and Pull or Push.",0,1,DC_POWER(PUSH)|DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Pull recovers faster (up to 4 pulls per Grip vs 3 pushes) to counter close; Push helps push them away when low on ^1HP^7.",0,1,DC_POWER(PUSH)|DC_POWER(PULL),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Never bring a gripped opponent back to the same room backdrop between kicks, or they will snap-turn and Pull free.",0,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Shift your angle around the room between each kick in a ^3GK^7 so the opponent loses track of your position.",0,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Grip from mid-range rather than point-blank so the victim cannot immediately ^3flipkick^7 you during the grab animation.",0,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Grip when your opponent is focused elsewhere or mid-fan rather than charging straight into their crosshair.",0,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7After Grip ends or breaks, check where the target landed before swinging so you do not slash empty air.",0,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Vary your ^3PK^7 and ^3GK^7 entries with lateral strafe jumps so your opponent cannot pre-swing into a straight-line rush.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* B7. Saber Throw & Pull-Throw-Kick (PTK) */
	{"^7Saber throw deals %d base ^1damage^7 on contact and catches opponents while they swing, cast Force, or recover.",0,1,DC_POWER(THROW),0,0,DUEL_CURRICULUM_VALUE,DUEL_VALUE_THROW_BASE_DAMAGE,-1},
	{"^7Throw spends %d ^5FP^7 on launch, and your normal Force regeneration pauses while the blade is flying through the air.",0,1,DC_POWER(THROW),0,0,DUEL_CURRICULUM_ACTION_COST,DUEL_CURRICULUM_THROW,-1},
	{"^7Aim level 3 Throw like a laser pointer: your flying blade steers straight toward whatever surface or player you trace.",0,1,DC_POWER(THROW),DC_POWER(THROW),DC_POWER(THROW),DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7If you throw far across the room and then aim at a nearby wall, your blade immediately backtracks to the new point.",0,1,DC_POWER(THROW),DC_POWER(THROW),DC_POWER(THROW),DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Start throws aimed directly at your opponent, then flick your crosshair to an unguarded side at the last instant to hit.",0,1,DC_POWER(THROW),DC_POWER(THROW),DC_POWER(THROW),DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Leading a throw too early to one side lets your opponent turn and block; hide the curve until the blade closes in.",0,1,DC_POWER(THROW),DC_POWER(THROW),DC_POWER(THROW),DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Push (%d ^5FP^7) + Throw (%d ^5FP^7) costs %d ^5FP^7; use Push's longer ^3Grounded Stun^7 to hold them still for the flying blade.",0,1,DC_POWER(PUSH)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_TWO_COSTS_SUM,DUEL_CURRICULUM_PUSH,DUEL_CURRICULUM_THROW},
	{"^7Pull (%d ^5FP^7) + Throw (%d ^5FP^7) costs %d ^5FP^7 total; yank them into the blade's path for %d base ^1damage^7.",0,1,DC_POWER(PULL)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_PAIR_THROW_DAMAGE,DUEL_CURRICULUM_PULL,DUEL_CURRICULUM_THROW},
	{"^7^3Pull-Throw-Kick^7 (^3PTK^7): throw your saber, Pull the target into the blade, then ^3flipkick^7; 30 throw + 20 kick deals 50 ^1damage^7.",0,1,DC_POWER(PULL)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Sequence your ^3PTK^7 cleanly: launch the throw first, Pull them into the incoming blade, and ^3flipkick^7 as they arrive.",0,1,DC_POWER(PULL)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Chain 2 to 3 PTKs in a row against a panicked defender by starting the next throw as your ^3flipkick^7 lands.",0,1,DC_POWER(PULL)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Watch cover when throwing: walls block your blade's path and leave you unarmed while the saber travels back.",0,1,DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* B8. Saber Fanning, Shield Shaving & Yellow Poke */
	{"^7^3Fanning^7; sweeping your saber side-to-side while strafing; builds an active block box and shreds enemy shields.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Use yellow stance for fast, agile ^3fanning^7 swings that let you stay mobile without locking yourself into slow animations.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Shave their shields early: ^1HP^7 can be drained or healed back, but lost ^1armor^7 is gone for the rest of the duel.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Fan straight into a predictable ^3PK^7 rush; you trade a small amount of ^1HP^7 while stripping away their unrecoverable shields.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Once your opponent's shields are stripped, every late-game throw, kick, and lightning tick cuts straight into ^1HP^7.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Yellow poke^7: aim right of your target, swing right-to-left (D + attack), then turn back against the swing to isolate the blade.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Turning back against a ^3yellow poke^7 swing isolates the blade inside their hitbox for extra ^1damage^7 through guards.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Use ^3yellow poke^7 to punish opponents who open a duel with a reckless kata or stand still waiting for a ^3Grounded Stun^7.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Swipe-kick: with yellow or staff stance, step forward with a horizontal slash and immediately ^3flipkick^7 while they recover.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Wall-running straight up: space out your initial jump taps to gain a higher starting point and jump off at the peak.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* B9. Foundational Drain & Health Economy */
	{"^7Drain needs 25 ^5FP^7 to start and fires every %d ms in %d-^5FP^7 ticks; missing a line trace skips the ^5FP^7 cost.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_TWO_VALUES_REVERSED,DUEL_VALUE_DRAIN_SHOT_COST,DUEL_VALUE_DRAIN_SHOT_MS},
	{"^7Each 5-^5FP^7 Drain tick steals up to %d enemy ^5FP^7 and heals %d ^1HP^7; giving you the full 4 ^1HP^7 even if they only had 1 ^5FP^7 left.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_TWO_VALUES,DUEL_VALUE_DRAIN_TARGET_LOSS,DUEL_VALUE_DRAIN_HEAL_GAIN},
	{"^7^3Drain Tap^7 conversions: 1 tick (5 ^5FP^7) steals 4 ^5FP^7 for 4 ^1HP^7; 2 ticks (10 ^5FP^7) steals 8 ^5FP^7 for 8 ^1HP^7.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Triple-Tap^7: 15 ^5FP^7 spent removes up to 12 ^5FP^7 and heals 12 ^1HP^7, even when the target has only 9 ^5FP^7 left.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Because any leftover enemy ^5FP^7 in a tick still awards the full 4 ^1HP^7, short 1- to 3-tick Drain taps give huge ^1HP^7 value.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Drain stops spending ^5FP^7 once your pool hits 20; never hold Drain down to 20 ^5FP^7 when you only needed a few ticks.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Over-draining down to 20 ^5FP^7 wastes your reserve and hands your opponent more Force than you have to counter.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Wait a split second before draining if your ^5FP^7 ends in 9 or 4 so you get a clean 5-^5FP^7 tick down to 20 instead of stopping at 24.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Drain only heals missing ^1HP^7; release it the instant you top off your ^1health^7 so extra ticks do not burn your ^5FP^7 pool.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Release Drain a split second early near full ^1health^7 because the power has a brief tail tick after you let go.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Drain multiplies its healing when hitting multiple targets in TFFA, restoring 4 ^1HP^7 per target on every clean tick.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Drainlock^7 traps an opponent in repeated Drain ticks; keeping them below 20 ^5FP^7 removes ^3Grounded Stun^7 and opens PKs.",0,1,DC_POWER(PULL)|DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Stop ^3fanning^7 and tap Drain after a close exchange to shave shields and steal ^1HP^7 while your opponent recovers.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Horizontal wall-running: hold forward along curved or flat walls to travel farther and faster in the same time.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Hold backward during a horizontal wall-run to stall your distance and bait an opponent into misjudging your landing.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* B10. Defensive Powers, Speed & Knockdown Survival */
	{"^7Heal spends %d ^5FP^7 for %d ^1HP^7 (capped at max ^1health^7); create space with Push or cover before casting.",0,1,DC_POWER(HEAL),0,0,DUEL_CURRICULUM_COST_AND_VALUE,DUEL_CURRICULUM_HEAL,DUEL_VALUE_HEAL_GAIN},
	{"^7Heal always spends %d ^5FP^7 even if you are only missing 5 ^1HP^7; do not cast Heal near full ^1health^7 when ^5FP^7 is tight.",0,1,DC_POWER(HEAL),0,0,DUEL_CURRICULUM_ACTION_COST,DUEL_CURRICULUM_HEAL,-1},
	{"^7Push (%d ^5FP^7) + Heal (%d ^5FP^7) costs %d ^5FP^7; knock the attacker back first so they cannot punish your Heal animation.",0,1,DC_POWER(HEAL)|DC_POWER(PUSH),0,0,DUEL_CURRICULUM_TWO_COSTS_SUM,DUEL_CURRICULUM_PUSH,DUEL_CURRICULUM_HEAL},
	{"^7Absorb spends %d ^5FP^7 to blunt Push, Pull, and Grip while converting incoming Force attacks into extra ^5FP^7 for you.",0,1,DC_POWER(ABSORB),0,0,DUEL_CURRICULUM_ACTION_COST,DUEL_CURRICULUM_ABSORB,-1},
	{"^7Against an Absorb user, hold Grip steady to drain their ^5FP^7 or switch to saber ^3fanning^7; never waste Force on raw Push.",0,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Protect spends %d ^5FP^7 to cut incoming saber and kick ^1damage^7, while Absorb handles Force powers; keep them distinct.",0,1,DC_POWER(PROTECT),0,0,DUEL_CURRICULUM_ACTION_COST,DUEL_CURRICULUM_PROTECT,-1},
	{"^7Activating Protect, Absorb, or Rage switches off your previous defensive buff; recheck your active power after swapping.",0,1,DC_POWER(PROTECT)|DC_POWER(ABSORB),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Rage needs %d ^5FP^7 and 10 ^1HP^7 to start, spending %d ^5FP^7; activate level 3 Rage before Grip's choke lands to survive.",0,1,DC_POWER(RAGE),0,0,DUEL_CURRICULUM_THRESHOLD_AND_COST,DUEL_CURRICULUM_RAGE,-1},
	{"^7Triggering Rage before Grip's 40-^1damage^7 choke saves that ^1HP^7; once Grip ends, strafe out of Drain range before de-raging.",0,1,DC_POWER(RAGE),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Keep at least 75 ^5FP^7 before popping Rage so you have 25 ^5FP^7 left to Drain back lost ^1health^7 right after de-raging.",0,1,DC_POWER(RAGE)|DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Speed spends %d ^5FP^7 to burst across the arena; tap it to catch regenerating opponents, but brake before overshooting.",0,1,DC_POWER(SPEED),0,0,DUEL_CURRICULUM_ACTION_COST,DUEL_CURRICULUM_SPEED,-1},
	{"^7Use Speed around corners to surprise an anti-draining opponent, Drain with your remaining 50 ^5FP^7, and escape cleanly.",0,1,DC_POWER(SPEED),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Know all 9 ways to survive a ^3Gripkick^7: Pull, Push, Drain, Rage, counter-Grip, Absorb, Protect, Heal, and staying flat.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7When knocked down inside a ^3Gripkick^7, stay flat; lying down makes you 40% harder to kick until you target-jump-Pull.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7In open combat, crouch + Push or Pull gets you off the ground fastest while immediately threatening a counter ^3PK^7.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7When knocked down at low ^1HP^7, hold Drain while pressing A or D to steal ^1health^7 and roll 90 degrees away from throws.",0,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Use a forward get-up roll with directional steering to circle behind an opponent who tries to fan you while you are down.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Avoid slow backward get-ups in the open unless you Grip the attacker mid-animation and yank them behind your feet.",0,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Use no-force strafe jumps when repositioning to preserve your Force pool while still moving faster than a sprint.",0,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* Tier A: Advanced Decision-Making - A1 Advanced Strafe-Jump Angles, Input Methods & Aerial Defense */
	{"^7Strafe jumping works because the engine caps single-axis speed; angling W + A/D near 20 degrees-30 degrees off-center adds acceleration.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7As your air speed climbs across jumps, the optimal acceleration angle widens slightly; keep your mouse yaw smooth and gradual.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Fullbeat strafing alternates W + A and W + D on each jump with a smooth yaw switch, keeping your travel line straight.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Halfbeat strafing holds a single strafe key (A or D) across multiple hops with slow continuous yaw for high-speed curves.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Tap jump as briefly as possible on touchdown; holding jump down longer than needed trims your air acceleration rate.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Start a strafe chain with a circle jump; turn ~45 degrees-90 degrees smoothly into your first jump while holding W + A/D for max launch speed.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Crouch-jump when strafing laterally; your lit saber creates a large block box that deflects incoming throws mid-air.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7While crouch-jumping, only your top and bottom angles are exposed; keep your crosshair tracking the flying blade.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Always crouch-jump during mid-range exchanges because a fast ^3PTK^7 can catch a standing strafe at any instant.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Keep your crosshair on an incoming throw until half a second before impact, then glance at the thrower to spot a flank.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Against a direct throw, strafe sideways first and watch whether the blade curves toward your new line before jumping.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Watch your opponent's returning saber just as closely as the outgoing throw; the return path still deals full contact ^1damage^7.",1,1,DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* A2. Intermediate & Advanced Drain Mastery */
	{"^7Drain delays their ^5FP^7 regen by %d ms vs your %d ms; you recover 5 ^5FP^7 sooner, letting you lock their Force pool down.",1,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_TWO_VALUES,DUEL_VALUE_DRAIN_TARGET_REGEN_DELAY_MS,DUEL_VALUE_DRAIN_SELF_REGEN_DELAY_MS},
	{"^7Because your Force regenerates 5 ^5FP^7 sooner after Drain, repeated triple-taps keep you at 20-35 ^5FP^7 while draining them dry.",1,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Drain-Rise^7: once they are drainlocked, space out brief taps so your ^5FP^7 climbs to 40 (Toss-Kick) or 60 (Grip) while theirs stays dry.",1,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Drain-rising to 40 ^5FP^7 sets up a Toss-Kick while your opponent is still locked under 20 ^5FP^7 without a ^3Grounded Stun^7.",1,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Drain-rise^7 to 50 ^5FP^7 and pop Speed against a low-^1HP^7, drainlocked opponent to shred them with fast saber fans before they recover.",1,1,DC_POWER(SPEED)|DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Drain-rising all the way to 60 ^5FP^7 lets you grab an opponent who has zero ^5FP^7 left to Pull out of your Grip.",1,1,DC_POWER(GRIP)|DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Drain-Fall^7: with a big Force lead, alternate ^3PK^7 ^1damage^7 with timed Drain taps so they never reach 20 ^5FP^7 to break lock.",1,1,DC_POWER(PULL)|DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7During a ^3Drain-Fall^7, match each ^3Drain tap^7's length to your last hit so you never over-drain and run out of ^3PK^7 Force.",1,1,DC_POWER(PULL)|DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Anti-Drain^7 denies their heal: dump your ^5FP^7 with Throw or Speed so they gain nothing, or break line of sight around cover.",1,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Against a throw-based anti-drainer, dodge the blade and tap Drain half a second after their saber returns while their ^5FP^7 is still low.",1,1,DC_POWER(DRAIN)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7When an anti-drainer dumps their ^5FP^7 to zero with throws, punish them immediately with ^3PK^7; they have no Force left to resist.",1,1,DC_POWER(PULL)|DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Break an enemy ^3drainlock^7 by rounding a corner to cut line of sight or strafing outside Drain range; never waste ^5FP^7 on panic casts.",1,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Memorize exact Drain range so you never walk into saber range unnecessarily or miss a Drain and expose your position.",1,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Missing Drain just outside range leaves your target's Force pool untouched, telling them immediately that they have the Force lead.",1,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Roll-Drain^7: press Drain right before rolling sideways to dodge incoming PKs and throws while stealing ^1HP^7 around corners.",1,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Use ^3Roll-Drain^7 to chase anti-drainers hugging corners; the roll closes distance while draining continuously through the motion.",1,1,DC_POWER(DRAIN),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* A3. Offensive Balance & Psychological Mindgames */
	{"^7Split your offense evenly: 1/3 ^3PTK^7, 1/3 saber ^3fanning^7/pokes, and 1/3 Grip; never rely on one predictable attack.",1,1,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Save Grip for 15-20% of your offense; an unexpected Grip lands far more often than forcing grabs under pressure.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Never grip twice in a row; after one Grip attempt, switch to ^3PTK^7 or saber pressure so your opponent cannot time a pre-Pull.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Copy-Cat-Catchon^7: opponents naturally mirror whatever attack you repeat; bait them with one style, then counter their copy.",1,1,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Wave a yellow fan in front of a saber-happy opponent to trigger ^3Copy-Cat-Catchon^7, then punish their incoming fan with Throw or Grip.",1,1,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Bait a ^3PTK^7 mirror with ^3Copy-Cat-Catchon^7, then crouch-jump their throw and counter with a utility Grip or saber swipe.",1,1,DC_POWER(PULL)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Stone Demeanor^7: hide your tells after taking a heavy staff kick; keep pressing briefly so they drop ^3anti-drain^7 and open up.",1,1,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Reverse ^3Stone Demeanor^7: after taking a tiny 10-shield scratch, backward-strafe fast to bait them into reckless finisher attempts.",1,1,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Dead-On Run: sprint straight at a cautious opponent without ^3fanning^7 or casting, then veer off at 8-10 feet to force an early move.",1,1,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Side-Side Shifty^7: snap from forward/back movement into a sharp A/D strafe to dodge red swings and DFAs in the ping gap.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7After dodging a heavy swing with ^3Side-Side Shifty^7, immediately retaliate with a ^3PK^7 or quick swipe before they recover.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Sticky Crosshair^7: at low ^1HP^7, keep your crosshair locked on their blade while circling with A/D + mouse turn to snap-break.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Circle opponents using A or D plus opposite mouse turn rather than WASD diagonals so your crosshair never leaves their saber.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Berserk only when both players are near death or you are trapped in a ^3drainlock^7; overwhelm them with fast fans and kicks.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* A4. Map Control, Chase & Animation Tricks */
	{"^7Map mastery wins chases: memorize direct room-to-room strafe routes and exact gap jumps to cut off fleeing opponents.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Chain no-force strafe jumps across wide gaps to overtake fleeing targets while arriving with a full 100-^5FP^7 pool.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Chase and fan simultaneously: swing while airborne and tap jump on every landing so you keep strafe momentum while slashing.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Double-roll in the same direction to freeze your roll animation on your opponent's screen, hiding where your second roll ends.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Repeat a forward staff kick twice in a row; the second kick turns invisible on your opponent's screen, catching fanners off guard.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Place staff kicks where a rushing opponent is moving rather than where they stand to score clean 150-^1damage^7 knockdowns.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Hold the final pose of a butterfly or duals kata by tapping jump on each landing without pressing directional keys mid-touchdown.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Maintain an immediate warm-up: drill strafe jumps, ^3PK^7 timing, and Drain taps before your first duel so you start at full speed.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Practice comeback discipline when down 17 ^1HP^7 to 100: play pure ^3Sticky Crosshair^7 defense, shave shields, and punish every overextension.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Identify why a combo failed; aim, spacing, ^5FP^7 cost, or a counter; and adjust your next entry instead of forcing the same line.",1,0,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* A5. Grip Mastery: Train Tracks, Velocity & Angles */
	{"^7The server updates your gripped target's destination six times per second; smoothly space your turns like train tracks so they never stall.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Jerking your crosshair wildly back and forth in Grip causes your target to stall in mid-air and gives them an easy Pull break.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Move gripped targets at maximum velocity at all times; time your sudden directional shifts right as they turn to Pull out.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Short yanks snap your view to a new angle before the target finishes traveling, pulling them in tight, fast straight-line cuts.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Avoid long yanks in Grip; waiting for the target to reach the end of a wide track gives them time to read your angle and Pull.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Outer revolutions orbit a gripped target at max 10-foot radius using a smooth turn speed around cl_yawspeed 235.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Inner revolutions turn faster (up to cl_yawspeed 310), pulling the target into a tighter, faster arc right around your body.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Alternate between outer and inner revolutions mid-Grip so your victim cannot predict your radial distance or turn speed.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Randomize your Grip kick angles by 120 degrees-210 degrees around the room rather than predictable 90 degrees or 180 degrees turns.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Never use a ^3sidekick^7 to bring a gripped target back in front of the same room backdrop you used on the previous kick.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Pre-kick in Grip: trigger your ^3flipkick^7 slightly before the target reaches the track on your screen to beat server ping delay.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Overkick: whip your gripped target in a tight vertical arc directly over your head and ^3flipkick^7 as they drop down the front.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Hold backward after an overkick so your airborne momentum carries you cleanly into position for a second arc.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Underkick: look straight down to ^3flipkick^7 first, then 180 and hold back to sweep the target underneath you to the far side.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Air-kick in Grip: pause slightly between your two ^3flipkick^7 jumps to strike higher and keep your victim suspended off the floor.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Thunderkick^7: pull your gripped target directly above your head, crouch, and ^3sidekick^7 to launch them diagonally at high speed.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* A6. Named GK Tech, Grip Starts & Post-Grip Finishers */
	{"^7Watch ^3sidekick^7 Force costs inside Grip: three sidekicks burn 48 ^5FP^7 and stall regen, leaving zero ^5FP^7 for a post-Grip ^3PK^7.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Pump-fake Grip starts: yank up briefly so they 180 and look down to Pull, then drop them right back in front of you.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Inside Turning: flick fast in the opposite direction to pull your target across a tight inner arc toward your other side.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Merry-go-Round: hold your gripped target stationary while you orbit around them with WASD, reversing direction mid-spin.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Roll-Over ^3GK^7 start: roll sideways, Grip mid-roll, and whip the target over you with a 150 degrees-210 degrees inner revolution.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Loop-d-Loop: underkick your gripped target, then arc them straight back over your head in a continuous vertical loop.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Intercept ^3Thunderkick^7: yank wide, 180-yank them straight into your body, and crouch-^3sidekick^7 as they pass overhead.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Axial Fake-Out: hold your victim directly above or below you while strafing in all four directions so they cannot tell which way to 180.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Sector-^3GK^7: ^3flipkick^7 upward, yank 120 degrees to one side, and strafe over your target to land on their blind side before they Pull.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Throw-Toss-Kick: yank your gripped target straight up, release Grip so they fly behind you, then 180 and ^3PTK^7 their down-Pull.",1,1,DC_POWER(PULL)|DC_POWER(GRIP)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Utility Grip: if their saber is mid-throw, hold them at steady speed so the blade stays out of their hand and they cannot Pull.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Undergripping just outside Grip range flickers your hand and wastes 20 ^5FP^7; learn exact lock-on distance before committing.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Manipulate your victim's mind's eye by moving them first, then strafing yourself while keeping them pinned in one spot.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Pre-pull right before rolling into a Grip start; the brief Pull stun guarantees you win the Grip grab first.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Vertical ^3PK^7: aim slightly above an airborne target so they land at your feet rather than your head, and delay your second jump.",1,1,DC_POWER(PULL)|DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Post-Grip finisher: if they survive and jump away to Drain, immediately vertical-^3PK^7 into their airborne escape path.",1,1,DC_POWER(PULL)|DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Combine a saber throw with a vertical ^3PK^7 post-Grip to dump your ^5FP^7 to zero, denying their Drain while hitting them mid-air.",1,1,DC_POWER(PULL)|DC_POWER(GRIP)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7If they survive Grip and roll away, stun them with Push or Pull to interrupt their Drain and finish with a kick.",1,1,DC_POWER(PUSH)|DC_POWER(PULL)|DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Post-Grip Speed trap: pop Speed and stand still until they try to Drain, then burst forward into a finishing kick.",1,1,DC_POWER(SPEED)|DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Grip drains %d ^5FP^7 every %d ms after grab; track your remaining ^5FP^7 during long holds so you always have 20 ^5FP^7 to finish.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_TWO_VALUES,DUEL_VALUE_GRIP_HOLD_COST,DUEL_VALUE_GRIP_HOLD_MS},
	/* A7. Rolling Combos, Toss Rejection & Meta Counters */
	{"^7^3Toss Kick^7: throw your saber at close range and immediately Pull-kick so the blade strikes first and your ^3flipkick^7 lands second.",1,1,DC_POWER(PULL)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Landing two Toss Kicks in a row deals 100 combined ^1HP^7 and shield ^1damage^7; follow with Push after the second kick to reset safely.",1,1,DC_POWER(PULL)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Roll-^3PTK^7^7: launch your saber, then Pull while rolling sideways; the roll moves you automatically while keeping your aim free.",1,1,DC_POWER(PULL)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Roll forward during a ^3Roll-^3PTK^7^7 to keep offensive pressure on, or roll backward if you expect an immediate counter-Drain.",1,1,DC_POWER(PULL)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7^3Pull-Throw-Roll-Grip^7 costs 100 ^5FP^7 (20 throw + 20 pull + 60 grip); kick fast because no ^5FP^7 remains for a post-Grip ^3PK^7.",1,1,DC_POWER(PULL)|DC_POWER(GRIP)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Clouded Toss Rejection (dual sabers): time a forward swing's 'X' animation into an incoming throw to knock it out of the air.",1,1,DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Grounded Toss Rejection: crouch to lower your dual-saber hitbox, then release crouch as you swing so the 'X' traps the blade from below.",1,1,DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Jumping Toss Rejection: jump, swing forward, and crouch right as the 'X' forms to catch high diving throws above your head.",1,1,DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Laser-Sight Toss Rejection: steer your own throw slightly above or below an incoming blade to knock their saber out of the sky.",1,1,DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Close-quarters throw control: practice steering a level 3 throw inside tight rooms without letting the blade clip a wall.",1,1,DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Rage drains %d ^1HP^7 every %d ms; against a ^3PK^7-spamming Light Sider, pop level 3 Rage to eat two kicks and burn 40 of their ^5FP^7.",1,1,DC_POWER(RAGE),0,0,DUEL_CURRICULUM_TWO_VALUES,DUEL_VALUE_RAGE_HEALTH_DRAIN,DUEL_VALUE_RAGE_DRAIN_MS},
	{"^7Rage-Speed ^3anti-drain^7: pop Speed and Rage at 100 ^5FP^7 and rush a low-^1HP^7 drainer; if they Grip you, spam forward flipkicks to pummel them.",1,1,DC_POWER(SPEED)|DC_POWER(RAGE),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Duel-start Rush: activate Speed and Rage right before a duel begins to enter with 100 ^5FP^7 plus active speed and ^1damage^7 buffs.",1,1,DC_POWER(SPEED)|DC_POWER(RAGE),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Level 2 Lightning reaches half the map at %d ^5FP^7/tick (1-%d ^1dmg^7); use it to finish a fleeing, shield-stripped opponent.",1,1,DC_POWER(LIGHTNING),0,0,DUEL_CURRICULUM_TWO_VALUES,DUEL_VALUE_LIGHTNING_SHOT_COST,DUEL_VALUE_LIGHTNING_BASE_MAX},
	{"^7Lightning-Roll: tap Lightning right before rolling sideways to shock an approaching opponent while evading their swing line.",1,1,DC_POWER(LIGHTNING),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Duel opening vs Throw: crouch-jump strafe laterally while keeping your crosshair on the blade, or counter-throw into their Pull.",1,1,DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Duel opening vs Jumpers: wait until an airborne opponent reaches the peak of their jump, then ^3PK^7 them and follow with a steered throw.",1,1,DC_POWER(PULL)|DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7One ^3PK^7 deals 20 ^1damage^7; at 80 ^1HP^7, opponents rarely Drain, and two ^3GK^7 kicks finish them.",1,1,DC_POWER(PULL)|DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Duel opening vs Fanners: backstep out of saber range and launch one or two steered throws straight into their swing path.",1,1,DC_POWER(THROW),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Against a Light Sider spamming Absorb-rolls, pop Speed and fan aggressively to strip their shields and stop their Force gain.",1,1,DC_POWER(SPEED),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Break out of Grip with a Pull-kick: snap toward the gripper, Pull to break the hold, and ^3flipkick^7 immediately in the same motion.",1,1,DC_POWER(GRIP),0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	{"^7Meta-game mastery means turning every clean opening into a killing sequence while using your opponent's own habits against them.",1,1,0,0,0,DUEL_CURRICULUM_LITERAL,-1,-1},
	/* Appended to preserve the persistent indices of all existing lessons. */
	DC_B("^7Knocked down and hurt? Hold Drain and press A or D without forward input to roll sideways; aim at a target with ^5FP^7.", DC_POWER(DRAIN)),
	DC_B("^7A jump kick-up can get you moving, but exposes you to Pull, saber throws and swings. Check the attacker and your escape route first.", 0),
	DC_B("^7While knocked down, face the attacker and use Push + jump to make space and rise; a throw can punish the exposed Push animation.", DC_POWER(PUSH)),
};

/* Ordered factual rewards for wins against bots; these do not advance the lesson catalog. */
static const duel_curriculum_lesson_t g_duelTutorialWinFacts[] = {
	DC_LESSON("Advanced fact: Drain needs ^525 FP^7 to start; each processed shot uses 5 ^5FP^7, while a line miss can skip that cost.",1,1,0,0,0),
	DC_LESSON("Advanced fact: normal ^5FP^7 regeneration pauses while your thrown saber is in flight.",1,1,0,0,0),
	DC_LESSON("Advanced fact: Protect and Absorb cancel each other unless the server enables Force Combo.",1,1,0,0,0),
	DC_LESSON("Advanced fact: a ready grounded target can be stunned by Push or Pull; an airborne or attacking target may be displaced instead.",1,1,0,0,0)
};

#define DUEL_CURRICULUM_COUNT (sizeof(g_duelCurriculumLessons) / sizeof(g_duelCurriculumLessons[0]))
#define DUEL_TUTORIAL_WIN_FACT_COUNT (sizeof(g_duelTutorialWinFacts) / sizeof(g_duelTutorialWinFacts[0]))

static inline int G_DuelCurriculumAllowed(const duel_curriculum_lesson_t *lesson,
	int fullForce, unsigned int availablePowers, const int *powerLevels)
{
	unsigned int bit;
	int i;

	if (!lesson || (lesson->fullForce && !fullForce) ||
		(lesson->level2Powers & ~lesson->requiredPowers) ||
		(lesson->level3Powers & ~lesson->level2Powers) ||
		(lesson->requiredPowers & ~((1u << DUEL_CURRICULUM_POWER_COUNT) - 1u)) ||
		(lesson->requiredPowers & availablePowers) != lesson->requiredPowers)
		return 0;
	if (lesson->requiredPowers && !powerLevels)
		return 0;
	for (i = 0; i < DUEL_CURRICULUM_POWER_COUNT; ++i)
	{
		bit = 1u << i;
		if ((lesson->requiredPowers & bit) && powerLevels[i] < 1)
			return 0;
		if ((lesson->level2Powers & bit) && powerLevels[i] < 2)
			return 0;
		if ((lesson->level3Powers & bit) && powerLevels[i] < 3)
			return 0;
	}
	return 1;
}

static inline int G_DuelCurriculumRender(const duel_curriculum_lesson_t *lesson,
	const duel_curriculum_inputs_t *inputs, char *output, size_t outputSize)
{
	int written, first, second, i, j;
	unsigned int mask;

	if (!lesson || !lesson->text || !output || !outputSize)
		return 0;
	output[0] = '\0';
	if (lesson->format == DUEL_CURRICULUM_LITERAL)
	{
		size_t length = strlen(lesson->text);
		if (length >= outputSize || length >= 150)
			return 0;
		memcpy(output, lesson->text, length + 1);
		return 1;
	}
	if (!inputs)
		return 0;
	if (lesson->format == DUEL_CURRICULUM_DRAIN_EXCHANGE)
	{
		unsigned int required = (1u << DUEL_VALUE_DRAIN_SHOT_COST) |
			(1u << DUEL_VALUE_DRAIN_HEAL_GAIN) | (1u << DUEL_VALUE_DRAIN_TARGET_LOSS);
		int cost = inputs->values[DUEL_VALUE_DRAIN_SHOT_COST];
		int heal = inputs->values[DUEL_VALUE_DRAIN_HEAL_GAIN];
		int loss = inputs->values[DUEL_VALUE_DRAIN_TARGET_LOSS];
		if ((inputs->validValues & required) != required ||
			cost < 0 || cost > 999999 || heal < 0 || heal > 999999 || loss < 0 || loss > 999999)
			return 0;
		written = snprintf(output, outputSize, lesson->text, cost * 10, heal * 10, loss * 10);
		if (written < 0 || (size_t)written >= outputSize || written >= 150)
		{
			output[0] = '\0';
			return 0;
		}
		return 1;
	}
	if (lesson->format == DUEL_CURRICULUM_PTK_EXAMPLE)
	{
		unsigned int required = (1u << DUEL_VALUE_THROW_BASE_DAMAGE) |
			(1u << DUEL_VALUE_FLIPKICK_BASE_DAMAGE);
		int swing = 30;
		int thrown = inputs->values[DUEL_VALUE_THROW_BASE_DAMAGE];
		int kick = inputs->values[DUEL_VALUE_FLIPKICK_BASE_DAMAGE];
		if ((inputs->validValues & required) != required ||
			thrown < 0 || thrown > 999999 ||
			kick < 0 || kick > 999999)
			return 0;
		written = snprintf(output, outputSize, lesson->text, swing, thrown, kick, swing + thrown + kick);
		if (written < 0 || (size_t)written >= outputSize || written >= 150)
		{
			output[0] = '\0';
			return 0;
		}
		return 1;
	}
	i = lesson->formatPower;
	j = lesson->formatArg;
	first = second = 0;
	if (lesson->format == DUEL_CURRICULUM_MINIMUM_FP ||
		lesson->format == DUEL_CURRICULUM_THRESHOLD_AND_COST)
	{
		if (i < 0 || i >= DUEL_CURRICULUM_POWER_COUNT ||
			!(inputs->validMinimums & (1u << i)))
			return 0;
		first = inputs->minimumFP[i];
		if (lesson->format == DUEL_CURRICULUM_THRESHOLD_AND_COST)
		{
			if (!(inputs->validActionCosts & (1u << i)))
				return 0;
			second = inputs->actionCost[i];
		}
	}
	else if (lesson->format == DUEL_CURRICULUM_ACTION_COST ||
		lesson->format == DUEL_CURRICULUM_TWO_COSTS_SUM ||
		lesson->format == DUEL_CURRICULUM_PAIR_THROW_DAMAGE ||
		lesson->format == DUEL_CURRICULUM_COST_AND_VALUE)
	{
		if (i < 0 || i >= DUEL_CURRICULUM_POWER_COUNT ||
			!(inputs->validActionCosts & (1u << i)))
			return 0;
		first = inputs->actionCost[i];
		if (lesson->format == DUEL_CURRICULUM_TWO_COSTS_SUM ||
			lesson->format == DUEL_CURRICULUM_PAIR_THROW_DAMAGE)
		{
			if (j < 0 || j >= DUEL_CURRICULUM_POWER_COUNT ||
				!(inputs->validActionCosts & (1u << j)))
				return 0;
			if (lesson->format == DUEL_CURRICULUM_PAIR_THROW_DAMAGE &&
				(!(inputs->validValues & (1u << DUEL_VALUE_THROW_BASE_DAMAGE)) ||
				inputs->values[DUEL_VALUE_THROW_BASE_DAMAGE] < 0 ||
				inputs->values[DUEL_VALUE_THROW_BASE_DAMAGE] > 999999))
				return 0;
			second = inputs->actionCost[j];
		}
		else if (lesson->format == DUEL_CURRICULUM_COST_AND_VALUE)
		{
			if (j < 0 || j >= DUEL_CURRICULUM_VALUE_COUNT ||
				!(inputs->validValues & (1u << j)))
				return 0;
			second = inputs->values[j];
		}
	}
	else if (lesson->format == DUEL_CURRICULUM_VALUE ||
		lesson->format == DUEL_CURRICULUM_TWO_VALUES ||
		lesson->format == DUEL_CURRICULUM_TWO_VALUES_REVERSED)
	{
		if (i < 0 || i >= DUEL_CURRICULUM_VALUE_COUNT)
			return 0;
		mask = 1u << i;
		if (!(inputs->validValues & mask))
			return 0;
		first = inputs->values[i];
		if (lesson->format == DUEL_CURRICULUM_TWO_VALUES ||
			lesson->format == DUEL_CURRICULUM_TWO_VALUES_REVERSED)
		{
			if (j < 0 || j >= DUEL_CURRICULUM_VALUE_COUNT ||
				!(inputs->validValues & (1u << j)))
				return 0;
			second = inputs->values[j];
		}
	}
	else
		return 0;
	if (first < 0 || first > 999999 || second < 0 || second > 999999)
		return 0;
	if (lesson->format == DUEL_CURRICULUM_PAIR_THROW_DAMAGE)
		written = snprintf(output, outputSize, lesson->text, first, second, first + second,
			inputs->values[DUEL_VALUE_THROW_BASE_DAMAGE]);
	else if (lesson->format == DUEL_CURRICULUM_TWO_COSTS_SUM)
		written = snprintf(output, outputSize, lesson->text, first, second, first + second);
	else if (lesson->format == DUEL_CURRICULUM_TWO_VALUES_REVERSED)
		written = snprintf(output, outputSize, lesson->text, second, first);
	else if (lesson->format == DUEL_CURRICULUM_THRESHOLD_AND_COST ||
		lesson->format == DUEL_CURRICULUM_TWO_VALUES ||
		lesson->format == DUEL_CURRICULUM_COST_AND_VALUE)
		written = snprintf(output, outputSize, lesson->text, first, second);
	else
		written = snprintf(output, outputSize, lesson->text, first);
	if (written < 0 || (size_t)written >= outputSize || written >= 150)
	{
		output[0] = '\0';
		return 0;
	}
	return 1;
}

#define DUEL_CURRICULUM_INTRO_COUNT 28
#define DUEL_CURRICULUM_RECOVERY_COUNT 3
#define DUEL_CURRICULUM_RECOVERY_FIRST ((int)DUEL_CURRICULUM_COUNT - DUEL_CURRICULUM_RECOVERY_COUNT)

/* Walk the remaining beginner lessons without repeating them in this session. */
static inline int G_DuelCurriculumNextBasic(int start, unsigned int availablePowers,
	const int *powerLevels, const duel_curriculum_inputs_t *inputs,
	char *output, size_t outputSize)
{
	int i;
	char scratch[150];
	if (start < DUEL_CURRICULUM_INTRO_COUNT)
		start = DUEL_CURRICULUM_INTRO_COUNT;
	for (i = start; i < (int)DUEL_CURRICULUM_COUNT; ++i)
		if (!g_duelCurriculumLessons[i].advanced &&
			G_DuelCurriculumAllowed(&g_duelCurriculumLessons[i], 1, availablePowers, powerLevels) &&
			G_DuelCurriculumRender(&g_duelCurriculumLessons[i], inputs, scratch, sizeof(scratch)))
			return G_DuelCurriculumRender(&g_duelCurriculumLessons[i], inputs, output, outputSize) ? i : -1;
	return -1;
}

/* Rotation is zero-based; unavailable or unrenderable lessons are skipped. */
static inline int G_DuelCurriculumSelect(int rotation, int fullForce,
	unsigned int availablePowers, const int *powerLevels,
	const duel_curriculum_inputs_t *inputs, char *output, size_t outputSize)
{
	int i, count, tier, ordinal, pass;
	char scratch[150];

	if (rotation < 0 || !output || !outputSize)
		return -1;
	output[0] = '\0';
	if (fullForce && rotation < DUEL_CURRICULUM_INTRO_COUNT)
	{
		for (i = rotation; i < DUEL_CURRICULUM_INTRO_COUNT; ++i)
			if (G_DuelCurriculumAllowed(&g_duelCurriculumLessons[i], fullForce, availablePowers, powerLevels) &&
				G_DuelCurriculumRender(&g_duelCurriculumLessons[i], inputs, scratch, sizeof(scratch)))
				return G_DuelCurriculumRender(&g_duelCurriculumLessons[i], inputs, output, outputSize) ? i : -1;
		return -1;
	}
	tier = fullForce ? (rotation - DUEL_CURRICULUM_INTRO_COUNT) % 2 : rotation % 2;
	ordinal = fullForce ? (rotation - DUEL_CURRICULUM_INTRO_COUNT) / 2 : rotation / 2;
	for (pass = 0; pass < 2; ++pass)
	{
		count = 0;
		for (i = fullForce && tier == 0 ? DUEL_CURRICULUM_INTRO_COUNT : 0; i < (int)DUEL_CURRICULUM_COUNT; ++i)
			if (g_duelCurriculumLessons[i].advanced == tier &&
				G_DuelCurriculumAllowed(&g_duelCurriculumLessons[i], fullForce, availablePowers, powerLevels) &&
				G_DuelCurriculumRender(&g_duelCurriculumLessons[i], inputs, scratch, sizeof(scratch)))
				++count;
		if (count)
		{
			ordinal %= count;
			for (i = fullForce && tier == 0 ? DUEL_CURRICULUM_INTRO_COUNT : 0; i < (int)DUEL_CURRICULUM_COUNT; ++i)
				if (g_duelCurriculumLessons[i].advanced == tier &&
					G_DuelCurriculumAllowed(&g_duelCurriculumLessons[i], fullForce, availablePowers, powerLevels) &&
					G_DuelCurriculumRender(&g_duelCurriculumLessons[i], inputs, scratch, sizeof(scratch)) &&
					ordinal-- == 0)
					return G_DuelCurriculumRender(&g_duelCurriculumLessons[i], inputs, output, outputSize) ? i : -1;
		}
		tier = 1 - tier;
	}
	return -1;
}

static inline int G_DuelCurriculumIntroGroup(int index)
{
	if (index < 0 || index >= 110) return -1;
	if (index < 6) return 0;
	if (index < 17) return 1;
	if (index < 21) return 2;
	if (index < 31) return 3;
	if (index < 41) return 4;
	if (index < 54) return 5;
	if (index < 66) return 6;
	if (index < 76) return 7;
	if (index < 91) return 8;
	return 9;
}

static inline int G_DuelCurriculumIntroBatch(int start, unsigned int availablePowers,
	const int *powerLevels, const duel_curriculum_inputs_t *inputs,
	char messages[][150], int *indices, int limit)
{
	int count = 0, selected, group = -1;
	char message[150];
	if (start < 0 || start >= DUEL_CURRICULUM_INTRO_COUNT || limit <= 0)
		return 0;
	while (count < limit && start < DUEL_CURRICULUM_INTRO_COUNT)
	{
		selected = G_DuelCurriculumSelect(start, 1, availablePowers, powerLevels,
			inputs, message, sizeof(message));
		if (selected < 0 || (count && G_DuelCurriculumIntroGroup(selected) != group))
			break;
		group = G_DuelCurriculumIntroGroup(selected);
		memcpy(messages[count], message, strlen(message) + 1);
		indices[count] = selected;
		start = selected + 1;
		++count;
	}
	return count;
}

static inline int G_DuelCurriculumBasicBatch(int start, unsigned int availablePowers,
	const int *powerLevels, const duel_curriculum_inputs_t *inputs,
	char messages[][150], int *indices, int limit)
{
	int count = 0, selected, previous = -1;
	unsigned int topic = 0;
	char message[150];
	while (count < limit)
	{
		selected = G_DuelCurriculumNextBasic(start, availablePowers, powerLevels,
			inputs, message, sizeof(message));
		if (selected < 0 || (count && (selected != previous + 1 || !topic ||
			g_duelCurriculumLessons[selected].requiredPowers != topic)))
			break;
		topic = g_duelCurriculumLessons[selected].requiredPowers;
		memcpy(messages[count], message, strlen(message) + 1);
		indices[count] = previous = selected;
		start = selected + 1;
		++count;
	}
	return count;
}

/* Scan in catalog order, recording only delivered indices. Ineligible lessons
 * remain available if the player's powers or server restrictions change. */
static inline int G_DuelCurriculumStartedBasics(const unsigned char *seen)
{
	int i;
	for (i = 0; i < (int)DUEL_CURRICULUM_COUNT; ++i)
		if (seen[i] && !g_duelCurriculumLessons[i].advanced)
			return 1;
	return 0;
}

static inline int G_DuelCurriculumUnheardBatchForMode(int first, int end, int advanced,
	int fullForce, const unsigned char *seen, unsigned int availablePowers, const int *powerLevels,
	const duel_curriculum_inputs_t *inputs, char messages[][150], int *indices, int limit)
{
	int i, count = 0, previous = -1, group = -1;
	unsigned int topic = 0;
	char message[150];
	/* Teach recovery after the initial controls/health messages without changing
	 * existing database IDs; ineligible power-specific lessons remain unheard. */
	if (fullForce && !advanced && first == 0 && end == DUEL_CURRICULUM_INTRO_COUNT &&
		seen[0] && seen[1] && seen[2] && seen[3] && seen[4] && seen[5])
	{
		for (i = DUEL_CURRICULUM_RECOVERY_FIRST;
			i < (int)DUEL_CURRICULUM_COUNT && count < limit; ++i)
		{
			const duel_curriculum_lesson_t *lesson = &g_duelCurriculumLessons[i];
			if (seen[i] || !G_DuelCurriculumAllowed(lesson, fullForce, availablePowers, powerLevels) ||
				!G_DuelCurriculumRender(lesson, inputs, message, sizeof(message)))
				continue;
			indices[count] = i;
			memcpy(messages[count++], message, strlen(message) + 1);
		}
		if (count)
			return count;
	}
	for (i = first; i < end && i < (int)DUEL_CURRICULUM_COUNT && count < limit; ++i)
	{
		const duel_curriculum_lesson_t *lesson = &g_duelCurriculumLessons[i];
		if (seen[i] || lesson->advanced != advanced ||
			!G_DuelCurriculumAllowed(lesson, fullForce, availablePowers, powerLevels) ||
			!G_DuelCurriculumRender(lesson, inputs, message, sizeof(message)))
			continue;
		if (count && (advanced || (first == 0 ?
			G_DuelCurriculumIntroGroup(i) != group :
			(i != previous + 1 || !topic || lesson->requiredPowers != topic))))
			break;
		group = G_DuelCurriculumIntroGroup(i);
		topic = lesson->requiredPowers;
		previous = indices[count] = i;
		memcpy(messages[count++], message, strlen(message) + 1);
	}
	return count;
}

static inline int G_DuelCurriculumUnheardBatch(int first, int end, int advanced,
	const unsigned char *seen, unsigned int availablePowers, const int *powerLevels,
	const duel_curriculum_inputs_t *inputs, char messages[][150], int *indices, int limit)
{
	return G_DuelCurriculumUnheardBatchForMode(first, end, advanced, 1, seen,
		availablePowers, powerLevels, inputs, messages, indices, limit);
}

#undef DC_ACT_VALUE
#undef DC_VALUES
#undef DC_ANYVALUE
#undef DC_VALUE
#undef DC_PAIR
#undef DC_PULL_THROW
#undef DC_PTK_EXAMPLE
#undef DC_DRAIN_EXCHANGE
#undef DC_ACT2
#undef DC_ACT
#undef DC_START
#undef DC_AT
#undef DC_BT
#undef DC_A
#undef DC_B
#undef DC_COST
#undef DC_LESSON
#undef DC_POWER

#endif
