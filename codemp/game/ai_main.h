/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, OpenJK contributors

This file is part of the OpenJK source code.

OpenJK is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, see <http://www.gnu.org/licenses/>.
===========================================================================
*/

#pragma once

#include "bg_saga.h"
#include "ai_combat_tuning.h"
#include "ai_strafejump.h"

//#define FORCEJUMP_INSTANTMETHOD 1

#define MAX_CHAT_BUFFER_SIZE 8192
#define MAX_CHAT_LINE_SIZE 128

#define TABLE_BRANCH_DISTANCE 32
#define MAX_NODETABLE_SIZE 16384

#define MAX_LOVED_ONES 4
#define MAX_ATTACHMENT_NAME 64

#define MAX_FORCE_INFO_SIZE 2048

#define WPFLAG_JUMP				0x00000010 //jump when we hit this
#define WPFLAG_DUCK				0x00000020 //duck while moving around here
#define WPFLAG_NOVIS			0x00000400 //go here for a bit even with no visibility
#define WPFLAG_SNIPEORCAMPSTAND	0x00000800 //a good position to snipe or camp - stand
#define WPFLAG_WAITFORFUNC		0x00001000 //wait for a func brushent under this point before moving here
#define WPFLAG_SNIPEORCAMP		0x00002000 //a good position to snipe or camp - crouch
#define WPFLAG_ONEWAY_FWD		0x00004000 //can only go forward on the trial from here (e.g. went over a ledge)
#define WPFLAG_ONEWAY_BACK		0x00008000 //can only go backward on the trail from here
#define WPFLAG_GOALPOINT		0x00010000 //make it a goal to get here.. goal points will be decided by setting "weight" values
#define WPFLAG_RED_FLAG			0x00020000 //red flag
#define WPFLAG_BLUE_FLAG		0x00040000 //blue flag
#define WPFLAG_SIEGE_REBELOBJ	0x00080000 //rebel siege objective
#define WPFLAG_SIEGE_IMPERIALOBJ	0x00100000 //imperial siege objective
#define WPFLAG_NOMOVEFUNC		0x00200000 //don't move over if a func is under

#define WPFLAG_CALCULATED		0x00400000 //don't calculate it again
#define WPFLAG_NEVERONEWAY		0x00800000 //never flag it as one-way

#define LEVELFLAG_NOPOINTPREDICTION			1 //don't take waypoint beyond current into account when adjusting path view angles
#define LEVELFLAG_IGNOREINFALLBACK			2 //ignore enemies when in a fallback navigation routine
#define LEVELFLAG_IMUSTNTRUNAWAY			4 //don't be scared

#define WP_KEEP_FLAG_DIST			128

#define BWEAPONRANGE_MELEE			1
#define BWEAPONRANGE_MID			2
#define BWEAPONRANGE_LONG			3
#define BWEAPONRANGE_SABER			4

#define MELEE_ATTACK_RANGE			256
#define SABER_ATTACK_RANGE			128
#define MAX_CHICKENWUSS_TIME		10000 //wait 10 secs between checking which run-away path to take

#define BOT_RUN_HEALTH				40
#define BOT_WPTOUCH_DISTANCE		32
#define ENEMY_FORGET_MS				10000
//if our enemy isn't visible within 10000ms (aprx 10sec) then "forget" about him and treat him like every other threat, but still look for
//more immediate threats while main enemy is not visible

#define BOT_PLANT_DISTANCE			256 //plant if within this radius from the last spotted enemy position
#define BOT_PLANT_INTERVAL			15000 //only plant once per 15 seconds at max
#define BOT_PLANT_BLOW_DISTANCE		256 //blow det packs if enemy is within this radius and I am further away than the enemy

#define BOT_MAX_WEAPON_GATHER_TIME	1000 //spend a max of 1 second after spawn issuing orders to gather weapons before attacking enemy base
#define BOT_MAX_WEAPON_CHASE_TIME	15000 //time to spend gathering the weapon before persuing the enemy base (in case it takes longer than expected)

#define BOT_MAX_WEAPON_CHASE_CTF	5000 //time to spend gathering the weapon before persuing the enemy base (in case it takes longer than expected) [ctf-only]

#define BOT_MIN_SIEGE_GOAL_SHOOT		1024
#define BOT_MIN_SIEGE_GOAL_TRAVEL	128

#define BASE_GUARD_DISTANCE			256 //guarding the flag
#define BASE_FLAGWAIT_DISTANCE		256 //has the enemy flag and is waiting in his own base for his flag to be returned
#define BASE_GETENEMYFLAG_DISTANCE	256 //waiting around to get the enemy's flag

#define BOT_FLAG_GET_DISTANCE		256

#define BOT_SABER_THROW_RANGE		800

typedef enum
{
	BOT_COMBAT_ACTION_AGGRESSION = 0,
	BOT_COMBAT_ACTION_RETREAT_DEFENSE
} bot_combat_action_t;

typedef enum
{
	CTFSTATE_NONE,
	CTFSTATE_ATTACKER,
	CTFSTATE_DEFENDER,
	CTFSTATE_RETRIEVAL,
	CTFSTATE_GUARDCARRIER,
	CTFSTATE_GETFLAGHOME,
	CTFSTATE_MAXCTFSTATES
} bot_ctf_state_t;

typedef enum
{
	SIEGESTATE_NONE,
	SIEGESTATE_ATTACKER,
	SIEGESTATE_DEFENDER,
	SIEGESTATE_MAXSIEGESTATES
} bot_siege_state_t;

typedef enum
{
	TEAMPLAYSTATE_NONE,
	TEAMPLAYSTATE_FOLLOWING,
	TEAMPLAYSTATE_ASSISTING,
	TEAMPLAYSTATE_REGROUP,
	TEAMPLAYSTATE_MAXTPSTATES
} bot_teamplay_state_t;

typedef struct botattachment_s
{
	int level;
	char name[MAX_ATTACHMENT_NAME];
} botattachment_t;

typedef struct nodeobject_s
{
	vec3_t origin;
//	int index;
	float weight;
	int flags;
	int neighbornum;
	int inuse;
} nodeobject_t;

typedef struct boteventtracker_s
{
	int			eventSequence;
	int			events[MAX_PS_EVENTS];
	float		eventTime;
} boteventtracker_t;

typedef struct botskills_s
{
	int					reflex;
	float				accuracy;
	float				turnspeed;
	float				turnspeed_combat;
	float				maxturn;
	int					perfectaim;
} botskills_t;

