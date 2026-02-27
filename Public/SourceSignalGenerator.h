#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SourceSignalGenerator.generated.h"

/*
============================
信号类型
============================
*/
UENUM(BlueprintType)
enum class ESignalType : uint8
{
    CW,
    LFM,
    HFM,
    FSK,
    Pulse
};

/*
============================
换能器参数
============================
*/
USTRUCT(BlueprintType)
struct FTransducerParameters
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float Power = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float Efficiency = 0.7f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float DirectivityIndex = 20.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float Frequency = 5000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float ElementSpacing = 0.5f;
};

/*
============================
生成信号数据结构
============================
*/
USTRUCT(BlueprintType)
struct FGeneratedSourceSignal
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    TArray<float> TimeData;

    UPROPERTY(BlueprintReadOnly)
    float SourceLevel = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float SampleRate = 48000.0f;

    UPROPERTY(BlueprintReadOnly)
    float Duration = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    int32 NumSamples = 0;

    UPROPERTY(BlueprintReadOnly)
    float CenterFrequency = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float Bandwidth = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float PeakAmplitude = 1.0f;

    UPROPERTY(BlueprintReadOnly)
    float RMSAmplitude = 0.707f;

    UPROPERTY(BlueprintReadOnly)
    float TrueBearing = -1.0f;

    UPROPERTY(BlueprintReadOnly)
    float TrueRange = 0.0f;   // ⭐ 新增距离
};

/*
============================
信号生成器
============================
*/
UCLASS()
class PERFORMANCE_FORECAST_API USourceSignalGenerator
    : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:

    UFUNCTION(BlueprintCallable)
    static FGeneratedSourceSignal GenerateCWSignal(
        float Frequency = 5000.0f,
        float Duration = 0.1f,
        float SampleRate = 48000.0f,
        float Amplitude = 1.0f,
        float SourceBearing = 0.0f,
        float RangeMeters = 1000.0f,
        FTransducerParameters Transducer = FTransducerParameters()
    );

    UFUNCTION(BlueprintCallable)
    static FGeneratedSourceSignal GenerateLFMSignal(
        float StartFrequency = 4000.0f,
        float EndFrequency = 6000.0f,
        float Duration = 0.1f,
        float SampleRate = 48000.0f,
        float Amplitude = 1.0f,
        float SourceBearing = 0.0f,
        float RangeMeters = 1000.0f,
        FTransducerParameters Transducer = FTransducerParameters()
    );

private:

    static float CalculateSourceLevel(
        float Power,
        float Efficiency,
        float DirectivityIndex);

    static float CalculatePeakAmplitude(const TArray<float>& Signal);

    static float CalculateRMS(const TArray<float>& Signal);

    static void FillSignalMetadata(
        FGeneratedSourceSignal& Signal,
        float CenterFreq,
        float Bandwidth,
        const FTransducerParameters& Transducer);

    static float CalculatePropagationDelay(
        float RangeMeters,
        float BearingDeg,
        float ElementSpacing,
        float SoundSpeed,
        int32 ElementIndex);
};