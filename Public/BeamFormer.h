#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TowedArrayModel.h"
#include "BeamFormer.generated.h"

USTRUCT(BlueprintType)
struct FComplexNumber
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeamFormer")
    float Real = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BeamFormer")
    float Imag = 0.0f;
};

USTRUCT(BlueprintType)
struct PERFORMANCE_FORECAST_API FBeamFormingResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "BeamFormer")
    TArray<float> Bearings;

    UPROPERTY(BlueprintReadOnly, Category = "BeamFormer")
    TArray<float> BeamPower;

    UPROPERTY(BlueprintReadOnly, Category = "BeamFormer")
    float BearingResolution = 1.0f;

    UPROPERTY(BlueprintReadOnly, Category = "BeamFormer")
    float MainLobeWidth = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "BeamFormer")
    int32 NumBeams = 0;
};

UCLASS()
class PERFORMANCE_FORECAST_API UBeamFormer : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:

    /**
     * 常规波束形成
     * @param ArraySignal 阵列接收信号
     * @param Params 阵列参数
     * @param AngleStart 起始角度（度）
     * @param AngleEnd 结束角度（度）
     * @param AngleStep 角度步长（度）
     * @return 波束形成结果
     */
    UFUNCTION(BlueprintCallable, Category = "BeamFormer")
    static FBeamFormingResult ConventionalBeamforming(
        const FArrayReceivedSignal& ArraySignal,
        const FTowedArrayParameters& Params,
        float AngleStart,
        float AngleEnd,
        float AngleStep);



    /**
 * 常规波束形成（支持复数信号）
 * @param ArraySignal 阵列接收信号（实部和虚部交替存储）
 * @param Params 阵列参数
 * @param AngleStart 起始角度（度）
 * @param AngleEnd 结束角度（度）
 * @param AngleStep 角度步长（度）
 * @return 波束形成结果
 */
    UFUNCTION(BlueprintCallable, Category = "BeamFormer")
    static FBeamFormingResult ConventionalBeamformingComplex(
        const FArrayReceivedSignal& ArraySignal,
        const FTowedArrayParameters& Params,
        float AngleStart,
        float AngleEnd,
        float AngleStep);




    /**
* 常规波束形成（支持复数信号）
* @param ArraySignal 阵列接收信号（实部和虚部交替存储）
* @param Params 阵列参数
* @param AngleStart 起始角度（度）
* @param AngleEnd 结束角度（度）
* @param AngleStep 角度步长（度）
* @return 波束形成结果
*/
    UFUNCTION(BlueprintCallable, Category = "BeamFormer")
    static FBeamFormingResult ConventionalBeamformingComplexTest(
        const FArrayReceivedSignal& ArraySignal,
        const FTowedArrayParameters& Params,
        float AngleStart,
        float AngleEnd,
        float AngleStep);

    /**
     * 计算主瓣宽度
     * @param Params 阵列参数
     * @return 主瓣宽度（度）
     */
    UFUNCTION(BlueprintCallable, Category = "BeamFormer")
    static float CalculateMainLobeWidth(const FTowedArrayParameters& Params);

    /**
     * 计算导向矢量
     * @param AngleDeg 角度（度）
     * @param Params 阵列参数
     * @param ElementIndex 阵元索引
     * @return 复数导向矢量值
     */
    UFUNCTION(BlueprintCallable, Category = "BeamFormer")
    static FComplexNumber CalculateSteeringVector(float AngleDeg, const FTowedArrayParameters& Params, int32 ElementIndex);

    /**
     * 计算完整的导向矢量数组
     * @param AngleDeg 角度（度）
     * @param Params 阵列参数
     * @return 复数导向矢量数组
     */
    UFUNCTION(BlueprintCallable, Category = "BeamFormer")
    static TArray<FComplexNumber> CalculateSteeringVectorArray(float AngleDeg, const FTowedArrayParameters& Params);



    UFUNCTION(BlueprintCallable, Category = "Beam|BeamFormer", meta = (WorldContext = "WorldContextObject"))
    static UTextureRenderTarget2D* RenderBeamFormerToTexture(
        UObject* WorldContextObject,
        const FBeamFormingResult& Result,
        float EstimatedAngle,
        int32 TextureWidth = 1024,
        int32 TextureHeight = 512
    );


    UFUNCTION(BlueprintCallable, Category = "Beam|BeamFormer Renderer")
    static UTexture2D* RenderBeamFormerTargetToTexture2D(UTextureRenderTarget2D* RenderTarget);



    /**
 * 复数乘法
 * @param A 复数A
 * @param B 复数B
 * @return A * B
 */
    UFUNCTION(BlueprintPure, Category = "BeamFormer|Math")
    static FComplexNumber ComplexMultiply(const FComplexNumber& A, const FComplexNumber& B);

    /**
     * 复数点积（共轭转置）：a^H * b
     * @param A 复数数组A
     * @param B 复数数组B
     * @return 点积结果
     */
    UFUNCTION(BlueprintPure, Category = "BeamFormer|Math")
    static FComplexNumber ComplexDotProduct(const TArray<FComplexNumber>& A, const TArray<FComplexNumber>& B);

    /**
     * 计算复数的模平方
     * @param Complex 复数
     * @return |z|^2
     */
    UFUNCTION(BlueprintPure, Category = "BeamFormer|Math")
    static float ComplexMagnitudeSquared(const FComplexNumber& Complex);

    UFUNCTION(BlueprintPure, Category = "BeamFormer|Math")
    static FBeamFormingResult EstimateBeamAngle(
        const FBeamFormingResult& Result,
        const FTowedArrayParameters& Params,
        float& OutEstimatedAngle);


};