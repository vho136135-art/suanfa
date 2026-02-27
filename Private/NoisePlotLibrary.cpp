#include "NoisePlotLibrary.h"
#include "Engine/Canvas.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"

UTextureRenderTarget2D* UNoisePlotLibrary::RenderNoiseCurveToRenderTarget(
    UObject* WorldContextObject,
    const TArray<double>& FreqHz,
    const TArray<double>& NoiseDB,
    int32 TextureWidth,
    int32 TextureHeight)
{
    // 验证输入
    if (FreqHz.Num() < 2 || FreqHz.Num() != NoiseDB.Num())
    {
        UE_LOG(LogTemp, Error, TEXT("Noise data invalid: FreqHz=%d, NoiseDB=%d"),
            FreqHz.Num(), NoiseDB.Num());
        return nullptr;
    }

    if (!WorldContextObject)
    {
        UE_LOG(LogTemp, Error, TEXT("WorldContextObject is null"));
        return nullptr;
    }

    // 创建 RenderTarget
    UTextureRenderTarget2D* RenderTarget = NewObject<UTextureRenderTarget2D>(WorldContextObject);
    RenderTarget->RenderTargetFormat = RTF_RGBA8;
    RenderTarget->ClearColor = FLinearColor::White;
    RenderTarget->bForceLinearGamma = true;
    RenderTarget->InitAutoFormat(TextureWidth, TextureHeight);
    RenderTarget->UpdateResourceImmediate(true);

    // 开始绘制到 RenderTarget
    UCanvas* Canvas;
    FVector2D CanvasSize;
    FDrawToRenderTargetContext Context;

    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(
        WorldContextObject,
        RenderTarget,
        Canvas,
        CanvasSize,
        Context
    );

    if (Canvas)
    {
        // 绘制白色背景
        Canvas->K2_DrawBox(
            FVector2D(0, 0),
            FVector2D(TextureWidth, TextureHeight),
            1.0f,
            FLinearColor::White
        );

        // 绘制噪声曲线
        DrawNoiseOnCanvas(Canvas, FreqHz, NoiseDB, TextureWidth, TextureHeight);
    }

    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(WorldContextObject, Context);

    return RenderTarget;
}

UTexture2D* UNoisePlotLibrary::RenderNoiseCurveToTexture2D(
    UObject* WorldContextObject,
    const TArray<double>& FreqHz,
    const TArray<double>& NoiseDB,
    int32 TextureWidth,
    int32 TextureHeight)
{
    UTextureRenderTarget2D* RT = RenderNoiseCurveToRenderTarget(
        WorldContextObject,
        FreqHz,
        NoiseDB,
        TextureWidth,
        TextureHeight
    );

    if (!RT)
    {
        return nullptr;
    }

    return RenderTargetToTexture2D(RT);
}

UTexture2D* UNoisePlotLibrary::RenderTargetToTexture2D(UTextureRenderTarget2D* RenderTarget)
{
    if (!RenderTarget)
    {
        return nullptr;
    }

    // 使用引擎自带的转换函数
    return RenderTarget->ConstructTexture2D(
        GetTransientPackage(),
        TEXT("NoiseTexture"),
        EObjectFlags::RF_NoFlags,
        CTF_Default
    );
}



UTexture2D* UNoisePlotLibrary::RenderTargetToTexture2DPT(UTextureRenderTarget2D* RenderTarget)
{
    if (!RenderTarget)
    {
        return nullptr;
    }

    // 使用引擎自带的转换函数
    return RenderTarget->ConstructTexture2D(
        GetTransientPackage(),
        TEXT("NoiseTexturePT"),
        EObjectFlags::RF_NoFlags,
        CTF_Default
    );
}




UTexture2D* UNoisePlotLibrary::RenderTargetToTexture2DTY(UTextureRenderTarget2D* RenderTarget)
{
    if (!RenderTarget)
    {
        return nullptr;
    }

    // 使用引擎自带的转换函数
    return RenderTarget->ConstructTexture2D(
        GetTransientPackage(),
        TEXT("NoiseTextureTY"),
        EObjectFlags::RF_NoFlags,
        CTF_Default
    );
}

