#include "NetCDFBPLibrary.h"
#include "Misc/Paths.h"

extern "C"
{
#include "netcdf.h"
}

static int FindNearestIndex(const TArray<float>& Array, float Value)
{
    int BestIndex = 0;
    float BestDist = FMath::Abs(Array[0] - Value);

    for (int i = 1; i < Array.Num(); ++i)
    {
        float Dist = FMath::Abs(Array[i] - Value);
        if (Dist < BestDist)
        {
            BestDist = Dist;
            BestIndex = i;
        }
    }
    return BestIndex;
}

bool UNetCDFBPLibrary::GetEnvironmentData(
    const FString& NCFilePath,
    float Latitude,
    float Longitude,
    FEnvironmentData& OutData)
{
    int ncid = -1;
    int latVarId = -1, lonVarId = -1;
    int mlotst_id = -1, so_id = -1, ugo_id = -1, vgo_id = -1, zo_id = -1;

    int Ret = nc_open(TCHAR_TO_ANSI(*NCFilePath), NC_NOWRITE, &ncid);
    if (Ret != NC_NOERR)
    {
        UE_LOG(LogTemp, Error, TEXT("NetCDF open failed: %s"), ANSI_TO_TCHAR(nc_strerror(Ret)));
        return false;
    }

    // 注意：lat / lon 通常是变量不是维度
    nc_inq_varid(ncid, "lat", &latVarId);
    nc_inq_varid(ncid, "lon", &lonVarId);

    nc_inq_varid(ncid, "mlotst", &mlotst_id);
    nc_inq_varid(ncid, "so", &so_id);
    nc_inq_varid(ncid, "ugo", &ugo_id);
    nc_inq_varid(ncid, "vgo", &vgo_id);
    nc_inq_varid(ncid, "zo", &zo_id);

    // 读取 lat / lon 数组
    int LatDimId, LonDimId;
    size_t LatLen = 0, LonLen = 0;

    nc_inq_dimid(ncid, "lat", &LatDimId);
    nc_inq_dimlen(ncid, LatDimId, &LatLen);
    nc_inq_dimid(ncid, "lon", &LonDimId);
    nc_inq_dimlen(ncid, LonDimId, &LonLen);

    TArray<float> LatArr, LonArr;
    LatArr.SetNum(LatLen);
    LonArr.SetNum(LonLen);

    nc_get_var_float(ncid, latVarId, LatArr.GetData());
    nc_get_var_float(ncid, lonVarId, LonArr.GetData());

    int LatIndex = FindNearestIndex(LatArr, Latitude);
    int LonIndex = FindNearestIndex(LonArr, Longitude);

    size_t Start[2] = { (size_t)LatIndex, (size_t)LonIndex };
    size_t Count[2] = { 1, 1 };

    nc_get_vara_float(ncid, mlotst_id, Start, Count, &OutData.MLotst);
    nc_get_vara_float(ncid, so_id, Start, Count, &OutData.So);
    nc_get_vara_float(ncid, ugo_id, Start, Count, &OutData.Ugo);
    nc_get_vara_float(ncid, vgo_id, Start, Count, &OutData.Vgo);
    nc_get_vara_float(ncid, zo_id, Start, Count, &OutData.Zo);

    // 计算合成流速大小
    OutData.CurrentSpeed = FMath::Sqrt(OutData.Ugo * OutData.Ugo + OutData.Vgo * OutData.Vgo);

    // 计算流向角（0=正北，顺时针）
    float AngleRad = FMath::Atan2(OutData.Ugo, OutData.Vgo);
    OutData.CurrentDirectionDeg = FMath::RadiansToDegrees(AngleRad);
    if (OutData.CurrentDirectionDeg < 0)
        OutData.CurrentDirectionDeg += 360.0f;

    nc_close(ncid);
    return true;
}
