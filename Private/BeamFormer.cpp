#include "BeamFormer.h"
#include "Math/UnrealMathUtility.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"

DEFINE_LOG_CATEGORY_STATIC(LogBeamFormer, Log, All);

/* =============================
复数数学函数实现
============================= */

FComplexNumber UBeamFormer::ComplexMultiply(const FComplexNumber& A, const FComplexNumber& B)
{
    FComplexNumber Result;
    Result.Real = A.Real * B.Real - A.Imag * B.Imag;
    Result.Imag = A.Real * B.Imag + A.Imag * B.Real;
    return Result;
}

FComplexNumber UBeamFormer::ComplexDotProduct(const TArray<FComplexNumber>& A, const TArray<FComplexNumber>& B)
{
    if (A.Num() != B.Num() || A.Num() == 0)
    {
        return FComplexNumber();
    }

    FComplexNumber Result;
    Result.Real = 0.0f;
    Result.Imag = 0.0f;

    for (int32 i = 0; i < A.Num(); i++)
    {
        // a^H * b = conj(a) * b
        float ConjReal = A[i].Real;
        float ConjImag = -A[i].Imag; // 共轭

        Result.Real += ConjReal * B[i].Real - ConjImag * B[i].Imag;
        Result.Imag += ConjReal * B[i].Imag + ConjImag * B[i].Real;
    }

    return Result;
}

float UBeamFormer::ComplexMagnitudeSquared(const FComplexNumber& Complex)
{
    return Complex.Real * Complex.Real + Complex.Imag * Complex.Imag;
}

/* =============================
波束形成核心函数
============================= */

float UBeamFormer::CalculateMainLobeWidth(const FTowedArrayParameters& Params)
{
    float Lambda = Params.SoundSpeed / Params.Frequency;
    float Width = 0.886f * Lambda / (Params.NumElements * Params.ElementSpacing);
    return FMath::RadiansToDegrees(Width);
}

FComplexNumber UBeamFormer::CalculateSteeringVector(float AngleDeg, const FTowedArrayParameters& Params, int32 ElementIndex)
{
    if (ElementIndex < 0 || ElementIndex >= Params.NumElements)
    {
        return FComplexNumber();
    }

    float Lambda = Params.SoundSpeed / Params.Frequency;
    float AngleRad = FMath::DegreesToRadians(AngleDeg);

    float Phase = 2.0f * PI * Params.ElementSpacing * ElementIndex * FMath::Sin(AngleRad) / Lambda;

    FComplexNumber Result;
    Result.Real = FMath::Cos(Phase);
    Result.Imag = -FMath::Sin(Phase); // 负号：exp(-j*phase)

    return Result;
}

TArray<FComplexNumber> UBeamFormer::CalculateSteeringVectorArray(float AngleDeg, const FTowedArrayParameters& Params)
{
    TArray<FComplexNumber> Steering;
    Steering.SetNum(Params.NumElements);

    float Lambda = Params.SoundSpeed / Params.Frequency;
    float AngleRad = FMath::DegreesToRadians(AngleDeg);

    for (int32 Elem = 0; Elem < Params.NumElements; Elem++)
    {
        float Phase = 2.0f * PI * Params.ElementSpacing * Elem * FMath::Sin(AngleRad) / Lambda;

        Steering[Elem].Real = FMath::Cos(Phase);
        Steering[Elem].Imag = -FMath::Sin(Phase);
    }

    return Steering;
}

