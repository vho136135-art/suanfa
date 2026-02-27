#include "TowedArrayModelTest.h"
#include "TowedArrayModel.h"
#include "BeamFormer.h"
#include "Math/UnrealMathUtility.h"

FBeamFormingResult UTowedArrayModelTest::RunBeamformingTest(
    float& OutEstimatedAngle)
{
    FTowedArrayParameters Params;

    Params.NumElements = 16;
    Params.ElementSpacing = 0.5f;
    Params.SoundSpeed = 1500.0f;
    Params.Frequency = 1000.0f;

    int32 NumSamples = 2048;

    FArrayReceivedSignal Signal;

    Signal.NumElements = Params.NumElements;
    Signal.NumSamples = NumSamples;

    /* =============================
    重要：每次都要重新初始化信号数组
    ============================= */

    // 正确的数组大小：每个样本需要2个float（实部和虚部）
    int32 TotalComplexFloats = Params.NumElements * NumSamples * 2;
    Signal.ElementSignals.Empty();  // 清空原有数据
    Signal.ElementSignals.SetNum(TotalComplexFloats);
    // 初始化为0
    for (int32 i = 0; i < TotalComplexFloats; i++)
    {
        Signal.ElementSignals[i] = 0.0f;
    }

    /* =============================
    Ground Truth DOA
    ============================= */

    float TrueAngle = 30.0f;

    float Lambda = Params.SoundSpeed / Params.Frequency;
    float AngleRad = FMath::DegreesToRadians(TrueAngle);

    /* =============================
    计算真实的导向矢量
    ============================= */

    TArray<FComplexNumber> SteeringTrue;
    SteeringTrue.SetNum(Params.NumElements);

    for (int32 Elem = 0; Elem < Params.NumElements; Elem++)
    {
        float Phase = 2.0f * PI * Params.ElementSpacing * Elem * FMath::Sin(AngleRad) / Lambda;

        SteeringTrue[Elem].Real = FMath::Cos(Phase);
        SteeringTrue[Elem].Imag = -FMath::Sin(Phase);  // exp(-j*phase)
    }

    /* =============================
    生成复数窄带信号
    ============================= */

    TArray<FComplexNumber> BaseSignal;
    BaseSignal.SetNum(NumSamples);

    for (int32 n = 0; n < NumSamples; n++)
    {
        float t = (float)n / 1000.0f;
        BaseSignal[n].Real = FMath::Cos(2.0f * PI * 50.0f * t);
        BaseSignal[n].Imag = FMath::Sin(2.0f * PI * 50.0f * t);
    }

    /* =============================
    生成阵列接收信号并直接存储到Signal.ElementSignals
    避免使用临时数组Signals
    ============================= */

    // 直接填充Signal.ElementSignals
    for (int32 Elem = 0; Elem < Params.NumElements; Elem++)
    {
        for (int32 n = 0; n < NumSamples; n++)
        {
            int32 Index = (Elem * NumSamples + n) * 2;  // 每个样本2个float

            // 复数乘法：steering_true[Elem] * base_signal[n]
            float Real = SteeringTrue[Elem].Real * BaseSignal[n].Real -
                SteeringTrue[Elem].Imag * BaseSignal[n].Imag;
            float Imag = SteeringTrue[Elem].Real * BaseSignal[n].Imag +
                SteeringTrue[Elem].Imag * BaseSignal[n].Real;

            // 存储实部和虚部
            Signal.ElementSignals[Index] = Real;
            Signal.ElementSignals[Index + 1] = Imag;
        }
    }

    /* =============================
    添加复数高斯噪声
    ============================= */

    for (int32 Elem = 0; Elem < Params.NumElements; Elem++)
    {
        for (int32 n = 0; n < NumSamples; n++)
        {
            int32 Index = (Elem * NumSamples + n) * 2;

            // 生成标准正态分布随机数
            float U1 = FMath::FRand();
            float U2 = FMath::FRand();

            // Box-Muller变换
            float R = FMath::Sqrt(-2.0f * FMath::Loge(U1));
            float NoiseReal = R * FMath::Cos(2.0f * PI * U2);
            float NoiseImag = R * FMath::Sin(2.0f * PI * U2);

            // 添加噪声
            Signal.ElementSignals[Index] += 0.3f * NoiseReal;
            Signal.ElementSignals[Index + 1] += 0.3f * NoiseImag;
        }
    }

    /* =============================
    Beamforming
    ============================= */

    auto Result = UBeamFormer::ConventionalBeamformingComplex(
        Signal,
        Params,
        -90,
        90,
        1);

    /* =============================
    DOA Estimation
    ============================= */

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
    if (Result.BeamPower.Num() == 0 ||
        Result.Bearings.Num() == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("Beamforming result invalid"));

        OutEstimatedAngle = -90.0f;
        return Result;
    }
    OutEstimatedAngle = Result.Bearings[EstimatedIndex];

    // 输出结果
    float MainLobeWidth = UBeamFormer::CalculateMainLobeWidth(Params);
    UE_LOG(LogTemp, Log, TEXT("================================="));
    UE_LOG(LogTemp, Log, TEXT("Main lobe width: %.2f°"), MainLobeWidth);
    UE_LOG(LogTemp, Log, TEXT("True Angle: %.2f°"), TrueAngle);
    UE_LOG(LogTemp, Log, TEXT("Estimated Angle: %.2f°"), OutEstimatedAngle);
    UE_LOG(LogTemp, Log, TEXT("================================="));

    return Result;
}



