// TowedArrayModel.cpp
#include "TowedArrayModel.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Math/UnrealMathUtility.h"


static float GaussianRandom()
{
    float U1 = FMath::FRand();
    float U2 = FMath::FRand();

    U1 = FMath::Max(U1, 1e-7f);

    float Radius = FMath::Sqrt(-2.0f * FMath::Loge(U1));
    float Theta = 2.0f * PI * U2;

    return Radius * FMath::Cos(Theta);
}

FArrayReceivedSignal UTowedArrayModel::GenerateArraySignal(
    const TArray<float>& ReceivedLevel,
    const TArray<float>& NoiseLevel,
    FTowedArrayParameters ArrayParams,
    float SignalDuration,
    float SampleRate)
{
    FArrayReceivedSignal Result;
    Result.NumElements = ArrayParams.NumElements;
    Result.SampleRate = SampleRate;
    Result.NumSamples = FMath::CeilToInt(SignalDuration * SampleRate);
    Result.SNR = ReceivedLevel;

    // 一维数组大小 = NumElements × NumSamples
    int32 TotalSize = Result.NumElements * Result.NumSamples;
    Result.ElementSignals.SetNum(TotalSize);

    UE_LOG(LogTemp, Log, TEXT("Generating array signal: %d elements × %d samples = %d total"),
        Result.NumElements, Result.NumSamples, TotalSize);

    // 为每个阵元生成信号
    for (int32 ElementIdx = 0; ElementIdx < Result.NumElements; ElementIdx++)
    {
        for (int32 SampleIdx = 0; SampleIdx < Result.NumSamples; SampleIdx++)
        {
            float t = static_cast<float>(SampleIdx) / SampleRate;

            // 简化模型：生成带噪声的正弦波
            float SignalComponent = FMath::Sin(2.0f * PI * ArrayParams.Frequency * t);
            float NoiseComponent = FMath::FRandRange(-1.0f, 1.0f);

            float SNR_Linear = 1.0f;
            float SignalValue = SignalComponent + NoiseComponent / FMath::Sqrt(SNR_Linear);

            // 使用静态函数设置值
            SetArraySignalValue(Result, ElementIdx, SampleIdx, SignalValue);
        }
    }

    UE_LOG(LogTemp, Log, TEXT("Array signal generation complete"));

    return Result;
}



