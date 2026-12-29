// OpenPF2 Game Framework for Unreal Engine, Copyright 2026, Guy Elsmore-Paddock. All Rights Reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "PF2RenameGameplayTagsCommandlet.h"

#include <Dom/JsonObject.h>
#include <EdGraph/EdGraphNode.h>
#include <EdGraph/EdGraphPin.h>
#include <Engine/Blueprint.h>
#include <Engine/DataTable.h>
#include <GameplayTagContainer.h>
#include <GameplayTagsSettings.h>
#include <GameplayTagsManager.h>
#include <Misc/AutomationTest.h>
#include <Misc/EngineVersionComparison.h>
#if UE_VERSION_OLDER_THAN(5, 5, 0)
#include <InstancedStruct.h>
#else
#include <StructUtils/InstancedStruct.h>
#endif
#include <Kismet2/BlueprintEditorUtils.h>
#include <Kismet2/KismetEditorUtilities.h>
#include <Misc/ConfigCacheIni.h>
#include <Misc/FileHelper.h>
#include <Misc/PackageName.h>
#include <Misc/Paths.h>
#include <Serialization/JsonReader.h>
#include <Serialization/JsonSerializer.h>
#include <Serialization/JsonWriter.h>
#include <UObject/Package.h>
#include <UObject/SavePackage.h>
#include <UObject/UObjectHash.h>
#include <UObject/UnrealType.h>

namespace
{
	FString RenamePinText(FString Text, const TMap<FString, FString>& Redirects);

	/** Collects serialized tag values and potential untyped legacy references from one package. */
	struct FTagSnapshot
	{
		/** Canonical typed values and Blueprint pin defaults, keyed by their owning object and property. */
		TMap<FString, FString> Values;
		/** Exact legacy names still stored in untyped name or string properties. */
		TArray<FString> LegacyReferences;
		/** Legacy names and their canonical replacements from the migration configuration. */
		TMap<FString, FString> Redirects;
		/** Number of invalid, nonempty gameplay tags encountered. */
		int32 InvalidTags = 0;
		/** Compare pre-reconstruction pin literals using the names that the migration will persist. */
		bool bCanonicalizeLiterals = false;
		/** Rewrite serialized tag literals in Blueprint variable descriptions during the save pass. */
		bool bRenameLiterals = false;

