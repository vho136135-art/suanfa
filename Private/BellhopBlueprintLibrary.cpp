#include "BellhopBlueprintLibrary.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"

extern "C" {
#include "bellhop_bridge.h"
}

// 静态成员初始化
void* UBellhopBlueprintLibrary::BellhopDLLHandle = nullptr;
UBellhopBlueprintLibrary::FuncBellhopComputeFromNC UBellhopBlueprintLibrary::ComputeFromNCFunc = nullptr;
UBellhopBlueprintLibrary::FuncBellhopGetSSPFromNC UBellhopBlueprintLibrary::GetSSPFunc = nullptr;
UBellhopBlueprintLibrary::FuncBellhopFreeResult UBellhopBlueprintLibrary::FreeResultFunc = nullptr;
UBellhopBlueprintLibrary::FuncBellhopFreeSSP UBellhopBlueprintLibrary::FreeSSPFunc = nullptr;
UBellhopBlueprintLibrary::FuncNoiseComputeSpectrum UBellhopBlueprintLibrary::NoiseComputeSpectrumFunc = nullptr;
UBellhopBlueprintLibrary::FuncNoiseIntegrateBand UBellhopBlueprintLibrary::NoiseIntegrateBandFunc = nullptr;

// ================= DLL 加载 =================

bool UBellhopBlueprintLibrary::LoadBellhopDLL()
{
    if (BellhopDLLHandle != nullptr)
        return true;

    FString DLLPath = FPaths::ConvertRelativePathToFull(
        FPaths::Combine(FPaths::ProjectDir(), TEXT("ThirdParty/Bellhop/Lib/bellhop_bridge.dll"))
    );

    UE_LOG(LogTemp, Log, TEXT("Attempting to load Bellhop DLL from: %s"), *DLLPath);

    if (!FPaths::FileExists(DLLPath))
    {
        UE_LOG(LogTemp, Error, TEXT("Bellhop DLL not found at: %s"), *DLLPath);
        return false;
    }

    BellhopDLLHandle = FPlatformProcess::GetDllHandle(*DLLPath);
    if (!BellhopDLLHandle)
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to load Bellhop DLL!"));
        return false;
    }

    UE_LOG(LogTemp, Log, TEXT("Bellhop DLL loaded successfully!"));
    return LoadFunctionPointers();
}

bool UBellhopBlueprintLibrary::LoadFunctionPointers()
{
    if (!BellhopDLLHandle) return false;

    ComputeFromNCFunc = (FuncBellhopComputeFromNC)FPlatformProcess::GetDllExport(BellhopDLLHandle, TEXT("bellhop_compute_from_nc"));
    GetSSPFunc = (FuncBellhopGetSSPFromNC)FPlatformProcess::GetDllExport(BellhopDLLHandle, TEXT("bellhop_get_ssp_from_nc"));
    FreeResultFunc = (FuncBellhopFreeResult)FPlatformProcess::GetDllExport(BellhopDLLHandle, TEXT("bellhop_free_result"));
    FreeSSPFunc = (FuncBellhopFreeSSP)FPlatformProcess::GetDllExport(BellhopDLLHandle, TEXT("bellhop_free_ssp"));
    NoiseComputeSpectrumFunc = (FuncNoiseComputeSpectrum)FPlatformProcess::GetDllExport(BellhopDLLHandle, TEXT("noise_compute_spectrum"));
    NoiseIntegrateBandFunc = (FuncNoiseIntegrateBand)FPlatformProcess::GetDllExport(BellhopDLLHandle, TEXT("noise_integrate_band"));

    if (!ComputeFromNCFunc || !GetSSPFunc || !FreeResultFunc || !FreeSSPFunc)
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to load one or more Bellhop functions"));
        return false;
    }

    return true;
}

bool UBellhopBlueprintLibrary::IsBellhopDLLLoaded()
{
    return LoadBellhopDLL();
}

