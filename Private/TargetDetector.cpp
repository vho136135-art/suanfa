// TargetDetector.cpp
#include "TargetDetector.h"
#include "Math/UnrealMathUtility.h"







/* =========================================================
   CFAR Detection Industrial Stable Version
   水声拖曳阵列检测终极稳定版
   ========================================================= */

FDetectionResult UTargetDetector::CFARDetection(
    FBeamFormingResult BeamFormingResult,
    float FalseAlarmRate,
    int32 GuardCells,
    int32 TrainingCells)
{
    FDetectionResult Result;

    int32 NumBeams = BeamFormingResult.BeamPower.Num();

    if (NumBeams <= GuardCells + TrainingCells)
        return Result;

    int32 TargetID = 0;

    UE_LOG(LogTemp, Warning,
        TEXT("CFAR Detection Start → NumBeams=%d"),
        NumBeams);

    /* =====================================================
       ⭐ 安全 Log10 内联计算（核心）
       ===================================================== */

    auto SafeLog10 = [](float x)
        {
            float safeX = FMath::Max(x, 1e-20f);

            return FMath::Loge(safeX) /
                FMath::Loge(10.0f);
        };

    /* =====================================================
       ⭐ 全局最大功率归一化（防止 Strength=1）
       ===================================================== */

    float GlobalMaxPower = 1e-20f;

    for (float v : BeamFormingResult.BeamPower)
    {
        float linear =
            FMath::Pow(10.0f, v / 10.0f);

        GlobalMaxPower =
            FMath::Max(GlobalMaxPower, linear);
    }

    UE_LOG(LogTemp, Warning,
        TEXT("GlobalMaxPower=%f"),
        GlobalMaxPower);

    float Pfa =
        FMath::Clamp(FalseAlarmRate, 1e-10f, 0.1f);

    /* =====================================================
       ⭐ CFAR 主循环
       ===================================================== */

    for (int32 i = GuardCells + TrainingCells;
        i < NumBeams - GuardCells - TrainingCells; i++)
    {
        float NoisePower = 0.0f;
        int32 TrainingCount = 0;

        /* ===== 训练窗统计 ===== */

        for (int32 j = i - GuardCells - TrainingCells;
            j < i - GuardCells; j++)
        {
            NoisePower +=
                FMath::Pow(
                    10.0f,
                    BeamFormingResult.BeamPower[j] / 10.0f);

            TrainingCount++;
        }

        for (int32 j = i + GuardCells + 1;
            j <= i + GuardCells + TrainingCells; j++)
        {
            NoisePower +=
                FMath::Pow(
                    10.0f,
                    BeamFormingResult.BeamPower[j] / 10.0f);

            TrainingCount++;
        }

        NoisePower /= FMath::Max(TrainingCount, 1);

        float Alpha =
            TrainingCount *
            (FMath::Pow(Pfa, -1.0f / TrainingCount) - 1.0f);

        Alpha = FMath::Max(Alpha, 1e-12f);

        float CFARThreshold =
            Alpha * NoisePower;

        float TestPower =
            FMath::Pow(
                10.0f,
                BeamFormingResult.BeamPower[i] / 10.0f);

        /* =====================================================
           ⭐ 检测判定
           ===================================================== */

        if (TestPower > CFARThreshold)
        {
            if (!BeamFormingResult.Bearings.IsValidIndex(i))
                continue;

            FDetectedTarget Target;

            Target.Bearing =
                BeamFormingResult.Bearings[i];

            /* ⭐ 强度归一化（核心解决 Strength=1） */

            Target.SignalStrength =
                TestPower / GlobalMaxPower;

            float SNR =
                10.0f *
                (SafeLog10(TestPower) -
                    SafeLog10(NoisePower));

            Target.SNR = SNR;

            Target.Confidence =
                FMath::Exp(
                    -FMath::Max(0.0f, 20.0f - SNR) / 10.0f);

            Target.TargetID = TargetID++;
            Target.bFalseAlarm = false;

            Result.Targets.Add(Target);
        }
    }

    Result.TotalDetections = Result.Targets.Num();

    UE_LOG(LogTemp, Warning,
        TEXT("CFAR Detection Complete → Targets=%d"),
        Result.TotalDetections);

    return Result;
}

FDetectionResult UTargetDetector::ThresholdDetection(
    FBeamFormingResult BeamFormingResult,
    float Threshold)
{
    FDetectionResult Result;
    Result.DetectionThreshold = Threshold;

    int32 TargetID = 0;

    for (int32 i = 0; i < BeamFormingResult.BeamPower.Num(); i++)
    {
        if (BeamFormingResult.BeamPower[i] > Threshold)
        {
            FDetectedTarget Target;
            Target.Bearing = BeamFormingResult.Bearings[i];
            Target.SignalStrength =
                FMath::Pow(
                    10.0f,
                    BeamFormingResult.BeamPower[i] / 10.0f);
            Target.SNR = BeamFormingResult.BeamPower[i] - Threshold;
            Target.Confidence = FMath::Clamp((Target.SignalStrength - Threshold) / 20.0f, 0.0f, 1.0f);
            Target.TargetID = TargetID++;

            Result.Targets.Add(Target);
        }
    }

    Result.TotalDetections = Result.Targets.Num();

    UE_LOG(LogTemp, Log, TEXT("Threshold Detection: %d targets above %.2f dB"),
        Result.TotalDetections, Threshold);

    return Result;
}

float UTargetDetector::CalculateDetectionThreshold(
    float FalseAlarmProbability,
    float NoiseLevel)
{
    float K = -10.0f * FMath::LogX(10.0f, FalseAlarmProbability);

    return NoiseLevel + K;
}
