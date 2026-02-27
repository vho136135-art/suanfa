// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SonarBPFunctionLibrary.generated.h"

/**
 * 
 */

 // ======== 蓝图可用输入结构体 ========
USTRUCT(BlueprintType)
struct FPlatformState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadWrite)
    float SpeedKnots;

    UPROPERTY(BlueprintReadWrite)
    float DepthM;
};

USTRUCT(BlueprintType)
struct FTowState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadWrite)
    float CableLengthM;

    UPROPERTY(BlueprintReadWrite)
    float TowSpeedKnots;
};

USTRUCT(BlueprintType)
struct FEnvironmentState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadWrite)
    float WindSpeedMS;

    UPROPERTY(BlueprintReadWrite)
    float ShippingDensity;
};

USTRUCT(BlueprintType)
struct FSSPProfile
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    int NumLayers;

    UPROPERTY(BlueprintReadWrite)
    TArray<float> Depth;       // 改为 TArray，可在蓝图访问

    UPROPERTY(BlueprintReadWrite)
    TArray<float> SoundSpeed;  // 改为 TArray，可在蓝图访问
};

USTRUCT(BlueprintType)
struct FTargetState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadWrite)
    float SourceLevelDB;
};

// ======== 蓝图可用输出结构体 ========
USTRUCT(BlueprintType)
struct FSonarOutputBP
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    float SNR;

    UPROPERTY(BlueprintReadWrite)
    float NL_Env;

    UPROPERTY(BlueprintReadWrite)
    float NL_Plat;

    UPROPERTY(BlueprintReadWrite)
    float NL_Flow;

    UPROPERTY(BlueprintReadWrite)
    float NL_Total;

    UPROPERTY(BlueprintReadWrite)
    float AG;

    UPROPERTY(BlueprintReadWrite)
    TArray<float> SSP_Depth;

    UPROPERTY(BlueprintReadWrite)
    TArray<float> SSP_SoundSpeed;
};

UCLASS()
class PERFORMANCE_FORECAST_API USonarBPFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:

    UFUNCTION(BlueprintCallable, Category = "Sonar|Performance")
    static FSonarOutputBP RunSonarPredictionBPFull(
        FPlatformState Platform,
        FTowState Tow,
        FEnvironmentState Env,
        FSSPProfile SSP,
        FTargetState Target,
        float FrequencyHz,
        float RangeKm,
        int ArrayElements);
	
};
