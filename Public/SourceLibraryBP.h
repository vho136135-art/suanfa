#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SourceLibraryBP.generated.h"

// 蓝图可调用的声源类型
UENUM(BlueprintType)
enum class ESourceTypeBP : uint8
{
    Submarine    UMETA(DisplayName = "Submarine"),
    SurfaceShip  UMETA(DisplayName = "SurfaceShip"),
    Generic      UMETA(DisplayName = "Generic")
};

// 返回给蓝图的声源信息结构体
USTRUCT(BlueprintType)
struct FSourceInfo
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Source")
    ESourceTypeBP Type;//声源类型

    UPROPERTY(BlueprintReadOnly, Category = "Source")
    double FreqCenterHz;//中心频率

    UPROPERTY(BlueprintReadOnly, Category = "Source")
    double FreqBandwidthHz;//频带宽度

    UPROPERTY(BlueprintReadOnly, Category = "Source")
    double DepthM;//深度

    UPROPERTY(BlueprintReadOnly, Category = "Source")
    double SLMax;//峰值声源级

    UPROPERTY(BlueprintReadOnly, Category = "Source")
    double Ang1Deg;

    UPROPERTY(BlueprintReadOnly, Category = "Source")
    double Ang2Deg;
};

// DLL 输入参数结构体（最小接口声明）
struct SourceParam
{
    const char* type;
    double freq_center;
    double freq_bw;
    double depth_m;
    double SL_max;
};

// DLL 最小声明（不需要头文件）
extern "C" __declspec(dllimport)
int GenerateSourceSpectrum(int n_sources, const SourceParam* params,
    int n_freqs, double* freqs, double* SL,
    double* ang1_deg, double* ang2_deg);

UCLASS()
class PERFORMANCE_FORECAST_API USourceLibraryBP : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:

    // 生成单个声源
    UFUNCTION(BlueprintCallable, Category = "SourceLibrary")
    static FSourceInfo GenerateSingleSourceDynamic(
        ESourceTypeBP Type,
        double FreqCenterHz,
        double FreqBWHz,
        double DepthM,
        double SLMax,
        int NFreqs = 201//频率点数
    );
};
