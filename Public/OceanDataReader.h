#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "OceanDataReader.generated.h"

USTRUCT(BlueprintType)
struct FOceanData
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Ocean")
    double To = 0.0;     // 温度

    UPROPERTY(BlueprintReadOnly, Category = "Ocean")
    double So = 0.0;     // 盐度

    UPROPERTY(BlueprintReadOnly, Category = "Ocean")
    double Ugo = 0.0;    // 东向流速 (m/s)

    UPROPERTY(BlueprintReadOnly, Category = "Ocean")
    double Vgo = 0.0;    // 北向流速 (m/s)

    UPROPERTY(BlueprintReadOnly, Category = "Ocean")
    double Zo = 0.0;     // 海表高度

    UPROPERTY(BlueprintReadOnly, Category = "Ocean")
    double MLotst = 0.0; // 混合层深度

    // ----------------- 新增 Kts -----------------
    UPROPERTY(BlueprintReadOnly, Category = "Ocean")
    double UgoKts = 0.0;

    UPROPERTY(BlueprintReadOnly, Category = "Ocean")
    double VgoKts = 0.0;

    UPROPERTY(BlueprintReadOnly, Category = "Ocean")
    double SpeedMps = 0.0;   // 流速大小 m/s

    UPROPERTY(BlueprintReadOnly, Category = "Ocean")
    double SpeedKts = 0.0;   // 流速大小 kts

    UPROPERTY(BlueprintReadOnly, Category = "Ocean")
    double DirectionDeg = 0.0; // 流向角度
};

UCLASS()
class PERFORMANCE_FORECAST_API UOceanDataReader : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:

    UFUNCTION(BlueprintCallable, Category = "Ocean")
    static void ReadOceanDataFromNC(
        const FString& NCFilePath,
        double Latitude,
        double Longitude,
        FOceanData& OutData,
        FString& OutError
    );

    UFUNCTION(BlueprintCallable, Category = "Ocean")
    static void ReadOceanDataFromNC_AtTD(
        const FString& NCFilePath,
        double Latitude,
        double Longitude,
        int32 TimeIndex,
        int32 DepthIndex,
        FOceanData& OutData,
        FString& OutError
    );

private:

    static double MpsToKts(double speed_mps)
    {
        return speed_mps / 0.514444;
    }
};
