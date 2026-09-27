#include "Editor/ChallengeLandscapeTools.h"

#include "Challenge.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "LandscapeProxy.h"

TArray<FName> UChallengeLandscapeTools::RegisterTargetLayers(ALandscapeProxy* Landscape, const TArray<ULandscapeLayerInfoObject*>& LayerInfos)
{
	TArray<FName> Registered;
#if WITH_EDITOR
	if (!Landscape)
	{
		UE_LOG(LogChallenge, Warning, TEXT("RegisterTargetLayers: no landscape"));
		return Registered;
	}

	ULandscapeInfo* Info = Landscape->GetLandscapeInfo();
	if (!Info)
	{
		Info = Landscape->CreateLandscapeInfo();
	}
	if (!Info)
	{
		UE_LOG(LogChallenge, Warning, TEXT("RegisterTargetLayers: %s has no ULandscapeInfo"), *Landscape->GetName());
		return Registered;
	}

	int32 Added = 0;
	for (ULandscapeLayerInfoObject* LayerInfo : LayerInfos)
	{
		if (!LayerInfo)
		{
			continue;
		}
		if (!Landscape->HasTargetLayer(LayerInfo))
		{
			Landscape->Modify();
			Info->CreateTargetLayerSettingsFor(LayerInfo);
			++Added;
		}
		Registered.Add(LayerInfo->GetLayerName());
	}
	Info->UpdateLayerInfoMap();

	UE_LOG(LogChallenge, Log, TEXT("RegisterTargetLayers: %s now has %d target layers (%d added)"),
		*Landscape->GetName(), Landscape->GetTargetLayers().Num(), Added);
#else
	UE_LOG(LogChallenge, Warning, TEXT("RegisterTargetLayers is editor-only"));
#endif
	return Registered;
}

TArray<FName> UChallengeLandscapeTools::GetRegisteredTargetLayers(const ALandscapeProxy* Landscape)
{
	TArray<FName> Names;
#if WITH_EDITOR
	if (Landscape)
	{
		Landscape->GetTargetLayers().GetKeys(Names);
	}
#endif
	return Names;
}

bool UChallengeLandscapeTools::ForceLayersFullUpdate(ALandscapeProxy* Landscape)
{
	ALandscape* Parent = Cast<ALandscape>(Landscape);
	if (!Parent && Landscape)
	{
		Parent = Landscape->GetLandscapeActor();
	}
	if (!Parent)
	{
		return false;
	}
#if WITH_EDITOR
	Parent->ForceLayersFullUpdate();
	return true;
#else
	// Day 13: ALandscape::ForceLayersFullUpdate is editor-only; the game target (first built for the Day 13 package) has no body for it.
	UE_LOG(LogChallenge, Warning, TEXT("ForceLayersFullUpdate is editor-only"));
	return false;
#endif
}