FBeamFormingResult UTowedArrayModelTest::RunBeamformingTest1(
    float& OutEstimatedAngle)
{
    FTowedArrayParameters Params;

    Params.NumElements = 16;
    Params.ElementSpacing = 0.5f;
    Params.SoundSpeed = 1500.0f;
    Params.Frequency = 1000.0f;

    int32 NumSamples = 2048;

    FArrayReceivedSignal Signal;

    Signal.NumElements = Params.NumElements;
    Signal.NumSamples = NumSamples;

    /* =============================
    初始化信号数组
    ============================= */

    int32 TotalComplexFloats = Params.NumElements * NumSamples * 2;
    Signal.ElementSignals.Empty();
    Signal.ElementSignals.SetNum(TotalComplexFloats);

    // 初始化为0
    for (int32 i = 0; i < TotalComplexFloats; i++)
    {
        Signal.ElementSignals[i] = 0.0f;
    }

    UE_LOG(LogTemp, Log, TEXT("Signal array initialized: %d elements × %d samples × 2 = %d floats"),
        Params.NumElements, NumSamples, TotalComplexFloats);

    /* =============================
    Ground Truth DOA
    ============================= */

    float TrueAngle = 30.0f;
    float Lambda = Params.SoundSpeed / Params.Frequency;
    float AngleRad = FMath::DegreesToRadians(TrueAngle);

    UE_LOG(LogTemp, Log, TEXT("True Angle: %.1f°, Lambda: %.4f, AngleRad: %.4f"),
        TrueAngle, Lambda, AngleRad);

    /* =============================
    计算真实的导向矢量
    ============================= */

    TArray<FComplexNumber> SteeringTrue;
    SteeringTrue.SetNum(Params.NumElements);

    for (int32 Elem = 0; Elem < Params.NumElements; Elem++)
    {
        float Phase = 2.0f * PI * Params.ElementSpacing * Elem * FMath::Sin(AngleRad) / Lambda;

        SteeringTrue[Elem].Real = FMath::Cos(Phase);
        SteeringTrue[Elem].Imag = -FMath::Sin(Phase);  // exp(-j*phase)
    }

    /* =============================
    生成复数窄带信号
    ============================= */

    TArray<FComplexNumber> BaseSignal;
    BaseSignal.SetNum(NumSamples);

    for (int32 n = 0; n < NumSamples; n++)
    {
        float t = (float)n / 1000.0f;
        BaseSignal[n].Real = FMath::Cos(2.0f * PI * 50.0f * t);
        BaseSignal[n].Imag = FMath::Sin(2.0f * PI * 50.0f * t);
    }

    // 验证信号能量
    float SignalEnergy = 0.0f;
    for (int32 n = 0; n < NumSamples; n++)
    {
        SignalEnergy += BaseSignal[n].Real * BaseSignal[n].Real + BaseSignal[n].Imag * BaseSignal[n].Imag;
    }
    SignalEnergy /= NumSamples;
    UE_LOG(LogTemp, Log, TEXT("Base signal average energy: %.4f"), SignalEnergy);

    /* =============================
    生成阵列接收信号
    ============================= */

    for (int32 Elem = 0; Elem < Params.NumElements; Elem++)
    {
        for (int32 n = 0; n < NumSamples; n++)
        {
            int32 Index = (Elem * NumSamples + n) * 2;

            // 复数乘法：steering_true[Elem] * base_signal[n]
            float Real = SteeringTrue[Elem].Real * BaseSignal[n].Real -
                SteeringTrue[Elem].Imag * BaseSignal[n].Imag;
            float Imag = SteeringTrue[Elem].Real * BaseSignal[n].Imag +
                SteeringTrue[Elem].Imag * BaseSignal[n].Real;

            Signal.ElementSignals[Index] = Real;
            Signal.ElementSignals[Index + 1] = Imag;
        }
    }

    /* =============================
    添加复数高斯噪声（修复版）
    ============================= */

    float TotalNoisePower = 0.0f;
    int32 NoiseSampleCount = 0;

    for (int32 Elem = 0; Elem < Params.NumElements; Elem++)
    {
        for (int32 n = 0; n < NumSamples; n++)
        {
            int32 Index = (Elem * NumSamples + n) * 2;

            // 生成两个独立的[0,1)均匀分布随机数
            float U1 = FMath::FRand();
            float U2 = FMath::FRand();

            // 确保U1不为0，避免log(0)
            U1 = FMath::Max(U1, 1e-7f);
            U2 = FMath::Max(U2, 1e-7f);

            // Box-Muller变换生成标准正态分布
            float Radius = FMath::Sqrt(-2.0f * FMath::Loge(U1));
            float Angle = 2.0f * PI * U2;

            float NoiseReal = Radius * FMath::Cos(Angle);
            float NoiseImag = Radius * FMath::Sin(Angle);

            // 累积噪声功率
            TotalNoisePower += NoiseReal * NoiseReal + NoiseImag * NoiseImag;
            NoiseSampleCount++;

            // 添加噪声（0.3是噪声标准差）
            Signal.ElementSignals[Index] += 0.3f * NoiseReal;
            Signal.ElementSignals[Index + 1] += 0.3f * NoiseImag;
        }
    }

    // 计算平均噪声功率
    if (NoiseSampleCount > 0)
    {
        TotalNoisePower /= NoiseSampleCount;
        UE_LOG(LogTemp, Log, TEXT("Average noise power (before scaling): %.4f"), TotalNoisePower);
        UE_LOG(LogTemp, Log, TEXT("Average noise power (after scaling with 0.3): %.4f"), TotalNoisePower * 0.09f);
    }

    // 验证最终信号功率
    float FinalSignalPower = 0.0f;
    int32 PowerSampleCount = 0;
    for (int32 i = 0; i < FMath::Min(1000, TotalComplexFloats); i += 2)
    {
        FinalSignalPower += Signal.ElementSignals[i] * Signal.ElementSignals[i] +
            Signal.ElementSignals[i + 1] * Signal.ElementSignals[i + 1];
        PowerSampleCount++;
    }
    FinalSignalPower /= PowerSampleCount;
    UE_LOG(LogTemp, Log, TEXT("First %d samples average power: %.4f"), PowerSampleCount, FinalSignalPower);

    /* =============================
    Beamforming
    ============================= */

    auto Result = UBeamFormer::ConventionalBeamformingComplexTest(
        Signal,
        Params,
        -90,
        90,
        1);

    /* =============================
    DOA Estimation
    ============================= */

    if (Result.BeamPower.Num() == 0 || Result.Bearings.Num() == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("Beamforming result invalid"));
        OutEstimatedAngle = -90.0f;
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

    // 输出结果
    float MainLobeWidth = UBeamFormer::CalculateMainLobeWidth(Params);
    UE_LOG(LogTemp, Log, TEXT("================================="));
    UE_LOG(LogTemp, Log, TEXT("Main lobe width: %.2f°"), MainLobeWidth);
    UE_LOG(LogTemp, Log, TEXT("True Angle: %.2f°"), TrueAngle);
    UE_LOG(LogTemp, Log, TEXT("Estimated Angle: %.2f°"), OutEstimatedAngle);
    UE_LOG(LogTemp, Log, TEXT("Max Power: %.2f dB at index %d"), MaxPower, EstimatedIndex);
    UE_LOG(LogTemp, Log, TEXT("================================="));

    return Result;
}