//bot state
typedef struct bot_state_s
{
	int inuse;										//true if this state is used by a bot client
	int botthink_residual;							//residual for the bot thinks
	int client;										//client number of the bot
	int entitynum;									//entity number of the bot
	playerState_t cur_ps;							//current player state
	usercmd_t lastucmd;								//usercmd from last frame
	bot_settings_t settings;						//several bot settings
	float thinktime;								//time the bot thinks this frame
	vec3_t origin;									//origin of the bot
	vec3_t velocity;								//velocity of the bot
	vec3_t eye;										//eye coordinates of the bot
	int setupcount;									//true when the bot has just been setup
	float ltime;									//local bot time
	float entergame_time;							//time the bot entered the game
	int ms;											//move state of the bot
	int gs;											//goal state of the bot
	int ws;											//weapon state of the bot
	vec3_t viewangles;								//current view angles
	vec3_t ideal_viewangles;						//ideal view angles
	vec3_t viewanglespeed;

	//rww - new AI values
	gentity_t			*currentEnemy;
	gentity_t			*revengeEnemy;

	gentity_t			*squadLeader;

	gentity_t			*lastHurt;
	gentity_t			*lastAttacked;

	gentity_t			*wantFlag;

	gentity_t			*touchGoal;
	gentity_t			*shootGoal;

	gentity_t			*dangerousObject;

	vec3_t				staticFlagSpot;

	int					revengeHateLevel;
	int					isSquadLeader;

	int					squadRegroupInterval;
	int					squadCannotLead;

	int					lastDeadTime;

	wpobject_t			*wpCurrent;
	wpobject_t			*wpDestination;
	wpobject_t			*wpStoreDest;
	vec3_t				goalAngles;
	vec3_t				goalMovedir;
	vec3_t				goalPosition;

	vec3_t				lastEnemySpotted;
	vec3_t				hereWhenSpotted;
	int					lastVisibleEnemyIndex;
	int					lastVisibleEnemyTime;
	int					routeAirEnemy;
	int					routeAirEnemyUntil;
	int					routeAirEnemyConnectTime;
	int					routeRetreatPushNext;
	int					routeAirborneSeen;
	int					cornerMode;
	int					cornerUntil;
	int					cornerNextTime;
	int					cornerTarget;
	int					cornerConnectTime;
	int					cornerHurtTime;
	int					cornerOffense;
	int					cornerAfterCover;
	int					cornerThrowRequested;
	int					cornerForceUsed;
	int					cornerLightningHold;
	vec3_t				cornerCover;
	vec3_t				cornerPeek;
	int					lostSightSeenTime;
	int					lostSightTarget;
	int					lostSightMode;
	int					lostSightUntil;
	int					lostSightStarted;
	int					lostSightWaitStill;
	qboolean			lostSightRoamStarted;
	qboolean			lostSightRoamGoalValid;
	vec3_t				lostSightRoamGoal;
	int					hitSpotted;

	int				wpDirection;

	float				destinationGrabTime;
	float				wpSeenTime;
	float				wpTravelTime;
	float				wpDestSwitchTime;
	float				wpSwitchTime;
	float				wpDestIgnoreTime;

	float				timeToReact;

	float				enemySeenTime;

	float				chickenWussCalculationTime;

	float				beStill;
	float				duckTime;
	float				jumpTime;
	float				jumpHoldTime;
	float				jumpPrep;
	float				forceJumping;
	float				jDelay;

	float				aimOffsetTime;
	float				aimOffsetAmtYaw;
	float				aimOffsetAmtPitch;

	float				frame_Waypoint_Len;
	int					frame_Waypoint_Vis;
	float				frame_Enemy_Len;
	int					frame_Enemy_Vis;

	int					isCamper;
	float				isCamping;
	wpobject_t			*wpCamping;
	wpobject_t			*wpCampingTo;
	qboolean			campStanding;

	int					randomNavTime;
	int					randomNav;
	int					customNavReverseTime;
	int					lastWPIndex;	//index of the waypoint we were travelling to before wpCurrent was cleared; -1 if none
	int					lastWPDir;		//wpDirection we were travelling in when lastWPIndex was set
	int					wpNoPathSince; // timestamp when wpCurrent first became NULL while not actively fighting
	int					wpHardFailCount; // consecutive hard waypoint-visibility failures (WPOrgVisible==2)
	int					wpRepathLockUntil; // cooldown gate before repeating aggressive wpCurrent reset/flip

	int					saberSpecialist;

	int					canChat;
	int					chatFrequency;
	char				currentChat[MAX_CHAT_LINE_SIZE];
	float				chatTime;
	float				chatTime_stored;
	int					doChat;
	int					chatTeam;
	gentity_t			*chatObject;
	gentity_t			*chatAltObject;

	float				meleeStrafeTime;
	int					meleeStrafeDir;
	float				meleeStrafeDisable;

	int					ChargeTime;
	int					altChargeTime;

	float				escapeDirTime;

	float				dontGoBack;

	int					doAttack;
	int					doAltAttack;

	int					forceWeaponSelect;
	int					virtualWeapon;

	int					plantTime;
	int					plantDecided;
	int					plantContinue;
	int					plantKillEmAll;

	int					runningLikeASissy;
	int					runningToEscapeThreat;
	int					combatAction;

	//char				chatBuffer[MAX_CHAT_BUFFER_SIZE];
	//Since we're once again not allocating bot structs dynamically,
	//shoving a 64k chat buffer into one is a bad thing.

	botskills_t			skills;

	botattachment_t		loved[MAX_LOVED_ONES];
	int					lovednum;

	int					loved_death_thresh;

	//Personality bias derived from the bot's .jkb "hatelevel" value, feeding into
	//BotGetAggressionBias() so individual bots can have distinct aggression leanings
	//without touching the global bot_aggressionbias cvar. Range [-1,1], 0 = neutral.
	float				hateLevelAggressionBias;

	int					deathActivitiesDone;

	float				botWeaponWeights[WP_NUM_WEAPONS];

	int					ctfState;

	int					siegeState;

	int					teamplayState;

	int					jmState;

	int					state_Forced; //set by player ordering menu

	int					saberDefending;
	int					saberDefendDecideTime;
	int					saberBFTime;
	int					saberBTime;
	int					saberSTime;
	int					saberThrowTime;
	int					saberThrowStartTime;
	int					saberThrowComboTarget;
	int					saberThrowComboPower;
	int					saberThrowComboRequestedAt;
	int					saberThrowComboUntil;
	int					saberThrowComboCastAt;
	int					saberThrowComboCooldown;
	qboolean			saberThrowComboStunOnly;
	int					saberThrowComboChainTarget;
	int					saberThrowComboChainAt;
	int					saberThrowCompletionKey;
	int					saberThrowCompletionMs;
	qboolean			saberThrowPassedTarget; // current throw has flown past the target once
	int					saberIgniteRetryTime; // last combat saber ignite attempt (level.time)
	int					jumpSwingStage; // newbotai_jump_swing_stage_t
	int					jumpSwingStageTime;
	int					jumpSwingDir; // strafe side for the jump-swing (-1 left, 1 right)
	int					jumpSwingRetreat;
	int					jumpSwingVertical;
	int					jumpSwingNextTime; // next time a jump-swing may be rolled
	int					jumpSwingPursuitTarget; // opponent index + 1 until landing
	int					snipeStage; // botcombat_snipe_stage_t
	int					snipeStageTime;
	qboolean			snipeAirborne;
	int					saberThrowPhase;
	int					saberThrowPhaseTime;
	int					saberThrowBreakKey; // throw start whose guard break was used
	int					saberThrowBreakHoldUntil;
	qboolean			flagPostSettled; // standing on a defended/waiting flag post
	int					flagPostSince;
	int					flagPostGoalType;
	int					flagPostClient;
	int					flagTeamRoleUntil;
	int					flagTeamRoleTeam;
	qboolean			flagTeamAttack;
	float				flagPostYaw;
	int					saberThrowSteerTime;
	int					saberThrowTargetNum;
	int					saberThrowLane;
	vec3_t				saberThrowAim;
	int					saberThrowClearSince;
	int					saberThrowWallUntil;
	int					saberThrowLastVisibleTime;
	int					saberThrowSeenEnemyHealth;
	int					saberThrowSeenEnemyRawHealth;
	int					saberThrowSeenEnemyForce;
	int					saberThrowObservationTarget;
	int					saberThrowObservationConnectTime;
	int					saberThrowObservationTime;
	qboolean			saberThrowObservationProtected;
	qboolean			saberThrowObservationDrain;
	qboolean			saberThrowObservationDraining;
	int					saberThrowIsolationFor;
	vec3_t				saberThrowIsolationPoint;
	vec3_t				saberThrowIsolationOwner;
	vec3_t				saberThrowIsolationDirection;
	float				saberThrowIsolationAdvance;
	float				saberThrowIsolationLimit;
	int					saberThrowIsolationMode;
	qboolean			saberThrowIsolationCandidate;
	qboolean			saberThrowIsolationEmitted;
	int					saberThrowIsolationTrial;
	int					saberThrowIsolationCell[3];
	int					saberThrowIsolationTarget;
	int					saberThrowIsolationConnectTime;
	int					saberThrowIsolationStarted;
	qboolean			saberThrowIsolationHit;
	int					saberThrowIsolationDealt;
	int					saberThrowIsolationTaken;
	int					saberThrowStartHealthLead;
	int					saberThrowStartForceLead;
	int					saberThrowBaselineEnemy;
	int					saberThrowProgressTime;
	float				saberThrowProgressDistance;

	qboolean			saberPower;
	int					saberPowerTime;

	int					botChallengingTime;
	int					botDuelRequestThrottleUntil; // minimum spacing between any duel send/accept action
	int					botDuelRetryUntil;

	char				forceinfo[MAX_FORCE_INFO_SIZE];

#ifndef FORCEJUMP_INSTANTMETHOD
	int					forceJumpChargeTime;
#endif

	int					doForcePush;

	int					noUseTime;
	qboolean			doingFallback;

	int					iHaveNoIdeaWhereIAmGoing;
	vec3_t				lastSignificantAreaChange;
	int					lastSignificantChangeTime;

	int					forceMove_Forward;
	int					forceMove_Right;
	int					forceMove_Up;
	int					fanAttackTime; // level.time the current fan-chain phase (hold/dwell) ends
	int					fanAttackDir;
	int					fanPhase; // FAN_PHASE_* - hold (exclusive strafe+attack) or dwell (free move)
	int					fanPackage; // FAN_PACKAGE_* - selected human-style pressure package for current fan chain
	int					fanPhaseStartTime; // level.time when the current fan-chain phase began
	int					fanChainStartTime; // level.time the fan chain began - chain hard-caps at 3s
	int					fanChainStartHealth; // health when the fan chain began
	int					fanSwingCount; // completed fan swings in the current chain
	int					fanChainTarget; // planned yellow/staff sweep-chain length (0 = none)
	int					fanSwingStarted; // latched once the current HOLD window actually starts a swing
	float				fanDwellYawOffset; // current dwell-yaw offset applied relative to normal aim
	int					fanWobbleStartTime; // level.time when fan-chain attack hold began for delayed wiggle/wobble aim offset
	int					fanLinkMove; // saberMove we linked out of on a no-dwell fan flip (its tail is not a new swing)
	int					fanSweepMove; // saberMove the swing-tracking yaw sweep is following
	int					fanSweepStartTime; // level.time that horizontal swing started
	int					swingDodgeEnemyMove; // enemy saberMove the current dodge was rolled for
	int					swingDodgeStyle; // NEWBOTAI_SWING_DODGE_* rolled for that enemy swing
	int					swingDodgeDir; // lateral dodge direction (+1 right, -1 left)
	qboolean			enemySwingActive; // enemy is in a saber start/attack move
	int					enemySwingStartTime; // level.time the current enemy swing began
	int					enemyAttackStartTime;
	int					enemyAttackMove;
	int					counterTrialSwing;
	int					counterTrialEnemy;
	int					counterTrialKey;
	int					counterTrialChoice;
	int					counterTrialPlanned;
	int					counterTrialDuration;
	int					counterTrialMove;
	int					counterTrialPhase;
	int					counterTrialMotor;
	int					counterEscapeTrialSwing;
	int					counterEscapeTrialEnemy;
	int					counterEscapeTrialPhase;
	int					counterPhaseEnemy;
	int					counterPhaseMove;
	int					counterPhaseStart;
	int					counterPhaseDuration;
	int					counterMotorUntil;
	int					counterMotorMode;
	int					enemySwingEndTime; // level.time the last enemy swing ended
	int					enemySwingChain; // enemy swings linked within NEWBOTAI_SWEEP_CHAIN_LINK_MS
	int					swingDodgeRolledFor; // enemySwingStartTime the dodge/advance was rolled for
	int					counterSwingFor; // enemySwingStartTime a counter-swing was pressed for
	int					saberSidestepUntil; // post-swing sidestep-back window end
	int					saberSidestepDir; // +1 right, -1 left
	int					saberSidestepMove; // our return saberMove the sidestep was rolled for
	int					airSwingRollTime; // level.time we last rolled whether an airborne swing is allowed
	int					airSwingAllowed; // result of that roll for the current jump
	int					counterThrowRollKey; // enemy throw (its start time) the counter-throw mistake was rolled for
	qboolean			counterThrowMistake; // low-skill roll: hold the saber instead of counter-throwing
	int					footingMistakeRollTime; // level.time the swing-footing mistake roll was taken
	qboolean			footingMistake; // low-skill roll: start swings out of reach / while backing off
	qboolean			swingFootingInReach; // last predicted peak range was inside the step-in swing range (hysteresis)
	qboolean			swingFootingCommitForward; // last footing START still needs forward to reach ~40-55u at peak
	int					drainHoldTime;
	qboolean			healDrainlockActive; // latched once a health-disadvantaged drainlock starts; stays active on the same enemy until topped off or aggression turns reckless
	int					healDrainlockTargetNum; // enemy clientNum associated with healDrainlockActive
	int					randomStrafeDir;
	int					randomStrafeEndTime;
	int					randomStrafeMode; // 1 = forward diagonal, -1 = backward diagonal, 0 = rare pure lateral strafe
	int					lastFlipkickAttemptTime;
	int					flipkickInputTime;
	qboolean			flipkickJumpHeld;
	int					jumpAttackGateTime; // level.time of the most recent jump/takeoff event used for post-jump saber attack suppression
	qboolean			jumpAttackGateJumping; // whether jump input/takeoff is currently active (edge detector for jumpAttackGateTime)
	int					lastSaberContactTime; // level.time of the most recent confirmed saber contact on currentEnemy; used to gate fan-chain -> flipkick combo timing
	int					lastSaberContactTargetNum; // enemy clientNum for lastSaberContactTime; fan-chain combo gate only accepts contact on currentEnemy
	int					lastEnemyDurability; // previous think's tracked enemy HP+armor snapshot for saber-contact confirmation
	int					lastEnemyDurabilityTargetNum; // enemy clientNum associated with lastEnemyDurability
	int					saberTacticAction;
	int					saberTacticUntil; // bounded exit deadline, followed by deliberate re-entry
	int					saberTacticChainLength; // consecutive saber attack transitions in the current pressure sequence
	int					saberTacticLastMove; // previous saberMove used to count pressure-chain transitions
	int					saberTacticGrade; // NEWBOTAI_SABER_GRADE_* rolled for the current decision window
	int					saberTacticGradeUntil; // level.time the current choice grade was rolled (held per swing)
	qboolean			saberTechniqueInReach; // planner range was inside the step-in swing range (hysteresis)
	int					saberHandoverOwner; // last saberTechniqueOwnsInputs seen at the input boundary
	int					saberHandoverTime; // time the input owner last changed
	int					saberHandoverForward; // longitudinal intent (-1/0/1) of the previous owner at the change
	int					saberLastForward; // longitudinal intent sent on the last input frame
	int					saberTacticEnemyHealth; // enemy HP+armor last frame, to detect landed hits
	int					saberTacticEnemyNum; // entity number the cached enemy health belongs to
	int					saberTacticLastHitTime;
	int					saberPressureTarget;
	int					saberPressureLastHit;
	int					saberPressureDealt;
	int					saberPressureTaken;
	int					saberTacticStrafeDir; // next horizontal input, derived from the accepted swing
	int					saberStrafeFlipTime; // next A/D switch while circling without swinging
	int					saberRandomStrafeUntil;
	int					saberRandomStrafeSide;
	int					circleEscapeStart; // circle-jump escape start time, 0 when idle
	int					circleEscapeSide; // -1 = A, 1 = D
	int					circleEscapeJumpTime; // takeoff time of the circle jump, 0 before
	int					circleEscapeHopsLeft; // chained retreat hops still allowed
	int					saberTechniqueFamily; // bot_fanbias weights sweeps and controlled alternatives
	int					saberTechniqueFamilyUntil; // accepted-boundary stamp for family selection
	int					saberTechniqueAcceptedTime;
	int					saberTechniqueActualDir;
	int					saberTechniqueAnim;
	int					saberTechniqueAnimMove;
	int					saberTechniqueAnimDuration;
	int					saberTechniqueAnimRemaining;
	int					saberTechniqueYawTime;
	float				saberTechniqueYawOffset; // bounded offset; never fed back into base aim smoothing
	float				saberTechniqueAppliedYaw;
	float				saberTechniqueAppliedPitch;
	float				saberTechniqueAppliedWiggle;
	float				saberSweepObservedYaw;
	int					saberSweepObservedTime;
	int					saberSweepObservedSwing;
	int					saberSweepObservedDirection;
	int					saberPokeHitTime;
	int					saberPokeSwingTime;
	int					saberPokeTarget;
	int					saberPokeSweepDirection;
	float				saberPokeStartYaw;
	float				saberPokeStartWiggle;
	qboolean			saberDefenseActive;
	int					saberParryMove;
	int					saberParrySeenTime;
	int					saberParryCounterRoll;
	int					saberParryCounterUntil;
	int					passiveWalkTarget;
	int					passiveWalkRange;
	int					humanDuelAttemptTarget;
	int					humanDuelAttemptTime;
	int					passiveMeditateAction;	// NEWBOTAI_MEDITATE_* chosen this frame (applied to the ucmd)
	int					passiveMeditateLingerUntil;	// keep meditating briefly after the target stops
	int					passiveMeditateTryTime;	// debounce for starting the meditate taunt
	int					passiveMeditateStartUntil;
	int					passiveMeditatePartnerPresent;
	int					saberDefenseEnemyNum;
	int					saberDefenseRecoveryUntil;
	int					saberDefenseFollowupUntil;
	int					saberFootingPhase;
	int					saberFootingMove;
	int					saberFootingTactic;
	int					saberFootingForward;
	int					saberFootingRight;
	qboolean			saberFootingValid;
	vec3_t				saberFootingWorldDir;
	int					rangedPickupEntity;
	int					rangedPickupWaypoint;
	qboolean			sfjNavGapPending;
	int					saberLearnedPreference;
	int					saberLearnedStimulus;
	int					saberLearnedFollow;
	int					saberTechniqueReentryUntil;
	int					saberTechniqueAirExitUntil;
	int					saberTechniqueJumpTime;
	int					saberTechniqueJumpCooldown;
	qboolean			saberTechniqueCandidate;
	qboolean			saberTechniqueOwnsInputs;
	qboolean			saberTechniqueClearQueuedAttack; // cleared with the next EA_ResetInput batch
	newbotai_saber_command_t saberTechniqueCommand;
	int					drainRollDir; // -1 left, 0 back, 1 right; used by NewBotAI_DrainRollEscape
	int					drainRollResetTime;
	int					gripkickJerkUntil;
	int					gripkickJerkCount;
	int					gripkickKickCount;
	int					gripkickJerkDirection;
	float				gripkickJerkYawOffset; // yaw offset (relative to facing the gripped target directly) applied by the jerk - clamped so it never pushes us outside the force-grip's own InFront cone and auto-breaks the grip early
	float				gripkickJerkPitch; // pitch (negative = up) of the current upward jerk
	int					gripkickPitchVariant; // 0: per-sequence upward jerk pitch range 20-60, 1: per-sequence upward jerk pitch range 50-90
	qboolean			gripkickActive;
	int					gripDrainUntil;
	int					gripDrainTarget;
	int					lightRecoveryTarget; // enemy entity number + 1 while escaping to regenerate
	int					lightRecoveryStart;
	qboolean			lightRecoveryReentry;
	qboolean			absorbResetHold;
	int					absorbResetPushTime;
	int					lastRetreatPushTime;
	int					gripkickAttemptTime; // level.time of the most recent gripkick flipkick attempt (success window is measured from this)
	int					gripkickDwellUntil; // while > level.time, gripkick holds the target with aim-down/forward-only movement before the next kick approach
	int					gripkickLookDownUntil; // while > level.time, gripkick holds aim-down and waits for grip drag before attempting flipkick
	int					gripkickRestackDir; // latched forward/back direction used to keep restacking movement stable until vertical overlap is resolved

	qboolean			wasDuelInProgress; // previous-think duelInProgress, used to count completed duels
	int					combatPath; // 0 uninitialized, 1 full force, 2 saber-only
	botlearn_opponent_pattern_t opponentPattern;
	int					duelCompletedCount; // duels finished since the last explore window - see bot_duelcountmax
	int					ffaExploreUntil; // while > level.time, -3/-4 bots skip duel issue/accept and explore for a new opponent - see bot_ffaexploretime
	int					duelBlacklistIndex; // recently-finished duel target to avoid reacquiring immediately during post-duel exploration
	int					duelBlacklistUntil; // cooldown expiry for duelBlacklistIndex
	int					duelOfferHoldUntil; // -3/-4/-5: stay passive while a bot-issued duel offer is pending
	int					duelOfferTargetNum; // client the pending offer was made to
	int					duelOfferHoldHealth; // health when the offer was made (heavy damage cancels the hold)
	int					duelSaberStyleChangeTime;
	int					duelPrepareTarget;
	int					duelPrepareSince;
	int					duelPrepareUntil;
	int					duelAcceptUntil;
	int					duelAcceptTarget;
	int					duelAcceptApproach;
	int					duelPrepareHealth;
	int					duelPrepareBlockedUntil;
	vec3_t				duelPrepareStartAngles;
	vec3_t				duelPrepareAimAngles;
	vec3_t				stuckCheckOrigin;
	int					stuckCheckSince;
	int					humanDuelTypePref; // last duel type a human offered this bot: 0 none, 1 saber, 2 force
	int					duelStalemateOtherNum; // -4: bot we are idling next to without a duel
	int					duelStalemateSince; // level.time the stalemate started
	int					duelRoamUntil; // -4: roam via waypoints after breaking a stalemate
	int					wallEscapeOption; // retreat wall escape currently committed to (NEWBOTAI_WALLESC_*)
	int					wallEscapeStart; // level.time the wall escape was chosen
	int					wallEscapeWallStart;
	int					wallrunFailTime;
	qboolean			wallEscapeJumpOff;
	int					wallEscapeUntil; // commit timer: no switching options before this
	int					wallEscapeNextTime; // earliest time a new wall escape may be chosen
	int					wallEscapeSide; // -1 left / 1 right for roll and hop escapes
	float				wallEscapeYaw; // yaw facing the wall for the vertical wallrun escape

	int					conserveUntil; // while > level.time, bot disengages (no force power use) to regen FP - see bot_conservation
	int					conserveNextRollTime; // debounce between chances to start a new conservation window

	int					saberRetrieveSpamTime; // level.time through which the next attack-toggle press is held while recalling a knocked-away saber
	qboolean			saberRetrieveSpamHeld; // whether the current attack-toggle press is the held or released half
	int					drainRollYawStart; // level.time when the knocked-down drain+sideways-roll 90-degree yaw-away blend began (0 = not blending)
	int					escapeYawOverrideUntil; // while > level.time, yaw escapes/rolls use the fixed NEWBOTAI_TUNING_ESCAPE_YAW_SPEED turn rate
	int					lastGripkickSuccessTime; // level.time of the most recent confirmed gripkick hit/knockdown, used to weight pullkick follow-ups

	int					navObstacleUntil; // stay in waypoint nav mode until this time when an obstacle blocks path to enemy
	int					combatNavHoldUntil; // remain in combat for 1500ms before returning to waypoint navigation
	int					lastHurtTime;     // level.time when this bot last took damage (set in BotDamageNotification)
	int					lastLightningHurtTime;
	int					lastLightningHurtTarget;
	int					lastFlipkickReceivedTime;
	int					lastFlipkickReceivedTarget;
	int					passiveSaberDefenseUntil;
	int					lastHurtMod;      // means of death of that damage (MOD_*)
	int					lastHardHitTime;  // level.time of the last push/pull/grip/knockdown or saber/melee hit
	int					enemyWaypointFallbackIndex; // cached nearest visible waypoint for currentEnemy when enemy->waypoint is unavailable
	int					enemyWaypointFallbackTime; // when enemyWaypointFallbackIndex should be refreshed
	int					enemyWaypointFallbackEnemyNum; // enemy entity number associated with enemyWaypointFallbackIndex
	vec3_t				combatStuckOrigin; // sampled combat position used to detect failing to make meaningful progress toward a target
	int					combatStuckSince; // when combatStuckOrigin was sampled/reset
	vec3_t				navRecoverOrigin; // sampled position while in direct recovery movement
	int					navRecoverStuckSince; // when navRecoverOrigin was last refreshed
	int					navRecoverMode; // 0 = direct pursuit, 1 = waypoint routing phase, 2 = temporary recovery/adventure traversal
	int					navRecoverModeUntil; // expiry for navRecoverMode==1
	int					navHoldUntil; // expiry for navRecoverMode==2 temporary walk-forward traversal
	qboolean			navBuildWaypointTrail; // on maps that start with no waypoints, append a waypoint at each adventure-phase end
	int					lightningHoldUntil; // keep selecting lightning until this time unless the target closes inside bot_lightningdistance
	int					routeDrainUntil; // bounded drain tap during a grounded recorded route recovery pause
	int					teamDrainUntil;
	int					routeDrainNextTime; // cooldown preventing route recovery taps from holding the route indefinitely
	int					routeDrainTargetNum;
	int					forceChoice;
	int					forceChoiceEnemy;
	int					forceChoiceUntil;
	int					forceChoiceSide;
	int					forcePreferenceUntil;
	int					forcePreferenceEnemy;
	int					forcePreferenceValid;
	int					forcePreferenceBonus[4];
	vec3_t				navHoldDirection; // held walk-forward direction captured from waypoint guidance
	vec3_t				navHoldGoal; // runtime forward target projected from navHoldDirection
	qboolean			navHoldGoalValid; // true after waypoint phase acquires a walk-forward direction
	int					duelNoStrafeUntil; // while > level.time, suppress lateral move input to ease duel acceptance aiming
	int					nextHopTime;      // level.time the next bot_hopfrequency-gated hop may fire (ambient/random or discretionary combat hop) - set to -1 after firing so the interval re-rolls only once we land again
	qboolean			hopWasGrounded;   // groundEntityNum state as of the last hop-frequency update - used to detect a fresh landing (from a flipkick/knockdown/etc, not our own hop) so we re-roll instead of firing immediately
	int					pullKickJumpTime; // level.time a scheduled pk/ptk flipkick jump should fire (0 = none pending)
	int					pullKickStunDeadline;
	int					pullKickTarget;
	int					ppkStage;
	int					ppkEnemy;
	int					ppkCastPower;
	int					ppkPulls;
	qboolean			ppkAntiDrain;
	int					ppkRequestedAt;
	int					ppkCooldownMarker;
	int					ppkDeadline;
	int					ppkRetryAt;
	int					ppkThrowBonus;
	int					duelOpeningStart;
	int					duelOpeningUntil;
	int					duelOpeningMode;
	int					duelOpeningSide;
	int					duelOpeningJumped;
	int					wallAvoidNextTime; // gates repeat wall-avoidance jump/turn attempts so we don't spam them every think

	bot_sfj_phase_t	sfjPhase;
	int					sfjSoakState;
	int					sfjSoakRoute;
	int					sfjSoakSince;
	int					sfjSoakStillSince;
	int					sfjSoakNoticeTime;
	int					sfjSoakUnavailable;
	int					sfjSoakEntry;		// route lab entry offset + 1, 0 when not a trial
	int					sfjSoakEntryNodes;	// landings passed from that entry
	int					sfjSoakEntryMs;		// time to the first of them
	vec3_t				sfjSoakEntryStart;
	vec3_t				sfjSoakEntryNode;
	bot_sfj_intent_t	sfjIntent;
	vec3_t				sfjIntentDirection;
	vec3_t				sfjIntentDestination;
	vec3_t				sfjCorridorStart;
	vec3_t				sfjCorridorPoints[BOT_SFJ_MAX_CORRIDOR_POINTS];
	int					sfjCorridorPointCount;
	int					sfjCorridorFirst;
	int					sfjCorridorLast;
	int					sfjCorridorStep;
	qboolean			sfjCorridorValid;
	qboolean			sfjCorridorForwardGoal;
	int					sfjIntentTime;
	int					sfjSafetyUntil;
	int					sfjPhaseTime;
	int					sfjCooldownUntil;
	int					sfjNextStartTime;
	int					sfjStartFrequency;
	int					sfjStrafeSide;
	qboolean			sfjStrafeOnly;
	qboolean			sfjBackward;		// retreat strafe jump with the view facing back (mirrored keys)
	float				sfjViewYaw;			// last emitted strafe view yaw (rate-limited aim)
	int					sfjViewTime;		// time sfjViewYaw was emitted (0 = reseed from the player state)
	int					sfjAirSince;		// time the current hop left the ground (0 = grounded)
	int					sfjAirSwitched;		// recorded mid-air side switch already done this hop
	int					sfjJumpReleaseTime;
	int					sfjRollPauseTime;
	int					sfjNavPauseUntil;
	qboolean			sfjNavPauseForJump;
	qboolean			sfjOwnsInput;
	qboolean			sfjLastRandomUse;
	qboolean			sfjPursuitLatched;
	int					sfjKickRecoilFor;
	int					sfjKickRecoilTime;
	qboolean			sfjKickRecoilBlocked;
	int					dispositionEngageUntil;	// negative-aggression bot fights instead of kiting until then
	int					dispositionNextRoll;
	int					dispositionDisengageTime;	// last frame combat chose to back off for disposition
	float				sfjLastEnemyDistance;
	int					sfjLastEnemyDistanceTime;
	int					sfjLastEnemyTargetNum;
	int					sfjArcCheckedTime;
	int					sfjArcSpeedContext;
	qboolean			sfjArcSafe;
	qboolean			sfjArcBlocked;
	qboolean			sfjArcHazard;		// last arc check failed on a hazard (liquid, nodrop, kill trigger, harmful landing, mover)
	qboolean			sfjArcTrusted;		// last arc check was accepted on trust in the human route
	vec3_t				sfjArcDirection;
	vec3_t				sfjArcDestination;
	int					sfjArcSide;
	qboolean			sfjArcStrafeOnly;
	int					sfjDebugNextTime;
	float				sfjPeakSpeed;		// fastest horizontal speed this strafe (BotSFJ_SlowedOut)
	int					sfjSlowedSince;		// level.time speed first fell below ground speed (wall-scrape grace)
	int					sfjRoute;			// recorded multi-node route being followed + 1 (0 = none)
	int					sfjRouteNode;		// next landing node on sfjRoute
	int					sfjRouteEndNode;		// exclusive end of the selected usable prefix
	int					sfjRouteTime;		// level.time the route was last advanced
	qboolean			sfjForceJumpHop;	// current recorded hop includes a force jump
	float				sfjForceJumpTargetHeight;
	int					sfjForceJumpHoldTrial;
	qboolean			sfjForceJumpHoldNoted;
	qboolean			sfjImprovisedForceTrial;
	qboolean			sfjImprovisedForceActive;
	qboolean			sfjImprovisedForceInterfered;
	int					sfjImprovisedForceContext;
	int					sfjImprovisedForceStartTime;
	vec3_t				sfjImprovisedForceStart;
	vec3_t				sfjImprovisedForceTarget;
	qboolean			sfjRouteApproach;
	qboolean			sfjRouteAcquiring;
	qboolean			sfjRouteAttemptActive;
	qboolean			sfjRouteInterfered;
	qboolean			sfjHopInterfered;
	int					sfjRouteStarted;
	int					sfjApproachStarted;
	int					sfjRouteStat;
	int					sfjRouteSpeedContext;
	qboolean			sfjRouteHopLaunched;
	qboolean			sfjRouteFailureNoted;
	int					sfjRouteLaunchedNode;
	qboolean			sfjRouteLaunchTrusted;
	qboolean			sfjRouteLandMeasured;	// first touchdown of this launch was scored
	qboolean			sfjRouteLandMissed;
	int					sfjVariantKey;		// route hop the variant below belongs to
	int					sfjVariant;			// hop variation option, 0 is the recording
	qboolean			sfjVariantSeeded;	// this hop's attempts are scored
	int					sfjVariantContext;	// speed context the variant was picked from
	qboolean			sfjVariantTried;	// soak attempt changed a hop: no route evidence
	int					sfjLandTime;
	float				sfjRouteSampleSpeed;
	vec3_t				sfjRouteSampleVelocity;
	qboolean			sfjRouteCollision;
	int					sfjRouteGroundNode;
	int					sfjNextRoute;
	int					sfjNextEntry;
	int					sfjRecoveryUntil;
	int					sfjRecoveryNextTime;
	vec3_t				sfjRecoveryTarget;
	float				sfjHopYawOffset;
	int					sfjTrialForceNode;
	int					sfjPendingHopStat;
	int					sfjPendingHopNode;
	int					sfjPendingHopTime;
	qboolean			sfjPendingHopFailed;
	qboolean			sfjPendingHopCompleted;
	qboolean			sfjPendingHopInterfered;
	vec3_t				sfjTravelGoal;
	qboolean			sfjTravelGoalValid;
	int					sfjTravelGoalKind;
	int					sfjTravelGoalType;
	int					sfjTravelGoalClient;
	float				sfjCornerWishCap;
	int					sfjWalkRoute;
	int					sfjWalkCount;
	int					sfjWalkIndex;
	int					sfjWalkPath[BOT_SFJ_WALK_PATH_MAX];
	int					sfjWalkRetryUntil;
	int					sfjGoalViewTime;	// last goal line-of-sight check (BotSFJ_TravelGoalInView)
	qboolean			sfjGoalVisible;
	int					sfjWalkProgressTime;
	int					sfjWalkCheckTime;
	float				sfjWalkBest;
	qboolean			sfjWalking;
	int					sfjWalkCommitUntil;	// planned walk chain is kept (no backtrack wipe) until then
	int					sfjLoopRoute;		// route the bot keeps replanning toward (loop learning)
	int					sfjLoopCount;
	int					sfjLoopSince;
	float				sfjLoopBestDist;
	int					sfjGoalProgressTime;	// last time the travel goal got closer
	float				sfjGoalProgressBest;
	int					sfjProgressRoute[BOT_SFJ_PROGRESS_MEMORY];	// route index + 1 started toward the goal
	float				sfjProgressDist[BOT_SFJ_PROGRESS_MEMORY];	// goal distance at that start
	int					sfjProgressTime[BOT_SFJ_PROGRESS_MEMORY];
	int					sfjProgressHead;
	int					sfjProgressGoalType;	// goal type the progress memory belongs to
	int					sfjJourneyStat[BOT_SFJ_RECENT_ROUTES];	// route stat slots run since spawn (capture credit)
	int					sfjJourneyCount;
	int					huntClient;			// FFA: hunted opponent's client number + 1 (0 none)
	int					huntRefreshTime;
	vec3_t				huntOrigin;			// snapshot of that opponent's position
	int					sfjWallRunUntil;
	int					sfjWallRunStage;
	int					sfjWallRunRetryUntil;
	float				sfjWallRunYaw;
	int					sfjDebugInfoTime;	// level 2 strafe event limiter
	int					sfjDebugBeatTime;	// level 2 strafe heartbeat
	int					sfjDebugKindTime[8];	// per-kind limiter for categorised strafe debug
	int					sfjDebugLineTime;	// level 3 in-game goal/start lines
	int					sfjRouteCollisions;	// momentum collisions in this attempt
	int					sfjRouteAttemptCollisions;	// momentum collisions over the whole route attempt
	qboolean			sfjRouteAttemptFlawed;	// a hop failed, died or collided during this attempt
	int					sfjRouteCollisionTime;
	int					sfjApproachBlockedSince;	// sustained blocked walk to a route start
	float				sfjVelYawPrev;		// velocity yaw tracking for early side switches
	int					sfjVelYawTime;
	float				sfjVelYawRate;
	int					sfjEdgeStallCount;	// ledge escapes close together (edge dancing)
	int					sfjEdgeStallTime;
	vec3_t				sfjEdgeStallOrigin;
	vec3_t				navLastSafeOrigin;	// last grounded spot with no lethal drop nearby
	int					navLastSafeTime;
	vec3_t				navWallJumpDirection;
	vec3_t				navWallJumpTarget;
	float				navWallJumpHeight;
	int					navWallJumpUntil;
	int					navWallJumpRetryUntil;
	int					combatDebugTime;	// decision-first combat debug limiter
	char				combatDebugLast[32];
	int					combatDebugBeatTime;	// bot_combatdebug heartbeat
	int					combatDebugHazardStart;
	int					combatDebugHazardLast;
	int					combatDebugHazardRepeats;
	int					combatDebugHazardActive;
	qboolean			sfjReplayActive;	// matched a recorded human sample this frame
	int					sfjReplayCursor;	// monotonic sample cursor on the current route
	int					sfjReplaySample;	// matched sample index (-1 none)
	int					sfjReplayClockNode;
	int					sfjReplayClockStart;
	int					sfjReplayClockBase;
	float				sfjReplayDeviation;	// distance from the human path
	float				sfjReplayCross;		// signed distance, positive = left of the human path
	float				sfjReplayBotSpeed;
	float				sfjReplayHumanSpeed;
	float				sfjReplayYaw;		// last view yaw taken from the human replay
	int					sfjReplayForward;
	int					sfjReplayRight;
	int					sfjReplayOffSince;
	int					sfjReplaySlowSince;
	qboolean			sfjReplayFallback;	// off the human line or slow: corner steering keeps the route
	int					sfjRoutePauseSince;	// route paused (not ended) while ledge recovery or a roll owns movement
	qboolean			sfjReplaySteer;		// human yaw/keys steer this frame (data turn, wallrun or trouble)
	int					navRideStart;		// standing on a lift since (0 = not riding)
	int					navRideRestSince;	// lift underfoot resting at its low end since
	int					navRideMover;		// lift entity being ridden (0 = none)
	int					navRideOnTime;		// last time the bot stood on navRideMover
	int					sfjRouteWallStage;	// recorded wallrun replay: 0 idle, 1 trigger, 2 on wall, 3 exit
	int					sfjRouteWallIndex;
	int					sfjRouteWallStart;
	int					sfjRouteWallUntil;
	int					sfjRouteWallDone;	// bitmask of wallruns already used this attempt
	int					sfjRouteWallJumpOffMs;	// human wall time before the second jump (0 = no jump-off)
	int					sfjRouteWallExit;	// 1 jumped off, 2 ledge flip, 0 dropped off
	int					sfjRouteWallSide;	// 0 vertical, -1/1 side run with the wall left/right
	float				navHazardYaw;		// combat hazard detour move yaw
	int					navHazardUntil;
	int					navHazardDebugTime;
	int					navPushCheckTime;
	qboolean			navPushExposed;
	vec3_t				navPushSafeDir;
	vec3_t				sfjLedgeDirection;
	int					sfjLedgeUntil;
	int					sfjTravelPlanTime;
	int					sfjPlannedRoute;
	int					sfjPlannedEntry;
	qboolean			sfjPlannedRetreat;
	int					sfjLastRoute;
	qboolean			sfjPlannedGoalLink;	// planned route is a short final link to the travel goal
	int					sfjStickyRoute;		// route index + 1 the last plan chose (anti-flutter)
	int					sfjStickyUntil;
	int					sfjChainFrom;		// route index + 1 this attempt was chained from (0 = none)
	int					sfjRouteGoalType;	// travel goal type when the current route started
	int					sfjRouteLaunchTime;	// level.time of the current route hop's takeoff
	int					sfjRouteLaunchCmdTime;
	int					sfjRouteJumpReleaseMs;
	qboolean			sfjRouteMomentumLost;	// speed fell under the walking floor after a takeoff
	qboolean			sfjWasCarrying;		// carried a flag last frame (pickup edge detection)
	int					sfjRecentRoutes[BOT_SFJ_RECENT_ROUTES];
	int					sfjRecentRouteHead;
	int					sfjRecentRouteUntil;
	int					sfjNextWaypointAcquire;
	vec3_t				sfjApproachTarget;	// current walk target while approaching a circle start
	float				sfjApproachRunup;	// run-up distance behind the circle start (0 = walk straight to it)
	qboolean			sfjApproachViaRunup;	// walking to the run-up point before lining up on the start
	float				sfjApproachBest;	// closest distance to the approach target so far
	int					sfjApproachBestTime;	// level.time sfjApproachBest last improved
	int					sfjSpeedSource;		// 0 none, 1 Speed not from a route, 2 Speed activated for a Speed route
	int					sfjSpeedPressTime;	// level.time the controller last pressed Force Speed
	int					sfjRouteSampleTime;
	vec3_t				sfjRouteSampleOrigin;
	float				sfjRouteDistance;
	float				sfjRouteSpeedIntegral;
	float				sfjRouteReferenceIntegral;
	int					sfjRouteRetryUntil[BOT_SFJ_MAX_TRACK_ROUTES];
	int					wpRecent[BOT_NAV_RECENT_WAYPOINTS];		// recently reached waypoint indices + 1 (0 = empty slot)
	int					wpRecentHead;
	wpobject_t			*wpSkipGoal;		// bot_waypointskip goal several trail points ahead (NULL = none)
	int					wpSkipGoalDir;		// wpDirection the goal was picked for
	int					wpSkipFailSince;	// level.time the bot first failed to advance toward wpSkipGoal (0 = advancing)
	int					footFwdSign, footFwdSince, footFwdActive;	// footing smoother: forward axis
	int					footSideSign, footSideSince, footSideActive;	// footing smoother: side axis
	int					footCrouchHeld, footCrouchReleased;	// footing smoother: crouch button
	int					footWalkHeld, footWalkReleased;	// footing smoother: walk button
	int					footDebugDeferred, footDebugTime;	// bot_footing_debug counters
	int					lateralSideLeft, lateralSideUntil;	// held side for drain/retreat lateral movement
	int					pursuitJumpTime, pursuitJumpCooldown;	// saber pursuit jump at a fleeing enemy
	int					saberEscapeStyle, saberEscapeStyleUntil;	// low-health escape style hold
	int					saberStillSince, saberStallBreakUntil;	// saber stall breaker
	float				navProgressBest;	// best distance to the current waypoint goal
	int					navProgressTime;	// level.time navProgressBest last improved
	int					navProgressGoal;	// waypoint index + 1 navProgressBest refers to (0 = none)
	int					counterPtkPulledAt; // level.time an enemy pull on us began (counter-PTK timing)
	int					counterPtkDoneFor; // counterPtkPulledAt we already answered
	int					counterDisplacementEffect; // pushEffectTime already answered
	qboolean			postKickWasGrounded; // grounded state last frame, to detect a flipkick landing
	int					postKickHandledFor; // lastFlipkickAttemptTime already handled
	int					postKickLandTime; // landing time after our flipkick with a force lead
	int					postKickEscapeUntil; // straight back-off after that landing
	qboolean			postKickPullPending; // immediate pull still to fire after that landing
	int					sfjPostKickHopCount; // bounded no-route backward strafe hops after a received kick
	int					gripMistakeDelayUntil; // level.time until which bot_gkmistakebias holds us from correctly breaking an opponent's grip (see NewBotAI_GetGripEscapeDelayMs) - rolled once per grip session
	qboolean			gripSpeedOffPressed; // alternates the force button while gripped with speed active so the speed-off toggle is spammed (press/release) instead of held
	int					gripReactLastCallTime; // level.time of the last NewBotAI_ReactToBeingGripped call, used to detect a fresh grip session (a gap since the last call) so the escape delay above is only rolled once per grip
	int					gripMistakeNeverEscape; // nonzero (expiry time) when bot_gkmistakebias rolled that this grip session is never escaped by a pull/push - the bot just kicks and waits the grip out; -1 = rolled, not never-escape (see NewBotAI_GetGripNeverEscapeChance)
	int					gripMistakeReverseUntil; // level.time until which a confused bot flips its grip escape to push instead of pull, shoving the opponent away instead of pulling free (see NewBotAI_GetGripPushInsteadChance)
	int					gripSessionStartTime; // level.time this grip session began (set once per fresh session alongside the rolls above) - used by NEWBOTAI_GRIP_NO_ESCAPE_WINDOW_MS to give a human player's grip time to build speed before bot_gkmistakebias weighting applies
	//end rww
} bot_state_t;