FBeamFormingResult UBeamFormer::ConventionalBeamforming(
    const FArrayReceivedSignal& ArraySignal,
    const FTowedArrayParameters& Params,
    float AngleStart,
    float AngleEnd,
    float AngleStep)
{
    FBeamFormingResult Result;

    // 生成角度数组
    TArray<float> Bearings;
    for (float Angle = AngleStart; Angle <= AngleEnd + 1e-6f; Angle += AngleStep)
    {
        Bearings.Add(Angle);
    }

    int32 NumBeams = Bearings.Num();
    Result.NumBeams = NumBeams;
    Result.Bearings = Bearings;
    Result.BearingResolution = AngleStep;
    Result.MainLobeWidth = CalculateMainLobeWidth(Params);
    Result.BeamPower.SetNum(NumBeams);

    UE_LOG(LogBeamFormer, Log, TEXT("Beamforming: %d beams from %.1f° to %.1f°, Main lobe width: %.2f°"),
        NumBeams, AngleStart, AngleEnd, Result.MainLobeWidth);

    for (int32 BeamIdx = 0; BeamIdx < NumBeams; BeamIdx++)
    {
        float Angle = Bearings[BeamIdx];

        // 计算导向矢量
        TArray<FComplexNumber> Steering = CalculateSteeringVectorArray(Angle, Params);

        // 波束输出能量
        float BeamEnergy = 0.0f;

        for (int32 SampleIdx = 0; SampleIdx < ArraySignal.NumSamples; SampleIdx++)
        {
            // 获取该时刻所有阵元的信号
            TArray<FComplexNumber> SampleValues;
            SampleValues.SetNum(Params.NumElements);

            for (int32 Elem = 0; Elem < Params.NumElements; Elem++)
            {
                int32 Index = Elem * ArraySignal.NumSamples + SampleIdx;

                // Python版本只用了实部，保持一致
                SampleValues[Elem].Real = ArraySignal.ElementSignals[Index];
                SampleValues[Elem].Imag = 0.0f;
            }

            // np.vdot(steering, sample_values) 等价实现
            FComplexNumber SampleSum = ComplexDotProduct(Steering, SampleValues);

            // |sum|^2
            BeamEnergy += ComplexMagnitudeSquared(SampleSum);
        }

        BeamEnergy /= ArraySignal.NumSamples;

        // 转换为dB：10 * log10(energy)
        Result.BeamPower[BeamIdx] = 10.0f * FMath::LogX(10.0f, FMath::Max(BeamEnergy, 1e-12f));
    }

    // 归一化到0 dB
    float MaxPower = -FLT_MAX;
    for (float Power : Result.BeamPower)
    {
        MaxPower = FMath::Max(MaxPower, Power);
    }

    for (float& Power : Result.BeamPower)
    {
        Power -= MaxPower;
    }

    UE_LOG(LogBeamFormer, Log, TEXT("Beamforming complete"));

    return Result;
}

