// Challenge — editor helpers Shovel's landscape namespace lacks: registering layer infos as landscape
// target layers (paint_weight_layer writes weights but never registers them). Bodies are no-ops outside
// the editor so the class packages cleanly; Python reaches them as unreal.ChallengeLandscapeTools.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ChallengeLandscapeTools.generated.h"

class ALandscapeProxy;
class ULandscapeLayerInfoObject;

UCLASS()
class CHALLENGE_API UChallengeLandscapeTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Registers each layer info as a target layer on the landscape (and its proxies). Returns the layer names now registered. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Landscape", meta = (DevelopmentOnly))
	static TArray<FName> RegisterTargetLayers(ALandscapeProxy* Landscape, const TArray<ULandscapeLayerInfoObject*>& LayerInfos);

	UFUNCTION(BlueprintCallable, Category = "Challenge|Landscape", meta = (DevelopmentOnly))
	static TArray<FName> GetRegisteredTargetLayers(const ALandscapeProxy* Landscape);

	/** Forces a full edit-layers merge so freshly registered / painted layers render. */
	UFUNCTION(BlueprintCallable, Category = "Challenge|Landscape", meta = (DevelopmentOnly))
	static bool ForceLayersFullUpdate(ALandscapeProxy* Landscape);
};