FArrayReceivedSignal UTowedArrayModel::GenerateArraySignalTest(
    const TArray<float>& ReceivedLevel,
    const TArray<float>& NoiseLevel,
    const FTowedArrayParameters& ArrayParams,
    float SignalDuration,
    float SampleRate,
    float IncidentAngleDeg)
{
    UE_LOG(LogTemp, Warning, TEXT("========== GenerateArraySignalTest =========="));

    FArrayReceivedSignal Result;

    //--------------------------------------------------
    // 基本参数
    //--------------------------------------------------

    Result.NumElements = ArrayParams.NumElements;
    Result.SampleRate = SampleRate;

    Result.NumSamples =
        FMath::Max(FMath::RoundToInt(SignalDuration * SampleRate), 1);

    Result.ElementSignals.SetNumZeroed(
        Result.NumElements *
        Result.NumSamples *
        2);

    //--------------------------------------------------
    // ⭐ Log10 安全函数
    //--------------------------------------------------

    auto Log10Safe = [](float x)
        {
            return FMath::Loge(FMath::Max(x, 1e-20f)) /
                FMath::Loge(10.0f);
        };

    //--------------------------------------------------
    // ⭐ RL NL 统计平均（幅度物理模型）
    //--------------------------------------------------

    auto DbArrayMean = [](const TArray<float>& DbArray)
        {
            if (DbArray.Num() == 0)
                return 0.0f;

            float Sum = 0.0f;

            for (float v : DbArray)
            {
                // ⭐ 注意：必须使用 20log 模型（幅度域）
                Sum += FMath::Pow(10.0f, v / 20.0f);
            }

            return Sum / DbArray.Num();
        };

    float RL_mean = DbArrayMean(ReceivedLevel);
    float NL_mean = DbArrayMean(NoiseLevel);

    UE_LOG(LogTemp, Warning, TEXT("RL_mean = %f"), RL_mean);
    UE_LOG(LogTemp, Warning, TEXT("NL_mean = %f"), NL_mean);

    //--------------------------------------------------
    // ⭐ SNR 模型（核心修正）
    //--------------------------------------------------

    float SNR_db =
        20.0f * (Log10Safe(RL_mean) - Log10Safe(NL_mean));

    UE_LOG(LogTemp, Warning, TEXT("SNR_db = %f"), SNR_db);

    float SignalScale =
        FMath::Pow(10.0f,
            FMath::Clamp(SNR_db, -40.0f, 40.0f) / 20.0f);

    UE_LOG(LogTemp, Warning, TEXT("SignalScale = %f"), SignalScale);

    float NoiseStd =
        FMath::Sqrt(FMath::Max(NL_mean, 1e-20f) / 2.0f);

    UE_LOG(LogTemp, Warning, TEXT("NoiseStd = %f"), NoiseStd);

    //--------------------------------------------------
    // ⭐ 阵列物理模型
    //--------------------------------------------------

    float ThetaRad =
        FMath::DegreesToRadians(IncidentAngleDeg);

    float c = ArrayParams.SoundSpeed;
    float f = ArrayParams.Frequency;
    float d = ArrayParams.ElementSpacing;

    float Lambda = c / (f + 1e-12f);
    float k = 2.0f * PI / Lambda;

    //--------------------------------------------------
    // ⭐⭐⭐⭐⭐ DOA 方向核（最重要）
    // 使用 exp(-j k d sinθ)
    //--------------------------------------------------

    float PhaseStep =
        -k * d * FMath::Sin(ThetaRad);

    UE_LOG(LogTemp, Warning, TEXT("PhaseStep = %f"), PhaseStep);

    //--------------------------------------------------
    // Steering vector
    //--------------------------------------------------

    TArray<FVector2D> SteeringVector;
    SteeringVector.SetNum(Result.NumElements);

    for (int32 Elem = 0; Elem < Result.NumElements; Elem++)
    {
        float Phase = PhaseStep * Elem;

        SteeringVector[Elem] =
            FVector2D(
                FMath::Cos(Phase),
                FMath::Sin(Phase));
    }

    //--------------------------------------------------
    // 基带信号
    //--------------------------------------------------

    TArray<FVector2D> BaseSignal;
    BaseSignal.SetNum(Result.NumSamples);

    float CarrierOmega = 2.0f * PI * f;

    for (int32 SampleIdx = 0; SampleIdx < Result.NumSamples; SampleIdx++)
    {
        float t = SampleIdx / SampleRate;

        BaseSignal[SampleIdx] =
            FVector2D(
                FMath::Cos(CarrierOmega * t),
                FMath::Sin(CarrierOmega * t));
    }

    //--------------------------------------------------
    // 复数乘法
    //--------------------------------------------------

    auto ComplexMul = [](const FVector2D& A, const FVector2D& B)
        {
            return FVector2D(
                A.X * B.X - A.Y * B.Y,
                A.X * B.Y + A.Y * B.X
            );
        };

    //--------------------------------------------------
    // ⭐ 信号生成
    //--------------------------------------------------

    float GlobalMaxPower = 0.0f;

    for (int32 Elem = 0; Elem < Result.NumElements; Elem++)
    {
        for (int32 SampleIdx = 0; SampleIdx < Result.NumSamples; SampleIdx++)
        {
            FVector2D Signal =
                ComplexMul(
                    SteeringVector[Elem],
                    BaseSignal[SampleIdx]);

            Signal *= SignalScale;

            //--------------------------------------------------
            // 复高斯噪声
            //--------------------------------------------------

            float U1 = FMath::Max(FMath::FRand(), 1e-12f);
            float U2 = FMath::FRand();

            float R =
                FMath::Sqrt(-2.0f * FMath::Loge(U1));

            FVector2D Noise(
                NoiseStd * R * FMath::Cos(2.0f * PI * U2),
                NoiseStd * R * FMath::Sin(2.0f * PI * U2)
            );

            //--------------------------------------------------

            int32 Index =
                (Elem * Result.NumSamples + SampleIdx) * 2;

            Result.ElementSignals[Index] =
                Signal.X + Noise.X;

            Result.ElementSignals[Index + 1] =
                Signal.Y + Noise.Y;

            GlobalMaxPower =
                FMath::Max(
                    GlobalMaxPower,
                    FMath::Square(Signal.X + Noise.X) +
                    FMath::Square(Signal.Y + Noise.Y));
        }
    }

    UE_LOG(LogTemp, Warning,
        TEXT("GlobalMaxPower = %f"), GlobalMaxPower);

    UE_LOG(LogTemp, Warning,
        TEXT("========== GenerateArraySignalTest END =========="));

    return Result;
}


