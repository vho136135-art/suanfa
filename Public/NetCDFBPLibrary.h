#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NetCDFBPLibrary.generated.h"

USTRUCT(BlueprintType)
struct FEnvironmentData
{
    GENERATED_BODY()

    // 混合层深度
    UPROPERTY(BlueprintReadOnly)
    float MLotst = 0.0f;

    // 盐度
    UPROPERTY(BlueprintReadOnly)
    float So = 0.0f;

    // 东向流速 (m/s)
    UPROPERTY(BlueprintReadOnly)
    float Ugo = 0.0f;

    // 北向流速 (m/s)
    UPROPERTY(BlueprintReadOnly)
    float Vgo = 0.0f;

    // 海表高度 / 深度
    UPROPERTY(BlueprintReadOnly)
    float Zo = 0.0f;

    // 合成流速大小
    UPROPERTY(BlueprintReadOnly)
    float CurrentSpeed = 0.0f;

    // 合成流向（角度，0=正北，顺时针）
    UPROPERTY(BlueprintReadOnly)
    float CurrentDirectionDeg = 0.0f;
};

UCLASS()
class PERFORMANCE_FORECAST_API UNetCDFBPLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "NetCDF|Environment")
    static bool GetEnvironmentData(
        const FString& NCFilePath,
        float Latitude,
        float Longitude,
        FEnvironmentData& OutData
    );
};