void UBellhopBlueprintLibrary::UnloadBellhopDLL()
{
    if (BellhopDLLHandle)
    {
        FPlatformProcess::FreeDllHandle(BellhopDLLHandle);
        BellhopDLLHandle = nullptr;
        ComputeFromNCFunc = nullptr;
        GetSSPFunc = nullptr;
        FreeResultFunc = nullptr;
        FreeSSPFunc = nullptr;
        NoiseComputeSpectrumFunc = nullptr;
        NoiseIntegrateBandFunc = nullptr;
        UE_LOG(LogTemp, Log, TEXT("Bellhop DLL unloaded"));
    }
}

// ================= TL 计算 =================
bool UBellhopBlueprintLibrary::ComputeBellhopFromNC_WithParams(
    const FString& RootPath,
    const FString& NcFilePath,
    double LatitudeDeg,
    double LongitudeDeg,
    const FBHNCParamsBP& Params,
    FBellhopResult& OutResult,
    FString& OutError)
{
    OutResult = FBellhopResult();
    OutError.Empty();

    if (!LoadBellhopDLL())
    {
        OutError = TEXT("Bellhop DLL load failed");
        return false;
    }

    BHNCParams P{};
    P.freq_hz = Params.FreqHz;
    P.desired_sd_m = Params.DesiredSourceDepthM;
    P.rmax_km = Params.RMaxKm;
    P.nrd = Params.NumReceiverDepth;
    P.nrr = Params.NumRanges;
    P.nbeams = Params.NumBeams;
    P.ang1_deg = Params.AngleMinDeg;
    P.ang2_deg = Params.AngleMaxDeg;
    P.dz_step_m = Params.DzStepM;
    P.box_margin_m = Params.BoxMarginM;
    P.box_r_km = Params.BoxRKm;
    P.time_index = Params.TimeIndex;

    int nrr = 0, nrz = 0;
    double* rr = nullptr;
    float* rz = nullptr;
    float* tl = nullptr;

    int nssp = 0;
    double* ssp_z = nullptr;
    double* ssp_c = nullptr;

    char ErrMsg[1024] = { 0 };

    int Ret = ComputeFromNCFunc(
        TCHAR_TO_UTF8(*RootPath),
        TCHAR_TO_UTF8(*NcFilePath),
        LatitudeDeg,
        LongitudeDeg,
        &P,
        &nrr, &nrz,
        &rr, &rz, &tl,
        &nssp, &ssp_z, &ssp_c,
        ErrMsg, 1024
    );

    if (Ret != 0)
    {
        OutError = UTF8_TO_TCHAR(ErrMsg);
        return false;
    }

    OutResult.NumRanges = nrr;
    OutResult.NumDepths = nrz;
    OutResult.RangeKm.Append(rr, nrr);
    OutResult.DepthM.Append(rz, nrz);
    OutResult.TransmissionLossDB.Append(tl, nrr * nrz);

    if (FreeResultFunc)
        FreeResultFunc(rr, rz, tl);

    return true;
}

// ================= SSP 获取 =================
bool UBellhopBlueprintLibrary::GetSSPFromNC(
    const FString& NcFilePath,
    double LatitudeDeg,
    double LongitudeDeg,
    const FBHNCParamsBP& Params,
    FBellhopSSP& OutSSP,
    FString& OutError)
{
    OutSSP = FBellhopSSP();
    OutError.Empty();

    if (!LoadBellhopDLL())
    {
        OutError = TEXT("Bellhop DLL load failed");
        return false;
    }

    BHNCParams P{};
    P.freq_hz = Params.FreqHz;
    P.desired_sd_m = Params.DesiredSourceDepthM;
    P.rmax_km = Params.RMaxKm;
    P.nrd = Params.NumReceiverDepth;
    P.nrr = Params.NumRanges;
    P.nbeams = Params.NumBeams;
    P.ang1_deg = Params.AngleMinDeg;
    P.ang2_deg = Params.AngleMaxDeg;
    P.dz_step_m = Params.DzStepM;
    P.box_margin_m = Params.BoxMarginM;
    P.box_r_km = Params.BoxRKm;
    P.time_index = Params.TimeIndex;

    int npts = 0;
    double* z_m = nullptr;
    double* c_mps = nullptr;
    char ErrMsg[1024] = { 0 };

    int Ret = GetSSPFunc(
        TCHAR_TO_UTF8(*NcFilePath),
        LatitudeDeg,
        LongitudeDeg,
        &P,
        &npts,
        &z_m,
        &c_mps,
        ErrMsg,
        1024
    );

    if (Ret != 0)
    {
        OutError = UTF8_TO_TCHAR(ErrMsg);
        return false;
    }

    OutSSP.NumPoints = npts;
    OutSSP.DepthM.Append(z_m, npts);
    OutSSP.SoundSpeedMPS.Append(c_mps, npts);

    if (FreeSSPFunc)
        FreeSSPFunc(z_m, c_mps);

    return true;
}