UTextureRenderTarget2D* UBeamFormer::RenderBeamFormerToTexture(
    UObject* WorldContextObject,
    const FBeamFormingResult& Result,
    float EstimatedAngle,
    int32 TextureWidth,
    int32 TextureHeight)
{
    if (!WorldContextObject || Result.Bearings.Num() == 0)
        return nullptr;

    UTextureRenderTarget2D* RenderTarget = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
    RenderTarget->RenderTargetFormat = RTF_RGBA8;
    RenderTarget->ClearColor = FLinearColor(1,1,1,1);
    RenderTarget->bForceLinearGamma = true;
    RenderTarget->InitAutoFormat(TextureWidth, TextureHeight);
    RenderTarget->UpdateResourceImmediate(true);

    FTextureRenderTargetResource* RenderTargetResource =
        RenderTarget->GameThread_GetRenderTargetResource();

    if (!RenderTargetResource)
        return nullptr;

    // ✅ 在GameThread获取字体
    UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

    ENQUEUE_RENDER_COMMAND(DrawBeamFormerCommand)(
        [RenderTargetResource, Result, EstimatedAngle,
         TextureWidth, TextureHeight, Font]
        (FRHICommandListImmediate& RHICmdList)
        {
            FCanvas Canvas(
                RenderTargetResource,
                nullptr,
                FGameTime(),
                GMaxRHIFeatureLevel
            );

            const float LeftMargin = 80.f;
            const float RightMargin = 60.f;
            const float TopMargin = 60.f;
            const float BottomMargin = 80.f;

            FVector2D PlotMin(LeftMargin, TopMargin);
            FVector2D PlotMax(TextureWidth - RightMargin,
                              TextureHeight - BottomMargin);

            float PlotWidth = PlotMax.X - PlotMin.X;
            float PlotHeight = PlotMax.Y - PlotMin.Y;

            // ===== 背景 =====
            FCanvasTileItem Bg(FVector2D(0,0),
                               FVector2D(TextureWidth,TextureHeight),
                               FLinearColor::White);
            Bg.BlendMode = SE_BLEND_Opaque;
            Canvas.DrawItem(Bg);

            // ===== 数据范围 =====
            float MinAngle = Result.Bearings[0];
            float MaxAngle = Result.Bearings.Last();

            float MinPower = Result.BeamPower[0];
            float MaxPower = 0.f;

            for (float P : Result.BeamPower)
                if (P < MinPower) MinPower = P;

            MinPower = FMath::Floor(MinPower/5.f)*5.f;

            auto AngleToX = [&](float A)
            {
                return PlotMin.X +
                    (A - MinAngle)/(MaxAngle - MinAngle + 1e-6f)*PlotWidth;
            };

            auto PowerToY = [&](float P)
            {
                return PlotMax.Y -
                    (P - MinPower)/(MaxPower - MinPower + 1e-6f)*PlotHeight;
            };

            const FLinearColor GridColor(0.85f,0.85f,0.85f,1);
            const FLinearColor AxisColor(0.1f,0.1f,0.1f,1);
            const FLinearColor BeamColor(0,0.2f,0.6f,1);
            const FLinearColor EstColor(0,0.4f,0.9f,1);

            int32 NumGrid = 6;

            // ===== 网格 =====
            for(int i=0;i<=NumGrid;i++)
            {
                float X = PlotMin.X + PlotWidth*i/NumGrid;
                FCanvasLineItem L(
                    FVector2D(X,PlotMin.Y),
                    FVector2D(X,PlotMax.Y));
                L.SetColor(GridColor);
                Canvas.DrawItem(L);
            }

            for(int i=0;i<=NumGrid;i++)
            {
                float Y = PlotMin.Y + PlotHeight*i/NumGrid;
                FCanvasLineItem L(
                    FVector2D(PlotMin.X,Y),
                    FVector2D(PlotMax.X,Y));
                L.SetColor(GridColor);
                Canvas.DrawItem(L);
            }

            // ===== 坐标轴 =====
            FCanvasLineItem XAxis(
                FVector2D(PlotMin.X,PlotMax.Y),
                FVector2D(PlotMax.X,PlotMax.Y));
            XAxis.SetColor(AxisColor);
            XAxis.LineThickness = 2;
            Canvas.DrawItem(XAxis);

            FCanvasLineItem YAxis(
                FVector2D(PlotMin.X,PlotMin.Y),
                FVector2D(PlotMin.X,PlotMax.Y));
            YAxis.SetColor(AxisColor);
            YAxis.LineThickness = 2;
            Canvas.DrawItem(YAxis);

            // ===== 刻度文字 =====
            if (Font)
            {
                for(int i=0;i<=NumGrid;i++)
                {
                    float Angle = MinAngle +
                        (MaxAngle-MinAngle)*i/NumGrid;
                    float X = PlotMin.X + PlotWidth*i/NumGrid;

                    FCanvasTextItem T(
                        FVector2D(X-15,PlotMax.Y+5),
                        FText::FromString(FString::Printf(TEXT("%.0f"),Angle)),
                        Font,
                        AxisColor);
                    T.EnableShadow(FLinearColor::White);
                    Canvas.DrawItem(T);
                }

                for(int i=0;i<=NumGrid;i++)
                {
                    float Power = MinPower +
                        (MaxPower-MinPower)*i/NumGrid;
                    float Y = PlotMin.Y + PlotHeight*i/NumGrid;

                    FCanvasTextItem T(
                        FVector2D(50,Y-6),
                        FText::FromString(FString::Printf(TEXT("%.0f"),Power)),
                        Font,
                        AxisColor);
                    T.EnableShadow(FLinearColor::White);
                    Canvas.DrawItem(T);
                }



            }

            

            

            // ==============================
            // X轴标题（居中写死）
            // ==============================
            
             FCanvasTextItem XLabel(
                    FVector2D(TextureWidth * 0.5f - 60.0f, TextureHeight - 40.0f),
                    FText::FromString(TEXT("Bearing (Degree)")),
                    Font,
                    AxisColor);

             XLabel.Scale = FVector2D(1.0f, 1.0f);
             XLabel.EnableShadow(FLinearColor::White);

             Canvas.DrawItem(XLabel);
           

            // ==============================
            // Y轴标题（写死，不旋转，最稳定）
            // ==============================
            FCanvasTextItem YLabel(
                    FVector2D(25.0f, 10.0f),
                    FText::FromString(TEXT("Beam Power (dB)")),
                    Font,
                    AxisColor);

             YLabel.Scale = FVector2D(1.0f, 1.0f);
             YLabel.EnableShadow(FLinearColor::White);

             Canvas.DrawItem(YLabel);
            
            
            

            // ===== 波束曲线（最上层之一） =====
            for(int i=0;i<Result.Bearings.Num()-1;i++)
            {
                FVector2D P1(
                    AngleToX(Result.Bearings[i]),
                    PowerToY(Result.BeamPower[i]));

                FVector2D P2(
                    AngleToX(Result.Bearings[i+1]),
                    PowerToY(Result.BeamPower[i+1]));

                FCanvasLineItem L(P1,P2);
                L.SetColor(BeamColor);
                L.LineThickness = 3;
                Canvas.DrawItem(L);
            }

            // ===== 估计角度（最顶层） =====
            float EstX = AngleToX(EstimatedAngle);

            for(float Y=PlotMin.Y;Y<PlotMax.Y;Y+=12)
            {
                FCanvasLineItem D(
                    FVector2D(EstX,Y),
                    FVector2D(EstX,Y+5));
                D.SetColor(EstColor);
                D.LineThickness = 2;
                Canvas.DrawItem(D);
            }

            Canvas.Flush_RenderThread(RHICmdList);
        });

    FlushRenderingCommands();
    return RenderTarget;
}


