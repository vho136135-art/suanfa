// CalculateActive.cpp
#include "CalculateActive.h"
#include "Math/UnrealMathUtility.h"

TArray<float> UCalculateActive::CalculateSLTL(
    float SourceLevel,
    const TArray<float>& PropagationFactor)   // 实际是 20log10(|p|)
{
    TArray<float> ReceivedLevel;
    ReceivedLevel.SetNum(PropagationFactor.Num());

    UE_LOG(LogTemp, Warning, TEXT("========== CalculateSLTL =========="));
    UE_LOG(LogTemp, Warning, TEXT("SourceLevel = %.2f dB"), SourceLevel);

    if (PropagationFactor.Num() == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("PropagationFactor is empty!"));
        return ReceivedLevel;
    }

    //---------------------------------------
    // 检查输入范围
    //---------------------------------------

    float MinVal = FLT_MAX;
    float MaxVal = -FLT_MAX;

    for (float v : PropagationFactor)
    {
        MinVal = FMath::Min(MinVal, v);
        MaxVal = FMath::Max(MaxVal, v);
    }

    UE_LOG(LogTemp, Warning,
        TEXT("Input 20log10(|p|) range: [%f, %f]"),
        MinVal, MaxVal);

    //---------------------------------------
    // ⭐ 正确物理公式
    // RL = SL + 20log10(|p|)
    //---------------------------------------

    for (int32 i = 0; i < PropagationFactor.Num(); i++)
    {
        float X = PropagationFactor[i];

        // 数值保护：极小值截断
        if (X < -200.0f)
        {
            X = -200.0f;
        }

        ReceivedLevel[i] = SourceLevel + X;
    }

    //---------------------------------------
    // 输出范围检查
    //---------------------------------------

    float RLMin = FLT_MAX;
    float RLMax = -FLT_MAX;

    for (float v : ReceivedLevel)
    {
        RLMin = FMath::Min(RLMin, v);
        RLMax = FMath::Max(RLMax, v);
    }

    UE_LOG(LogTemp, Warning,
        TEXT("Output RL range: [%f, %f] dB"),
        RLMin, RLMax);

    if (ReceivedLevel.Num() >= 5)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("First 5 RL: %f, %f, %f, %f, %f"),
            ReceivedLevel[0],
            ReceivedLevel[1],
            ReceivedLevel[2],
            ReceivedLevel[3],
            ReceivedLevel[4]);
    }

    UE_LOG(LogTemp, Warning, TEXT("==================================="));

    return ReceivedLevel;
}


TArray<float> UCalculateActive::CalculateRLNL(
    const TArray<float>& ReceivedLevel,
    const TArray<float>& NoiseLevel)
{
    TArray<float> SNR;

    // 检查数组长度
    if (ReceivedLevel.Num() != NoiseLevel.Num())
    {
        UE_LOG(LogTemp, Error, TEXT("CalculateSNR: Array size mismatch! RL size=%d, NL size=%d"),
            ReceivedLevel.Num(), NoiseLevel.Num());
        return SNR;
    }

    SNR.SetNum(ReceivedLevel.Num());

    // SNR = RL - NL
    for (int32 i = 0; i < ReceivedLevel.Num(); i++)
    {
        SNR[i] = ReceivedLevel[i] - NoiseLevel[i];
    }

    UE_LOG(LogTemp, Log, TEXT("CalculateSNR: RL array size=%d, NL array size=%d, SNR array size=%d"),
        ReceivedLevel.Num(), NoiseLevel.Num(), SNR.Num());

    return SNR;
}
