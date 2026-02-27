#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GribDataReader.generated.h"

// 气象数据结构（只包含表层常用数据）
USTRUCT(BlueprintType)
struct FMeteoData
{
    GENERATED_BODY()

    // 温度
    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Temperature")
    double Temperature = 0.0;  // K

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Temperature")
    double TemperatureCelsius = 0.0;  // °C

    // 气压
    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Pressure")
    double SurfacePressure = 0.0;  // Pa

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Pressure")
    double SeaLevelPressure = 0.0;  // Pa

    // 风
    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Wind")
    double UWind = 0.0;  // m/s

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Wind")
    double VWind = 0.0;  // m/s

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Wind")
    double WindSpeed = 0.0;  // m/s

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Wind")
    double WindSpeedKts = 0.0;  // 节

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Wind")
    double WindDirection = 0.0;  // °

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Wind")
    double Gust = 0.0;  // m/s

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Wind")
    double GustKts = 0.0;  // 节

    // 降水
    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Precipitation")
    double PrecipitationRate = 0.0;  // kg/m²/s

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Precipitation")
    double SnowDepth = 0.0;  // m

    // 云
    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Cloud")
    double TotalCloudCover = 0.0;  // %

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Cloud")
    double LowCloudCover = 0.0;  // %

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Cloud")
    double MiddleCloudCover = 0.0;  // %

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Cloud")
    double HighCloudCover = 0.0;  // %

    // 其他
    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Other")
    double Visibility = 0.0;  // m

    UPROPERTY(BlueprintReadWrite, Category = "Meteo|Other")
    double RelativeHumidity = 0.0;  // %
};

// GRIB 变量信息
USTRUCT(BlueprintType)
struct FGribVariableInfo
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "Grib")
    FString ShortName;

    UPROPERTY(BlueprintReadWrite, Category = "Grib")
    FString LongName;

    UPROPERTY(BlueprintReadWrite, Category = "Grib")
    FString Units;
};

UCLASS()
class PERFORMANCE_FORECAST_API UGribDataReader : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    // 只读取表层数据
    UFUNCTION(BlueprintCallable, Category = "Grib Reader")
    static void ReadSurfaceDataFromGrib(
        const FString& NCFilePath,
        double Latitude,
        double Longitude,
        FMeteoData& OutData,
        FString& OutError
    );

    // 获取 NetCDF 文件中所有变量
    UFUNCTION(BlueprintCallable, Category = "Grib Reader")
    static TArray<FGribVariableInfo> GetGribVariables(const FString& NCFilePath);

private:
    static double MpsToKts(double Mps) { return Mps * 1.94384; }
    static double KelvinToCelsius(double K) { return K - 273.15; }

    static void CalculateWindSpeedAndDirection(
        double U, double V,
        double& OutSpeed, double& OutSpeedKts, double& OutDirection
    );
};
