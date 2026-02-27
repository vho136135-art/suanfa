// HeatmapUtilities.h

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/Texture2D.h"
#include "Engine/CanvasRenderTarget2D.h"
#include "HeatmapUtilities.generated.h"

/**
 * 颜色映射方案
 */
UENUM(BlueprintType)
enum class EHeatmapColorScheme : uint8
{
    BlueToRed       UMETA(DisplayName = "Blue to Red"),
    RedToBlue       UMETA(DisplayName = "Red to Blue"),
    Grayscale       UMETA(DisplayName = "Grayscale"),
    Rainbow         UMETA(DisplayName = "Rainbow"),
    Viridis         UMETA(DisplayName = "Viridis"),
    Plasma          UMETA(DisplayName = "Plasma"),
    Turbo           UMETA(DisplayName = "Turbo"),
    Jet             UMETA(DisplayName = "Jet"),
    Custom          UMETA(DisplayName = "Custom")
};

/**
 * 热力图配置
 */
USTRUCT(BlueprintType)
struct FHeatmapConfig
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heatmap")
    EHeatmapColorScheme ColorScheme = EHeatmapColorScheme::BlueToRed;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heatmap")
    float MinValue = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heatmap")
    float MaxValue = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heatmap")
    bool bAutoCalculateRange = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heatmap")
    bool bInvertColors = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heatmap")
    bool bUseLogScale = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heatmap")
    FLinearColor CustomColorStart = FLinearColor::Blue;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heatmap")
    FLinearColor CustomColorEnd = FLinearColor::Red;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heatmap")
    FLinearColor InvalidValueColor = FLinearColor::Black;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heatmap")
    bool bFlipVertical = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heatmap")
    bool bFlipHorizontal = false;
};

/**
 * 高性能热力图工具库
 */
UCLASS()
class PERFORMANCE_FORECAST_API UHeatmapUtilities : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    // ========== 核心函数 ==========

    /**
     * 快速绘制热力图到 Texture2D（高性能）
     */
    UFUNCTION(BlueprintCallable, Category = "Utilities|Heatmap")
    static UTexture2D* CreateHeatmapTextureFast(
        const TArray<float>& Data,
        int32 Width,
        int32 Height,
        const FHeatmapConfig& Config
    );



    UFUNCTION(BlueprintCallable, Category = "Heatmap")
    static UTexture2D* CreateBellhopHeatmapWithAxes(
        const FBellhopResult& Result,
        float MinTL,
        float MaxTL,
        EHeatmapColorScheme ColorScheme,
        int32 TextureWidth = 800,
        int32 TextureHeight = 600
    );


    UFUNCTION(BlueprintCallable, Category = "Heatmap", meta = (WorldContext = "WorldContextObject"))
    static UTextureRenderTarget2D* CreateBellhopHeatmapWithAxesRT(
        UObject* WorldContextObject,
        const FBellhopResult& Result,
        float MinTL,
        float MaxTL,
        EHeatmapColorScheme ColorScheme,
        int32 TextureWidth = 1024,
        int32 TextureHeight = 768
    );

    UFUNCTION(BlueprintCallable, Category = "Heatmap")
    static UTexture2D* RenderTargetToTexture2D(UTextureRenderTarget2D* RenderTarget);




    /**
     * 更新现有 Texture2D 的热力图数据（最快）
     */
    UFUNCTION(BlueprintCallable, Category = "Utilities|Heatmap")
    static bool UpdateHeatmapTexture(
        UTexture2D* Texture,
        const TArray<float>& Data,
        int32 Width,
        int32 Height,
        const FHeatmapConfig& Config
    );

    // ========== Bellhop 专用函数 ==========

    /**
     * 绘制 Bellhop 热力图（自动处理数据格式）
     */
    UFUNCTION(BlueprintCallable, Category = "Acoustics|Bellhop|Visualization")
    static UTexture2D* CreateBellhopHeatmap(
        const FBellhopResult& Result,
        float MinTL = 40.0f,
        float MaxTL = 150.0f,
        EHeatmapColorScheme ColorScheme = EHeatmapColorScheme::BlueToRed
    );

    /**
     * 绘制 Bellhop 热力图（高级控制版本）
     */
    UFUNCTION(BlueprintCallable, Category = "Acoustics|Bellhop|Visualization")
    static UTexture2D* CreateBellhopHeatmapAdvanced(
        const FBellhopResult& Result,
        float MinTL,
        float MaxTL,
        EHeatmapColorScheme ColorScheme,
        bool bTranspose,
        bool bSwapDimensions,
        bool bFlipVertical,
        bool bFlipHorizontal
    );

    // ========== 调试函数 ==========

    /**
     * 调试：打印 Bellhop 数据统计信息
     */
    UFUNCTION(BlueprintCallable, Category = "Acoustics|Bellhop|Debug")
    static void DebugBellhopData(const FBellhopResult& Result);

    /**
     * 创建测试热力图（用于验证绘制功能）
     */
    UFUNCTION(BlueprintCallable, Category = "Utilities|Heatmap|Debug")
    static UTexture2D* CreateTestHeatmap(
        int32 Width = 512,
        int32 Height = 512,
        EHeatmapColorScheme ColorScheme = EHeatmapColorScheme::Viridis
    );

    // ========== 工具函数 ==========

    /**
     * 转置数据（交换行列）
     */
    UFUNCTION(BlueprintCallable, Category = "Utilities|Heatmap")
    static TArray<float> TransposeHeatmapData(
        const TArray<float>& Data,
        int32 Width,
        int32 Height,
        int32& OutWidth,
        int32& OutHeight
    );

    /**
     * 获取颜色（纯函数）
     */
    UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Utilities|Heatmap")
    static FLinearColor GetColorFromValue(
        float NormalizedValue,
        EHeatmapColorScheme ColorScheme,
        const FLinearColor& CustomStart = FLinearColor::Blue,
        const FLinearColor& CustomEnd = FLinearColor::Red
    );

    /**
     * 生成颜色查找表
     */
    UFUNCTION(BlueprintCallable, Category = "Utilities|Heatmap")
    static TArray<FColor> GenerateColorLUT(
        EHeatmapColorScheme ColorScheme,
        int32 NumSteps = 256,
        const FLinearColor& CustomStart = FLinearColor::Blue,
        const FLinearColor& CustomEnd = FLinearColor::Red
    );

private:
    // 内部辅助函数
    static float NormalizeValue(float Value, float MinValue, float MaxValue, bool bUseLogScale);
    static void CalculateDataRange(const TArray<float>& Data, float& OutMin, float& OutMax);
    static FLinearColor GetColorForScheme(float NormalizedValue, EHeatmapColorScheme Scheme,
        const FLinearColor& CustomStart, const FLinearColor& CustomEnd);

    static void DrawPixelChar(uint8* Pixels, int32 TextureWidth, int32 TextureHeight,
        TCHAR Char, int32 X, int32 Y, const FColor& Color, int32 Scale = 2);
    static void DrawPixelText(uint8* Pixels, int32 TextureWidth, int32 TextureHeight,
        const FString& Text, int32 X, int32 Y, const FColor& Color, int32 Scale = 2);


    // 颜色方案实现
    static FLinearColor RainbowColor(float t);
    static FLinearColor ViridisColor(float t);
    static FLinearColor PlasmaColor(float t);
    static FLinearColor TurboColor(float t);
    static FLinearColor JetColor(float t);


};