void UNoisePlotLibrary::DrawNoiseOnCanvas(
    UCanvas* Canvas,
    const TArray<double>& FreqHz,
    const TArray<double>& NoiseDB,
    int32 Width,
    int32 Height)
{
    if (!Canvas || FreqHz.Num() < 2)
    {
        return;
    }

    // ============ 布局参数 ============
    const float LeftMargin = 50.0f;
    const float RightMargin = 50.0f;
    const float TopMargin = 50.0f;
    const float BottomMargin = 60.0f;

    const FVector2D PlotMin(LeftMargin, TopMargin);
    const FVector2D PlotMax(Width - RightMargin, Height - BottomMargin);
    const float PlotWidth = PlotMax.X - PlotMin.X;
    const float PlotHeight = PlotMax.Y - PlotMin.Y;

    // ============ 颜色定义 ============
    const FLinearColor BlackColor(0.0f, 0.0f, 0.0f, 1.0f);
    const FLinearColor GrayGrid(0.85f, 0.85f, 0.85f, 1.0f);
    const FLinearColor BlueLine(0.2f, 0.5f, 0.9f, 1.0f);

    // ============ 数据范围（实际刻度范围）============
    const double MinF = 1.0;
    const double MaxF = 100000.0;
    const double MinN = 0.0;
    const double MaxN = 100.0;

    // ============ 显示范围（比数据范围稍大，让刻度不顶边）============
    // X轴对数坐标，扩展一点
    const double DisplayMinF = 0.8;      // 比 1 小一点
    const double DisplayMaxF = 150000.0; // 比 100000 大一点
    const double LogDisplayMinF = FMath::Loge(DisplayMinF);
    const double LogDisplayMaxF = FMath::Loge(DisplayMaxF);

    // Y轴线性坐标，扩展一点
    const double DisplayMinN = -5.0;     // 比 0 小一点
    const double DisplayMaxN = 105.0;    // 比 100 大一点

    // ============ 坐标转换 Lambda ============
    auto DataToScreen = [&](double F, double N) -> FVector2D
        {
            double LogF = FMath::Loge(FMath::Max(F, 0.1));
            float X = PlotMin.X + static_cast<float>((LogF - LogDisplayMinF) / (LogDisplayMaxF - LogDisplayMinF)) * PlotWidth;
            float Y = PlotMin.Y + static_cast<float>((DisplayMaxN - N) / (DisplayMaxN - DisplayMinN)) * PlotHeight;
            return FVector2D(X, Y);
        };

    // ============ 1. 绘制网格 ============
    TArray<double> XTickValues = { 1, 10, 100, 1000, 10000, 100000 };
    TArray<double> YTickValues = { 0, 20, 40, 60, 80, 100 };

    // X轴网格（垂直线）
    for (double TickVal : XTickValues)
    {
        FVector2D P = DataToScreen(TickVal, MinN);
        Canvas->K2_DrawLine(
            FVector2D(P.X, PlotMin.Y),
            FVector2D(P.X, PlotMax.Y),
            1.0f,
            GrayGrid
        );
    }

    // Y轴网格（水平线）
    for (double TickVal : YTickValues)
    {
        FVector2D P = DataToScreen(MinF, TickVal);
        Canvas->K2_DrawLine(
            FVector2D(PlotMin.X, P.Y),
            FVector2D(PlotMax.X, P.Y),
            1.0f,
            GrayGrid
        );
    }

    // ============ 2. 只绘制左边和下边边框（L型）============
    Canvas->K2_DrawLine(PlotMin, FVector2D(PlotMin.X, PlotMax.Y), 2.0f, BlackColor);
    Canvas->K2_DrawLine(FVector2D(PlotMin.X, PlotMax.Y), PlotMax, 2.0f, BlackColor);

    // ============ 3. 绘制噪声曲线 ============
    for (int32 i = 0; i < FreqHz.Num() - 1; i++)
    {
        if (FreqHz[i] <= 0 || FreqHz[i + 1] <= 0) continue;

        FVector2D P1 = DataToScreen(FreqHz[i], NoiseDB[i]);
        FVector2D P2 = DataToScreen(FreqHz[i + 1], NoiseDB[i + 1]);
        Canvas->K2_DrawLine(P1, P2, 2.5f, BlueLine);
    }

    // ============ 4. 绘制刻度和文字 ============
    UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
    if (!Font) Font = GEngine ? GEngine->GetSmallFont() : nullptr;
    if (!Font) return;

    const FVector2D TextScale(1.0f, 1.0f);
    const float TickLen = 6.0f;

    // ----- X轴刻度 -----
    for (double TickVal : XTickValues)
    {
        FVector2D P = DataToScreen(TickVal, DisplayMinN);

        // 刻度线（从坐标轴向下）
        Canvas->K2_DrawLine(
            FVector2D(P.X, PlotMax.Y),
            FVector2D(P.X, PlotMax.Y + TickLen),
            1.5f,
            BlackColor
        );

        // 刻度值
        FString Label = FString::Printf(TEXT("%.0f"), TickVal);
        float LabelOffset = Label.Len() * 4.0f;
        Canvas->K2_DrawText(
            Font,
            Label,
            FVector2D(P.X - LabelOffset, PlotMax.Y + TickLen + 2),
            TextScale,
            BlackColor
        );
    }

    // X轴标题
    Canvas->K2_DrawText(
        Font,
        TEXT("Frequency (Hz)"),
        FVector2D(PlotMin.X + PlotWidth / 2 - 55, Height - 18),
        TextScale,
        BlackColor
    );

    // ----- Y轴刻度 -----
    for (double TickVal : YTickValues)
    {
        FVector2D P = DataToScreen(DisplayMinF, TickVal);

        // 刻度线（从坐标轴向左）
        Canvas->K2_DrawLine(
            FVector2D(PlotMin.X - TickLen, P.Y),
            FVector2D(PlotMin.X, P.Y),
            1.5f,
            BlackColor
        );

        // 刻度值
        FString Label = FString::Printf(TEXT("%.0f"), TickVal);
        Canvas->K2_DrawText(
            Font,
            Label,
            FVector2D(LeftMargin - 28, P.Y - 7),
            TextScale,
            BlackColor
        );
    }

    // Y轴标题
    Canvas->K2_DrawText(
        Font,
        TEXT("Noise Level (dB)"),
        FVector2D(5, TopMargin - 20),
        TextScale,
        BlackColor
    );
}