// ================= TL 查询 =================
bool UBellhopBlueprintLibrary::GetTransmissionLossAt(
    const FBellhopResult& Result, int32 RangeIndex, int32 DepthIndex, float& OutTL)
{
    if (RangeIndex < 0 || DepthIndex < 0 ||
        RangeIndex >= Result.NumRanges || DepthIndex >= Result.NumDepths)
        return false;

    int32 Index = DepthIndex * Result.NumRanges + RangeIndex;
    OutTL = Result.TransmissionLossDB[Index];
    return true;
}

// ================= 噪声频谱计算 (结构体封装版) =================
void UBellhopBlueprintLibrary::NoiseComputeSpectrumBP(
    const FBNoiseParamsBP& Params,
    TArray<double>& freq_hz,
    TArray<double>& NL_env_db,
    TArray<double>& NL_plat_bb_db,
    TArray<double>& NL_tow_db,
    TArray<double>& NL_tot_db,
    TArray<double>& NL_plat_tones_db,
    FString& ErrorMessage
)
{
    if (!NoiseComputeSpectrumFunc)
    {
        ErrorMessage = TEXT("Noise DLL function not loaded");
        return;
    }

    freq_hz.SetNum(Params.n);
    NL_env_db.SetNum(Params.n);
    NL_plat_bb_db.SetNum(Params.n);
    NL_tow_db.SetNum(Params.n);
    NL_tot_db.SetNum(Params.n);
    NL_plat_tones_db.SetNum(Params.n);

    char errMsg[1024] = { 0 };



    UE_LOG(LogTemp, Log, TEXT("Bellhop Params"));

    UE_LOG(LogTemp, Log, TEXT("Bellhop Params entered"));
    UE_LOG(LogTemp, Log, TEXT("wind = %f"), Params.wind);

    int result = NoiseComputeSpectrumFunc(
        Params.fMin, Params.fMax, Params.n,
        Params.wind, Params.ship,
        Params.vPlat, Params.vTow,
        freq_hz.GetData(),
        NL_env_db.GetData(),
        NL_plat_bb_db.GetData(),
        NL_tow_db.GetData(),
        NL_tot_db.GetData(),
        NL_plat_tones_db.GetData(),
        errMsg, sizeof(errMsg)
    );

    if (result != 0)
    {
        ErrorMessage = UTF8_TO_TCHAR(errMsg);
    }
    else
    {
        ErrorMessage.Empty();
    }
}

// ================= 噪声频带积分 =================
void UBellhopBlueprintLibrary::NoiseIntegrateBand(
    const TArray<double>& freq_hz,
    const TArray<double>& NL_db,
    double fLow, double fHigh,
    double& outBandLevel_db,
    FString& ErrorMessage
)
{
    if (!NoiseIntegrateBandFunc)
    {
        ErrorMessage = TEXT("Noise DLL function not loaded");
        outBandLevel_db = 0.0;
        return;
    }

    char errMsg[1024] = { 0 };

    int result = NoiseIntegrateBandFunc(
        freq_hz.GetData(), NL_db.GetData(), freq_hz.Num(),
        fLow, fHigh,
        &outBandLevel_db,
        errMsg, sizeof(errMsg)
    );

    if (result != 0)
    {
        ErrorMessage = UTF8_TO_TCHAR(errMsg);
    }
    else
    {
        ErrorMessage.Empty();
    }
}