void *B_TempAlloc(int size);
void B_TempFree(int size);

void *B_Alloc(int size);
void B_Free(void *ptr);

//resets the whole bot state
void BotResetState(bot_state_t *bs);
//returns the number of bots in the game
int NumBots(void);

void BotUtilizePersonality(bot_state_t *bs);
int BotDoChat(bot_state_t *bs, char *section, int always);
void StandardBotAI(bot_state_t *bs, float thinktime);
void NewBotAI(bot_state_t *bs, float thinktime);
void BotWaypointRender(void);
int OrgVisibleBox(vec3_t org1, vec3_t mins, vec3_t maxs, vec3_t org2, int ignore);
int BotIsAChickenWuss(bot_state_t *bs);
int GetNearestVisibleWP(vec3_t org, int ignore);
int GetBestIdleGoal(bot_state_t *bs);

char *ConcatArgs( int start );

extern vmCvar_t bot_forcepowers;
extern vmCvar_t bot_forgimmick;
extern vmCvar_t bot_honorableduelacceptance;
#ifdef _DEBUG
extern vmCvar_t bot_nogoals;
extern vmCvar_t bot_debugmessages;
#endif

extern vmCvar_t bot_attachments;
extern vmCvar_t bot_camp;

extern vmCvar_t bot_wp_info;
extern vmCvar_t bot_wp_edit;
extern vmCvar_t bot_wp_clearweight;
extern vmCvar_t bot_wp_distconnect;
extern vmCvar_t bot_wp_visconnect;

extern wpobject_t *flagRed;
extern wpobject_t *oFlagRed;
extern wpobject_t *flagBlue;
extern wpobject_t *oFlagBlue;

extern gentity_t *eFlagRed;
extern gentity_t *eFlagBlue;

extern char gBotChatBuffer[MAX_CLIENTS][MAX_CHAT_BUFFER_SIZE];
extern float gWPRenderTime;
extern float gDeactivated;
extern float gBotEdit;
extern int gWPRenderedFrame;

extern wpobject_t *gWPArray[MAX_WPARRAY_SIZE];
extern int gWPNum;

extern int gLastPrintedIndex;
extern nodeobject_t nodetable[MAX_NODETABLE_SIZE];
extern int nodenum;

extern int gLevelFlags;

extern float floattime;
#define FloatTime() floattime
