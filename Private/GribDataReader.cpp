#include "GribDataReader.h"
#include "netcdf.h"
#include "Math/UnrealMathUtility.h"

// 读取 2D 变量 (lat, lon)
static bool Read2D_Double(int ncid, const char* varName, size_t lat, size_t lon, double& OutValue)
{
    int varId;
    if (nc_inq_varid(ncid, varName, &varId) != NC_NOERR)
        return false;

    size_t start[2] = { lat, lon };
    size_t count[2] = { 1, 1 };
    return nc_get_vara_double(ncid, varId, start, count, &OutValue) == NC_NOERR;
}

// 查找最近 lat/lon 索引
static bool GetLatLonIndex(int ncid, double Latitude, double Longitude, size_t& OutLatIndex, size_t& OutLonIndex)
{
    int latVarId, lonVarId;
    if (nc_inq_varid(ncid, "latitude", &latVarId) != NC_NOERR &&
        nc_inq_varid(ncid, "lat", &latVarId) != NC_NOERR)
        return false;

    if (nc_inq_varid(ncid, "longitude", &lonVarId) != NC_NOERR &&
        nc_inq_varid(ncid, "lon", &lonVarId) != NC_NOERR)
        return false;

    int latDimId, lonDimId;
    size_t latLen, lonLen;
    nc_inq_vardimid(ncid, latVarId, &latDimId);
    nc_inq_vardimid(ncid, lonVarId, &lonDimId);
    nc_inq_dimlen(ncid, latDimId, &latLen);
    nc_inq_dimlen(ncid, lonDimId, &lonLen);

    TArray<double> Lats, Lons;
    Lats.SetNum(latLen);
    Lons.SetNum(lonLen);

    nc_get_var_double(ncid, latVarId, Lats.GetData());
    nc_get_var_double(ncid, lonVarId, Lons.GetData());

    OutLatIndex = 0;
    OutLonIndex = 0;

    double MinLat = FMath::Abs(Lats[0] - Latitude);
    double MinLon = FMath::Abs(Lons[0] - Longitude);

    for (size_t i = 1; i < latLen; ++i)
    {
        double d = FMath::Abs(Lats[i] - Latitude);
        if (d < MinLat) { MinLat = d; OutLatIndex = i; }
    }
    for (size_t i = 1; i < lonLen; ++i)
    {
        double d = FMath::Abs(Lons[i] - Longitude);
        if (d < MinLon) { MinLon = d; OutLonIndex = i; }
    }
    return true;
}

// 计算风速和风向
void UGribDataReader::CalculateWindSpeedAndDirection(
    double U, double V,
    double& OutSpeed, double& OutSpeedKts, double& OutDirection)
{
    OutSpeed = FMath::Sqrt(U * U + V * V);
    OutSpeedKts = MpsToKts(OutSpeed);
    OutDirection = FMath::RadiansToDegrees(FMath::Atan2(-U, -V)) + 180.0;

    while (OutDirection < 0.0) OutDirection += 360.0;
    while (OutDirection >= 360.0) OutDirection -= 360.0;
}

// 读取表层数据
void UGribDataReader::ReadSurfaceDataFromGrib(
    const FString& NCFilePath,
    double Latitude,
    double Longitude,
    FMeteoData& OutData,
    FString& OutError)
{
    int ncid;
    if (nc_open(TCHAR_TO_ANSI(*NCFilePath), NC_NOWRITE, &ncid) != NC_NOERR)
    {
        OutError = TEXT("Failed to open NetCDF file");
        return;
    }

    size_t latIndex = 0, lonIndex = 0;
    if (!GetLatLonIndex(ncid, Latitude, Longitude, latIndex, lonIndex))
    {
        OutError = TEXT("Failed to locate lat/lon index");
        nc_close(ncid);
        return;
    }

    double value = 0.0;

    // 温度
    if (Read2D_Double(ncid, "t", latIndex, lonIndex, value) ||
        Read2D_Double(ncid, "t2m", latIndex, lonIndex, value))
    {
        OutData.Temperature = value;
        OutData.TemperatureCelsius = KelvinToCelsius(value);
    }

    // 表面气压
    Read2D_Double(ncid, "sp", latIndex, lonIndex, OutData.SurfacePressure);

    // 海平面气压
    if (!Read2D_Double(ncid, "prmsl", latIndex, lonIndex, OutData.SeaLevelPressure))
        Read2D_Double(ncid, "mslet", latIndex, lonIndex, OutData.SeaLevelPressure);

    // 风
    double U = 0.0, V = 0.0;
    if (Read2D_Double(ncid, "u10", latIndex, lonIndex, U)) OutData.UWind = U;
    else Read2D_Double(ncid, "u", latIndex, lonIndex, U), OutData.UWind = U;

    if (Read2D_Double(ncid, "v10", latIndex, lonIndex, V)) OutData.VWind = V;
    else Read2D_Double(ncid, "v", latIndex, lonIndex, V), OutData.VWind = V;

    CalculateWindSpeedAndDirection(U, V, OutData.WindSpeed, OutData.WindSpeedKts, OutData.WindDirection);

    // 阵风
    if (Read2D_Double(ncid, "gust", latIndex, lonIndex, value))
    {
        OutData.Gust = value;
        OutData.GustKts = MpsToKts(value);
    }

    // 降水率
    Read2D_Double(ncid, "prate", latIndex, lonIndex, OutData.PrecipitationRate);

    // 积雪深度
    Read2D_Double(ncid, "sde", latIndex, lonIndex, OutData.SnowDepth);

    // 云量
    Read2D_Double(ncid, "tcc", latIndex, lonIndex, OutData.TotalCloudCover);
    Read2D_Double(ncid, "lcc", latIndex, lonIndex, OutData.LowCloudCover);
    Read2D_Double(ncid, "mcc", latIndex, lonIndex, OutData.MiddleCloudCover);
    Read2D_Double(ncid, "hcc", latIndex, lonIndex, OutData.HighCloudCover);

    // 能见度
    Read2D_Double(ncid, "vis", latIndex, lonIndex, OutData.Visibility);

    // 相对湿度
    if (!Read2D_Double(ncid, "r", latIndex, lonIndex, OutData.RelativeHumidity))
        Read2D_Double(ncid, "r2", latIndex, lonIndex, OutData.RelativeHumidity);

    nc_close(ncid);
    OutError = TEXT("Success");
}

// 获取 NetCDF 所有变量
TArray<FGribVariableInfo> UGribDataReader::GetGribVariables(const FString& NCFilePath)
{
    TArray<FGribVariableInfo> Variables;
    int ncid;
    if (nc_open(TCHAR_TO_ANSI(*NCFilePath), NC_NOWRITE, &ncid) != NC_NOERR)
        return Variables;

    int numVars;
    nc_inq_nvars(ncid, &numVars);

    for (int varId = 0; varId < numVars; ++varId)
    {
        FGribVariableInfo Info;
        char varName[NC_MAX_NAME + 1];
        nc_inq_varname(ncid, varId, varName);
        Info.ShortName = FString(varName);

        char longName[256] = { 0 };
        if (nc_get_att_text(ncid, varId, "long_name", longName) == NC_NOERR)
            Info.LongName = FString(longName);

        char units[256] = { 0 };
        if (nc_get_att_text(ncid, varId, "units", units) == NC_NOERR)
            Info.Units = FString(units);

        Variables.Add(Info);
    }

    nc_close(ncid);
    return Variables;
}
