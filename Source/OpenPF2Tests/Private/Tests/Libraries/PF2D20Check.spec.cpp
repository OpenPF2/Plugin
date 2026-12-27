// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// Content from Pathfinder 2nd Edition is licensed under the Open Game License (OGL) v1.0a, subject to the following:
//   - Open Game License v 1.0a, Copyright 2000, Wizards of the Coast, Inc.
//   - System Reference Document, Copyright 2000, Wizards of the Coast, Inc.
//   - Pathfinder Core Rulebook (Second Edition), Copyright 2019, Paizo Inc.
//
// Except for material designated as Product Identity, the game mechanics and logic in this file are Open Game Content,
// as defined in the Open Game License version 1.0a, Section 1(d) (see accompanying LICENSE.TXT). No portion of this
// file other than the material designated as Open Game Content may be reproduced in any form without written
// permission.

#include "Libraries/PF2AttackStatLibrary.h"

#include "Tests/PF2SpecBase.h"

#include "PF2ScopedTestDice.h"

BEGIN_DEFINE_PF_SPEC(
	FPF2D20CheckSpec,
	"OpenPF2.Libraries.D20Checks",
	EAutomationTestFlags::ProductFilter | EnhancedAutomationApplicationContextMask
)
END_DEFINE_PF_SPEC(FPF2D20CheckSpec)

void FPF2D20CheckSpec::Define()
{
	// Source: Pathfinder 2E Core Rulebook, Chapter 9, page 445, "Step 4: Determine the Degree of Success and Effect".
	Describe(TEXT("Attack checks against AC 20"), [this]()
	{
		struct FAttackCase
		{
			int32 Seed;
			int32 Face;
			int32 Modifier;
			EPF2DegreeOfSuccess Expected;
		};

		const FAttackCase Cases[] =
		{
			{18,  1,  0, EPF2DegreeOfSuccess::CriticalFailure},
			{18,  1, 22, EPF2DegreeOfSuccess::Failure},
			{18,  1, 29, EPF2DegreeOfSuccess::Success},
			{17, 20, -10, EPF2DegreeOfSuccess::Failure},
			{17, 20, -1, EPF2DegreeOfSuccess::Success},
			{17, 20,  0, EPF2DegreeOfSuccess::CriticalSuccess},
			{17, 20, 10, EPF2DegreeOfSuccess::CriticalSuccess},
			{ 6, 10,  0, EPF2DegreeOfSuccess::CriticalFailure},
			{ 6, 10,  1, EPF2DegreeOfSuccess::Failure},
			{ 6, 10,  9, EPF2DegreeOfSuccess::Failure},
			{ 6, 10, 10, EPF2DegreeOfSuccess::Success},
			{ 6, 10, 19, EPF2DegreeOfSuccess::Success},
			{ 6, 10, 20, EPF2DegreeOfSuccess::CriticalSuccess},
		};

		for (const FAttackCase& Example : Cases)
		{
			It(FString::Printf(TEXT("resolves face %d with modifier %+d"), Example.Face, Example.Modifier),
				[this, Example]()
				{
					const FPF2ScopedTestDice Dice(Example.Seed);
					this->TestEqual(
						TEXT("Controlled face"),
						FRandomStream(Example.Seed).RandRange(1, 20),
						Example.Face
					);

					this->TestEqual(
						TEXT("Degree after one natural adjustment"),
						UPF2AttackStatLibrary::CalculateAttackRoll(1, {}, Example.Modifier, 0, {}, 20),
						Example.Expected
					);
				}
			);
		}

		It(TEXT("preserves a successful non-d20 attack on a 1"), [this]()
		{
			const FPF2ScopedTestDice Dice(18);
			this->TestEqual(
				TEXT("1d6 plus 22 stays a success"),
				UPF2AttackStatLibrary::CalculateAttackRoll(1, {}, 22, 0, {}, 20, 1, 6),
				EPF2DegreeOfSuccess::Success
			);
		});

		It(TEXT("preserves the existing maximum-face bonus on a d6"), [this]()
		{
			const FPF2ScopedTestDice Dice(17);
			this->TestEqual(
				TEXT("6 plus 14 keeps the existing increase"),
				UPF2AttackStatLibrary::CalculateAttackRoll(1, {}, 14, 0, {}, 20, 1, 6),
				EPF2DegreeOfSuccess::CriticalSuccess
			);
		});
	});

	// Source: Pathfinder 2E Core Rulebook, Chapter 9, page 445, "Step 4: Determine the Degree of Success and Effect".
	Describe(TEXT("Flat checks"), [this]()
	{
		struct FFlatCheckCase
		{
			int32 Seed;
			int32 Face;
			int32 DifficultyClass;
			EPF2DegreeOfSuccess Expected;
		};

		const FFlatCheckCase Cases[] =
		{
			{18,  1,  1, EPF2DegreeOfSuccess::Failure},
			{18,  1,  2, EPF2DegreeOfSuccess::CriticalFailure},
			{18,  1, 11, EPF2DegreeOfSuccess::CriticalFailure},
			{ 6, 10, 10, EPF2DegreeOfSuccess::Success},
			{ 6, 10, 11, EPF2DegreeOfSuccess::Failure},
			{17, 20, 10, EPF2DegreeOfSuccess::CriticalSuccess},
			{17, 20, 20, EPF2DegreeOfSuccess::CriticalSuccess},
			{17, 20, 21, EPF2DegreeOfSuccess::Success},
		};

		for (const FFlatCheckCase& Example : Cases)
		{
			It(FString::Printf(TEXT("adjusts a roll of %d against DC %d"), Example.Face, Example.DifficultyClass),
				[this, Example]()
				{
					const FPF2ScopedTestDice Dice(Example.Seed);
					int32 Face = 0;

					const EPF2DegreeOfSuccess Result = UPF2AttackStatLibrary::CalculateFlatCheck(
						Example.DifficultyClass,
						Face
					);

					this->TestEqual(TEXT("Unmodified die face"), Face, Example.Face);
					this->TestEqual(TEXT("Final degree"), Result, Example.Expected);
				}
			);
		}
	});
}