float UTowedArrayModel::CalculateArrayGain(int32 NumElements)
{
    if (NumElements <= 0)
    {
        return 0.0f;
    }

    // AG = 10*log10(N)
    return 10.0f * FMath::LogX(10.0f, static_cast<float>(NumElements));
}

float UTowedArrayModel::CalculateDirectivity(
    float Angle,
    FTowedArrayParameters ArrayParams)
{
    // 线阵方向性函数
    float Lambda = ArrayParams.SoundSpeed / ArrayParams.Frequency;
    float d = ArrayParams.ElementSpacing;
    int32 N = ArrayParams.NumElements;

    float AngleRad = FMath::DegreesToRadians(Angle);
    float u = PI * d * FMath::Sin(AngleRad) / Lambda;

    if (FMath::Abs(u) < 1e-6f)
    {
        return 0.0f;
    }

    float Numerator = FMath::Sin(N * u);
    float Denominator = N * FMath::Sin(u);

    if (FMath::Abs(Denominator) < 1e-6f)
    {
        return 0.0f;
    }

    float DirectivityLinear = FMath::Abs(Numerator / Denominator);
    float DirectivityDB = 20.0f * FMath::LogX(10.0f, FMath::Max(DirectivityLinear, 1e-10f));

    return DirectivityDB;
}

TArray<float> UTowedArrayModel::GetElementSignal(
    FArrayReceivedSignal ArraySignal,
    int32 ElementIdx)
{
    TArray<float> ElementData;

    if (ElementIdx < 0 || ElementIdx >= ArraySignal.NumElements)
    {
        UE_LOG(LogTemp, Warning, TEXT("Invalid element index: %d"), ElementIdx);
        return ElementData;
    }

    ElementData.SetNum(ArraySignal.NumSamples);

    for (int32 SampleIdx = 0; SampleIdx < ArraySignal.NumSamples; SampleIdx++)
    {
        ElementData[SampleIdx] = GetArraySignalValue(ArraySignal, ElementIdx, SampleIdx);
    }

    return ElementData;
}

float UTowedArrayModel::GetArraySignalValue(
    const FArrayReceivedSignal& ArraySignal,
    int32 ElementIdx,
    int32 SampleIdx)
{
    if (ElementIdx < 0 || ElementIdx >= ArraySignal.NumElements ||
        SampleIdx < 0 || SampleIdx >= ArraySignal.NumSamples)
    {
        return 0.0f;
    }

    int32 Index = ElementIdx * ArraySignal.NumSamples + SampleIdx;

    if (Index >= 0 && Index < ArraySignal.ElementSignals.Num())
    {
        return ArraySignal.ElementSignals[Index];
    }

    return 0.0f;
}

UTextureRenderTarget2D* UTowedArrayModel::RenderArraySignalToTexture(
    UObject* WorldContextObject,
    const FArrayReceivedSignal& ArraySignal,
    int32 TextureWidth,
    int32 TextureHeight)
{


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
        DrawArraySignalOnCanvas(Canvas, ArraySignal, TextureWidth, TextureHeight);
    }

    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(WorldContextObject, Context);

    return RenderTarget;
}


UTexture2D* UTowedArrayModel::RenderTargetToTexture2D(UTextureRenderTarget2D* RenderTarget)
{
    if (!RenderTarget)
    {
        return nullptr;
    }

    // 使用引擎自带的转换函数
    UTexture2D* Texture = UKismetRenderingLibrary::RenderTargetCreateStaticTexture2DEditorOnly(
        RenderTarget,
        TEXT("TowedArrayTexture"),
        TC_Default,
        TMGS_FromTextureGroup
    );

    return Texture;
}

