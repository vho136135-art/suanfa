

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UObject/NoExportTypes.h"
#include "Engine/TextureRenderTarget2D.h"
#include <BellhopBlueprintLibrary.h>
#include "SSPPlotLibrary.generated.h"

UCLASS(Blueprintable, BlueprintType)
class PERFORMANCE_FORECAST_API USSPPlotLibrary : public UObject
{
    GENERATED_BODY()

public:
    // 创建并绘制 SSP 到纹理
    UFUNCTION(BlueprintCallable, Category = "SSP Renderer")
    static UTextureRenderTarget2D* RenderSSPToTexture(
        const TArray<float>& DepthM,
        const TArray<float>& SoundSpeedMPS,
        int32 TextureWidth = 1024,
        int32 TextureHeight = 1024,
        UObject* WorldContext = nullptr
    );

    // 从 FBellhopSSP 直接绘制
    UFUNCTION(BlueprintCallable, Category = "SSP Renderer")
    static UTextureRenderTarget2D* RenderBellhopSSPToTexture(
        const FBellhopSSP& SSP,
        int32 TextureWidth = 1024,
        int32 TextureHeight = 1024,
        UObject* WorldContext = nullptr
    );

    // 保存为 PNG 文件
    UFUNCTION(BlueprintCallable, Category = "SSP Renderer")
    static bool SaveTextureToFile(UTextureRenderTarget2D* RenderTarget, const FString& FilePath);

    UFUNCTION(BlueprintCallable, Category = "SSP Renderer")
    static UTexture2D* RenderTargetToTexture2D(UTextureRenderTarget2D* RenderTarget);

private:
    static void DrawSSPOnCanvas(
        FCanvas* Canvas,
        const TArray<float>& DepthM,
        const TArray<float>& SoundSpeedMPS,
        int32 Width,
        int32 Height
    );

    static void DrawLine(FCanvas* Canvas, FVector2D Start, FVector2D End, FLinearColor Color, float Thickness);
    static void DrawText(FCanvas* Canvas, const FString& Text, FVector2D Position, FLinearColor Color, float Scale = 1.0f);
};