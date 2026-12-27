# Minimum scope and verification index

Use the stable IDs below to trace the [README minimum](../README.md#L71-L149) to an acceptance case.
Line numbers refer to Plugin `a8776f7`. Each group heading also covers its parent bullet.
A row records a starting point and the work still to prove. **All checks here are planned.**
Existing specs and assets identify places to investigate. Their presence gives no pass result.

- **Source and rights.** Numbers refer to printed pages of the Pathfinder Core Rulebook
  (Second Edition, fourth printing). Treat each numbered row as a candidate for Open Game Content
  review under [LICENSE.txt](../LICENSE.txt#L37-L54). Follow the [citation checks](../CONTRIBUTING.md#citing-open-game-content)
  in every affected file. The inventory does not clear text, art, setting names or third-party assets for reuse.
- **Project** marks an OpenPF2 requirement from the indicated README line. In mixed rows the book
  supplies the mechanic and the project supplies the interface or automation. Check the file's existing license.
  A **blocked** source needs identification and notice review by 7C before importing material.
- **Evidence** names files by stem in [the framework](../Source/OpenPF2GameFramework),
  suites in [OpenPF2Tests](../Source/OpenPF2Tests) or assets in [Content](../Content).
  A dash means no direct evidence recorded. It makes no claim of absence.
- **Owner** identifies the roadmap epic responsible for closing the gap. When several are listed,
  the first owns the case and the others supply dependencies. Record a passing revision, scenario
  and report before counting a case as covered. Apply NET to each networked behavior.

## Characters, math and networking

| ID | README | Requirement and source | Evidence | Owner | Gap and planned check |
| --- | --- | --- | --- | --- | --- |
| HUM | 72 | Human and four heritages, 56–59 | GE_Ancestry_Human_Base, HalfElf, HalfOrc and Versatile | 6A | Build each heritage separately. Verify Skilled grants training and later expertise, Versatile offers a general feat, and the other two enable their respective ancestry choices. |
| BAR | 73 | Barbarian, 83–93 | PF2ClassGameplayEffectBase, PF2CharacterBase | 6B | Advance each of five instincts through levels 1–20. Compare feature grants at each level and check Rage ends without removing permanent benefits. |
| ARCH | 74 | Barbarian archetype, 219, 221 | PF2ClassDifficultyClassCalculation.spec | 6B, 4B | Check all six feats. Reject a Barbarian taking its own dedication. On a qualifying Fighter, grant the dedication once and check later choices. |
| BG | 75 | 35 backgrounds, 60–64 | PF2BackgroundGameplayEffectBase | 6A | For every background compare boosts, skill, named Lore and feat with the entry. Resolve duplicate training without losing a choice. |
| SK | 76 | 17 skills and actions, 234–253, Table 4–1 | PF2SkillModifierCalculation.spec | 6C, 5A | Enumerate every skill/action pairing, including shared actions. Check training, time, targets and all applicable degrees. Retain distinct Lore subjects. |
| DICE | 77 | Dice, 7–8, 443–445 | PF2DiceLibrary.spec | 1B | Repeat a seeded series, verify die bounds and sums, and confirm resolving a supplied roll consumes no additional draw. |
| BP | 78–79 | Project Blueprint math, 443–453 | PF2CharacterStatLibrary, PF2AttackStatLibrary | 1B, 5A | Pair every rule calculation in this index with a native and Blueprint call. Compare results at boundaries, including derived values and damage. |
| NET | 80–81 | Project multiplayer | PF2CharacterAttributeSet, PF2CharacterCommand | 7A, 1A, 1C | Observe a server HP change on a connected replica. For ownership and privacy use separate processes, a remote owner, observer and late joiner. Swap listen-host roles and check for duplicate effects. |
| STAT | 82 | Project GAS stats, 19–31, 444 | PF2CharacterAttributeSet.spec | 1B | Reverse modifier order, remove temporary equipment and change training at constant ability score. Check final values on authority and owner. |
| META | 83–84 | Languages, alignment and deity, 28–29, 65, 437–440 | PF2CharacterBase alignment and additional languages | 3A, 6A | Combine learned and inherited languages once. Persist alignment and a game-defined deity choice and verify dependent restrictions after reload. |
| CREATE | 85–86 | Project creation UI, 19–30 | Optional boost widgets | 4A, 3A | Complete a Human Barbarian in a customized starter screen. Go back, replace a choice and confirm only legal, complete selections reach the character. |

## Items and equipment (87)

| ID | README | Requirement and source | Evidence | Owner | Gap and planned check |
| --- | --- | --- | --- | --- | --- |
| INV | 88 | Inventory, equipment and project UI, 271–273 | PF2InventoryComponent, PF2EquippedItemsComponent | 3B, 1D, 4A | Read contents inside add, remove and clear callbacks, including delayed loads. Verify carried and equipped views agree after reconnect. |
| SLOT | 89 | Equip and unequip, 271–273, 470 | PF2EquipableItemSlot | 3B | Equip a compatible item, reject an invalid slot, then unequip and confirm its benefit disappears once. |
| HAND | 90 | Hands, 272, 279–280 | PF2Item linked slots | 3B | Hold a two-handed weapon, reject a conflicting grip and verify releasing a hand updates available actions. |
| BULK | 91 | Bulk, 272 | PF2InventoryComponent | 5D | Combine ten light items and cross the encumbrance and maximum thresholds. Remove weight and recheck movement. |
| COIN | 92 | Currency and price, 271–272 | CurrencyUnits tags | 5D | Pay a mixed-denomination cost, verify change and reject insufficient funds without an inventory mutation. |
| ILVL | 93 | Item level, 271 | PF2Item | 5D | Distinguish item level from owner level and verify a level-limited selection accepts the boundary and excludes the next level. |
| ARM | 94 | Armor types and AC, 274–276 | PF2ArmorClassCalculation.spec | 5D | Compare unarmored, light, medium and heavy defenses. Exercise Dexterity caps, proficiency and removal. |
| BREAK | 95–96 | Item damage and destruction, 272–273, 277 | PF2Item definition | 5D | Damage one of two identical shields through Hardness, broken threshold and destruction. The other copy must remain intact on both clients. |
| WPN | 149 | All Chapter 6 weapons, 278–285, 292 | PF2MeleeWeapon, PF2RangedWeapon, PF2RangedWeaponAmmo | 6D | Reconcile Tables 6–7 and 6–8 against playable profiles, including ammunition, traits and the generic bomb entry against Table 6–11. Check melee reach and ranged increments. |

## Modes, encounters (100) and actions (107)

| ID | README | Requirement and source | Evidence | Owner | Gap and planned check |
| --- | --- | --- | --- | --- | --- |
| MODE | 97 | Encounter, exploration and downtime, 468–481 | PF2GameModeBase, PF2ModeOfPlayRuleSetBase | 5E | Switch through all three modes and verify only the active ruleset accepts commands. |
| SIGHT | 98–99 | Project automatic transition, detection 464–467, 479 | PF2GameModeBase | 3C | Pass an undetected hostile, then reveal it to two party members. Start one encounter on detection. |
| JOIN | 101–103 | Party and enemy participants, 468 | PF2EncounterModeOfPlayRuleSetBase | 4C | Add allies and enemies before and during combat. Check each participant appears once and departure removes its turn. |
| INIT | 104 | Automatic initiative, 468 | PF2CharacterInitiativeQueueComponent.spec | 3C | Observe one roll per entrant, including a late arrival. Check ties and nonpositive totals without dropping participants. |
| TURN | 105–106 | Initiative order and project control modes, 468–469 | PF2CharacterInitiativeQueueComponent | 3D, 5E | Replay identical actions with turn-based and real-time input. Preserve server turn order and reject premature execution. |
| BIND | 108 | Project control bindings and UI | PF2InteractableAbilityBase | 4A | Rebind and reload. Only the new input activates the selected action once for the owning player. |
| QUEUE | 109–110 | Project real-time queue, 468–469 | PF2CommandQueueComponent | 2B | Queue outside the turn. Invalidate the first target and verify the next legal command executes in order without charging the invalid one. |
| SELECT | 111 | Project action selection UI | PF2InteractableAbilityInterface | 3B, 4A | Choose an ability and target, cancel, then confirm a new selection. Deliver only the confirmed command. |
| TRIG | 112 | Triggered actions, 461–463, 472–473 | PF2GameplayAbilityBase | 4C | Compare a matching trigger with a near miss. Offer the triggered free action only for the matching event. |
| COST | 113–114 | Actions, activities, reactions and free actions, 461–463, 468–469 | PF2CharacterAttributeSet encounter pools | 2B | Spend one then two actions. Reject overspending. Charge reactions separately and allow a legal free action with no actions left. |
| REACT | 115 | Reaction triggers, 472–473 | PF2CharacterAttributeSet reaction points | 4C | Offer a legal reaction to its controller. Check decline, acceptance, duplicate reply and a later trigger after expenditure. |
| MOVE | 118 | Movement limits, 463, 471–475 | BPI_MovementGrid, BP_SquareMovementGrid | 5E | Compare path preview with server cost over difficult terrain. Test reach, a blocked route and a destination just beyond Speed. |
| METRIC | 148 | Project units, README 151–163 | README conversion | 5E | Convert 5 feet to 1.5 m and 60 feet to 18 m. Compare reach, height, Stride, range and UI at the same boundary. |

## Rewards (119) and feats (125)

| ID | README | Requirement and source | Evidence | Owner | Gap and planned check |
| --- | --- | --- | --- | --- | --- |
| HERO | 120 | Hero Points, 460, 507 | — | 4D | End an encounter without an award, then authorize an award. Enforce the cap and session reset independently of encounter transitions. |
| XP | 121 | Experience, 507–508 | PF2CharacterAttributeSet Experience | 3E | Award encounter XP to eligible characters once, even if completion is signaled twice. |
| LOOT | 122 | Project drops and treasure, 508–511 | PF2InventoryComponent | 4D, 3B | Have two players claim one drop concurrently. Observe one transfer and no duplicate on reconnect. |
| LEVEL | 123 | Level advancement, 31 | PF2CharacterBase | 3E | At standard speed advance from 990 XP with a 20 XP award. Gain one level, retain 10 XP and refresh dependent statistics. |
| BOOST | 124 | Boosts and project UI, 20, 31 | PF2AbilityBoostRuleOptionValidator.spec, Optional/UI/AbilityBoosts | 3E, 1B | Reject repeated selections within a set. Verify permanent 16 becomes 18 and 18 becomes 19 even under a temporary modifier. |
| GENERAL | 126 | General feats including skill feats, 255–269 | — | 6C | Enumerate every general feat. Exercise its minimum level, prerequisites and benefit, including choices granted via BG. |
| HUMANFEAT | 127–128 | Human ancestry feats, 56–59 | PF2AncestryFeatCapCalculation.spec | 6A, 6E | Check Human, Half-Elf and Half-Orc options at each tier. Expand granted choices, including Multitalented, and reject illegal selections. |
| CLASSFEAT | 129–130 | Barbarian feats, 83–93 | PF2ClassGameplayEffectBase | 6B | Match every class feat to a level and prerequisites. Compare eligible and incompatible instincts, then apply the selected benefit. |
| CHOOSE | 131 | Project feat picker, 31, 219, 255 | — | 4B | Filter by legal slot and prerequisites, show unmet requirements and reject a stale choice on the server. |

## Damage, conditions and checks (136–137)

| ID | README | Requirement and source | Evidence | Owner | Gap and planned check |
| --- | --- | --- | --- | --- | --- |
| STACK | 116–117 | Damage stacking, 450–453, 544–545, 621 | PF2RollWeaponAttackExecution | 5B | Combine 5 initial fire and 1 splash before defenses. With applicable resistances 2 and 4 expect 2 remaining. Separately retain persistent fire 2 over fire 1 and keep acid 1. |
| COND | 132 | Conditions and afflictions, 457–458, 618–623 | PF2ConditionsKnockoutAndDeath.spec, Conditions tags | 5C, 1C | Advance a poison through stages and recovery. Verify stunned costs actions and unconscious restricts them. Release one Grapple source while preserving another. |
| HP | 133 | Health, 459–461 | PF2ConditionsDyingRecoveryByHealing.spec | 5B, 1A | Observe two distinct HP values on a client replica. Then exhaust temporary HP, reach zero and verify recovery and healing transitions. |
| TYPE | 134–135 | Damage effects and resistance attributes, 451–453 | GE_ApplyEnergyForceDamage, GE_ResistEnergyForceDamage, PF2ApplyDamageFromSourceExecution | 5B | Apply each type with matching and unrelated resistance. Verify captured attribute, weakness and immunity against final HP. |
| DC | 136–137 | DC and degree, 444–446 | PF2AttackStatLibrary | 1B | Fortitude +7 gives DC 17. Against DC 20 compare ordinary totals 10, 11, 19, 20, 29 and 30 before natural adjustments. |
| ATK | 138 | Attack rolls, 278, 445–447 | PF2RollWeaponAttackExecution | 1B | Natural 1 with +22 against AC 20 must yield failure. Check a natural 20 and both degree limits through the weapon path. |
| PER | 139 | Perception, 448, 464–467 | PF2PerceptionModifierCalculation.spec | 5A | Check detection against a known Stealth DC. Apply proficiency once and compare the resulting detection state for two observers. |
| SAVE | 140 | Saving throws, 448–449 | PF2SavingThrowModifierCalculation.spec | 5A | Compare Fortitude, Reflex and Will with their governing modifiers. Exercise all four basic save outcomes on 8 damage. |
| SKCHECK | 141 | Skill checks, 449, Grapple 242 | PF2SkillModifierCalculation.spec | 1C, 5A | Resolve Athletics against Fortitude DC. Check every degree and allow only the target to select the critical failure consequence once. |
| FLAT | 142 | Flat checks, 445–446, 450 | PF2AttackStatLibrary CalculateFlatCheck | 1B | Vary training and bonuses while holding roll and DC fixed. Expect no modifier change and one natural adjustment. |
| SECRET | 143 | Secret checks, 239, 450, 503–506 | Secret trait, PF2CharacterCommand | 1C | For Recall Knowledge compare default, override and impossible rulings. Deliver only an approved clue to the requester. Verify an active observer and late joiner receive no private data. |
| DMG | 144 | Damage rolls, 450–453 | PF2AttackAttributeSet.spec | 5B | Resolve damage after a hit without a second check against AC. On a critical hit double eligible damage and leave splash undoubled. |

## Downtime (145)

| ID | README | Requirement and source | Evidence | Owner | Gap and planned check |
| --- | --- | --- | --- | --- | --- |
| REST | 146 | Long-term rest, 481 | PF2ModeOfPlayType | 4D | Compare an incomplete rest with a full day and night. Apply recovery once and respect maximum HP. |
| RETRAIN | 147 | Skill retraining, 481 | PF2CharacterAttributeSet | 4D | Move an eligible skill increase after the required time. Reject an illegal rank and recheck benefits dependent on the old rank. |

## Source boundaries

- **Blocked for import — creature statistics** (SK, GENERAL, HUMANFEAT). Animal and mount choices
  can require records beyond this book. 5H and 6F must identify each required profile and edition.
  7C must check designations, exclusions and notices before use. The project's
  [Section 15](../LICENSE.txt#L569-L576) lists the Core Rulebook and has no Bestiary entry.
  Use game-supplied records while this is unresolved.
- **Game inputs** (META, SECRET, LOOT). The game supplies setting-specific deity records, facts,
  misleading clues and reward tables. Verify missing inputs produce an actionable diagnostic.
  Review any proposed external source separately with 7C.
- **Project policy** (TURN, QUEUE, SIGHT, BIND). Real-time scheduling, automatic encounter entry
  and controls need project acceptance cases. Do not attribute those design decisions to the book.
  The relevant owners must document policy before claiming parity across control modes.

## HUMANFEAT → Multitalented → dedication

Start at **Multitalented** (Human feat 9, p. 58). Resolve its single granted choice under
**Multiclass Archetypes** (p. 219). The table lists the Core candidates before filtering.
Each source is the named class's **Dedication** entry. The source and rights rules above apply.
The ancestry feat cap spec alone cannot verify these grants. All cases remain planned.

1. Require access to the Human feat at its proper tier. Offer only level 2 multiclass dedications.
2. Exclude the character's own class. A Human Barbarian cannot use this route to take ARCH.
3. Check every listed ability at 14 or higher. Half-Elves waive only the ability score checks.
4. For this choice, bypass the current archetype's requirement to take more feats before another
   dedication. Keep other eligibility rules, including the same-class exclusion, and track the
   new dedication's restrictions for subsequent ordinary choices.
5. Resolve the chosen dedication's grants and replacement skills. Record their source so that
   later retraining can revalidate dependent choices. Never grant the entire base class.

**Owners.** 6A supplies Multitalented, 4B handles filtering and 6E tracks the additional class
choices. ARCH belongs to 6B. Test each row at the threshold and again with each required score
individually lowered to 13. Repeat with a Half-Elf and with a same-class character. For an eligible
choice, check the following downstream effects in addition to eligibility.

| ID | Dedication and page | Required scores | Grant or choice to verify | Related work |
| --- | --- | --- | --- | --- |
| MT-ALC | Alchemist 220 | INT | Train in bombs and Crafting, grant Alchemical Crafting, four additional level 1 formulas and daily reagents. | GENERAL, WPN, 5G |
| MT-BAR | Barbarian 221 | STR, CON | Grant Athletics, class DC and Rage. Select an instinct and apply its anathema without the other instinct abilities. | ARCH, 2C |
| MT-BRD | Bard 222 | CHA | Choose a muse, train Occultism and Performance and populate a two-cantrip occult repertoire. | SK, 5F |
| MT-CHM | Champion 223 | STR, CHA | Choose a compatible deity and cause. Check code, alignment, armor training and deity skill. | META, ARM |
| MT-CLR | Cleric 224 | WIS | Check deity restrictions, Religion and deity skill. Prepare two divine cantrips. | META, 5F |
| MT-DRU | Druid 225 | WIS | Choose an order, apply restrictions and language, train Nature and the order skill and prepare two primal cantrips. | META, SK, 5F |
| MT-FTR | Fighter 226 | STR, DEX | Train simple and martial weapons and class DC. Offer Acrobatics or Athletics with a fallback if both are trained. | WPN, SK |
| MT-MNK | Monk 227 | STR, DEX | Check unarmed training, Powerful Fist (156), class DC and the Acrobatics or Athletics choice. | SK, ATK |
| MT-RNG | Ranger 228 | DEX | Grant Survival or replacement training, class DC and Hunt Prey (168). | SK, SELECT |
| MT-ROG | Rogue 229 | DEX | Resolve a skill feat, Stealth or Thievery and another skill. Check light armor and Surprise Attack (181). | GENERAL, SK, ARM |
| MT-SOR | Sorcerer 230 | CHA | Choose a bloodline. Check its two skills, spell tradition and two-cantrip repertoire. | SK, 5F |
| MT-WIZ | Wizard 231 | INT | Select a school and train Arcana. Enter four common arcane cantrips in a spellbook and prepare two. | SK, 5F |

**Walkthrough.** Give a level 9 Human Barbarian STR 14, DEX 13 and an unfinished dedication
restriction. MT-FTR still fails on Dexterity. At DEX 14 the character can take MT-FTR through
Multitalented despite that restriction. At DEX 13 a Half-Elf Barbarian can do the same.
Neither can take MT-BAR. Conversely, a qualifying Human Fighter can choose MT-BAR and must
receive the instinct choice. Check that a second ordinary dedication attempt still respects
the new restriction.
