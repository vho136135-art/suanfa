// Fill out your copyright notice in the Description page of Project Settings.


#include "SSPPlotLibrary.h"
#pragma once
#include "Engine/Canvas.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Engine/TextureRenderTarget2D.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "IImageWrapperModule.h"
#include "IImageWrapper.h"
#include "Modules/ModuleManager.h"
#include <BellhopBlueprintLibrary.h>

UTextureRenderTarget2D* USSPPlotLibrary::RenderSSPToTexture(
    const TArray<float>& DepthM,
    const TArray<float>& SoundSpeedMPS,
    int32 TextureWidth,
    int32 TextureHeight,
    UObject* WorldContext)
{
    if (DepthM.Num() < 2 || DepthM.Num() != SoundSpeedMPS.Num())
    {
        UE_LOG(LogTemp, Error, TEXT("SSP data invalid"));
        return nullptr;
    }

    // 创建 Render Target
    UTextureRenderTarget2D* RenderTarget = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
    RenderTarget->RenderTargetFormat = RTF_RGBA8;
    RenderTarget->ClearColor = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);  // 纯白不透明
    RenderTarget->bForceLinearGamma = true;   // 关键：强制线性Gamma，避免颜色变灰
    RenderTarget->InitAutoFormat(TextureWidth, TextureHeight);
    RenderTarget->UpdateResourceImmediate(true);


    // 获取绘制上下文
    FTextureRenderTargetResource* RenderTargetResource = RenderTarget->GameThread_GetRenderTargetResource();
    if (!RenderTargetResource)
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to get render target resource"));
        return nullptr;
    }

    // 在渲染线程绘制
    ENQUEUE_RENDER_COMMAND(DrawSSPCommand)(
        [RenderTargetResource, DepthM, SoundSpeedMPS, TextureWidth, TextureHeight](FRHICommandListImmediate& RHICmdList)
        {
            FCanvas Canvas(
                RenderTargetResource,
                nullptr,
                FGameTime(),
                GMaxRHIFeatureLevel
            );

            Canvas.Clear(FLinearColor(1.0f, 1.0f, 1.0f, 1.0f));

            DrawSSPOnCanvas(&Canvas, DepthM, SoundSpeedMPS, TextureWidth, TextureHeight);

            Canvas.Flush_RenderThread(RHICmdList);
        }
        );

    // 等待渲染完成
    FlushRenderingCommands();

    return RenderTarget;
}

UTextureRenderTarget2D* USSPPlotLibrary::RenderBellhopSSPToTexture(
    const FBellhopSSP& SSP,
    int32 TextureWidth,
    int32 TextureHeight,
    UObject* WorldContext)
{
    // 转换 double 到 float
    TArray<float> DepthFloat;
    TArray<float> SpeedFloat;
    DepthFloat.Reserve(SSP.NumPoints);
    SpeedFloat.Reserve(SSP.NumPoints);

    for (int32 i = 0; i < SSP.NumPoints; i++)
    {
        DepthFloat.Add(static_cast<float>(SSP.DepthM[i]));
        SpeedFloat.Add(static_cast<float>(SSP.SoundSpeedMPS[i]));
    }

    return RenderSSPToTexture(DepthFloat, SpeedFloat, TextureWidth, TextureHeight, WorldContext);
}

