// Fill out your copyright notice in the Description page of Project Settings.


#include "SonarBPFunctionLibrary.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"

// ===== DLL 端的结构体 =====
struct SonarInput
{
    struct { float speed_knots; float depth_m; } platform;
    struct { float cable_length_m; float tow_speed_knots; } tow;
    struct { float wind_speed_ms; float shipping_density; } environment;
    struct { int num_layers; float depth[64]; float sound_speed[64]; } ssp;
    struct { float source_level_db; } target;
};

struct SonarOutput
{
    float SNR;
    float NL_env;
    float NL_plat;
    float NL_flow;
    float NL_total;
    float AG;
    int   ssp_layers;
    float ssp_depth[64];
    float ssp_sound_speed[64];
};

// DLL 函数指针类型
typedef SonarOutput(*RunFunc)(SonarInput, float, float, int);

FSonarOutputBP USonarBPFunctionLibrary::RunSonarPredictionBPFull(
    FPlatformState Platform,
    FTowState Tow,
    FEnvironmentState Env,
    FSSPProfile SSP,
    FTargetState Target,
    float FrequencyHz,
    float RangeKm,
    int ArrayElements)
{
    FSonarOutputBP OutputBP;

    // 1️⃣ DLL 路径
    FString DllPath = FPaths::Combine(FPaths::ProjectDir(), TEXT("Binaries/Win64/PassiveTowedSonarDLL.dll"));
    void* DLLHandle = FPlatformProcess::GetDllHandle(*DllPath);
    if (!DLLHandle)
    {
        UE_LOG(LogTemp, Error, TEXT("加载 DLL 失败: %s"), *DllPath);
        return OutputBP;
    }

    // 2️⃣ 获取 DLL 函数
    RunFunc Run = (RunFunc)FPlatformProcess::GetDllExport(DLLHandle, TEXT("RunSonarPredictionFull"));
    if (!Run)
    {
        UE_LOG(LogTemp, Error, TEXT("获取 DLL 函数失败"));
        FPlatformProcess::FreeDllHandle(DLLHandle);
        return OutputBP;
    }

    // 3️⃣ 构造 DLL 输入结构体
    SonarInput Input{};
    Input.platform.speed_knots = Platform.SpeedKnots;
    Input.platform.depth_m = Platform.DepthM;

    Input.tow.cable_length_m = Tow.CableLengthM;
    Input.tow.tow_speed_knots = Tow.TowSpeedKnots;

    Input.environment.wind_speed_ms = Env.WindSpeedMS;
    Input.environment.shipping_density = Env.ShippingDensity;

    Input.target.source_level_db = Target.SourceLevelDB;

    Input.ssp.num_layers = FMath::Clamp(SSP.NumLayers, 0, 64);
    for (int i = 0; i < Input.ssp.num_layers; i++)
    {
        Input.ssp.depth[i] = (i < SSP.Depth.Num()) ? SSP.Depth[i] : 0.0f;
        Input.ssp.sound_speed[i] = (i < SSP.SoundSpeed.Num()) ? SSP.SoundSpeed[i] : 1500.0f;
    }

    // 4️⃣ 调用 DLL
    SonarOutput Out = Run(Input, FrequencyHz, RangeKm, ArrayElements);

    // 5️⃣ 填充蓝图输出结构体
    OutputBP.SNR = Out.SNR;
    OutputBP.NL_Env = Out.NL_env;
    OutputBP.NL_Plat = Out.NL_plat;
    OutputBP.NL_Flow = Out.NL_flow;
    OutputBP.NL_Total = Out.NL_total;
    OutputBP.AG = Out.AG;
    UE_LOG(LogTemp, Error, TEXT("获取 DLL"));

    for (int i = 0; i < Out.ssp_layers; i++)
    {
        OutputBP.SSP_Depth.Add(Out.ssp_depth[i]);
        OutputBP.SSP_SoundSpeed.Add(Out.ssp_sound_speed[i]);
    }

    // 6️⃣ 卸载 DLL
    FPlatformProcess::FreeDllHandle(DLLHandle);

    return OutputBP;
}