void UTowedArrayModel::DebugArraySignal(const FArrayReceivedSignal& ArraySignal)
{
    if (ArraySignal.ElementSignals.Num() == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("[Array Debug] Signal array is EMPTY"));
        return;
    }

    float MinValue = FLT_MAX;
    float MaxValue = -FLT_MAX;
    float Sum = 0.0f;

    int32 Count = ArraySignal.ElementSignals.Num();

    int32 ZeroCount = 0;

    for (float V : ArraySignal.ElementSignals)
    {
        MinValue = FMath::Min(MinValue, V);
        MaxValue = FMath::Max(MaxValue, V);

        if (FMath::Abs(V) < 1e-9f)
            ZeroCount++;

        Sum += V;
    }

    float MeanValue = Sum / FMath::Max(Count, 1);

    float VarianceSum = 0;

    for (float V : ArraySignal.ElementSignals)
    {
        VarianceSum += FMath::Pow(V - MeanValue, 2);
    }

    float StdDev = FMath::Sqrt(VarianceSum / FMath::Max(Count, 1));

    UE_LOG(LogTemp, Warning, TEXT("===== Array Signal Debug ====="));
    UE_LOG(LogTemp, Warning, TEXT("Total Samples = %d"), Count);
    UE_LOG(LogTemp, Warning, TEXT("Min Value = %f"), MinValue);
    UE_LOG(LogTemp, Warning, TEXT("Max Value = %f"), MaxValue);
    UE_LOG(LogTemp, Warning, TEXT("Mean Value = %f"), MeanValue);
    UE_LOG(LogTemp, Warning, TEXT("StdDev = %f"), StdDev);
    UE_LOG(LogTemp, Warning, TEXT("Zero Sample Count = %d"), ZeroCount);

    if (StdDev < 1e-6f)
    {
        UE_LOG(LogTemp, Error,
            TEXT("⚠ Signal variance is extremely small → Signal may be constant"));
    }

    if (FMath::Abs(MaxValue - MinValue) < 1e-6f)
    {
        UE_LOG(LogTemp, Error,
            TEXT("⚠ Signal dynamic range collapsed"));
    }

    UE_LOG(LogTemp, Warning, TEXT("==============================="));
}