void USSPPlotLibrary::DrawSSPOnCanvas(
    FCanvas* Canvas,
    const TArray<float>& DepthM,
    const TArray<float>& SoundSpeedMPS,
    int32 Width,
    int32 Height)
{
    // 绘制参数
    const float Padding = 50.0f;  // 减小边距
    const FVector2D PlotMin(Padding, Padding);
    const FVector2D PlotMax(Width - Padding * 0.5f, Height - Padding);

    const FLinearColor BackgroundColor(1.0f, 1.0f, 1.0f, 0.9f);
    const FLinearColor GridColor(0.0f, 0.0f, 0.0f, 1.0f);
    const FLinearColor AxisColor(0.0f, 0.0f, 0.0f, 1.0f);
    const FLinearColor LineColor(0.0f, 0.0f, 0.5f, 1.0f);
    

    // ============ 计算数据范围 ============
    float MinC = SoundSpeedMPS[0], MaxC = SoundSpeedMPS[0];
    float MinZ = DepthM[0], MaxZ = DepthM[0];

    for (int32 i = 1; i < DepthM.Num(); i++)
    {
        MinC = FMath::Min(MinC, SoundSpeedMPS[i]);
        MaxC = FMath::Max(MaxC, SoundSpeedMPS[i]);
        MinZ = FMath::Min(MinZ, DepthM[i]);
        MaxZ = FMath::Max(MaxZ, DepthM[i]);
    }

    // 添加边距
    float CRange = MaxC - MinC;
    float ZRange = MaxZ - MinZ;
    if (CRange < 1.0f) CRange = 10.0f;
    if (ZRange < 1.0f) ZRange = 10.0f;

    MinC -= CRange * 0.05f;
    MaxC += CRange * 0.05f;
    MaxZ += ZRange * 0.02f;
    MinZ = FMath::Max(0.0f, MinZ - ZRange * 0.02f);

    // ============ 坐标转换 Lambda ============
    auto DataToScreen = [&](float C, float Z) -> FVector2D
        {
            float NormX = (C - MinC) / (MaxC - MinC);
            float NormY = (Z - MinZ) / (MaxZ - MinZ);
            return FVector2D(
                PlotMin.X + NormX * (PlotMax.X - PlotMin.X),
                PlotMin.Y + NormY * (PlotMax.Y - PlotMin.Y)
            );
        };

    // ============ 绘制背景 ============
    FCanvasTileItem BackgroundTile(
        PlotMin,
        PlotMax - PlotMin,
        BackgroundColor
    );
    BackgroundTile.BlendMode = SE_BLEND_Opaque;
    Canvas->DrawItem(BackgroundTile);

    // ============ 绘制网格 ============
    const int32 NumGridLines = 5;

    // 垂直网格线
    for (int32 i = 0; i <= NumGridLines; i++)
    {
        float X = PlotMin.X + (PlotMax.X - PlotMin.X) * i / NumGridLines;
        DrawLine(Canvas, FVector2D(X, PlotMin.Y), FVector2D(X, PlotMax.Y), GridColor, 1.0f);
    }

    // 水平网格线
    for (int32 i = 0; i <= NumGridLines; i++)
    {
        float Y = PlotMin.Y + (PlotMax.Y - PlotMin.Y) * i / NumGridLines;
        DrawLine(Canvas, FVector2D(PlotMin.X, Y), FVector2D(PlotMax.X, Y), GridColor, 1.0f);
    }

    // ============ 绘制坐标轴 ============
    // Y轴
    DrawLine(Canvas, PlotMin, FVector2D(PlotMin.X, PlotMax.Y), AxisColor, 2.0f);
    // X轴（底部）
    DrawLine(Canvas, FVector2D(PlotMin.X, PlotMax.Y), PlotMax, AxisColor, 2.0f);

    // ============ 绘制刻度标签 ============
    // X轴刻度（声速）
    for (int32 i = 0; i <= NumGridLines; i++)
    {
        float Value = MinC + (MaxC - MinC) * i / NumGridLines;
        float X = PlotMin.X + (PlotMax.X - PlotMin.X) * i / NumGridLines;

        FString Label = FString::Printf(TEXT("%.0f"), Value);
        DrawText(Canvas, Label, FVector2D(X - 15, PlotMax.Y + 5), AxisColor, 0.8f);
    }

    // Y轴刻度（深度）
    for (int32 i = 0; i <= NumGridLines; i++)
    {
        float Value = MinZ + (MaxZ - MinZ) * i / NumGridLines;
        float Y = PlotMin.Y + (PlotMax.Y - PlotMin.Y) * i / NumGridLines;

        FString Label = FString::Printf(TEXT("%.0f"), Value);
        DrawText(Canvas, Label, FVector2D(5, Y - 6), AxisColor, 0.8f);
    }

    // ============ 绘制轴标题 ============
    DrawText(Canvas, TEXT("Sound Speed (m/s)"), FVector2D(Width / 2 - 50, Height - 20), AxisColor, 0.9f);
    DrawText(Canvas, TEXT("Depth (m)"), FVector2D(5, 10), AxisColor, 0.9f);

    // ============ 绘制 SSP 曲线 ============
    for (int32 i = 0; i < DepthM.Num() - 1; i++)
    {
        FVector2D P1 = DataToScreen(SoundSpeedMPS[i], DepthM[i]);
        FVector2D P2 = DataToScreen(SoundSpeedMPS[i + 1], DepthM[i + 1]);
        DrawLine(Canvas, P1, P2, LineColor, 2.5f);
    }

    // ============ 绘制数据点 ============
    //const float PointRadius = 3.0f;
    //for (int32 i = 0; i < DepthM.Num(); i++)
    //{
    //    FVector2D P = DataToScreen(SoundSpeedMPS[i], DepthM[i]);

    //    FCanvasTileItem PointTile(
    //        P - FVector2D(PointRadius, PointRadius),
    //        FVector2D(PointRadius * 2, PointRadius * 2),
    //        PointColor
    //    );
    //    PointTile.BlendMode = SE_BLEND_Translucent;
    //    Canvas->DrawItem(PointTile);
    //}
}

