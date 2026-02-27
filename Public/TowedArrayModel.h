// TowedArrayModel.h
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TowedArrayModel.generated.h"

/**
 * 拖曳线列阵参数
 */
USTRUCT(BlueprintType)
struct FTowedArrayParameters
{
    GENERATED_BODY()

    // 阵元数量
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Array")
    int32 NumElements = 64;

    // 阵元间距（米）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Array")
    float ElementSpacing = 1.5f;

    // 工作频率（Hz）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Array")
    float Frequency = 300.0f;

    // 声速（m/s）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Array")
    float SoundSpeed = 1500.0f;

    // 拖曳深度（米）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Array")
    float TowedDepth = 200.0f;

    // 拖曳距离（米）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Array")
    float TowedDistance = 500.0f;

    // 阵列方向（度，相对于平台航向）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Array")
    float ArrayOrientation = 0.0f;
};

/**
 * 接收信号数据（阵列接收）
 * 使用一维数组存储，索引 = ElementIdx * NumSamples + SampleIdx
 */
USTRUCT(BlueprintType)
struct FArrayReceivedSignal
{
    GENERATED_BODY()



    // 各阵元接收的信号（一维数组，大小 = NumElements × NumSamples）
    // 访问方式：Index = ElementIdx * NumSamples + SampleIdx
    UPROPERTY(BlueprintReadOnly, Category = "Array Signal")
    TArray<float> ElementSignals;

    // 阵元数量
    UPROPERTY(BlueprintReadOnly, Category = "Array Signal")
    int32 NumElements = 0;

    // 采样点数
    UPROPERTY(BlueprintReadOnly, Category = "Array Signal")
    int32 NumSamples = 0;

    // 采样率（Hz）
    UPROPERTY(BlueprintReadOnly, Category = "Array Signal")
    float SampleRate = 48000.0f;

    // 信噪比数组（对应各距离点）
    UPROPERTY(BlueprintReadOnly, Category = "Array Signal")
    TArray<float> SNR;
};

/**
 * 拖曳线列阵模型
 */
UCLASS()
class PERFORMANCE_FORECAST_API UTowedArrayModel : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:


    UFUNCTION(BlueprintCallable, Category = "Sonar|Diagnostics")
    static void DebugArraySignal(const FArrayReceivedSignal& ArraySignal);


    /**
 * 绘制阵列接收信号矩阵到纹理
 */
    UFUNCTION(BlueprintCallable, Category = "Sonar|Towed Array", meta = (WorldContext = "WorldContextObject"))
    static UTextureRenderTarget2D* RenderArraySignalToTexture(
        UObject* WorldContextObject,
        const FArrayReceivedSignal& ArraySignal,
        int32 TextureWidth = 1024,
        int32 TextureHeight = 1024
        );


    UFUNCTION(BlueprintCallable, Category = "Sonar|Plot")
    static void DrawArraySignalOnCanvas(
        UCanvas* Canvas,
        const FArrayReceivedSignal& ArraySignal,
        int32 Width,
        int32 Height);


    UFUNCTION(BlueprintCallable, Category = "Sonar|Towed Array Renderer")
    static UTexture2D* RenderTargetToTexture2D(UTextureRenderTarget2D* RenderTarget);

    /**
     * 生成阵列接收信号
     * 根据 RL 和 NL 生成各阵元的接收信号
     *
     * @param ReceivedLevel 接收信号级数组 RL (dB)
     * @param NoiseLevel 噪声级数组 NL (dB)
     * @param ArrayParams 阵列参数
     * @param SignalDuration 信号时长（秒）
     * @param SampleRate 采样率（Hz）
     * @return 阵列接收信号
     */
    UFUNCTION(BlueprintCallable, Category = "Sonar|Towed Array")
    static FArrayReceivedSignal GenerateArraySignal(
        const TArray<float>& ReceivedLevel,
        const TArray<float>& NoiseLevel,
        FTowedArrayParameters ArrayParams,
        float SignalDuration = 0.1f,
        float SampleRate = 48000.0f
    );



    UFUNCTION(BlueprintCallable, Category = "Sonar|Towed Array")
    static FArrayReceivedSignal GenerateArraySignalTest(
        const TArray<float>& ReceivedLevel,
        const TArray<float>& NoiseLevel,
        const FTowedArrayParameters& ArrayParams,
        float SignalDuration = 0.1f,
        float SampleRate = 48000.0f,
        float IncidentAngleDeg = 30.0f
    );

    /**
     * 计算阵增益（理论值）
     * AG = 10*log10(N)，N为阵元数
     */
    UFUNCTION(BlueprintCallable, Category = "Sonar|Towed Array")
    static float CalculateArrayGain(int32 NumElements);

    /**
     * 计算阵列方向性函数
     * @param Angle 方位角（度）
     * @param ArrayParams 阵列参数
     * @return 方向性增益（dB）
     */
    UFUNCTION(BlueprintCallable, Category = "Sonar|Towed Array")
    static float CalculateDirectivity(
        float Angle,
        FTowedArrayParameters ArrayParams
    );

    /**
     * 辅助函数：从阵列信号中提取单个阵元的信号
     * @param ArraySignal 阵列信号
     * @param ElementIdx 阵元索引
     * @return 该阵元的信号数组
     */
    UFUNCTION(BlueprintCallable, Category = "Sonar|Towed Array")
    static TArray<float> GetElementSignal(
        FArrayReceivedSignal ArraySignal,
        int32 ElementIdx
    );

    /**
     * 辅助函数：获取指定阵元、指定采样点的信号值
     */
    UFUNCTION(BlueprintCallable, Category = "Sonar|Towed Array")
    static float GetArraySignalValue(
        const FArrayReceivedSignal& ArraySignal,
        int32 ElementIdx,
        int32 SampleIdx
    );

    /**
     * 辅助函数：设置指定阵元、指定采样点的信号值
     */
    UFUNCTION(BlueprintCallable, Category = "Sonar|Towed Array")
    static void SetArraySignalValue(
        UPARAM(ref) FArrayReceivedSignal& ArraySignal,
        int32 ElementIdx,
        int32 SampleIdx,
        float Value
    );
};