UTexture2D* UBeamFormer::RenderBeamFormerTargetToTexture2D(UTextureRenderTarget2D* RenderTarget)
{
    if (!RenderTarget)
    {
        return nullptr;
    }

    // 使用引擎自带的转换函数
    UTexture2D* Texture = UKismetRenderingLibrary::RenderTargetCreateStaticTexture2DEditorOnly(
        RenderTarget,
        TEXT("UBeamFormer"),
        TC_Default,
        TMGS_FromTextureGroup
    );

    return Texture;
}


FBeamFormingResult UBeamFormer::ConventionalBeamformingComplex(
    const FArrayReceivedSignal& ArraySignal,
    const FTowedArrayParameters& Params,
    float AngleStart,
    float AngleEnd,
    float AngleStep)
{
    FBeamFormingResult Result;

    // 生成角度数组
    TArray<float> Bearings;
    for (float Angle = AngleStart; Angle <= AngleEnd + 1e-6f; Angle += AngleStep)
    {
        Bearings.Add(Angle);
    }

    int32 NumBeams = Bearings.Num();
    Result.NumBeams = NumBeams;
    Result.Bearings = Bearings;
    Result.BearingResolution = AngleStep;
    Result.MainLobeWidth = CalculateMainLobeWidth(Params);
    Result.BeamPower.SetNum(NumBeams);

    UE_LOG(LogBeamFormer, Log, TEXT("Complex Beamforming: %d beams from %.1f° to %.1f°, Main lobe width: %.2f°"),
        NumBeams, AngleStart, AngleEnd, Result.MainLobeWidth);

    for (int32 BeamIdx = 0; BeamIdx < NumBeams; BeamIdx++)
    {
        float Angle = Bearings[BeamIdx];

        // 计算导向矢量
        TArray<FComplexNumber> Steering = CalculateSteeringVectorArray(Angle, Params);

        // 波束输出能量
        float BeamEnergy = 0.0f;

        for (int32 SampleIdx = 0; SampleIdx < ArraySignal.NumSamples; SampleIdx++)
        {
            // 获取该时刻所有阵元的复数信号
            TArray<FComplexNumber> SampleValues;
            SampleValues.SetNum(Params.NumElements);

            for (int32 Elem = 0; Elem < Params.NumElements; Elem++)
            {
                int32 Index = (Elem * ArraySignal.NumSamples + SampleIdx) * 2;

                SampleValues[Elem].Real = ArraySignal.ElementSignals[Index];
                SampleValues[Elem].Imag = ArraySignal.ElementSignals[Index + 1];
            }

            // np.vdot(steering, sample_values) 等价实现
            // vdot 使用 steering 的共轭
            FComplexNumber SampleSum;
            SampleSum.Real = 0.0f;
            SampleSum.Imag = 0.0f;

            for (int32 Elem = 0; Elem < Params.NumElements; Elem++)
            {
                // conj(steering) * sample_values
                float ConjReal = Steering[Elem].Real;
                float ConjImag = -Steering[Elem].Imag;  // 共轭

                SampleSum.Real += ConjReal * SampleValues[Elem].Real - ConjImag * SampleValues[Elem].Imag;
                SampleSum.Imag += ConjReal * SampleValues[Elem].Imag + ConjImag * SampleValues[Elem].Real;
            }

            // |sum|^2
            BeamEnergy += SampleSum.Real * SampleSum.Real + SampleSum.Imag * SampleSum.Imag;
        }

        BeamEnergy /= ArraySignal.NumSamples;

        // 转换为dB：10 * log10(energy)
        Result.BeamPower[BeamIdx] =
            10.0f * FMath::Loge(FMath::Max(BeamEnergy, 1e-12f)) /
            FMath::Loge(10.0f);
    }

    // 归一化到0 dB
    float MaxPower = -FLT_MAX;
    for (float Power : Result.BeamPower)
    {
        MaxPower = FMath::Max(MaxPower, Power);
    }

    for (float& Power : Result.BeamPower)
    {
        Power -= MaxPower;
    }

    UE_LOG(LogBeamFormer, Log, TEXT("Complex Beamforming complete"));

    return Result;
}


