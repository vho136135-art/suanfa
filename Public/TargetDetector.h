// TargetDetector.h
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BeamFormer.h"
#include "TargetDetector.generated.h"

/**
 * 检测到的目标
 */
USTRUCT(BlueprintType)
struct FDetectedTarget
{
    GENERATED_BODY()

    // 目标方位（度）
    UPROPERTY(BlueprintReadOnly, Category = "Target")
    float Bearing = 0.0f;

    // 目标信号强度（dB）
    UPROPERTY(BlueprintReadOnly, Category = "Target")
    float SignalStrength = 0.0f;

    // 信噪比（dB）
    UPROPERTY(BlueprintReadOnly, Category = "Target")
    float SNR = 0.0f;

    // 置信度（0-1）
    UPROPERTY(BlueprintReadOnly, Category = "Target")
    float Confidence = 0.0f;

    // 是否为虚警
    UPROPERTY(BlueprintReadOnly, Category = "Target")
    bool bFalseAlarm = false;

    // 目标ID
    UPROPERTY(BlueprintReadOnly, Category = "Target")
    int32 TargetID = -1;


};

/**
 * 检测结果
 */
USTRUCT(BlueprintType)
struct FDetectionResult
{
    GENERATED_BODY()

    // 检测到的目标列表
    UPROPERTY(BlueprintReadOnly, Category = "Detection")
    TArray<FDetectedTarget> Targets;

    // 检测阈值（dB）
    UPROPERTY(BlueprintReadOnly, Category = "Detection")
    float DetectionThreshold = 0.0f;

    // 虚警概率
    UPROPERTY(BlueprintReadOnly, Category = "Detection")
    float FalseAlarmProbability = 0.01f;

    // 检测概率
    UPROPERTY(BlueprintReadOnly, Category = "Detection")
    float DetectionProbability = 0.9f;

    // 总检测数
    UPROPERTY(BlueprintReadOnly, Category = "Detection")
    int32 TotalDetections = 0;
};

/**
 * 目标检测器
 */
UCLASS()
class PERFORMANCE_FORECAST_API UTargetDetector : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /**
     * CFAR 检测（恒虚警率检测）
     * Constant False Alarm Rate Detector
     *
     * @param BeamFormingResult 波束形成结果
     * @param FalseAlarmRate 虚警率（0-1）
     * @param GuardCells 保护单元数
     * @param TrainingCells 训练单元数
     * @return 检测结果
     */
    UFUNCTION(BlueprintCallable, Category = "Sonar|Detection")
    static FDetectionResult CFARDetection(
        FBeamFormingResult BeamFormingResult,
        float FalseAlarmRate = 0.01f,
        int32 GuardCells = 2,
        int32 TrainingCells = 10
    );

    /**
     * 简单阈值检测
     * @param BeamFormingResult 波束形成结果
     * @param Threshold 检测阈值（dB）
     * @return 检测结果
     */
    UFUNCTION(BlueprintCallable, Category = "Sonar|Detection")
    static FDetectionResult ThresholdDetection(
        FBeamFormingResult BeamFormingResult,
        float Threshold = -20.0f
    );

    /**
     * 计算检测阈值
     * 基于虚警概率
     */
    UFUNCTION(BlueprintCallable, Category = "Sonar|Detection")
    static float CalculateDetectionThreshold(
        float FalseAlarmProbability,
        float NoiseLevel
    );

};