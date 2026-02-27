// CalculateActive.h
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CalculateActive.generated.h"

/**
 * 主动声呐计算
 * 专门处理 SL（浮点）- TL（数组）的计算
 */
UCLASS()
class PERFORMANCE_FORECAST_API UCalculateActive : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /**
     * 计算接收信号级数组
     * RL = SL - TL
     *
     * @param SourceLevel 声源级 SL (dB) - 浮点数
     * @param TransmissionLoss 传播损失数组 TL (dB) - 数组
     * @return 接收信号级数组 RL (dB)
     */
    UFUNCTION(BlueprintCallable, Category = "Sonar|Calculate Active")
    static TArray<float> CalculateSLTL(
        float SourceLevel,
        const TArray<float>& TransmissionLoss
    );



    /**
     * 计算信噪比数组
     * SNR = RL - NL
     *
     * @param ReceivedLevel 接收信号级数组 RL (dB) - 数组
     * @param NoiseLevel 噪声级数组 NL (dB) - 数组
     * @return 信噪比数组 SNR (dB)
     */
    UFUNCTION(BlueprintCallable, Category = "Sonar|Calculate Active")
    static TArray<float> CalculateRLNL(
        const TArray<float>& ReceivedLevel,
        const TArray<float>& NoiseLevel
    );

};