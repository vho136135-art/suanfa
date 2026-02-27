#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "NoisePlotLibrary.generated.h"

UCLASS()
class PERFORMANCE_FORECAST_API UNoisePlotLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /**
     * 渲染噪声曲线到 RenderTarget
     * @param WorldContextObject - 世界上下文
     * @param FreqHz - 频率数组 (Hz)
     * @param NoiseDB - 噪声级数组 (dB)
     * @param TextureWidth - 纹理宽度
     * @param TextureHeight - 纹理高度
     * @return RenderTarget 对象
     */
    UFUNCTION(BlueprintCallable, Category = "Bellhop|NoisePlot", meta = (WorldContext = "WorldContextObject"))
    static UTextureRenderTarget2D* RenderNoiseCurveToRenderTarget(
        UObject* WorldContextObject,
        const TArray<double>& FreqHz,
        const TArray<double>& NoiseDB,
        int32 TextureWidth = 1024,
        int32 TextureHeight = 768
    );

    /**
     * 渲染噪声曲线到 Texture2D
     * @param WorldContextObject - 世界上下文
     * @param FreqHz - 频率数组 (Hz)
     * @param NoiseDB - 噪声级数组 (dB)
     * @param TextureWidth - 纹理宽度
     * @param TextureHeight - 纹理高度
     * @return Texture2D 对象
     */
    UFUNCTION(BlueprintCallable, Category = "Bellhop|NoisePlot", meta = (WorldContext = "WorldContextObject"))
    static UTexture2D* RenderNoiseCurveToTexture2D(
        UObject* WorldContextObject,
        const TArray<double>& FreqHz,
        const TArray<double>& NoiseDB,
        int32 TextureWidth = 1024,
        int32 TextureHeight = 768
    );

    /**
     * 将 RenderTarget 转换为 Texture2D
     * @param RenderTarget - 源 RenderTarget
     * @return Texture2D 对象
     */
    UFUNCTION(BlueprintCallable, Category = "Bellhop|NoisePlot")
    static UTexture2D* RenderTargetToTexture2D(UTextureRenderTarget2D* RenderTarget);



    UFUNCTION(BlueprintCallable, Category = "Bellhop|NoisePlot")
    static UTexture2D* RenderTargetToTexture2DPT(UTextureRenderTarget2D* RenderTarget);


    UFUNCTION(BlueprintCallable, Category = "Bellhop|NoisePlot")
    static UTexture2D* RenderTargetToTexture2DTY(UTextureRenderTarget2D* RenderTarget);

private:
    /** 在 Canvas 上绘制噪声曲线 */
    static void DrawNoiseOnCanvas(
        UCanvas* Canvas,
        const TArray<double>& FreqHz,
        const TArray<double>& NoiseDB,
        int32 Width,
        int32 Height
    );
};