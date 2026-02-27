#include "OceanDataReader.h"
#include "netcdf.h"
#include "Math/UnrealMathUtility.h"

// 读取 4D int16 + scale_factor/add_offset
static bool Read4D_Int16_WithScale(int ncid, int varid, size_t t, size_t z, size_t lat, size_t lon, double& OutValue)
{
    size_t start[4] = { t, z, lat, lon };
    size_t count[4] = { 1, 1, 1, 1 };

    short RawValue = 0;
    if (nc_get_vara_short(ncid, varid, start, count, &RawValue) != NC_NOERR)
        return false;

    double scale = 1.0, offset = 0.0;
    nc_get_att_double(ncid, varid, "scale_factor", &scale);
    nc_get_att_double(ncid, varid, "add_offset", &offset);

    OutValue = RawValue * scale + offset;
    return true;
}

// 读取 3D double
static bool Read3D_Double(int ncid, int varid, size_t t, size_t lat, size_t lon, double& OutValue)
{
    size_t start[3] = { t, lat, lon };
    size_t count[3] = { 1, 1, 1 };
    return nc_get_vara_double(ncid, varid, start, count, &OutValue) == NC_NOERR;
}

// 查找最近 lat/lon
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

// ------------------- 接口 -------------------
void UOceanDataReader::ReadOceanDataFromNC(
    const FString& NCFilePath,
    double Latitude,
    double Longitude,
    FOceanData& OutData,
    FString& OutError)
{
    ReadOceanDataFromNC_AtTD(NCFilePath, Latitude, Longitude, 0, 0, OutData, OutError);
}

void UOceanDataReader::ReadOceanDataFromNC_AtTD(
    const FString& NCFilePath,
    double Latitude,
    double Longitude,
    int32 TimeIndex,
    int32 DepthIndex,
    FOceanData& OutData,
    FString& OutError)
{
    int ncid;
    if (nc_open(TCHAR_TO_ANSI(*NCFilePath), NC_NOWRITE, &ncid) != NC_NOERR)
    {
        OutError = TEXT("Failed to open nc file");
        return;
    }

    size_t latIndex = 0, lonIndex = 0;
    if (!GetLatLonIndex(ncid, Latitude, Longitude, latIndex, lonIndex))
    {
        OutError = TEXT("Failed to locate lat/lon index");
        nc_close(ncid);
        return;
    }

    int to_id, so_id, ugo_id, vgo_id, zo_id, mlotst_id;
    nc_inq_varid(ncid, "to", &to_id);
    nc_inq_varid(ncid, "so", &so_id);
    nc_inq_varid(ncid, "ugo", &ugo_id);
    nc_inq_varid(ncid, "vgo", &vgo_id);
    nc_inq_varid(ncid, "zo", &zo_id);
    nc_inq_varid(ncid, "mlotst", &mlotst_id);

    size_t t = FMath::Max(0, TimeIndex);
    size_t z = FMath::Max(0, DepthIndex);

    // --------------- 读取 m/s 数据 ---------------
    Read4D_Int16_WithScale(ncid, to_id, t, z, latIndex, lonIndex, OutData.To);
    Read4D_Int16_WithScale(ncid, so_id, t, z, latIndex, lonIndex, OutData.So);
    Read4D_Int16_WithScale(ncid, ugo_id, t, z, latIndex, lonIndex, OutData.Ugo);
    Read4D_Int16_WithScale(ncid, vgo_id, t, z, latIndex, lonIndex, OutData.Vgo);
    Read4D_Int16_WithScale(ncid, zo_id, t, z, latIndex, lonIndex, OutData.Zo);
    Read3D_Double(ncid, mlotst_id, t, latIndex, lonIndex, OutData.MLotst);

    // --------------- 计算总流速和方向 ---------------
    double U = OutData.Ugo;
    double V = OutData.Vgo;

    double SpeedMps = FMath::Sqrt(U * U + V * V);
    double DirectionRad = FMath::Atan2(V, U); // 正东=0°,逆时针

    OutData.SpeedMps = SpeedMps;
    OutData.SpeedKts = MpsToKts(SpeedMps);
    OutData.UgoKts = MpsToKts(U);
    OutData.VgoKts = MpsToKts(V);
    OutData.DirectionDeg = FMath::RadiansToDegrees(DirectionRad);

    nc_close(ncid);
}