		void ReadProperty(const FProperty* Property, const void* Value, const FString& Path)
		{
			if (const FStructProperty* StructProperty = CastField<FStructProperty>(Property))
			{
				if (StructProperty->Struct == FGameplayTag::StaticStruct())
				{
					const FGameplayTag& Tag = *static_cast<const FGameplayTag*>(Value);
					this->Values.Add(Path, Tag.ToString());
					if (!Tag.GetTagName().IsNone() &&
						!FGameplayTag::RequestGameplayTag(Tag.GetTagName(), false).IsValid())
					{
						++this->InvalidTags;
					}
					return;
				}
				if (StructProperty->Struct == FGameplayTagContainer::StaticStruct())
				{
					TArray<FString> Names;
					for (const FGameplayTag& Tag : *static_cast<const FGameplayTagContainer*>(Value))
					{
						Names.Add(Tag.ToString());
						if (!FGameplayTag::RequestGameplayTag(Tag.GetTagName(), false).IsValid())
						{
							++this->InvalidTags;
						}
					}
					Names.Sort();
					this->Values.Add(Path, FString::Join(Names, TEXT("|")));
					return;
				}
				if (StructProperty->Struct == FGameplayTagQuery::StaticStruct())
				{
					FString Text;
					Property->ExportTextItem_Direct(Text, Value, nullptr, nullptr, PPF_None);
					this->Values.Add(Path, Text);
				}
				this->ReadStruct(StructProperty->Struct, Value, Path);
			}
			else if (const FArrayProperty* ArrayProperty = CastField<FArrayProperty>(Property))
			{
				FScriptArrayHelper Array(ArrayProperty, Value);
				for (int32 Index = 0; Index < Array.Num(); ++Index)
				{
					this->ReadProperty(ArrayProperty->Inner, Array.GetRawPtr(Index), Path + FString::Printf(TEXT("[%d]"), Index));
				}
			}
			else if (const FSetProperty* SetProperty = CastField<FSetProperty>(Property))
			{
				FScriptSetHelper Set(SetProperty, Value);
				for (int32 Index = 0; Index < Set.GetMaxIndex(); ++Index)
				{
					if (Set.IsValidIndex(Index))
					{
						this->ReadProperty(SetProperty->ElementProp, Set.GetElementPtr(Index), Path + ElementKey(SetProperty->ElementProp, Set.GetElementPtr(Index)));
					}
				}
			}
			else if (const FMapProperty* MapProperty = CastField<FMapProperty>(Property))
			{
				FScriptMapHelper Map(MapProperty, Value);
				for (int32 Index = 0; Index < Map.GetMaxIndex(); ++Index)
				{
					if (Map.IsValidIndex(Index))
					{
						const FString EntryPath = Path + ElementKey(MapProperty->KeyProp, Map.GetKeyPtr(Index));
						this->ReadProperty(MapProperty->KeyProp, Map.GetKeyPtr(Index), EntryPath + TEXT(".Key"));
						this->ReadProperty(MapProperty->ValueProp, Map.GetValuePtr(Index), EntryPath + TEXT(".Value"));
					}
				}
			}
			else if (const FNameProperty* NameProperty = CastField<FNameProperty>(Property))
			{
				this->CheckUntyped(NameProperty->GetPropertyValue(Value).ToString(), Path);
			}
			else if (const FStrProperty* StringProperty = CastField<FStrProperty>(Property))
			{
				FString Text = StringProperty->GetPropertyValue(Value);
				const FName Owner = Property->GetOwnerStruct()->GetFName();
				const bool bVariableDefault = (Owner == TEXT("StructVariableDescription") ||
					Owner == TEXT("BPVariableDescription")) &&
					(Property->GetFName() == TEXT("DefaultValue") || Property->GetFName() == TEXT("CurrentDefaultValue"));
				if (bVariableDefault && Text.Contains(TEXT("TagName=")))
				{
					const FString Canonical = RenamePinText(Text, this->Redirects);
					if (this->bRenameLiterals)
					{
						StringProperty->SetPropertyValue(const_cast<void*>(Value), Canonical);
						Text = Canonical;
					}
					this->Values.Add(Path, this->bCanonicalizeLiterals ? Canonical : Text);
					if (!this->bCanonicalizeLiterals && Text != Canonical)
					{
						this->LegacyReferences.Add(Path + TEXT("=") + Text);
					}
				}
				else
				{
					this->CheckUntyped(Text, Path);
				}
			}
		}

		void ReadStruct(const UStruct* Struct, const void* Value, const FString& Path)
		{
			if (Struct == FInstancedStruct::StaticStruct())
			{
				const auto& Instance = *static_cast<const FInstancedStruct*>(Value);
				if (Instance.IsValid())
				{
					if (Instance.GetScriptStruct() == FGameplayTag::StaticStruct())
					{
						const FGameplayTag& Tag = Instance.Get<FGameplayTag>();
						this->Values.Add(Path, Tag.ToString());
						if (!Tag.GetTagName().IsNone() && !FGameplayTag::RequestGameplayTag(Tag.GetTagName(), false).IsValid())
						{
							++this->InvalidTags;
						}
					}
					else
					{
						this->ReadStruct(Instance.GetScriptStruct(), Instance.GetMemory(), Path + TEXT(".Payload"));
					}
				}
				return;
			}
			for (TFieldIterator<FProperty> Iterator(Struct); Iterator; ++Iterator)
			{
				const FProperty* Property = *Iterator;
				if (!Property->HasAnyPropertyFlags(CPF_Transient | CPF_Deprecated | CPF_SkipSerialization))
				{
					for (int32 Index = 0; Index < Property->ArrayDim; ++Index)
					{
						this->ReadProperty(Property, Property->ContainerPtrToValuePtr<void>(Value, Index),
							Path + TEXT(".") + Property->GetName() + FString::Printf(TEXT("[%d]"), Index));
					}
				}
			}
		}