void USSPPlotLibrary::DrawLine(FCanvas* Canvas, FVector2D Start, FVector2D End, FLinearColor Color, float Thickness)
{
    FCanvasLineItem LineItem(Start, End);
    LineItem.SetColor(Color);
    LineItem.LineThickness = Thickness;
    Canvas->DrawItem(LineItem);
}

void USSPPlotLibrary::DrawText(FCanvas* Canvas, const FString& Text, FVector2D Position, FLinearColor Color, float Scale)
{
    // 文字 - 使用 MediumFont 更清晰
    UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
    if (!Font) Font = GEngine->GetSmallFont();
    if (!Font) return;

    FCanvasTextItem TextItem(Position, FText::FromString(Text), Font, Color);
    //TextItem.Scale = FVector2D(Scale, Scale)
    TextItem.Scale = FVector2D(1.0f, 1.0f);
    TextItem.BlendMode = SE_BLEND_Translucent;
    Canvas->DrawItem(TextItem);
}

UTexture2D* USSPPlotLibrary::RenderTargetToTexture2D(UTextureRenderTarget2D* RenderTarget)
{
    if (!RenderTarget)
    {
        return nullptr;
    }

    // 使用引擎自带的转换函数
    UTexture2D* Texture = UKismetRenderingLibrary::RenderTargetCreateStaticTexture2DEditorOnly(
        RenderTarget,
        TEXT("SSPTexture"),
        TC_Default,
        TMGS_FromTextureGroup
    );

    return Texture;
}

bool USSPPlotLibrary::SaveTextureToFile(UTextureRenderTarget2D* RenderTarget, const FString& FilePath)
{
    if (!RenderTarget) return false;

    FTextureRenderTargetResource* RTResource = RenderTarget->GameThread_GetRenderTargetResource();
    if (!RTResource) return false;

    // 读取像素数据
    TArray<FColor> OutPixels;
    RTResource->ReadPixels(OutPixels);

    // 创建图像包装器
    IImageWrapperModule& ImageWrapperModule = FModuleManager::LoadModuleChecked<IImageWrapperModule>(FName("ImageWrapper"));
    TSharedPtr<IImageWrapper> ImageWrapper = ImageWrapperModule.CreateImageWrapper(EImageFormat::PNG);

    const int32 Width = RenderTarget->SizeX;
    const int32 Height = RenderTarget->SizeY;

    if (ImageWrapper.IsValid() && ImageWrapper->SetRaw(OutPixels.GetData(), OutPixels.Num() * sizeof(FColor), Width, Height, ERGBFormat::BGRA, 8))
    {
        const TArray64<uint8>& PNGData = ImageWrapper->GetCompressed();
        return FFileHelper::SaveArrayToFile(PNGData, *FilePath);
    }

    return false;
}