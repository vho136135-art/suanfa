#include "SourceLibraryBP.h"
#include <vector>
#include <string>
#include <cstring>

FSourceInfo USourceLibraryBP::GenerateSingleSourceDynamic(
    ESourceTypeBP Type,
    double FreqCenterHz,
    double FreqBWHz,
    double DepthM,
    double SLMax,
    int NFreqs
)
{
    FSourceInfo Info;

    // -----------------------------
    // 填充 DLL 参数
    // -----------------------------
    SourceParam param{};
    std::string typeStr;

    switch (Type)
    {
    case ESourceTypeBP::Submarine: typeStr = "submarine"; break;
    case ESourceTypeBP::SurfaceShip: typeStr = "surface_ship"; break;
    default: typeStr = "generic"; break;
    }

    param.type = typeStr.c_str();
    param.freq_center = FreqCenterHz;
    param.freq_bw = FreqBWHz;
    param.depth_m = DepthM;
    param.SL_max = SLMax;

    // -----------------------------
    // 声谱数组和扇区角
    // -----------------------------
    std::vector<double> freqs(NFreqs, 0.0);
    std::vector<double> SL(NFreqs, 0.0);
    double ang1 = 0.0;
    double ang2 = 0.0;

    // 调用 DLL
    int ret = GenerateSourceSpectrum(1, &param, NFreqs, freqs.data(), SL.data(), &ang1, &ang2);
    if (ret != 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("GenerateSourceSpectrum failed!"));
    }

    // -----------------------------
    // 填充返回结构体
    // -----------------------------
    Info.Type = Type;
    Info.FreqCenterHz = FreqCenterHz;
    Info.FreqBandwidthHz = FreqBWHz;
    Info.DepthM = DepthM;
    Info.SLMax = SLMax;
    Info.Ang1Deg = ang1;
    Info.Ang2Deg = ang2;

    return Info;
}