FBeamFormingResult UBeamFormer::ConventionalBeamformingComplexTest(
    const FArrayReceivedSignal& ArraySignal,
    const FTowedArrayParameters& Params,
    float AngleStart,
    float AngleEnd,
    float AngleStep)
{
    FBeamFormingResult Result;

    // 生成角度数组
    TArray<float> Bearings;
    for (float Angle = AngleStart; Angle <= AngleEnd + 1e-6f; Angle += AngleStep)
    {
        Bearings.Add(Angle);
    }

    int32 NumBeams = Bearings.Num();
    Result.NumBeams = NumBeams;
    Result.Bearings = Bearings;
    Result.BearingResolution = AngleStep;
    Result.MainLobeWidth = CalculateMainLobeWidth(Params);
    Result.BeamPower.SetNum(NumBeams);

    UE_LOG(LogBeamFormer, Log, TEXT("Complex Beamforming: %d beams from %.1f° to %.1f°, Main lobe width: %.2f°"),
        NumBeams, AngleStart, AngleEnd, Result.MainLobeWidth);

    // 检查信号数据是否有效
    if (ArraySignal.ElementSignals.Num() != Params.NumElements * ArraySignal.NumSamples * 2)
    {
        UE_LOG(LogBeamFormer, Error, TEXT("Signal data size mismatch! Expected: %d, Actual: %d"),
            Params.NumElements * ArraySignal.NumSamples * 2, ArraySignal.ElementSignals.Num());

        // 返回无效结果
        for (int32 i = 0; i < NumBeams; i++)
        {
            Result.BeamPower[i] = -100.0f;
        }
        return Result;
    }

    for (int32 BeamIdx = 0; BeamIdx < NumBeams; BeamIdx++)
    {
        float Angle = Bearings[BeamIdx];

        // 计算导向矢量
        TArray<FComplexNumber> Steering = CalculateSteeringVectorArray(Angle, Params);

        // 波束输出能量
        float BeamEnergy = 0.0f;

        for (int32 SampleIdx = 0; SampleIdx < ArraySignal.NumSamples; SampleIdx++)
        {
            // 获取该时刻所有阵元的复数信号
            TArray<FComplexNumber> SampleValues;
            SampleValues.SetNum(Params.NumElements);

            for (int32 Elem = 0; Elem < Params.NumElements; Elem++)
            {
                int32 Index = (Elem * ArraySignal.NumSamples + SampleIdx) * 2;

                // 检查索引范围
                if (Index + 1 >= ArraySignal.ElementSignals.Num())
                {
                    UE_LOG(LogBeamFormer, Error, TEXT("Index out of range: %d, Max: %d"),
                        Index + 1, ArraySignal.ElementSignals.Num() - 1);
                    continue;
                }

                // 信号以[实部,虚部]交替存储
                SampleValues[Elem].Real = ArraySignal.ElementSignals[Index];
                SampleValues[Elem].Imag = ArraySignal.ElementSignals[Index + 1];
            }

            // np.vdot(steering, sample_values) 等价实现
            // vdot 使用 steering 的共轭
            FComplexNumber SampleSum;
            SampleSum.Real = 0.0f;
            SampleSum.Imag = 0.0f;

            for (int32 Elem = 0; Elem < Params.NumElements; Elem++)
            {
                // conj(steering) * sample_values
                float ConjReal = Steering[Elem].Real;
                float ConjImag = -Steering[Elem].Imag;  // 共轭

                SampleSum.Real += ConjReal * SampleValues[Elem].Real - ConjImag * SampleValues[Elem].Imag;
                SampleSum.Imag += ConjReal * SampleValues[Elem].Imag + ConjImag * SampleValues[Elem].Real;
            }

            // |sum|^2
            BeamEnergy += SampleSum.Real * SampleSum.Real + SampleSum.Imag * SampleSum.Imag;
        }

        BeamEnergy /= ArraySignal.NumSamples;

        // 转换为dB：10 * log10(energy)
        Result.BeamPower[BeamIdx] = 10.0f * FMath::LogX(10.0f, FMath::Max(BeamEnergy, 1e-12f));

        // 调试输出
        if (BeamIdx % 30 == 0)  // 每30个波束输出一次调试信息
        {
            UE_LOG(LogBeamFormer, Verbose, TEXT("Beam %d, Angle %.1f°, Power %.2f dB"),
                BeamIdx, Angle, Result.BeamPower[BeamIdx]);
        }
    }

    // 归一化到0 dB
    float MaxPower = -FLT_MAX;
    for (float Power : Result.BeamPower)
    {
        MaxPower = FMath::Max(MaxPower, Power);
    }

    // 如果所有功率都是负无穷或极小值
    if (MaxPower < -100.0f)
    {
        UE_LOG(LogBeamFormer, Warning, TEXT("All beam powers are very low! Max: %.2f dB"), MaxPower);
    }

    for (float& Power : Result.BeamPower)
    {
        Power -= MaxPower;
    }

    // 找到最大功率对应的角度
    int32 MaxIndex = 0;
    for (int32 i = 1; i < Result.BeamPower.Num(); i++)
    {
        if (Result.BeamPower[i] > Result.BeamPower[MaxIndex])
        {
            MaxIndex = i;
        }
    }

    UE_LOG(LogBeamFormer, Log, TEXT("Max power at angle: %.1f° (index %d, power %.2f dB)"),
        Result.Bearings[MaxIndex], MaxIndex, Result.BeamPower[MaxIndex] + MaxPower);

    UE_LOG(LogBeamFormer, Log, TEXT("Complex Beamforming complete"));

    return Result;
}



