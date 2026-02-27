#include "SourceSignalGenerator.h"
#include "Math/UnrealMathUtility.h"

float USourceSignalGenerator::CalculatePropagationDelay(
    float RangeMeters,
    float BearingDeg,
    float ElementSpacing,
    float SoundSpeed,
    int32 ElementIndex)
{
    float BearingRad = FMath::DegreesToRadians(BearingDeg);

    float PropagationDelay = RangeMeters / SoundSpeed;

    float ArrayDelay =
        ElementIndex *
        ElementSpacing *
        FMath::Sin(BearingRad) /
        SoundSpeed;

    return PropagationDelay + ArrayDelay;
}

FGeneratedSourceSignal USourceSignalGenerator::GenerateCWSignal(
    float Frequency,
    float Duration,
    float SampleRate,
    float Amplitude,
    float SourceBearing,
    float RangeMeters,
    FTransducerParameters Transducer)
{
    FGeneratedSourceSignal Result;

    Result.SampleRate = SampleRate;
    Result.Duration = Duration;
    Result.TrueBearing = SourceBearing;
    Result.TrueRange = RangeMeters;

    int32 NumSamples = FMath::CeilToInt(Duration * SampleRate);
    Result.NumSamples = NumSamples;
    Result.TimeData.SetNum(NumSamples);

    float SoundSpeed = 1500.0f;

    float Delay = CalculatePropagationDelay(
        RangeMeters,
        SourceBearing,
        Transducer.ElementSpacing,
        SoundSpeed,
        0);

    for (int32 i = 0; i < NumSamples; i++)
    {
        float t = (float)i / SampleRate;
        float SignalTime = t - Delay;

        Result.TimeData[i] =
            Amplitude *
            FMath::Sin(2.0f * PI * Frequency * SignalTime);
    }

    FillSignalMetadata(Result, Frequency, 0.0f, Transducer);

    return Result;
}

FGeneratedSourceSignal USourceSignalGenerator::GenerateLFMSignal(
    float StartFrequency,
    float EndFrequency,
    float Duration,
    float SampleRate,
    float Amplitude,
    float SourceBearing,
    float RangeMeters,
    FTransducerParameters Transducer)
{
    FGeneratedSourceSignal Result;

    Result.SampleRate = SampleRate;
    Result.Duration = Duration;
    Result.TrueBearing = SourceBearing;
    Result.TrueRange = RangeMeters;

    int32 NumSamples = FMath::CeilToInt(Duration * SampleRate);
    Result.NumSamples = NumSamples;
    Result.TimeData.SetNum(NumSamples);

    float k = (EndFrequency - StartFrequency) / Duration;
    float SoundSpeed = 1500.0f;

    float Delay = CalculatePropagationDelay(
        RangeMeters,
        SourceBearing,
        Transducer.ElementSpacing,
        SoundSpeed,
        0);

    for (int32 i = 0; i < NumSamples; i++)
    {
        float t = (float)i / SampleRate;
        float tau = t - Delay;

        float Phase = 2.0f * PI *
            (StartFrequency * tau + 0.5f * k * tau * tau);

        Result.TimeData[i] = Amplitude * FMath::Sin(Phase);
    }

    float CenterFreq = (StartFrequency + EndFrequency) * 0.5f;
    float BW = FMath::Abs(EndFrequency - StartFrequency);

    FillSignalMetadata(Result, CenterFreq, BW, Transducer);

    return Result;
}

float USourceSignalGenerator::CalculateSourceLevel(
    float Power,
    float Efficiency,
    float DirectivityIndex)
{
    if (Power <= 0 || Efficiency <= 0)
        return 0;

    float AcousticPower = Power * Efficiency;

    return 170.8f +
        10.0f * FMath::LogX(10.0f, AcousticPower) +
        DirectivityIndex;
}

float USourceSignalGenerator::CalculatePeakAmplitude(
    const TArray<float>& Signal)
{
    float MaxAbs = 0;

    for (float v : Signal)
        MaxAbs = FMath::Max(MaxAbs, FMath::Abs(v));

    return MaxAbs;
}

float USourceSignalGenerator::CalculateRMS(
    const TArray<float>& Signal)
{
    if (Signal.Num() == 0)
        return 0;

    float Sum = 0;

    for (float v : Signal)
        Sum += v * v;

    return FMath::Sqrt(Sum / Signal.Num());
}

void USourceSignalGenerator::FillSignalMetadata(
    FGeneratedSourceSignal& Signal,
    float CenterFreq,
    float Bandwidth,
    const FTransducerParameters& Transducer)
{
    Signal.CenterFrequency = CenterFreq;
    Signal.Bandwidth = Bandwidth;

    Signal.PeakAmplitude = CalculatePeakAmplitude(Signal.TimeData);
    Signal.RMSAmplitude = CalculateRMS(Signal.TimeData);

    Signal.SourceLevel = CalculateSourceLevel(
        Transducer.Power,
        Transducer.Efficiency,
        Transducer.DirectivityIndex);
}