		void CheckUntyped(const FString& Value, const FString& Path)
		{
			if (this->Redirects.Contains(Value))
			{
				this->LegacyReferences.Add(Path + TEXT("=") + Value);
			}
		}

		void ReadObjects(const TArray<UObject*>& Objects)
		{
			for (UObject* Object : Objects)
			{
				if (Object->HasAnyFlags(RF_Transient) || Object->GetName().StartsWith(TEXT("SKEL_")) ||
					Object->GetName().StartsWith(TEXT("REINST_")))
				{
					continue;
				}
				this->ReadStruct(Object->GetClass(), Object, Object->GetPathName());
				if (const UDataTable* Table = Cast<UDataTable>(Object))
				{
					if (Table->GetRowStruct() != nullptr)
					{
						for (const TPair<FName, uint8*>& Row : Table->GetRowMap())
						{
							this->ReadStruct(Table->GetRowStruct(), Row.Value,
								Object->GetPathName() + TEXT(".Row.") + Row.Key.ToString());
						}
					}
				}
				if (const UEdGraphNode* Node = Cast<UEdGraphNode>(Object))
				{
					for (const UEdGraphPin* Pin : Node->Pins)
					{
						if (Pin != nullptr && Pin->PinType.PinSubCategoryObject.IsValid() &&
							Pin->PinType.PinSubCategoryObject->GetName().StartsWith(TEXT("GameplayTag")))
						{
							// Reconstruction can create empty output defaults that Unreal discards on reload.
							// They contain no tag literal; retain all input defaults and nonempty outputs.
							if (Pin->Direction == EGPD_Output && Pin->DefaultValue.IsEmpty())
							{
								continue;
							}
							const FString Text = this->bCanonicalizeLiterals ?
								RenamePinText(Pin->DefaultValue, this->Redirects) : Pin->DefaultValue;
							this->Values.Add(Object->GetPathName() + TEXT(".Pin.") +
								FString::FromInt(Pin->Direction) + TEXT(".") + Pin->PinName.ToString(), Text);
							if (!this->bCanonicalizeLiterals && Text != RenamePinText(Text, this->Redirects))
							{
								this->LegacyReferences.Add(Object->GetPathName() + TEXT("=") + Text);
							}
						}
					}
				}
			}
		}

		static FString ElementKey(const FProperty* Property, const void* Value)
		{
			FString Text;
			Property->ExportTextItem_Direct(Text, Value, nullptr, nullptr, PPF_None);
			return TEXT("[") + Text + TEXT("]");
		}
	};

	/** Converts tag pin literals while preserving the rest of their serialized default text. */
	FString RenamePinText(FString Text, const TMap<FString, FString>& Redirects)
	{
		if (const FString* NewName = Redirects.Find(Text))
		{
			return *NewName;
		}
		// Only replace complete tag fields. Other members can contain the same text as a tag.
		const FString Prefix = TEXT("(TagName=\"");
		int32 Start = 0;
		while ((Start = Text.Find(Prefix, ESearchCase::CaseSensitive, ESearchDir::FromStart, Start)) != INDEX_NONE)
		{
			Start += Prefix.Len();
			const int32 End = Text.Find(TEXT("\""), ESearchCase::CaseSensitive, ESearchDir::FromStart, Start);
			if (End == INDEX_NONE)
			{
				break;
			}
			if (const FString* Name = Redirects.Find(Text.Mid(Start, End - Start)))
			{
				Text = Text.Left(Start) + *Name + Text.Mid(End);
				Start += Name->Len();
			}
		}
		return Text;
	}

