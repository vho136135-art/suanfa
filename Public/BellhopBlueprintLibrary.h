#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BellhopBlueprintLibrary.generated.h"

/** 传播损失结果 */
USTRUCT(BlueprintType)
struct FBellhopResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "Bellhop")
    TArray<double> RangeKm;

    UPROPERTY(BlueprintReadWrite, Category = "Bellhop")
    TArray<float> DepthM;

    UPROPERTY(BlueprintReadWrite, Category = "Bellhop")
    TArray<float> TransmissionLossDB;

    UPROPERTY(BlueprintReadWrite, Category = "Bellhop")
    int32 NumRanges = 0;

    UPROPERTY(BlueprintReadWrite, Category = "Bellhop")
    int32 NumDepths = 0;
};

/** 蓝图可配置 Bellhop 参数 */
USTRUCT(BlueprintType)
struct FBHNCParamsBP
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bellhop Params")
    double FreqHz = 300.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bellhop Params")
    double DesiredSourceDepthM = 800.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bellhop Params")
    double RMaxKm = 100.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bellhop Params")
    int32 NumReceiverDepth = 501;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bellhop Params")
    int32 NumRanges = 1000;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bellhop Params")
    int32 NumBeams = 200;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bellhop Params")
    double AngleMinDeg = -30.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bellhop Params")
    double AngleMaxDeg = 30.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bellhop Params")
    double DzStepM = 50.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bellhop Params")
    double BoxMarginM = 200.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bellhop Params")
    double BoxRKm = 102.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bellhop Params")
    int32 TimeIndex = 0;
};

/** 声速剖面结构 */
USTRUCT(BlueprintType)
struct FBellhopSSP
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "Bellhop SSP")
    TArray<double> DepthM;

    UPROPERTY(BlueprintReadWrite, Category = "Bellhop SSP")
    TArray<double> SoundSpeedMPS;

    UPROPERTY(BlueprintReadWrite, Category = "Bellhop SSP")
    int32 NumPoints = 0;
};

/** 噪声参数封装结构 */
USTRUCT(BlueprintType)
struct FBNoiseParamsBP
{
    GENERATED_BODY()

    //m/s风速
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise Params")
    double wind = 10.0;

    // dB: -10/0/+10   默认0
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise Params")
    double ship = 0.0;

    // kts  船速
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise Params")
    double vPlat = 8.0;

    // kts  拖曳速度
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise Params")
    double vTow = 8.0;


    //噪音频率范围
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise Params")
    double fMin = 1.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise Params")
    double fMax = 300000.0;

    //默认
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Noise Params")
    int32 n = 400;
};

/** Bellhop 蓝图函数库 */
UCLASS()
class PERFORMANCE_FORECAST_API UBellhopBlueprintLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /** Bellhop DLL 检查 */
    UFUNCTION(BlueprintCallable, Category = "Acoustics|Bellhop")
    static bool IsBellhopDLLLoaded();

    /** 计算 Bellhop */
    UFUNCTION(BlueprintCallable, Category = "Acoustics|Bellhop")
    static bool ComputeBellhopFromNC_WithParams(
        const FString& RootPath,
        const FString& NcFilePath,
        double LatitudeDeg,
        double LongitudeDeg,
        const FBHNCParamsBP& Params,
        FBellhopResult& OutResult,
        FString& OutError
    );

    /** 获取声速剖面 */
    UFUNCTION(BlueprintCallable, Category = "Acoustics|Bellhop")
    static bool GetSSPFromNC(
        const FString& NcFilePath,
        double LatitudeDeg,
        double LongitudeDeg,
        const FBHNCParamsBP& Params,
        FBellhopSSP& OutSSP,
        FString& OutError
    );

    /** 噪声计算（改为使用结构体封装参数） */
    UFUNCTION(BlueprintCallable, Category = "Acoustics|Noise")
    static void NoiseComputeSpectrumBP(
        const FBNoiseParamsBP& Params,
        TArray<double>& freq_hz,
        TArray<double>& NL_env_db,
        TArray<double>& NL_plat_bb_db,
        TArray<double>& NL_tow_db,
        TArray<double>& NL_tot_db,
        TArray<double>& NL_plat_tones_db,
        FString& ErrorMessage
    );

    /** 噪声频带积分 */
    UFUNCTION(BlueprintCallable, Category = "Acoustics|Noise")
    static void NoiseIntegrateBand(
        const TArray<double>& freq_hz,
        const TArray<double>& NL_db,
        double fLow, double fHigh,
        double& outBandLevel_db,
        FString& ErrorMessage
    );

    /** 获取特定点传输损失 */
    UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Acoustics|Bellhop")
    static bool GetTransmissionLossAt(
        const FBellhopResult& Result,
        int32 RangeIndex,
        int32 DepthIndex,
        float& OutTL
    );

    /** 卸载 DLL */
    UFUNCTION(BlueprintCallable, Category = "Acoustics|Bellhop")
    static void UnloadBellhopDLL();

private:
    static void* BellhopDLLHandle;

    struct BHNCParams
    {
        double freq_hz;
        double desired_sd_m;
        double rmax_km;
        int nrd;
        int nrr;
        int nbeams;
        double ang1_deg;
        double ang2_deg;
        double dz_step_m;
        double box_margin_m;
        double box_r_km;
        int time_index;
    };

    typedef int (*FuncBellhopComputeFromNC)(
        const char* root,
        const char* nc_path_utf8,
        double lat_deg,
        double lon_deg,
        const BHNCParams* p,
        int* nrr, int* nrz,
        double** rr_km,
        float** rz_m,
        float** tl_db,
        int* nssp,
        double** ssp_z_m,
        double** ssp_c_mps,
        char* errMsgUtf8,
        int errMsgCap
        );

    typedef int (*FuncBellhopGetSSPFromNC)(
        const char* nc_path_utf8,
        double lat_deg,
        double lon_deg,
        const BHNCParams* p,
        int* npts,
        double** z_m,
        double** c_mps,
        char* errMsgUtf8,
        int errMsgCap
        );

    typedef void (*FuncBellhopFreeResult)(
        double* rr_km,
        float* rz_m,
        float* tl_db
        );

    typedef void (*FuncBellhopFreeSSP)(
        double* z_m,
        double* c_mps
        );

    static FuncBellhopComputeFromNC ComputeFromNCFunc;
    static FuncBellhopGetSSPFromNC GetSSPFunc;
    static FuncBellhopFreeResult FreeResultFunc;
    static FuncBellhopFreeSSP FreeSSPFunc;

    static bool LoadBellhopDLL();
    static bool LoadFunctionPointers();

    typedef int (*FuncNoiseComputeSpectrum)(
        double fMin, double fMax, int nPoints,
        double windSpeed_ms, double shippingLevel_db,
        double platformSpeed_kts, double towSpeed_kts,
        double* freq_hz,
        double* NL_env_db,
        double* NL_plat_bb_db,
        double* NL_tow_db,
        double* NL_tot_db,
        double* NL_plat_tones_db,
        char* errMsgUtf8, int errCap
        );

    typedef int (*FuncNoiseIntegrateBand)(
        const double* freq_hz, const double* NL_db, int nPoints,
        double fLow, double fHigh,
        double* outBandLevel_db,
        char* errMsgUtf8, int errCap
        );

    static FuncNoiseComputeSpectrum NoiseComputeSpectrumFunc;
    static FuncNoiseIntegrateBand NoiseIntegrateBandFunc;
};