void UTowedArrayModel::DrawArraySignalOnCanvas(
    UCanvas* Canvas,
    const FArrayReceivedSignal& ArraySignal,
    int32 Width,
    int32 Height)
{
    if (!Canvas)
        return;

    if (ArraySignal.NumSamples <= 1 ||
        ArraySignal.SampleRate <= 0)
        return;

    // ================================
    // Static Font Cache（不改.h最优解）
    // ================================

    static UFont* CachedFont = nullptr;

    if (!CachedFont)
    {
        CachedFont = GEngine->GetMediumFont();
        if (!CachedFont)
            return;
    }

    UFont* Font = CachedFont;

    // ================================
    // Layout
    // ================================

    const float LeftMargin = 70.f;
    const float RightMargin = 40.f;
    const float TopMargin = 60.f;
    const float BottomMargin = 80.f;

    FVector2D PlotMin(LeftMargin, TopMargin);
    FVector2D PlotMax(Width - RightMargin, Height - BottomMargin);

    float PlotWidth = PlotMax.X - PlotMin.X;
    float PlotHeight = PlotMax.Y - PlotMin.Y;

    int32 PlotElements =
        FMath::Min(ArraySignal.NumElements, 5);

    int32 NumSamples = ArraySignal.NumSamples;
    float SampleRate = ArraySignal.SampleRate;

    float TotalTime =
        FMath::Max(NumSamples / SampleRate, 0.0001f);

    // ================================
    // Signal Cache Flatten（核心性能优化）
    // ================================

    int32 TotalCount =
        ArraySignal.NumElements *
        ArraySignal.NumSamples;

    TArray<float> SignalCache;
    SignalCache.Reserve(TotalCount);

    for (int32 E = 0; E < ArraySignal.NumElements; E++)
    {
        for (int32 S = 0; S < ArraySignal.NumSamples; S++)
        {
            SignalCache.Add(
                UTowedArrayModel::GetArraySignalValue(
                    ArraySignal,
                    E,
                    S));
        }
    }

    // 降采样绘制（最重要优化之一）
    int32 DrawStep =
        FMath::Max(1, NumSamples / 1200);

    // ================================
    // Colors
    // ================================

    TArray<FLinearColor> CurveColors;
    CurveColors.Add(FLinearColor(0.3f, 0.4f, 1.f, 1.f));
    CurveColors.Add(FLinearColor(1.f, 0.5f, 0.f, 1.f));
    CurveColors.Add(FLinearColor(0.f, 0.7f, 0.3f, 1.f));
    CurveColors.Add(FLinearColor(1.f, 0.2f, 0.2f, 1.f));
    CurveColors.Add(FLinearColor(0.6f, 0.f, 0.8f, 1.f));

    const FLinearColor GridColor(0.85f, 0.85f, 0.85f, 1);
    const FLinearColor BlackColor(0, 0, 0, 1);

    // ================================
    // Mapping Lambda
    // ================================

    float PlotHeightStep =
        PlotHeight / FMath::Max(PlotElements, 1);

    auto DataToScreen =
        [&](int32 SampleIdx, int32 ElementIdx, float Value)
        {
            float Time =
                (float)SampleIdx / SampleRate;

            float X =
                PlotMin.X +
                (Time / TotalTime) * PlotWidth;

            float YCenter =
                PlotMin.Y +
                PlotHeightStep * (ElementIdx + 0.5f);

            float Y =
                YCenter -
                Value * (PlotHeight * 0.08f);

            return FVector2D(X, Y);
        };

    // ================================
    // Grid
    // ================================

    const int32 GridCountX = 6;

    for (int i = 0; i <= GridCountX; i++)
    {
        float Alpha = (float)i / GridCountX;

        float X = PlotMin.X + Alpha * PlotWidth;

        Canvas->K2_DrawLine(
            FVector2D(X, PlotMin.Y),
            FVector2D(X, PlotMax.Y),
            1.f,
            GridColor);
    }

    int32 GridCountY = PlotElements * 2;

    for (int i = 0; i <= GridCountY; i++)
    {
        float Alpha = (float)i / GridCountY;

        float Y = PlotMin.Y + Alpha * PlotHeight;

        Canvas->K2_DrawLine(
            FVector2D(PlotMin.X, Y),
            FVector2D(PlotMax.X, Y),
            1.f,
            GridColor);
    }

    // ================================
    // Curve Drawing（核心优化循环）
    // ================================

    for (int32 ElementIdx = 0;
        ElementIdx < PlotElements;
        ElementIdx++)
    {
        FLinearColor CurveColor =
            CurveColors[ElementIdx % CurveColors.Num()];

        int32 BaseIndex =
            ElementIdx * NumSamples;

        FVector2D PrevPoint;
        bool bHasPrev = false;

        for (int32 SampleIdx = 0;
            SampleIdx < NumSamples - 1;
            SampleIdx += DrawStep)
        {
            int32 Index1 =
                BaseIndex + SampleIdx;

            int32 Index2 =
                BaseIndex +
                FMath::Min(
                    SampleIdx + DrawStep,
                    NumSamples - 1);

            float V1 = SignalCache[Index1];
            float V2 = SignalCache[Index2];

            FVector2D P1 =
                DataToScreen(
                    SampleIdx,
                    ElementIdx,
                    V1);

            FVector2D P2 =
                DataToScreen(
                    SampleIdx + DrawStep,
                    ElementIdx,
                    V2);

            if (bHasPrev)
            {
                Canvas->K2_DrawLine(
                    PrevPoint,
                    P1,
                    2.f,
                    CurveColor);
            }

            Canvas->K2_DrawLine(
                P1,
                P2,
                2.f,
                CurveColor);

            PrevPoint = P2;
            bHasPrev = true;
        }
    }

    // ================================
    // Title
    // ================================

    Canvas->K2_DrawText(
        Font,
        TEXT("Towed Array Signals"),
        FVector2D(Width / 2 - 80, 20),
        FVector2D(1, 1),
        BlackColor);
}


void UTowedArrayModel::SetArraySignalValue(
    FArrayReceivedSignal& Signal,
    int32 ElementIdx,
    int32 SampleIdx,
    float Value)
{
    if (ElementIdx < 0 ||
        ElementIdx >= Signal.NumElements)
        return;

    if (SampleIdx < 0 ||
        SampleIdx >= Signal.NumSamples)
        return;

    int32 Index =
        ElementIdx * Signal.NumSamples + SampleIdx;

    if (Signal.ElementSignals.IsValidIndex(Index))
    {
        Signal.ElementSignals[Index] = Value;
    }
}



