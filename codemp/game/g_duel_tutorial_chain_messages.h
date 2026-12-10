#ifndef G_DUEL_TUTORIAL_CHAIN_MESSAGES_H
#define G_DUEL_TUTORIAL_CHAIN_MESSAGES_H

enum
{
	DTC_POOR_FORCE,
	DTC_DRAIN_EXPOSURE,
	DTC_LOW_HEALTH,
	DTC_FORCE_DEFICIT,
	DTC_VS_PTK,
	DTC_VS_PK,
	DTC_VS_GK,
	DTC_VS_SABER,
	DTC_SABER_REPLY,
	DTC_BOT_SUCCESS,
	/* Moment themes are appended: theme ids are persisted in LocalBotTutorialChainV1. */
	DTC_MISSED_FINISH,
	DTC_MISSED_FORCE_LEAD,
	DTC_RECOVER_INTO_THROW,
	DTC_RECOVER_EXPOSED,
	DTC_MIRROR_LOW,
	DTC_THEME_COUNT
};

typedef struct
{
	int theme;
	const char *text;
} duel_chain_message_t;

static const duel_chain_message_t g_duelChainMessages[] =
{
	/* Poor Force */
	{ DTC_POOR_FORCE, "^7%s: %d/%d dry casts, no ^1damage^7. Switch to saber ^3fanning^7 or poke instead of casting again." },
	{ DTC_POOR_FORCE, "^7%s: %d/%d empty Force dumps. Do not fire a second Pull before your first throw lands; strafe out and rebuild ^5FP^7." },
	{ DTC_POOR_FORCE, "^7%s: %d/%d Force entries did no ^1damage^7. Let the kick end, then saber-punish recovery." },
	{ DTC_POOR_FORCE, "^7%s: %d/%d low-value Force spends. Save ^5FP^7 for a Pull break or defense, not a miss." },
	{ DTC_POOR_FORCE, "^7%s: %d/%d repeated Force attempts failed to land. Change your angle or use a ^3yellow poke^7 before spending Force again." },
	{ DTC_POOR_FORCE, "^7%s: %d/%d Force-heavy tries missed. Mix in saber pressure so your opponent cannot sit on a single defensive read." },
	/* Drain Exposure */
	{ DTC_DRAIN_EXPOSURE, "^7%s: Drain left you under 20 ^5FP^7 %d/%d times. Break line of sight or ^3roll-drain^7 instead of Pull." },
	{ DTC_DRAIN_EXPOSURE, "^7%s: %d/%d exchanges ended under 20 ^5FP^7 after Drain; another Pull just resets your regen delay. Make space first." },
	{ DTC_DRAIN_EXPOSURE, "^7%s: Drained under 20 ^5FP^7 %d/%d times; lost ^3Grounded Stun^7. Strafe around cover before re-engaging." },
	{ DTC_DRAIN_EXPOSURE, "^7%s: Drained dry %d/%d times while close. Back off or ^3roll-drain^7 laterally to limit ticks." },
	{ DTC_DRAIN_EXPOSURE, "^7%s: %d/%d Drain-lock windows left you under 20 ^5FP^7. Step out of Drain range and regen before contesting Force again." },
	{ DTC_DRAIN_EXPOSURE, "^7%s: %d/%d times caught low on ^5FP^7 under Drain. Use cover or a lateral ^3roll-drain^7 to break the lock cleanly." },
	/* Low Health */
	{ DTC_LOW_HEALTH, "^7%s: Attacked at %d ^1HP^7 vs %d with no recovery after. Create space with Push or cover and tap Drain or Heal." },
	{ DTC_LOW_HEALTH, "^7%s: At %d ^1HP^7 vs %d, no top-up. Heal or Drain toward 100 ^1HP^7 before heavy ^5FP^7 spending." },
	{ DTC_LOW_HEALTH, "^7%s: %d ^1HP^7 vs %d at engagement; no recovery followed. Use ^3Stone Demeanor^7 to disengage safely, then Drain or Heal." },
	{ DTC_LOW_HEALTH, "^7%s: At %d ^1HP^7 vs %d, attacked with Drain or Heal ready. Make space and recover first." },
	{ DTC_LOW_HEALTH, "^7%s: %d ^1HP^7 vs %d with low buffer; no recovery tried. Back off around a corner and recover before taking another hit." },
	{ DTC_LOW_HEALTH, "^7%s: Traded at %d ^1HP^7 vs %d without healing. Recover ^1HP^7 first so one kick or throw does not end the round." },
	/* Force Deficit */
	{ DTC_FORCE_DEFICIT, "^7%s: Entered at %d ^5FP^7 vs %d. Back off and regen; casting heavy combos at a Force deficit leaves nothing to break Grip." },
	{ DTC_FORCE_DEFICIT, "^7%s: %d ^5FP^7 vs %d at attack; answer with low-cost saber swings or pokes instead of matching expensive Force casts." },
	{ DTC_FORCE_DEFICIT, "^7%s: Down %d ^5FP^7 to %d; save your reserve for a Pull or Push break rather than forcing another 40-^5FP^7 Pull-Throw." },
	{ DTC_FORCE_DEFICIT, "^7%s: Started the exchange at %d ^5FP^7 vs %d. Let your Force pool rebuild before committing to a ^3PK^7 or Grip entry." },
	{ DTC_FORCE_DEFICIT, "^7%s: %d ^5FP^7 against %d; you had too little reserve to counter after casting. Hold back and recover ^5FP^7 first." },
	{ DTC_FORCE_DEFICIT, "^7%s: Engaged at %d ^5FP^7 vs %d. Use movement and saber spacing to buy time for regeneration before attacking again." },
	/* Vs PTK */
	{ DTC_VS_PTK, "^7%s: Lost %d/%d ^3PTK^7 trades. Strafe laterally, then fan into kick recovery instead of mirroring Pull." },
	{ DTC_VS_PTK, "^7%s: %d/%d bad ^3PTK^7 trades; your shields are getting shaved. Swing during kick recovery to save ^5FP^7 and trade back." },
	{ DTC_VS_PTK, "^7%s: Took %d/%d bad trades against ^3PTK^7. Reset your spacing and vary your angle instead of walking into the same line." },
	{ DTC_VS_PTK, "^7%s: %d/%d ^3PTK^7 losses came from chasing in a straight line. Angle your strafe jumps and punish the kick recovery." },
	{ DTC_VS_PTK, "^7%s: %d/%d ^3PTK^7 losses. Save 20 ^5FP^7; punish the landing with a saber hit instead of mirroring Pull." },
	{ DTC_VS_PTK, "^7%s: Lost %d/%d ^3PTK^7 trades. Break rhythm with lateral dodge and ^3yellow poke^7, not a head-on trade." },
	/* Vs PK */
	{ DTC_VS_PK, "^7%s: Lost %d/%d trades to ^3PK^7. Fan through the incoming kick to shave shields, or angle your jump to throw off timing." },
	{ DTC_VS_PK, "^7%s: Bad ^3PK^7 trades %d/%d times; let the kick miss and punish recovery with a saber swipe, not Pull." },
	{ DTC_VS_PK, "^7%s: %d/%d bad ^3PK^7 trades. Rebuild above 20 ^5FP^7 before re-engaging; below 20, Pull displaces." },
	{ DTC_VS_PK, "^7%s: %d/%d ^3PK^7 losses happened on predictable straight-line entries. Vary your approach angle and hop timing." },
	{ DTC_VS_PK, "^7%s: Took %d/%d bad ^3PK^7 trades. Avoid getting backed toward walls or corners where your escape options shrink." },
	{ DTC_VS_PK, "^7%s: %d/%d ^3PK^7 exchanges went against you. Punish the post-kick pause with a saber hit instead of racing another Pull." },
	/* Vs GK */
	{ DTC_VS_GK, "^7%s: %d/%d bad ^3GK^7 trades. Snap to backdrop and Push/Pull before the level-3 40-^1damage^7 choke." },
	{ DTC_VS_GK, "^7%s: %d/%d bad ^3GK^7 trades; if Pull breaks fail and you have 50+ ^5FP^7, trigger Rage before the choke, then strafe out." },
	{ DTC_VS_GK, "^7%s: %d/%d ^3GK^7 losses; if knocked down mid-Grip, stay flat to make kicks harder, then break out on a stall." },
	{ DTC_VS_GK, "^7%s: %d/%d ^3GK^7 holds left low ^5FP^7. Save Force for your break instead of burning it before Grip." },
	{ DTC_VS_GK, "^7%s: Caught in %d/%d repeated ^3GK^7 angles. Read the backdrop change quickly and snap your view toward the new side." },
	{ DTC_VS_GK, "^7%s: %d/%d bad ^3GK^7 trades cost ^1HP^7/^1AP^7. After breaking free at low ^1HP^7, Push away and recover." },
	/* Vs Saber */
	{ DTC_VS_SABER, "^7%s: Lost %d/%d saber exchanges. Stop pulling into active swings; use lateral strafes and counter during recovery." },
	{ DTC_VS_SABER, "^7%s: %d/%d bad trades vs saber ^3fanning^7; step back and throw your blade into their swing instead of trading close." },
	{ DTC_VS_SABER, "^7%s: %d/%d negative saber trades; save your ^5FP^7 for defense and vary your entry timing between swings." },
	{ DTC_VS_SABER, "^7%s: %d/%d saber losses happened near walls or corners. Keep open space behind you so you can evade swings cleanly." },
	{ DTC_VS_SABER, "^7%s: Took %d/%d bad saber trades. Use a ^3yellow poke^7 or timed throw rather than walking straight into a live fan." },
	{ DTC_VS_SABER, "^7%s: %d/%d close saber exchanges went poorly. Back off to reset spacing and shave shields from a safer angle." },
	/* Saber Reply */
	{ DTC_SABER_REPLY, "^7%s: Good trade (%d dealt vs %d taken); your saber replies saved ^5FP^7 while shaving shields. Keep mixing that in." },
	{ DTC_SABER_REPLY, "^7%s: %d dealt vs %d taken using low-cost saber answers. Holding your ^5FP^7 reserve set up the stronger follow-up." },
	{ DTC_SABER_REPLY, "^7%s: Strong %d vs %d ^1damage^7 trade; punishing with your saber instead of extra Pulls kept your Force pool healthy." },
	{ DTC_SABER_REPLY, "^7%s: %d dealt vs %d taken on saber-backed replies. Mixing saber punishes with your 1/3 offense keeps opponents guessing." },
	{ DTC_SABER_REPLY, "^7%s: Clean %d vs %d trade; using a ^3yellow poke^7 or swing on recovery got ^1damage^7 without spending extra Force." },
	{ DTC_SABER_REPLY, "^7%s: %d dealt vs %d taken with disciplined saber replies. Saving ^5FP^7 there gave you room for a finisher next." },
	/* Bot Success */
	{ DTC_BOT_SUCCESS, "^7%s: That habit worked %d/%d times vs bots, but human duelists will read the repeat and counter-Pull or ^3yellow poke^7." },
	{ DTC_BOT_SUCCESS, "^7%s: %d/%d positive bot trades on this chain; good drill, just mix up your angles and timing against real players." },
	{ DTC_BOT_SUCCESS, "^7%s: %d/%d bot wins with this pattern; against humans, follow the 1/3 offense split so you do not get Copy-Cat countered." },
	{ DTC_BOT_SUCCESS, "^7%s: %d/%d positive bot trades; vary kicks and entries before humans adapt." },
	{ DTC_BOT_SUCCESS, "^7%s: Worked %d/%d times vs bots; against human players, change your Grip angles and timing so they cannot snap-break." },
	{ DTC_BOT_SUCCESS, "^7%s: %d/%d positive bot trades with this habit. Test different follow-ups against humans once they adapt to the opening." },
	/* Missed finish: (enemy HP, your HP, your FP) */
	{ DTC_MISSED_FINISH, "^7I was at %d ^1HP^7 and you had %d, enough to finish me, but you let me recover. Press with a kick, throw or fan." },
	{ DTC_MISSED_FINISH, "^7I was down to %d ^1HP^7 vs your %d and you gave me time to heal. Chase with a fan or ^3PK^7 before I Drain or Heal." },
	{ DTC_MISSED_FINISH, "^7At %d ^1HP^7 I was one hit from losing, with you at %d. Do not stop pressing to let me recover; finish the exchange." },
	{ DTC_MISSED_FINISH, "^7My %d ^1HP^7 vs your %d: a ^3PTK^7 or kick ends it. Backing off here let me recover and wasted your lead." },
	{ DTC_MISSED_FINISH, "^7I was at %d ^1HP^7 vs your %d with %d ^5FP^7 to spare on your side; that is enough for a ^3PK^7. Close in instead of waiting." },
	{ DTC_MISSED_FINISH, "^7Missed lead: I had %d ^1HP^7, you %d. Do not hand a low-^1HP^7 opponent free recovery; keep fanning or Pull-kick." },
	/* Missed Force lead: (enemy FP, your FP, your HP) */
	{ DTC_MISSED_FORCE_LEAD, "^7I was down to %d ^5FP^7 and you had %d, but you let me regen. Keep me under 20 with Drain taps so I cannot Pull-break." },
	{ DTC_MISSED_FORCE_LEAD, "^7At %d ^5FP^7 I could not break a Grip, and you had %d. Use that window for a ^3PK^7 or Grip instead of waiting." },
	{ DTC_MISSED_FORCE_LEAD, "^7I was at %d ^5FP^7 vs your %d: too low to answer a ^3PK^7. Press the lead before my Force comes back." },
	{ DTC_MISSED_FORCE_LEAD, "^7My ^5FP^7 was %d vs your %d and you did not press. A ^3drainlock^7 keeps me under 20 and opens ^3PKs^7." },
	{ DTC_MISSED_FORCE_LEAD, "^7With %d ^5FP^7 against your %d, I could not Pull or Push out. Spend your reserve on a kick or Grip now." },
	{ DTC_MISSED_FORCE_LEAD, "^7I was dry at %d ^5FP^7 while you held %d. Convert that Force lead into ^1damage^7 before my regen returns." },
	/* Recovering after a throw: (power, your HP, enemy HP) */
	{ DTC_RECOVER_INTO_THROW, "^7You used %s at %d ^1HP^7 (me %d) after my throw and got hit. Watch the blade before recovering." },
	{ DTC_RECOVER_INTO_THROW, "^7%s at %d ^1HP^7 vs my %d after a throw left you exposed. Crouch-jump or sidestep the blade before casting." },
	{ DTC_RECOVER_INTO_THROW, "^7You used %s at %d ^1HP^7 after my throw (I had %d) and got hit. Watch the blade, then try ^3roll-drain^7." },
	{ DTC_RECOVER_INTO_THROW, "^7%s at %d ^1HP^7 vs %d after my throw left you exposed. Face and block the blade before recovering." },
	{ DTC_RECOVER_INTO_THROW, "^7You committed to %s at %d ^1HP^7 against my %d after my throw and got hit. Make space before recovering." },
	{ DTC_RECOVER_INTO_THROW, "^7%s at %d ^1HP^7 (my %d) after my throw left you open. Watch the blade and strafe before recovering." },
	/* Recovering while pressed: (power, your HP, enemy HP) */
	{ DTC_RECOVER_EXPOSED, "^7You used %s at %d ^1HP^7 (me %d) after I attacked and got hit. Push or step out of range first, then recover." },
	{ DTC_RECOVER_EXPOSED, "^7%s at %d ^1HP^7 vs my %d after my attack left you exposed. Break contact or use cover before recovering." },
	{ DTC_RECOVER_EXPOSED, "^7Recovering with %s at %d ^1HP^7 (my %d) after my attack left you open. Make space first; recovery needs a clear window." },
	{ DTC_RECOVER_EXPOSED, "^7%s at %d ^1HP^7 vs %d after my attack got punished. Back off around a corner before you Drain or Heal." },
	{ DTC_RECOVER_EXPOSED, "^7You cast %s at %d ^1HP^7 against my %d after my attack and got hit. Kick or Push me away first." },
	{ DTC_RECOVER_EXPOSED, "^7%s at %d ^1HP^7 (me %d) after my attack left you open. Roll or retreat out of reach, then recover." },
	/* Mirroring at low resources: (power, your HP, your FP, enemy HP) */
	{ DTC_MIRROR_LOW, "^7You answered my %s with the same power at %d ^1HP^7/%d ^5FP^7 vs my %d and lost the trade. Back off or Drain instead." },
	{ DTC_MIRROR_LOW, "^7Mirroring my %s at %d ^1HP^7 and %d ^5FP^7 (me %d ^1HP^7) lost you ^1HP^7. Hold ^5FP^7 for a break; fan or retreat." },
	{ DTC_MIRROR_LOW, "^7%s mirrored at %d ^1HP^7/%d ^5FP^7 vs my %d ^1HP^7 lost the trade; opponents expect the copy. Vary your answer." },
	{ DTC_MIRROR_LOW, "^7Answering my %s at %d ^1HP^7 and %d ^5FP^7 (me %d ^1HP^7) left you behind. Retreat, Drain or block instead of matching." },
	{ DTC_MIRROR_LOW, "^7Matching my %s at just %d ^1HP^7 and %d ^5FP^7 vs my %d ^1HP^7 cost the trade. Save ^5FP^7 for a Pull or Push break." },
	{ DTC_MIRROR_LOW, "^7You copied my %s at %d ^1HP^7/%d ^5FP^7 (me %d ^1HP^7) and came out behind. Fan or step out first, then Drain back." },
};

/* Multi-hit loss variants use the total damage taken during the latest exchange. */
static const char *const g_duelChainDamageMessages[] = {
	"^7%s: You took %d total ^1damage^7 in that ^3PTK^7 exchange. Strafe away and punish the kick recovery.",
	"^7%s: You took %d total ^1damage^7 in that ^3PK^7 exchange. Let the kick miss and punish its recovery.",
	"^7%s: You took %d total ^1damage^7 in that ^3GK^7 exchange. Break Grip, then make space.",
	"^7%s: You took %d total ^1damage^7 in that saber exchange. Step back and punish the recovery."
};

#define DUEL_CHAIN_MESSAGE_COUNT (sizeof(g_duelChainMessages) / sizeof(g_duelChainMessages[0]))

#endif
