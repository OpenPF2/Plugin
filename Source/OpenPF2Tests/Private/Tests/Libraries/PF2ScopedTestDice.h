// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include "Libraries/PF2DiceLibrary.h"

/** Runs one synchronous test with a known stream, restoring its original seed and position on scope exit. */
class FPF2ScopedTestDice final
{
private:
	/** Restores the entire stream, including draws made before the test. */
	TGuardValue<FRandomStream> RestoreStream;

public:
	explicit FPF2ScopedTestDice(const int32 Seed) :
		RestoreStream(UPF2DiceLibrary::DiceRng, FRandomStream(Seed))
	{
	}

	FPF2ScopedTestDice(const FPF2ScopedTestDice&) = delete;
	FPF2ScopedTestDice& operator=(const FPF2ScopedTestDice&) = delete;
};
