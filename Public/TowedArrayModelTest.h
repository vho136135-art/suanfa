#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BeamFormer.h"
#include "TowedArrayModelTest.generated.h"

UCLASS()
class PERFORMANCE_FORECAST_API UTowedArrayModelTest :
    public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:

    UFUNCTION(BlueprintCallable, Category = "Beamforming")
    static FBeamFormingResult RunBeamformingTest(
        float& OutEstimatedAngle);

    UFUNCTION(BlueprintCallable, Category = "Beamforming")
    static FBeamFormingResult RunBeamformingTest1(
        float& OutEstimatedAngle);
};