FBeamFormingResult UBeamFormer::EstimateBeamAngle(
    const FBeamFormingResult& Result,
    const FTowedArrayParameters& Params,
    float& OutEstimatedAngle)
{
    OutEstimatedAngle = -90.0f;

    if (Result.BeamPower.Num() == 0 || Result.Bearings.Num() == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("Beamforming result invalid"));
        return Result;
    }

    int32 EstimatedIndex = 0;
    float MaxPower = -FLT_MAX;

    for (int32 i = 0; i < Result.BeamPower.Num(); i++)
    {
        if (Result.BeamPower[i] > MaxPower)
        {
            MaxPower = Result.BeamPower[i];
            EstimatedIndex = i;
        }
    }

    OutEstimatedAngle = Result.Bearings[EstimatedIndex];

    // 输出日志
    float MainLobeWidth = UBeamFormer::CalculateMainLobeWidth(Params);

    UE_LOG(LogTemp, Log, TEXT("================================="));
    UE_LOG(LogTemp, Log, TEXT("Main lobe width: %.2f°"), MainLobeWidth);
    UE_LOG(LogTemp, Log, TEXT("Estimated Angle: %.2f°"), OutEstimatedAngle);
    UE_LOG(LogTemp, Log, TEXT("Max Power: %.2f dB at index %d"), MaxPower, EstimatedIndex);
    UE_LOG(LogTemp, Log, TEXT("================================="));

    return Result;
}