	bool HasSelectedRedirects(const TArray<FGameplayTagRedirect>& Active, const TSet<FName>* Selected)
	{
		for (const FGameplayTagRedirect& Redirect : Active)
		{
			if (!Selected || Selected->Contains(Redirect.OldTagName))
			{
				return true;
			}
		}
		return false;
	}

	bool HasActiveRedirects(const TSet<FName>* Selected)
	{
#if !UE_VERSION_OLDER_THAN(5, 6, 0)
		TArray<const FGameplayTagSource*> Sources;
		UGameplayTagsManager::Get().FindTagSourcesWithType(EGameplayTagSourceType::TagList, Sources);
		for (const FGameplayTagSource* Source : Sources)
		{
			if (Source && Source->SourceTagList && HasSelectedRedirects(Source->SourceTagList->GameplayTagRedirects, Selected))
			{
				return true;
			}
		}
#endif
		return HasSelectedRedirects(GetDefault<UGameplayTagsSettings>()->GameplayTagRedirects, Selected);
	}
}

UPF2RenameGameplayTagsCommandlet::UPF2RenameGameplayTagsCommandlet()
{
	this->IsClient = false;
	this->IsServer = false;
	this->IsEditor = true;
	this->LogToConsole = true;
}

int32 UPF2RenameGameplayTagsCommandlet::Main(const FString& Params)
{
	FString ManifestPath, ReportPath, BaselinePath, RedirectConfig;
	FParse::Value(*Params, TEXT("Manifest="), ManifestPath);
	FParse::Value(*Params, TEXT("Report="), ReportPath);
	FParse::Value(*Params, TEXT("Baseline="), BaselinePath);
	FParse::Value(*Params, TEXT("RedirectConfig="), RedirectConfig);
	const bool bResave = FParse::Param(*Params, TEXT("Resave"));
	const bool bNoRedirects = FParse::Param(*Params, TEXT("NoRedirects"));
	const bool bVerify = FParse::Param(*Params, TEXT("VerifyRenames"));
	if ((bResave && (bNoRedirects || bVerify || !BaselinePath.IsEmpty())) ||
		(bVerify && BaselinePath.IsEmpty()))
	{
		UE_LOG(LogTemp, Error, TEXT("Run Resave separately. VerifyRenames requires a Baseline."));
		return 1;
	}
	TArray<FString> Filenames;
	if (ManifestPath.IsEmpty() || ReportPath.IsEmpty() ||
		!FFileHelper::LoadFileToStringArray(Filenames, *ManifestPath) || Filenames.IsEmpty())
	{
		UE_LOG(LogTemp, Error, TEXT("A nonempty Manifest and a Report path are required."));
		return 1;
	}
	FTagSnapshot Snapshot;
	TSet<FName> Selected;
	FConfigFile RedirectFile;
	TArray<FString> Entries;
	if (!RedirectConfig.IsEmpty())
	{
		RedirectFile.Combine(RedirectConfig);
		RedirectFile.GetArray(TEXT("/Script/GameplayTags.GameplayTagsSettings"), TEXT("GameplayTagRedirects"), Entries);
	}
	if (Entries.IsEmpty() && (bResave || bVerify || !RedirectConfig.IsEmpty()))
	{
		UE_LOG(LogTemp, Error, TEXT("Supply a RedirectConfig containing gameplay tag redirects."));
		return 1;
	}
	for (const FString& Entry : Entries)
	{
		FString OldName, NewName;
		FParse::Value(*Entry, TEXT("OldTagName="), OldName);
		FParse::Value(*Entry, TEXT("NewTagName="), NewName);
		const FName Source(*OldName);
		const FName Target(*NewName);
		if (Source.IsNone() || Target.IsNone() || Source == Target || Selected.Contains(Source) ||
			!FGameplayTag::RequestGameplayTag(Target, false).IsValid())
		{
			UE_LOG(LogTemp, Error, TEXT("Invalid rename, duplicate source or unregistered target in %s"), *Entry);
			return 1;
		}
		Selected.Add(Source);
		Snapshot.Redirects.Add(OldName, NewName);
	}
	for (const TPair<FString, FString>& Rename : Snapshot.Redirects)
	{
		if (Selected.Contains(FName(*Rename.Value)))
		{
			UE_LOG(LogTemp, Error, TEXT("Map %s directly to its final destination."), *Rename.Key);
			return 1;
		}
	}
	if ((bNoRedirects || bVerify) && HasActiveRedirects(bNoRedirects ? nullptr : &Selected))
	{
		UE_LOG(LogTemp, Error, TEXT("Audit found active gameplay tag redirects. Disable them and restart."));
		return 1;
	}
	TSet<FString> ManifestPackages;
	for (const FString& Filename : Filenames)
	{
		FString Package;
		if (!FPackageName::TryConvertFilenameToLongPackageName(Filename, Package) || ManifestPackages.Contains(Package))
		{
			UE_LOG(LogTemp, Error, TEXT("Invalid or duplicate package %s"), *Filename);
			return 1;
		}
		ManifestPackages.Add(Package);
	}
	if (bResave)
	{
		for (const TPair<FString, FString>& Redirect : Snapshot.Redirects)
		{
			const FString Literal = TEXT("(TagName=\"") + Redirect.Key + TEXT("\")");
			const TCHAR* Buffer = *Literal;
			FGameplayTag Imported;
			if (!Imported.ImportTextItem(Buffer, PPF_None, nullptr, GWarn) ||
				!Imported.IsValid() || Imported.ToString() != Redirect.Value)
			{
				UE_LOG(LogTemp, Error, TEXT("Legacy tag import failed: %s -> %s; got %s"),
					*Redirect.Key, *Redirect.Value, *Imported.ToString());
				return 1;
			}
		}
	}
	int32 Failures = 0, Saved = 0, Blueprints = 0;
	TArray<TSharedPtr<FJsonValue>> Packages;
	for (const FString& Filename : Filenames)
	{
		const int32 PreviousFailures = Failures;
		FString PackageName;
		if (!FPackageName::TryConvertFilenameToLongPackageName(Filename, PackageName))
		{
			UE_LOG(LogTemp, Error, TEXT("Cannot resolve package: %s"), *Filename);
			++Failures;
			continue;
		}
		UPackage* Package = LoadPackage(nullptr, *PackageName, LOAD_None);
		if (Package == nullptr)
		{
			UE_LOG(LogTemp, Error, TEXT("Cannot load package: %s"), *PackageName);
			++Failures;
			continue;
		}
		Package->FullyLoad();
		const int32 PreviousValueCount = Snapshot.Values.Num();
		bool bContainsBlueprint = false;
		TArray<UObject*> Objects;
		Objects.Reset();
		GetObjectsWithPackage(Package, Objects);
		FTagSnapshot Before;
		Before.Redirects = Snapshot.Redirects;
		Before.bCanonicalizeLiterals = bResave;
		Before.ReadObjects(Objects);
		if (bResave)
		{
			FTagSnapshot LiteralMigration;
			LiteralMigration.Redirects = Snapshot.Redirects;
			LiteralMigration.bRenameLiterals = true;
			LiteralMigration.ReadObjects(Objects);
			for (UObject* Object : Objects)
			{
				if (UEdGraphNode* Node = Cast<UEdGraphNode>(Object))
				{
					for (UEdGraphPin* Pin : Node->Pins)
					{
						if (Pin != nullptr && Pin->PinType.PinSubCategoryObject.IsValid() &&
							Pin->PinType.PinSubCategoryObject->GetName().StartsWith(TEXT("GameplayTag")))
						{
							Pin->DefaultValue = RenamePinText(Pin->DefaultValue, Snapshot.Redirects);
						}
					}
				}
			}
		}
		for (UObject* Object : Objects)
		{
			if (UBlueprint* Blueprint = Cast<UBlueprint>(Object))
			{
				bContainsBlueprint = true;
				++Blueprints;
				if (bResave)
				{
					FBlueprintEditorUtils::RefreshAllNodes(Blueprint);
					FKismetEditorUtilities::CompileBlueprint(Blueprint, EBlueprintCompileOptions::SkipGarbageCollection);
					if (Blueprint->Status == BS_Error)
					{
						++Failures;
					}
				}
			}
		}
		Objects.Reset();
		GetObjectsWithPackage(Package, Objects);
		FTagSnapshot After;
		After.Redirects = Snapshot.Redirects;
		After.ReadObjects(Objects);
		if (bResave)
		{
			for (const TPair<FString, FString>& Value : Before.Values)
			{
				const FString* Actual = After.Values.Find(Value.Key);
				if (Actual == nullptr || *Actual != Value.Value)
				{
					UE_LOG(LogTemp, Error, TEXT("Tag value changed during reconstruction: %s"), *Value.Key);
					++Failures;
				}
			}
		}
		Snapshot.Values.Append(After.Values);
		Snapshot.InvalidTags += Before.InvalidTags + After.InvalidTags;
		Snapshot.LegacyReferences.Append(After.LegacyReferences);
		if (bResave && Failures == PreviousFailures && Before.InvalidTags == 0 && After.InvalidTags == 0 &&
			After.LegacyReferences.IsEmpty() && (bContainsBlueprint || Snapshot.Values.Num() > PreviousValueCount))
		{
			FSavePackageArgs SaveArgs;
			SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
			SaveArgs.SaveFlags = SAVE_NoError;
			if (!UPackage::SavePackage(Package, nullptr, *Filename, SaveArgs))
			{
				++Failures;
			}
			else
			{
				++Saved;
			}
		}
		Packages.Add(MakeShared<FJsonValueString>(PackageName));
		UE_LOG(LogTemp, Display, TEXT("Tag migration processed %s%s"), *PackageName,
			bContainsBlueprint ? TEXT(" [Blueprint]") : TEXT(""));
		CollectGarbage(RF_NoFlags);
	}
	TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
	TSharedRef<FJsonObject> Values = MakeShared<FJsonObject>();
	Snapshot.Values.KeySort(TLess<FString>());
	for (const TPair<FString, FString>& Value : Snapshot.Values)
	{
		Values->SetStringField(Value.Key, Value.Value);
	}
	Report->SetObjectField(TEXT("Values"), Values);
	Report->SetArrayField(TEXT("Packages"), Packages);
	Report->SetNumberField(TEXT("Saved"), Saved);
	Report->SetNumberField(TEXT("Blueprints"), Blueprints);
	Report->SetNumberField(TEXT("InvalidTags"), Snapshot.InvalidTags);
	TArray<TSharedPtr<FJsonValue>> LegacyReferences;
	for (const FString& Reference : Snapshot.LegacyReferences)
	{
		LegacyReferences.Add(MakeShared<FJsonValueString>(Reference));
	}
	Report->SetArrayField(TEXT("LegacyReferences"), LegacyReferences);
	if (!BaselinePath.IsEmpty())
	{
		FString BaselineText;
		TSharedPtr<FJsonObject> Baseline;
		if (!FFileHelper::LoadFileToString(BaselineText, *BaselinePath) ||
			!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(BaselineText), Baseline))
		{
			++Failures;
		}
		else
		{
			for (const TSharedPtr<FJsonValue>& Package : Baseline->GetArrayField(TEXT("Packages")))
			{
				if (!ManifestPackages.Remove(Package->AsString()))
				{
					UE_LOG(LogTemp, Error, TEXT("Unexpected baseline package %s"), *Package->AsString());
					++Failures;
				}
			}
			TMap<FString, TSharedPtr<FJsonValue>> Expected;
			for (const auto& Value : Baseline->GetObjectField(TEXT("Values"))->Values)
			{
				Expected.Add(FString(*Value.Key), Value.Value);
			}
			// Older reports also captured empty output defaults. Normalize only those entries.
			const FString OutputPinMarker = TEXT(".Pin.") + FString::FromInt(EGPD_Output) + TEXT(".");
			for (auto Iterator = Expected.CreateIterator(); Iterator; ++Iterator)
			{
				const int32 MarkerIndex = Iterator.Key().Find(OutputPinMarker);
				if (Iterator.Value()->Type == EJson::String && Iterator.Value()->AsString().IsEmpty() &&
					MarkerIndex != INDEX_NONE && MarkerIndex + OutputPinMarker.Len() < Iterator.Key().Len())
				{
					Iterator.RemoveCurrent();
				}
			}
			if (Expected.Num() != Values->Values.Num() ||
				Baseline->GetArrayField(TEXT("Packages")).Num() != Packages.Num())
			{
				++Failures;
			}
			for (const TPair<FString, TSharedPtr<FJsonValue>>& Value : Expected)
			{
				FString Actual;
				if (!Values->TryGetStringField(Value.Key, Actual) || Actual != Value.Value->AsString())
				{
					UE_LOG(LogTemp, Error, TEXT("Tag value changed after reload: %s"), *Value.Key);
					++Failures;
				}
			}
		}
	}
	Failures += Snapshot.InvalidTags + Snapshot.LegacyReferences.Num();
	Report->SetNumberField(TEXT("Failures"), Failures);
	FString ReportText;
	FJsonSerializer::Serialize(Report, TJsonWriterFactory<>::Create(&ReportText));
	if (!FFileHelper::SaveStringToFile(ReportText, *ReportPath))
	{
		return 1;
	}
	UE_LOG(LogTemp, Display, TEXT("Gameplay tag rename: %d packages, %d Blueprints, %d saved, %d failures."),
		Packages.Num(), Blueprints, Saved, Failures);
	return Failures == 0 ? 0 : 1;
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPF2RenameTest, "OpenPF2.Editor.GameplayTagRename",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPF2RenameTest::RunTest(const FString& Parameters)
{
	FGameplayTagRedirect Other;
	Other.OldTagName = TEXT("Game.Other");
	const TSet<FName> Selected = {FName(TEXT("Game.Old"))};
	TestFalse(TEXT("Unrelated redirects remain available"), HasSelectedRedirects({Other}, &Selected));
	TestTrue(TEXT("Strict mode checks all redirects"), HasSelectedRedirects({Other}, nullptr));
	Other.OldTagName = TEXT("Game.Old");
	TestTrue(TEXT("Selected redirects block verification"), HasSelectedRedirects({Other}, &Selected));

	const TMap<FString, FString> Redirects = {{TEXT("Skill.Acrobatics"), TEXT("PF2.Proficiency.Skill.Acrobatics")}};
	TestEqual(TEXT("Preserve unrelated lookup keys"),
		RenamePinText(TEXT("(TagName=\"Skill.Acrobatics\",LookupKey=\"Skill.Acrobatics\")"), Redirects),
		FString(TEXT("(TagName=\"PF2.Proficiency.Skill.Acrobatics\",LookupKey=\"Skill.Acrobatics\")")));

	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(TEXT("PF2.Equipped.Armor"));
	FInstancedStruct Instance;
	Instance.InitializeAs<FGameplayTagContainer>();
	Instance.GetMutable<FGameplayTagContainer>().AddTag(Tag);
	FTagSnapshot Snapshot;
	Snapshot.ReadStruct(FInstancedStruct::StaticStruct(), &Instance, TEXT("Test"));
	TestTrue(TEXT("An instanced payload contributes values to the save decision"), Snapshot.Values.Num() > 0);
	return true;
}
#endif
