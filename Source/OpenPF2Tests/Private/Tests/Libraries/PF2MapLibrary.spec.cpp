// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "Libraries/PF2MapLibrary.h"

#include <UObject/UnrealType.h>

#include "Tests/PF2SpecBase.h"

DEFINE_PF_SPEC(FPF2MapLibrarySpec,
               "OpenPF2.Libraries.Map",
               EAutomationTestFlags::ProductFilter | EnhancedAutomationApplicationContextMask)

void FPF2MapLibrarySpec::Define()
{
	Describe(TEXT("Map pair iteration"), [this]
	{
		/** Removing an earlier pair must leave the remaining key and value readable together. */
		It(TEXT("skips a removed pair and returns the surviving pair once"), [this]
		{
			const UFunction* InvertMap = UPF2MapLibrary::StaticClass()->FindFunctionByName(
				GET_FUNCTION_NAME_CHECKED(UPF2MapLibrary, InvertMap)
			);
			const FMapProperty* MapProperty = FindFProperty<FMapProperty>(InvertMap, TEXT("InputMap"));
			TMap<int32, int32> Pairs;

			if (!TestNotNull(TEXT("The input map has reflected type information"), MapProperty))
			{
				return;
			}

			Pairs.Add(1, 10);
			Pairs.Add(2, 20);
			Pairs.Remove(1);

			FPF2MapPairIterator Iterator(MapProperty, &Pairs);

			if (TestTrue(TEXT("The surviving pair is available"), Iterator.HasPair()))
			{
				int32 Key   = 0,
				      Value = 0;

				Iterator.GetCurrentKey(&Key);
				Iterator.GetCurrentValue(&Value);

				TestEqual(TEXT("Surviving key"), Key, 2);
				TestEqual(TEXT("Surviving value"), Value, 20);

				++Iterator;
				TestFalse(TEXT("No more pairs remain"), Iterator.HasPair());
			}
		});
	});
}
