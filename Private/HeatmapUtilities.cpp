// HeatmapUtilities.cpp

#include "HeatmapUtilities.h"
#include "BellhopBlueprintLibrary.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "RenderUtils.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Engine/Canvas.h"
#include "Engine/TextureRenderTarget2D.h"

// ============================================================================
// 核心函数实现
// ============================================================================
static const uint8 Font5x7[128][7] = {
    // 0-31 控制字符，填充空
    {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0},
    {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0},
    {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0},
    {0}, {0},
    // 32 ' ' 空格
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    // 33-39
    {0}, {0}, {0}, {0}, {0}, {0}, {0},
    // 40 '('
    {0x02, 0x04, 0x04, 0x04, 0x04, 0x04, 0x02},
    // 41 ')'
    {0x04, 0x02, 0x02, 0x02, 0x02, 0x02, 0x04},
    // 42-44
    {0}, {0}, {0},
    // 45 '-'
    {0x00, 0x00, 0x00, 0x0E, 0x00, 0x00, 0x00},
    // 46 '.'
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02},
    // 47
    {0},
    // 48 '0'
    {0x06, 0x09, 0x09, 0x09, 0x09, 0x09, 0x06},
    // 49 '1'
    {0x02, 0x06, 0x02, 0x02, 0x02, 0x02, 0x07},
    // 50 '2'
    {0x06, 0x09, 0x01, 0x02, 0x04, 0x08, 0x0F},
    // 51 '3'
    {0x06, 0x09, 0x01, 0x06, 0x01, 0x09, 0x06},
    // 52 '4'
    {0x01, 0x03, 0x05, 0x09, 0x0F, 0x01, 0x01},
    // 53 '5'
    {0x0F, 0x08, 0x0E, 0x01, 0x01, 0x09, 0x06},
    // 54 '6'
    {0x06, 0x08, 0x08, 0x0E, 0x09, 0x09, 0x06},
    // 55 '7'
    {0x0F, 0x01, 0x01, 0x02, 0x04, 0x04, 0x04},
    // 56 '8'
    {0x06, 0x09, 0x09, 0x06, 0x09, 0x09, 0x06},
    // 57 '9'
    {0x06, 0x09, 0x09, 0x07, 0x01, 0x01, 0x06},
    // 58-64
    {0}, {0}, {0}, {0}, {0}, {0}, {0},
    // 65 'A'
    {0x06, 0x09, 0x09, 0x0F, 0x09, 0x09, 0x09},
    // 66 'B'
    {0x0E, 0x09, 0x09, 0x0E, 0x09, 0x09, 0x0E},
    // 67 'C'
    {0x06, 0x09, 0x08, 0x08, 0x08, 0x09, 0x06},
    // 68 'D'
    {0x0E, 0x09, 0x09, 0x09, 0x09, 0x09, 0x0E},
    // 69 'E'
    {0x0F, 0x08, 0x08, 0x0E, 0x08, 0x08, 0x0F},
    // 70 'F'
    {0x0F, 0x08, 0x08, 0x0E, 0x08, 0x08, 0x08},
    // 71 'G'
    {0x06, 0x09, 0x08, 0x0B, 0x09, 0x09, 0x06},
    // 72 'H'
    {0x09, 0x09, 0x09, 0x0F, 0x09, 0x09, 0x09},
    // 73 'I'
    {0x07, 0x02, 0x02, 0x02, 0x02, 0x02, 0x07},
    // 74 'J'
    {0x03, 0x01, 0x01, 0x01, 0x01, 0x09, 0x06},
    // 75 'K'
    {0x09, 0x0A, 0x0C, 0x08, 0x0C, 0x0A, 0x09},
    // 76 'L'
    {0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0F},
    // 77 'M'
    {0x09, 0x0F, 0x0F, 0x09, 0x09, 0x09, 0x09},
    // 78 'N'
    {0x09, 0x0D, 0x0D, 0x0B, 0x0B, 0x09, 0x09},
    // 79 'O'
    {0x06, 0x09, 0x09, 0x09, 0x09, 0x09, 0x06},
    // 80 'P'
    {0x0E, 0x09, 0x09, 0x0E, 0x08, 0x08, 0x08},
    // 81 'Q'
    {0x06, 0x09, 0x09, 0x09, 0x0B, 0x0A, 0x05},
    // 82 'R'
    {0x0E, 0x09, 0x09, 0x0E, 0x0A, 0x09, 0x09},
    // 83 'S'
    {0x06, 0x09, 0x08, 0x06, 0x01, 0x09, 0x06},
    // 84 'T'
    {0x0F, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02},
    // 85 'U'
    {0x09, 0x09, 0x09, 0x09, 0x09, 0x09, 0x06},
    // 86 'V'
    {0x09, 0x09, 0x09, 0x09, 0x09, 0x06, 0x02},
    // 87 'W'
    {0x09, 0x09, 0x09, 0x09, 0x0F, 0x0F, 0x09},
    // 88 'X'
    {0x09, 0x09, 0x06, 0x02, 0x06, 0x09, 0x09},
    // 89 'Y'
    {0x09, 0x09, 0x06, 0x02, 0x02, 0x02, 0x02},
    // 90 'Z'
    {0x0F, 0x01, 0x02, 0x02, 0x04, 0x08, 0x0F},
    // 91-96
    {0}, {0}, {0}, {0}, {0}, {0},
    // 97 'a'
    {0x00, 0x00, 0x06, 0x01, 0x07, 0x09, 0x07},
    // 98 'b'
    {0x08, 0x08, 0x0E, 0x09, 0x09, 0x09, 0x0E},
    // 99 'c'
    {0x00, 0x00, 0x06, 0x09, 0x08, 0x09, 0x06},
    // 100 'd'
    {0x01, 0x01, 0x07, 0x09, 0x09, 0x09, 0x07},
    // 101 'e'
    {0x00, 0x00, 0x06, 0x09, 0x0F, 0x08, 0x06},
    // 102 'f'
    {0x03, 0x04, 0x04, 0x0E, 0x04, 0x04, 0x04},
    // 103 'g'
    {0x00, 0x00, 0x07, 0x09, 0x07, 0x01, 0x06},
    // 104 'h'
    {0x08, 0x08, 0x0E, 0x09, 0x09, 0x09, 0x09},
    // 105 'i'
    {0x02, 0x00, 0x06, 0x02, 0x02, 0x02, 0x07},
    // 106 'j'
    {0x01, 0x00, 0x03, 0x01, 0x01, 0x09, 0x06},
    // 107 'k'
    {0x08, 0x08, 0x09, 0x0A, 0x0C, 0x0A, 0x09},
    // 108 'l'
    {0x06, 0x02, 0x02, 0x02, 0x02, 0x02, 0x07},
    // 109 'm'
    {0x00, 0x00, 0x0D, 0x0F, 0x0B, 0x09, 0x09},
    // 110 'n'
    {0x00, 0x00, 0x0E, 0x09, 0x09, 0x09, 0x09},
    // 111 'o'
    {0x00, 0x00, 0x06, 0x09, 0x09, 0x09, 0x06},
    // 112 'p'
    {0x00, 0x00, 0x0E, 0x09, 0x0E, 0x08, 0x08},
    // 113 'q'
    {0x00, 0x00, 0x07, 0x09, 0x07, 0x01, 0x01},
    // 114 'r'
    {0x00, 0x00, 0x0B, 0x0C, 0x08, 0x08, 0x08},
    // 115 's'
    {0x00, 0x00, 0x06, 0x08, 0x06, 0x01, 0x0E},
    // 116 't'
    {0x04, 0x04, 0x0E, 0x04, 0x04, 0x04, 0x03},
    // 117 'u'
    {0x00, 0x00, 0x09, 0x09, 0x09, 0x09, 0x07},
    // 118 'v'
    {0x00, 0x00, 0x09, 0x09, 0x09, 0x06, 0x02},
    // 119 'w'
    {0x00, 0x00, 0x09, 0x09, 0x0B, 0x0F, 0x09},
    // 120 'x'
    {0x00, 0x00, 0x09, 0x06, 0x02, 0x06, 0x09},
    // 121 'y'
    {0x00, 0x00, 0x09, 0x09, 0x07, 0x01, 0x06},
    // 122 'z'
    {0x00, 0x00, 0x0F, 0x02, 0x04, 0x08, 0x0F},
};


UTexture2D* UHeatmapUtilities::CreateHeatmapTextureFast(
    const TArray<float>& Data,
    int32 Width,
    int32 Height,
    const FHeatmapConfig& Config)
{
    // 验证输入
    if (Width <= 0 || Height <= 0 || Data.Num() != Width * Height)
    {
        UE_LOG(LogTemp, Error, TEXT("Invalid heatmap parameters: %dx%d, data size: %d"),
            Width, Height, Data.Num());
        return nullptr;
    }

    // 计算数据范围
    float MinValue = Config.MinValue;
    float MaxValue = Config.MaxValue;
    if (Config.bAutoCalculateRange)
    {
        CalculateDataRange(Data, MinValue, MaxValue);
        UE_LOG(LogTemp, Log, TEXT("Auto calculated range: %.2f to %.2f"), MinValue, MaxValue);
    }

    // 创建纹理
    UTexture2D* Texture = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8);
    if (!Texture)
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to create texture"));
        return nullptr;
    }

    // 设置纹理参数
    Texture->CompressionSettings = TextureCompressionSettings::TC_Default;
    Texture->SRGB = false;
    Texture->Filter = TextureFilter::TF_Bilinear;
    Texture->AddressX = TextureAddress::TA_Clamp;
    Texture->AddressY = TextureAddress::TA_Clamp;

    // 锁定纹理进行写入
    FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
    void* TextureData = Mip.BulkData.Lock(LOCK_READ_WRITE);
    uint8* Pixels = static_cast<uint8*>(TextureData);

    // 高性能：直接写入像素
    const int32 TotalPixels = Width * Height;

    for (int32 i = 0; i < TotalPixels; ++i)
    {
        float Value = Data[i];

        FColor PixelColor;

        if (!FMath::IsFinite(Value))
        {
            PixelColor = Config.InvalidValueColor.ToFColor(false);
        }
        else
        {
            float Normalized = NormalizeValue(Value, MinValue, MaxValue, Config.bUseLogScale);
            if (Config.bInvertColors) Normalized = 1.0f - Normalized;

            FLinearColor LinearColor = GetColorForScheme(
                Normalized, Config.ColorScheme,
                Config.CustomColorStart, Config.CustomColorEnd
            );

            PixelColor = LinearColor.ToFColor(false);
        }

        // 计算实际像素位置（考虑翻转）
        int32 X = i % Width;
        int32 Y = i / Width;

        if (Config.bFlipHorizontal) X = Width - 1 - X;
        if (Config.bFlipVertical) Y = Height - 1 - Y;

        int32 PixelIndex = (Y * Width + X) * 4;

        // BGRA 格式
        Pixels[PixelIndex + 0] = PixelColor.B;
        Pixels[PixelIndex + 1] = PixelColor.G;
        Pixels[PixelIndex + 2] = PixelColor.R;
        Pixels[PixelIndex + 3] = PixelColor.A;
    }

    Mip.BulkData.Unlock();
    Texture->UpdateResource();

    UE_LOG(LogTemp, Log, TEXT("Created heatmap texture: %dx%d"), Width, Height);

    return Texture;
}

bool UHeatmapUtilities::UpdateHeatmapTexture(
    UTexture2D* Texture,
    const TArray<float>& Data,
    int32 Width,
    int32 Height,
    const FHeatmapConfig& Config)
{
    if (!Texture || Data.Num() != Width * Height)
    {
        return false;
    }

    float MinValue = Config.MinValue;
    float MaxValue = Config.MaxValue;
    if (Config.bAutoCalculateRange)
    {
        CalculateDataRange(Data, MinValue, MaxValue);
    }

    FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
    void* TextureData = Mip.BulkData.Lock(LOCK_READ_WRITE);
    uint8* Pixels = static_cast<uint8*>(TextureData);

    const int32 TotalPixels = Width * Height;

    for (int32 i = 0; i < TotalPixels; ++i)
    {
        float Value = Data[i];

        FColor PixelColor;

        if (!FMath::IsFinite(Value))
        {
            PixelColor = Config.InvalidValueColor.ToFColor(false);
        }
        else
        {
            float Normalized = NormalizeValue(Value, MinValue, MaxValue, Config.bUseLogScale);
            if (Config.bInvertColors) Normalized = 1.0f - Normalized;

            FLinearColor LinearColor = GetColorForScheme(
                Normalized, Config.ColorScheme,
                Config.CustomColorStart, Config.CustomColorEnd
            );

            PixelColor = LinearColor.ToFColor(false);
        }

        int32 X = i % Width;
        int32 Y = i / Width;
        if (Config.bFlipHorizontal) X = Width - 1 - X;
        if (Config.bFlipVertical) Y = Height - 1 - Y;

        int32 PixelIndex = (Y * Width + X) * 4;

        Pixels[PixelIndex + 0] = PixelColor.B;
        Pixels[PixelIndex + 1] = PixelColor.G;
        Pixels[PixelIndex + 2] = PixelColor.R;
        Pixels[PixelIndex + 3] = PixelColor.A;
    }

    Mip.BulkData.Unlock();
    Texture->UpdateResource();

    return true;
}

// ============================================================================
// Bellhop 专用函数
// ============================================================================

UTexture2D* UHeatmapUtilities::CreateBellhopHeatmap(
    const FBellhopResult& Result,
    float MinTL,
    float MaxTL,
    EHeatmapColorScheme ColorScheme)
{
    const int32 NumRanges = Result.NumRanges;  // 水平方向（X轴）
    const int32 NumDepths = Result.NumDepths;  // 垂直方向（Y轴）

    UE_LOG(LogTemp, Warning, TEXT("NumRanges: %d, NumDepths: %d, DataSize: %d"),
        NumRanges, NumDepths, Result.TransmissionLossDB.Num());

    // 计算数据范围
    float DataMin = FLT_MAX, DataMax = -FLT_MAX;
    for (float V : Result.TransmissionLossDB)
    {
        if (FMath::IsFinite(V))
        {
            DataMin = FMath::Min(DataMin, V);
            DataMax = FMath::Max(DataMax, V);
        }
    }
    UE_LOG(LogTemp, Warning, TEXT("TL range: %.2f to %.2f dB"), DataMin, DataMax);

    // ========== 关键：Bellhop 数据布局是 [depth][range] ==========
    // 即 data[id * nr + ir]，深度优先存储
    // 这意味着数据已经是正确的纹理布局，不需要重排！

    // 直接使用原始数据，但要确认维度
    // 纹理宽度 = NumRanges（水平，距离）
    // 纹理高度 = NumDepths（垂直，深度）

    TArray<float> TextureData;
    TextureData.SetNumUninitialized(NumRanges * NumDepths);

    // Bellhop 实际布局测试：尝试 [depth * numRanges + range]
    for (int32 DepthIdx = 0; DepthIdx < NumDepths; ++DepthIdx)
    {
        for (int32 RangeIdx = 0; RangeIdx < NumRanges; ++RangeIdx)
        {
            // 尝试不同的源索引方式
            // 方式A: depth-major (Fortran风格)
            int32 SrcIndex = DepthIdx * NumRanges + RangeIdx;

            // 目标索引：正常的行优先
            int32 DstIndex = DepthIdx * NumRanges + RangeIdx;

            if (SrcIndex < Result.TransmissionLossDB.Num())
            {
                TextureData[DstIndex] = Result.TransmissionLossDB[SrcIndex];
            }
        }
    }

    // 配置
    FHeatmapConfig Config;
    Config.ColorScheme = EHeatmapColorScheme::Jet;
    Config.bAutoCalculateRange = false;
    Config.MinValue = (MinTL != 0.0f || MaxTL != 0.0f) ? MinTL : DataMin;
    Config.MaxValue = (MinTL != 0.0f || MaxTL != 0.0f) ? MaxTL : DataMax;
    Config.bInvertColors = false;
    Config.bFlipVertical = false;
    Config.bFlipHorizontal = false;

    // 宽度=距离，高度=深度
    return CreateHeatmapTextureFast(TextureData, NumRanges, NumDepths, Config);
}



UTexture2D* UHeatmapUtilities::CreateBellhopHeatmapWithAxes(
    const FBellhopResult& Result,
    float MinTL,
    float MaxTL,
    EHeatmapColorScheme ColorScheme,
    int32 TextureWidth,
    int32 TextureHeight)
{
    if (Result.NumRanges <= 0 || Result.NumDepths <= 0)
    {
        return nullptr;
    }

    // ============ 布局参数 ============
    const float LeftMargin = 70.0f;
    const float BottomMargin = 55.0f;
    const float TopMargin = 35.0f;
    const float RightMargin = 95.0f;
    const float ColorBarWidth = 20.0f;
    const float ColorBarGap = 12.0f;

    const float HeatmapLeft = LeftMargin;
    const float HeatmapTop = TopMargin;
    const float HeatmapRight = TextureWidth - RightMargin;
    const float HeatmapBottom = TextureHeight - BottomMargin;
    const float HeatmapWidth = HeatmapRight - HeatmapLeft;
    const float HeatmapHeight = HeatmapBottom - HeatmapTop;

    const float ColorBarLeft = HeatmapRight + ColorBarGap;
    const float ColorBarRight = ColorBarLeft + ColorBarWidth;

    // 计算数据范围
    float DataMin = FLT_MAX, DataMax = -FLT_MAX;
    for (float V : Result.TransmissionLossDB)
    {
        if (FMath::IsFinite(V))
        {
            DataMin = FMath::Min(DataMin, V);
            DataMax = FMath::Max(DataMax, V);
        }
    }

    if (MinTL != 0.0f || MaxTL != 0.0f)
    {
        DataMin = MinTL;
        DataMax = MaxTL;
    }

    // 坐标范围
    float RangeMin = Result.RangeKm.Num() > 0 ? Result.RangeKm[0] : 0.0f;
    float RangeMax = Result.RangeKm.Num() > 0 ? Result.RangeKm[Result.RangeKm.Num() - 1] : Result.NumRanges;
    float DepthMin = Result.DepthM.Num() > 0 ? Result.DepthM[0] : 0.0f;
    float DepthMax = Result.DepthM.Num() > 0 ? Result.DepthM[Result.DepthM.Num() - 1] : Result.NumDepths;

    // ============ 创建纹理 ============
    UTexture2D* Texture = UTexture2D::CreateTransient(TextureWidth, TextureHeight, PF_B8G8R8A8);
    if (!Texture)
    {
        return nullptr;
    }

    Texture->CompressionSettings = TextureCompressionSettings::TC_VectorDisplacementmap;
    Texture->SRGB = false;
    Texture->Filter = TextureFilter::TF_Bilinear;
    Texture->AddressX = TextureAddress::TA_Clamp;
    Texture->AddressY = TextureAddress::TA_Clamp;

    FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
    void* TextureData = Mip.BulkData.Lock(LOCK_READ_WRITE);
    uint8* Pixels = static_cast<uint8*>(TextureData);

    const int32 NumRanges = Result.NumRanges;
    const int32 NumDepths = Result.NumDepths;

    // ============ 辅助函数 ============
    auto SetPixel = [&](int32 X, int32 Y, const FColor& Color)
        {
            if (X >= 0 && X < TextureWidth && Y >= 0 && Y < TextureHeight)
            {
                int32 Index = (Y * TextureWidth + X) * 4;
                Pixels[Index + 0] = Color.B;
                Pixels[Index + 1] = Color.G;
                Pixels[Index + 2] = Color.R;
                Pixels[Index + 3] = Color.A;
            }
        };

    auto DrawHLine = [&](int32 X1, int32 X2, int32 Y, const FColor& Color, int32 Thickness = 1)
        {
            for (int32 t = 0; t < Thickness; ++t)
            {
                for (int32 X = X1; X <= X2; ++X)
                {
                    SetPixel(X, Y + t, Color);
                }
            }
        };

    auto DrawVLine = [&](int32 X, int32 Y1, int32 Y2, const FColor& Color, int32 Thickness = 1)
        {
            for (int32 t = 0; t < Thickness; ++t)
            {
                for (int32 Y = Y1; Y <= Y2; ++Y)
                {
                    SetPixel(X + t, Y, Color);
                }
            }
        };

    auto FillRect = [&](int32 X1, int32 Y1, int32 X2, int32 Y2, const FColor& Color)
        {
            for (int32 Y = Y1; Y <= Y2; ++Y)
            {
                for (int32 X = X1; X <= X2; ++X)
                {
                    SetPixel(X, Y, Color);
                }
            }
        };

    const FColor WhiteBG(255, 255, 255, 255);
    const FColor BlackColor(0, 0, 0, 255);

    // ============ 1. 填充白色背景 ============
    for (int32 i = 0; i < TextureWidth * TextureHeight; ++i)
    {
        Pixels[i * 4 + 0] = 255;
        Pixels[i * 4 + 1] = 255;
        Pixels[i * 4 + 2] = 255;
        Pixels[i * 4 + 3] = 255;
    }

    // ============ 2. 绘制热力图 ============
    for (int32 DepthIdx = 0; DepthIdx < NumDepths; ++DepthIdx)
    {
        for (int32 RangeIdx = 0; RangeIdx < NumRanges; ++RangeIdx)
        {
            int32 DataIndex = DepthIdx * NumRanges + RangeIdx;
            if (DataIndex >= Result.TransmissionLossDB.Num()) continue;

            float Value = Result.TransmissionLossDB[DataIndex];
            float Normalized = 0.5f;

            if (FMath::IsFinite(Value))
            {
                Normalized = FMath::Clamp((Value - DataMin) / (DataMax - DataMin), 0.0f, 1.0f);
            }

            FLinearColor LinearColor = GetColorForScheme(Normalized, ColorScheme,
                FLinearColor::Blue, FLinearColor::Red);
            FColor PixelColor = LinearColor.ToFColor(false);

            int32 X1 = static_cast<int32>(HeatmapLeft + (static_cast<float>(RangeIdx) / NumRanges) * HeatmapWidth);
            int32 Y1 = static_cast<int32>(HeatmapTop + (static_cast<float>(DepthIdx) / NumDepths) * HeatmapHeight);
            int32 X2 = static_cast<int32>(HeatmapLeft + (static_cast<float>(RangeIdx + 1) / NumRanges) * HeatmapWidth);
            int32 Y2 = static_cast<int32>(HeatmapTop + (static_cast<float>(DepthIdx + 1) / NumDepths) * HeatmapHeight);

            FillRect(X1, Y1, X2, Y2, PixelColor);
        }
    }

    // ============ 3. 绘制热力图边框 ============
    int32 HLeft = static_cast<int32>(HeatmapLeft);
    int32 HRight = static_cast<int32>(HeatmapRight);
    int32 HTop = static_cast<int32>(HeatmapTop);
    int32 HBottom = static_cast<int32>(HeatmapBottom);

    DrawHLine(HLeft, HRight, HTop, BlackColor, 2);
    DrawHLine(HLeft, HRight, HBottom, BlackColor, 2);
    DrawVLine(HLeft, HTop, HBottom, BlackColor, 2);
    DrawVLine(HRight, HTop, HBottom, BlackColor, 2);

    // ============ 4. 绘制色条 ============
    int32 CBLeft = static_cast<int32>(ColorBarLeft);
    int32 CBRight = static_cast<int32>(ColorBarRight);
    int32 CBTop = HTop;
    int32 CBBottom = HBottom;

    for (int32 Y = CBTop; Y <= CBBottom; ++Y)
    {
        float t = 1.0f - static_cast<float>(Y - CBTop) / (CBBottom - CBTop);
        FLinearColor LinearColor = GetColorForScheme(t, ColorScheme,
            FLinearColor::Blue, FLinearColor::Red);
        FColor StepColor = LinearColor.ToFColor(false);
        DrawHLine(CBLeft, CBRight, Y, StepColor);
    }

    DrawHLine(CBLeft, CBRight, CBTop, BlackColor, 2);
    DrawHLine(CBLeft, CBRight, CBBottom, BlackColor, 2);
    DrawVLine(CBLeft, CBTop, CBBottom, BlackColor, 2);
    DrawVLine(CBRight, CBTop, CBBottom, BlackColor, 2);

    // ============ 5. 绘制刻度线和数值 ============
    const int32 NumXTicks = 5;
    const int32 NumYTicks = 5;
    const int32 NumCBTicks = 6;
    const int32 TickLen = 5;
    const int32 FontScale = 2;

    // ----- X轴刻度 (Range km) -----
    for (int32 i = 0; i <= NumXTicks; ++i)
    {
        float t = static_cast<float>(i) / NumXTicks;
        int32 X = static_cast<int32>(HeatmapLeft + t * HeatmapWidth);
        float Value = RangeMin + t * (RangeMax - RangeMin);

        // 刻度线
        DrawVLine(X, HBottom, HBottom + TickLen, BlackColor, 1);  // 线条细一点
        // 刻度值
        FString Label = FString::Printf(TEXT("%.0f"), Value);
        int32 TextWidth = Label.Len() * 6 * FontScale;
        DrawPixelText(Pixels, TextureWidth, TextureHeight, Label,
            X - TextWidth / 2, HBottom + TickLen + 4, BlackColor, FontScale);
    }

    // X轴标题
    FString XTitle = TEXT("Range (km)");
    int32 XTitleWidth = XTitle.Len() * 6 * FontScale;
    DrawPixelText(Pixels, TextureWidth, TextureHeight, XTitle,
        static_cast<int32>(HeatmapLeft + HeatmapWidth / 2 - XTitleWidth / 2),
        TextureHeight - 25, BlackColor, FontScale);

    // ----- Y轴刻度 (Depth m) -----
    for (int32 i = 0; i <= NumYTicks; ++i)
    {
        float t = static_cast<float>(i) / NumYTicks;
        int32 Y = static_cast<int32>(HeatmapTop + t * HeatmapHeight);
        float Value = DepthMin + t * (DepthMax - DepthMin);

        // 刻度线
        DrawHLine(HLeft - TickLen, HLeft, Y, BlackColor, 2);

        // 刻度值
        FString Label = FString::Printf(TEXT("%.0f"), Value);
        int32 TextWidth = Label.Len() * 6 * FontScale;
        DrawPixelText(Pixels, TextureWidth, TextureHeight, Label,
            HLeft - TickLen - TextWidth - 4, Y - 7 * FontScale / 2, BlackColor, FontScale);
    }

    // Y轴标题
    FString YTitle = TEXT("Depth (m)");
    DrawPixelText(Pixels, TextureWidth, TextureHeight, YTitle,
        5, 10, BlackColor, FontScale);

    // ----- 色条刻度 (TL dB) -----
    for (int32 i = 0; i <= NumCBTicks; ++i)
    {
        float t = static_cast<float>(i) / NumCBTicks;
        int32 Y = static_cast<int32>(CBTop + t * (CBBottom - CBTop));
        float Value = DataMax - t * (DataMax - DataMin);

        // 刻度线
        DrawHLine(CBRight, CBRight + TickLen, Y, BlackColor, 2);

        // 刻度值
        FString Label = FString::Printf(TEXT("%.0f"), Value);
        DrawPixelText(Pixels, TextureWidth, TextureHeight, Label,
            CBRight + TickLen + 4, Y - 7 * FontScale / 2, BlackColor, FontScale);
    }

    // 色条标题
    FString CBTitle = TEXT("TL(dB)");
    DrawPixelText(Pixels, TextureWidth, TextureHeight, CBTitle,
        CBLeft, static_cast<int32>(TopMargin) - 22, BlackColor, FontScale);

    Mip.BulkData.Unlock();
    Texture->UpdateResource();

    return Texture;
}



UTextureRenderTarget2D* UHeatmapUtilities::CreateBellhopHeatmapWithAxesRT(
    UObject* WorldContextObject,
    const FBellhopResult& Result,
    float MinTL,
    float MaxTL,
    EHeatmapColorScheme ColorScheme,
    int32 TextureWidth,
    int32 TextureHeight)
{
    if (Result.NumRanges <= 0 || Result.NumDepths <= 0)
    {
        return nullptr;
    }

    // ============ 布局参数 ============
    const float LeftMargin = 75.0f;
    const float BottomMargin = 60.0f;
    const float TopMargin = 35.0f;
    const float RightMargin = 95.0f;
    const float ColorBarWidth = 25.0f;
    const float ColorBarGap = 12.0f;

    const FVector2D HeatmapMin(LeftMargin, TopMargin);
    const FVector2D HeatmapMax(TextureWidth - RightMargin, TextureHeight - BottomMargin);
    const float HeatmapWidth = HeatmapMax.X - HeatmapMin.X;
    const float HeatmapHeight = HeatmapMax.Y - HeatmapMin.Y;

    const FVector2D ColorBarMin(HeatmapMax.X + ColorBarGap, HeatmapMin.Y);
    const FVector2D ColorBarMax(ColorBarMin.X + ColorBarWidth, HeatmapMax.Y);

    // ============ 数据范围 ============
    float DataMin = FLT_MAX, DataMax = -FLT_MAX;
    for (float V : Result.TransmissionLossDB)
    {
        if (FMath::IsFinite(V))
        {
            DataMin = FMath::Min(DataMin, V);
            DataMax = FMath::Max(DataMax, V);
        }
    }

    if (MinTL != 0.0f || MaxTL != 0.0f)
    {
        DataMin = MinTL;
        DataMax = MaxTL;
    }

    // 坐标范围
    float RangeMin = Result.RangeKm.Num() > 0 ? Result.RangeKm[0] : 0.0f;
    float RangeMax = Result.RangeKm.Num() > 0 ? Result.RangeKm.Last() : Result.NumRanges;
    float DepthMin = Result.DepthM.Num() > 0 ? Result.DepthM[0] : 0.0f;
    float DepthMax = Result.DepthM.Num() > 0 ? Result.DepthM.Last() : Result.NumDepths;

    const int32 NumRanges = Result.NumRanges;
    const int32 NumDepths = Result.NumDepths;

    // ============ 创建 RenderTarget ============
    UTextureRenderTarget2D* RenderTarget = NewObject<UTextureRenderTarget2D>(WorldContextObject);
    RenderTarget->RenderTargetFormat = RTF_RGBA8;
    RenderTarget->ClearColor = FLinearColor::White;
    RenderTarget->bForceLinearGamma = true;
    RenderTarget->InitAutoFormat(TextureWidth, TextureHeight);
    RenderTarget->UpdateResourceImmediate(true);

    UCanvas* Canvas;
    FVector2D CanvasSize;
    FDrawToRenderTargetContext Context;

    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(
        WorldContextObject, RenderTarget, Canvas, CanvasSize, Context);

    if (!Canvas)
    {
        UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(WorldContextObject, Context);
        return nullptr;
    }

    // 颜色定义
    const FLinearColor WhiteBG(1.0f, 1.0f, 1.0f, 1.0f);
    const FLinearColor BlackColor(0.0f, 0.0f, 0.0f, 1.0f);

    // ============ 1. 白色背景 ============
    Canvas->K2_DrawBox(FVector2D(0, 0), FVector2D(TextureWidth, TextureHeight), 1.0f, WhiteBG);

    // ============ 2. 绘制热力图 ============
    float PixelW = HeatmapWidth / NumRanges;
    float PixelH = HeatmapHeight / NumDepths;

    for (int32 DepthIdx = 0; DepthIdx < NumDepths; ++DepthIdx)
    {
        for (int32 RangeIdx = 0; RangeIdx < NumRanges; ++RangeIdx)
        {
            int32 DataIndex = DepthIdx * NumRanges + RangeIdx;
            if (DataIndex >= Result.TransmissionLossDB.Num()) continue;

            float Value = Result.TransmissionLossDB[DataIndex];
            float Normalized = 0.5f;

            if (FMath::IsFinite(Value))
            {
                Normalized = FMath::Clamp((Value - DataMin) / (DataMax - DataMin), 0.0f, 1.0f);
            }

            FLinearColor PixelColor = GetColorForScheme(Normalized, ColorScheme,
                FLinearColor::Blue, FLinearColor::Red);

            float X = HeatmapMin.X + RangeIdx * PixelW;
            float Y = HeatmapMin.Y + DepthIdx * PixelH;

            Canvas->K2_DrawBox(FVector2D(X, Y), FVector2D(PixelW + 1, PixelH + 1), 1.0f, PixelColor);
        }
    }

    // ============ 3. 热力图边框 ============
    Canvas->K2_DrawLine(HeatmapMin, FVector2D(HeatmapMin.X, HeatmapMax.Y), 2.0f, BlackColor);
    Canvas->K2_DrawLine(FVector2D(HeatmapMin.X, HeatmapMax.Y), HeatmapMax, 2.0f, BlackColor);
    Canvas->K2_DrawLine(HeatmapMax, FVector2D(HeatmapMax.X, HeatmapMin.Y), 2.0f, BlackColor);
    Canvas->K2_DrawLine(FVector2D(HeatmapMax.X, HeatmapMin.Y), HeatmapMin, 2.0f, BlackColor);

    // ============ 4. 绘制色条 ============
    int32 ColorBarSteps = static_cast<int32>(HeatmapHeight);
    float StepH = (ColorBarMax.Y - ColorBarMin.Y) / ColorBarSteps;

    for (int32 i = 0; i < ColorBarSteps; ++i)
    {
        float t = 1.0f - static_cast<float>(i) / ColorBarSteps;
        FLinearColor StepColor = GetColorForScheme(t, ColorScheme,
            FLinearColor::Blue, FLinearColor::Red);

        float Y = ColorBarMin.Y + i * StepH;
        Canvas->K2_DrawBox(FVector2D(ColorBarMin.X, Y), FVector2D(ColorBarWidth, StepH + 1), 1.0f, StepColor);
    }

    // 色条边框
    Canvas->K2_DrawLine(ColorBarMin, FVector2D(ColorBarMin.X, ColorBarMax.Y), 2.0f, BlackColor);
    Canvas->K2_DrawLine(FVector2D(ColorBarMin.X, ColorBarMax.Y), ColorBarMax, 2.0f, BlackColor);
    Canvas->K2_DrawLine(ColorBarMax, FVector2D(ColorBarMax.X, ColorBarMin.Y), 2.0f, BlackColor);
    Canvas->K2_DrawLine(FVector2D(ColorBarMax.X, ColorBarMin.Y), ColorBarMin, 2.0f, BlackColor);

    // ============ 5. 刻度和文字 ============
    UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
    if (!Font) Font = GEngine->GetSmallFont();

    if (!Font)
    {
        UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(WorldContextObject, Context);
        return RenderTarget;
    }

    const int32 NumXTicks = 5;
    const int32 NumYTicks = 5;
    const int32 NumCBTicks = 6;
    const float TickLen = 6.0f;
    const FVector2D TextScale(1.0f, 1.0f);

    // ----- X轴刻度 (Range km) -----
    for (int32 i = 0; i <= NumXTicks; ++i)
    {
        float t = static_cast<float>(i) / NumXTicks;
        float X = HeatmapMin.X + t * HeatmapWidth;
        float Value = RangeMin + t * (RangeMax - RangeMin);

        // 刻度线
        Canvas->K2_DrawLine(
            FVector2D(X, HeatmapMax.Y),
            FVector2D(X, HeatmapMax.Y + TickLen),
            1.5f, BlackColor);

        // 刻度值
        FString Label = FString::Printf(TEXT("%.0f"), Value);
        Canvas->K2_DrawText(Font, Label,
            FVector2D(X - 10, HeatmapMax.Y + TickLen + 2), TextScale, BlackColor);
    }

    // X轴标题
    Canvas->K2_DrawText(Font, TEXT("Range  (km)"),
        FVector2D(HeatmapMin.X + HeatmapWidth / 2 - 45, TextureHeight - 20),
        TextScale, BlackColor);

    // ----- Y轴刻度 (Depth m) -----
    for (int32 i = 0; i <= NumYTicks; ++i)
    {
        float t = static_cast<float>(i) / NumYTicks;
        float Y = HeatmapMin.Y + t * HeatmapHeight;
        float Value = DepthMin + t * (DepthMax - DepthMin);

        // 刻度线
        Canvas->K2_DrawLine(
            FVector2D(HeatmapMin.X - TickLen, Y),
            FVector2D(HeatmapMin.X, Y),
            1.5f, BlackColor);

        // 刻度值
        FString Label = FString::Printf(TEXT("%.0f"), Value);
        Canvas->K2_DrawText(Font, Label,
            FVector2D(5, Y - 7), TextScale, BlackColor);
    }

    // Y轴标题
    Canvas->K2_DrawText(Font, TEXT("Depth  (m)"),
        FVector2D(5, 5), TextScale, BlackColor);

    // ----- 色条刻度 (TL dB) -----
    for (int32 i = 0; i <= NumCBTicks; ++i)
    {
        float t = static_cast<float>(i) / NumCBTicks;
        float Y = ColorBarMin.Y + t * (ColorBarMax.Y - ColorBarMin.Y);
        float Value = DataMax - t * (DataMax - DataMin);

        // 刻度线
        Canvas->K2_DrawLine(
            FVector2D(ColorBarMax.X, Y),
            FVector2D(ColorBarMax.X + TickLen, Y),
            1.5f, BlackColor);

        // 刻度值
        FString Label = FString::Printf(TEXT("%.0f"), Value);
        Canvas->K2_DrawText(Font, Label,
            FVector2D(ColorBarMax.X + TickLen + 2, Y - 7), TextScale, BlackColor);
    }

    // 色条标题
    Canvas->K2_DrawText(Font, TEXT("TL(dB)"),
        FVector2D(ColorBarMin.X - 5, TopMargin - 18), TextScale, BlackColor);

    UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(WorldContextObject, Context);

    return RenderTarget;
}

UTexture2D* UHeatmapUtilities::RenderTargetToTexture2D(UTextureRenderTarget2D* RenderTarget)
{
    if (!RenderTarget)
    {
        return nullptr;
    }

    // 使用引擎自带的转换函数
    return RenderTarget->ConstructTexture2D(
        GetTransientPackage(),
        TEXT("HeatmapTexture"),
        EObjectFlags::RF_NoFlags,
        CTF_Default
    );
}


UTexture2D* UHeatmapUtilities::CreateBellhopHeatmapAdvanced(
    const FBellhopResult& Result,
    float MinTL,
    float MaxTL,
    EHeatmapColorScheme ColorScheme,
    bool bTranspose,
    bool bSwapDimensions,
    bool bFlipVertical,
    bool bFlipHorizontal)
{
    UE_LOG(LogTemp, Warning, TEXT("CreateBellhopHeatmapAdvanced:"));
    UE_LOG(LogTemp, Warning, TEXT("  Transpose=%d, Swap=%d, FlipV=%d, FlipH=%d"),
        bTranspose, bSwapDimensions, bFlipVertical, bFlipHorizontal);

    int32 SrcWidth = Result.NumRanges;
    int32 SrcHeight = Result.NumDepths;
    int32 DstWidth = bSwapDimensions ? SrcHeight : SrcWidth;
    int32 DstHeight = bSwapDimensions ? SrcWidth : SrcHeight;

    TArray<float> ProcessedData;

    if (bTranspose)
    {
        ProcessedData.SetNumUninitialized(Result.TransmissionLossDB.Num());

        if (bSwapDimensions)
        {
            // 转置 + 交换：深度优先
            for (int32 X = 0; X < SrcHeight; ++X)
            {
                for (int32 Y = 0; Y < SrcWidth; ++Y)
                {
                    int32 SrcIndex = Y * SrcHeight + X;
                    int32 DstIndex = X * SrcWidth + Y;
                    ProcessedData[DstIndex] = Result.TransmissionLossDB[SrcIndex];
                }
            }
        }
        else
        {
            // 只转置
            for (int32 Y = 0; Y < SrcHeight; ++Y)
            {
                for (int32 X = 0; X < SrcWidth; ++X)
                {
                    int32 SrcIndex = X * SrcHeight + Y;
                    int32 DstIndex = Y * SrcWidth + X;
                    ProcessedData[DstIndex] = Result.TransmissionLossDB[SrcIndex];
                }
            }
        }
    }
    else
    {
        ProcessedData = Result.TransmissionLossDB;
    }

    FHeatmapConfig Config;
    Config.ColorScheme = ColorScheme;
    Config.MinValue = MinTL;
    Config.MaxValue = MaxTL;
    Config.bAutoCalculateRange = true;
    Config.bFlipVertical = bFlipVertical;
    Config.bFlipHorizontal = bFlipHorizontal;

    return CreateHeatmapTextureFast(ProcessedData, DstWidth, DstHeight, Config);
}

// ============================================================================
// 调试函数
// ============================================================================

void UHeatmapUtilities::DebugBellhopData(const FBellhopResult& Result)
{
    UE_LOG(LogTemp, Warning, TEXT("========================================"));
    UE_LOG(LogTemp, Warning, TEXT("Bellhop Result Debug Information"));
    UE_LOG(LogTemp, Warning, TEXT("========================================"));

    UE_LOG(LogTemp, Warning, TEXT("Dimensions:"));
    UE_LOG(LogTemp, Warning, TEXT("  NumRanges: %d"), Result.NumRanges);
    UE_LOG(LogTemp, Warning, TEXT("  NumDepths: %d"), Result.NumDepths);
    UE_LOG(LogTemp, Warning, TEXT("  Expected data size: %d"), Result.NumRanges * Result.NumDepths);
    UE_LOG(LogTemp, Warning, TEXT("  Actual data size: %d"), Result.TransmissionLossDB.Num());

    if (Result.RangeKm.Num() > 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("Range array: %d elements"), Result.RangeKm.Num());
        UE_LOG(LogTemp, Warning, TEXT("  Range[0]: %.2f km"), Result.RangeKm[0]);
        UE_LOG(LogTemp, Warning, TEXT("  Range[last]: %.2f km"), Result.RangeKm[Result.RangeKm.Num() - 1]);
    }

    if (Result.DepthM.Num() > 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("Depth array: %d elements"), Result.DepthM.Num());
        UE_LOG(LogTemp, Warning, TEXT("  Depth[0]: %.2f m"), Result.DepthM[0]);
        UE_LOG(LogTemp, Warning, TEXT("  Depth[last]: %.2f m"), Result.DepthM[Result.DepthM.Num() - 1]);
    }

    if (Result.TransmissionLossDB.Num() > 0)
    {
        float Min = FLT_MAX, Max = -FLT_MAX, Sum = 0.0f;
        int32 ValidCount = 0;

        for (float Value : Result.TransmissionLossDB)
        {
            if (FMath::IsFinite(Value))
            {
                Min = FMath::Min(Min, Value);
                Max = FMath::Max(Max, Value);
                Sum += Value;
                ValidCount++;
            }
        }

        float Average = ValidCount > 0 ? Sum / ValidCount : 0.0f;

        UE_LOG(LogTemp, Warning, TEXT("Transmission Loss data:"));
        UE_LOG(LogTemp, Warning, TEXT("  Range: %.2f to %.2f dB"), Min, Max);
        UE_LOG(LogTemp, Warning, TEXT("  Average: %.2f dB"), Average);
        UE_LOG(LogTemp, Warning, TEXT("  Valid: %d / %d (%.1f%%)"),
            ValidCount, Result.TransmissionLossDB.Num(),
            100.0f * ValidCount / Result.TransmissionLossDB.Num());

        UE_LOG(LogTemp, Warning, TEXT("First 10 values:"));
        for (int32 i = 0; i < FMath::Min(10, Result.TransmissionLossDB.Num()); ++i)
        {
            UE_LOG(LogTemp, Warning, TEXT("  [%d] = %.2f dB"), i, Result.TransmissionLossDB[i]);
        }
    }

    UE_LOG(LogTemp, Warning, TEXT("========================================"));
}

UTexture2D* UHeatmapUtilities::CreateTestHeatmap(
    int32 Width,
    int32 Height,
    EHeatmapColorScheme ColorScheme)
{
    TArray<float> TestData;
    TestData.Reserve(Width * Height);

    for (int32 Y = 0; Y < Height; ++Y)
    {
        for (int32 X = 0; X < Width; ++X)
        {
            float Gradient = static_cast<float>(X) / Width;
            float Wave = FMath::Sin(Y * 0.05f) * 0.3f;
            float Value = (Gradient + Wave) * 100.0f;
            TestData.Add(Value);
        }
    }

    FHeatmapConfig Config;
    Config.ColorScheme = ColorScheme;
    Config.MinValue = 0.0f;
    Config.MaxValue = 100.0f;
    Config.bAutoCalculateRange = false;

    UE_LOG(LogTemp, Log, TEXT("Created test heatmap: %dx%d"), Width, Height);

    return CreateHeatmapTextureFast(TestData, Width, Height, Config);
}

// ============================================================================
// 工具函数
// ============================================================================

TArray<float> UHeatmapUtilities::TransposeHeatmapData(
    const TArray<float>& Data,
    int32 Width,
    int32 Height,
    int32& OutWidth,
    int32& OutHeight)
{
    if (Data.Num() != Width * Height)
    {
        UE_LOG(LogTemp, Error, TEXT("TransposeHeatmapData: Invalid size"));
        OutWidth = Width;
        OutHeight = Height;
        return Data;
    }

    TArray<float> Transposed;
    Transposed.SetNumUninitialized(Width * Height);

    for (int32 Y = 0; Y < Height; ++Y)
    {
        for (int32 X = 0; X < Width; ++X)
        {
            int32 SrcIndex = Y * Width + X;
            int32 DstIndex = X * Height + Y;
            Transposed[DstIndex] = Data[SrcIndex];
        }
    }

    OutWidth = Height;
    OutHeight = Width;

    return Transposed;
}

FLinearColor UHeatmapUtilities::GetColorFromValue(
    float NormalizedValue,
    EHeatmapColorScheme ColorScheme,
    const FLinearColor& CustomStart,
    const FLinearColor& CustomEnd)
{
    return GetColorForScheme(NormalizedValue, ColorScheme, CustomStart, CustomEnd);
}

TArray<FColor> UHeatmapUtilities::GenerateColorLUT(
    EHeatmapColorScheme ColorScheme,
    int32 NumSteps,
    const FLinearColor& CustomStart,
    const FLinearColor& CustomEnd)
{
    TArray<FColor> LUT;
    LUT.Reserve(NumSteps);

    for (int32 i = 0; i < NumSteps; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(NumSteps - 1);
        FLinearColor LinearColor = GetColorForScheme(t, ColorScheme, CustomStart, CustomEnd);
        LUT.Add(LinearColor.ToFColor(false));
    }

    return LUT;
}

// ============================================================================
// 内部辅助函数
// ============================================================================





void UHeatmapUtilities::DrawPixelChar(uint8* Pixels, int32 TextureWidth, int32 TextureHeight,
    TCHAR Char, int32 StartX, int32 StartY, const FColor& Color, int32 Scale)
{
    if (Char < 0 || Char >= 128) return;

    const uint8* CharData = Font5x7[Char];

    for (int32 Row = 0; Row < 7; ++Row)
    {
        uint8 RowBits = CharData[Row];
        for (int32 Col = 0; Col < 5; ++Col)
        {
            if (RowBits & (0x10 >> Col))
            {
                for (int32 sy = 0; sy < Scale; ++sy)
                {
                    for (int32 sx = 0; sx < Scale; ++sx)
                    {
                        int32 X = StartX + Col * Scale + sx;
                        int32 Y = StartY + Row * Scale + sy;

                        if (X >= 0 && X < TextureWidth && Y >= 0 && Y < TextureHeight)
                        {
                            int32 Index = (Y * TextureWidth + X) * 4;
                            Pixels[Index + 0] = Color.B;
                            Pixels[Index + 1] = Color.G;
                            Pixels[Index + 2] = Color.R;
                            Pixels[Index + 3] = Color.A;
                        }
                    }
                }
            }
        }
    }
}

void UHeatmapUtilities::DrawPixelText(uint8* Pixels, int32 TextureWidth, int32 TextureHeight,
    const FString& Text, int32 X, int32 Y, const FColor& Color, int32 Scale)
{
    int32 CharWidth = 6 * Scale;

    for (int32 i = 0; i < Text.Len(); ++i)
    {
        DrawPixelChar(Pixels, TextureWidth, TextureHeight, Text[i], X + i * CharWidth, Y, Color, Scale);
    }
}

float UHeatmapUtilities::NormalizeValue(float Value, float MinValue, float MaxValue, bool bUseLogScale)
{
    if (MinValue >= MaxValue)
    {
        return 0.5f;
    }

    if (bUseLogScale)
    {
        float LogMin = FMath::Loge(FMath::Max(MinValue, 0.001f));
        float LogMax = FMath::Loge(FMath::Max(MaxValue, 0.001f));
        float LogValue = FMath::Loge(FMath::Max(Value, 0.001f));
        return FMath::Clamp((LogValue - LogMin) / (LogMax - LogMin), 0.0f, 1.0f);
    }

    return FMath::Clamp((Value - MinValue) / (MaxValue - MinValue), 0.0f, 1.0f);
}

void UHeatmapUtilities::CalculateDataRange(const TArray<float>& Data, float& OutMin, float& OutMax)
{
    OutMin = FLT_MAX;
    OutMax = -FLT_MAX;

    for (float Value : Data)
    {
        if (FMath::IsFinite(Value))
        {
            OutMin = FMath::Min(OutMin, Value);
            OutMax = FMath::Max(OutMax, Value);
        }
    }

    if (OutMin == FLT_MAX || OutMax == -FLT_MAX)
    {
        OutMin = 0.0f;
        OutMax = 1.0f;
    }

    if (FMath::IsNearlyEqual(OutMin, OutMax))
    {
        OutMax = OutMin + 1.0f;
    }
}

FLinearColor UHeatmapUtilities::GetColorForScheme(
    float t,
    EHeatmapColorScheme Scheme,
    const FLinearColor& CustomStart,
    const FLinearColor& CustomEnd)
{
    t = FMath::Clamp(t, 0.0f, 1.0f);

    switch (Scheme)
    {
    case EHeatmapColorScheme::BlueToRed:
        return FMath::Lerp(FLinearColor::Blue, FLinearColor::Red, t);

    case EHeatmapColorScheme::RedToBlue:
        return FMath::Lerp(FLinearColor::Red, FLinearColor::Blue, t);

    case EHeatmapColorScheme::Grayscale:
        return FLinearColor(t, t, t, 1.0f);

    case EHeatmapColorScheme::Rainbow:
        return RainbowColor(t);

    case EHeatmapColorScheme::Viridis:
        return ViridisColor(t);

    case EHeatmapColorScheme::Plasma:
        return PlasmaColor(t);

    case EHeatmapColorScheme::Turbo:
        return TurboColor(t);

    case EHeatmapColorScheme::Jet:
        return JetColor(t);

    case EHeatmapColorScheme::Custom:
        return FMath::Lerp(CustomStart, CustomEnd, t);

    default:
        return FLinearColor::White;
    }
}

// ============================================================================
// 颜色方案实现
// ============================================================================

FLinearColor UHeatmapUtilities::RainbowColor(float t)
{
    float R, G, B;

    if (t < 0.2f)
    {
        float s = t / 0.2f;
        R = 0.5f * (1.0f - s);
        G = 0.0f;
        B = 1.0f;
    }
    else if (t < 0.4f)
    {
        float s = (t - 0.2f) / 0.2f;
        R = 0.0f;
        G = s;
        B = 1.0f;
    }
    else if (t < 0.6f)
    {
        float s = (t - 0.4f) / 0.2f;
        R = 0.0f;
        G = 1.0f;
        B = 1.0f - s;
    }
    else if (t < 0.8f)
    {
        float s = (t - 0.6f) / 0.2f;
        R = s;
        G = 1.0f;
        B = 0.0f;
    }
    else
    {
        float s = (t - 0.8f) / 0.2f;
        R = 1.0f;
        G = 1.0f - s;
        B = 0.0f;
    }

    return FLinearColor(R, G, B, 1.0f);
}

FLinearColor UHeatmapUtilities::ViridisColor(float t)
{
    static const FLinearColor Colors[] = {
        FLinearColor(0.267f, 0.005f, 0.329f, 1.0f),
        FLinearColor(0.283f, 0.141f, 0.458f, 1.0f),
        FLinearColor(0.254f, 0.265f, 0.530f, 1.0f),
        FLinearColor(0.207f, 0.372f, 0.553f, 1.0f),
        FLinearColor(0.164f, 0.471f, 0.558f, 1.0f),
        FLinearColor(0.128f, 0.567f, 0.551f, 1.0f),
        FLinearColor(0.135f, 0.659f, 0.518f, 1.0f),
        FLinearColor(0.267f, 0.749f, 0.441f, 1.0f),
        FLinearColor(0.478f, 0.821f, 0.318f, 1.0f),
        FLinearColor(0.741f, 0.873f, 0.150f, 1.0f),
        FLinearColor(0.993f, 0.906f, 0.144f, 1.0f)
    };

    constexpr int32 NumColors = sizeof(Colors) / sizeof(Colors[0]);
    float ScaledValue = t * (NumColors - 1);
    int32 Index = FMath::FloorToInt(ScaledValue);
    float Fraction = ScaledValue - Index;

    if (Index >= NumColors - 1)
    {
        return Colors[NumColors - 1];
    }

    return FMath::Lerp(Colors[Index], Colors[Index + 1], Fraction);
}

FLinearColor UHeatmapUtilities::PlasmaColor(float t)
{
    static const FLinearColor Colors[] = {
        FLinearColor(0.050f, 0.030f, 0.529f, 1.0f),
        FLinearColor(0.286f, 0.011f, 0.618f, 1.0f),
        FLinearColor(0.478f, 0.009f, 0.657f, 1.0f),
        FLinearColor(0.653f, 0.059f, 0.620f, 1.0f),
        FLinearColor(0.801f, 0.163f, 0.537f, 1.0f),
        FLinearColor(0.916f, 0.296f, 0.431f, 1.0f),
        FLinearColor(0.989f, 0.453f, 0.323f, 1.0f),
        FLinearColor(0.995f, 0.624f, 0.264f, 1.0f),
        FLinearColor(0.980f, 0.789f, 0.304f, 1.0f),
        FLinearColor(0.940f, 0.975f, 0.131f, 1.0f)
    };

    constexpr int32 NumColors = sizeof(Colors) / sizeof(Colors[0]);
    float ScaledValue = t * (NumColors - 1);
    int32 Index = FMath::FloorToInt(ScaledValue);
    float Fraction = ScaledValue - Index;

    if (Index >= NumColors - 1)
    {
        return Colors[NumColors - 1];
    }

    return FMath::Lerp(Colors[Index], Colors[Index + 1], Fraction);
}

FLinearColor UHeatmapUtilities::TurboColor(float t)
{
    const float R = FMath::Clamp(
        -0.8627f * t * t * t + 2.0369f * t * t - 0.3644f * t + 0.0f,
        0.0f, 1.0f
    );

    const float G = FMath::Clamp(
        1.5143f * t * t * t - 2.4166f * t * t + 1.7868f * t + 0.0f,
        0.0f, 1.0f
    );

    const float B = FMath::Clamp(
        -1.5143f * t * t * t + 1.4166f * t * t + 0.0977f * t + 0.5f,
        0.0f, 1.0f
    );

    return FLinearColor(R, G, B, 1.0f);
}

FLinearColor UHeatmapUtilities::JetColor(float t)
{
    float R, G, B;

    if (t < 0.125f)
    {
        R = 0.0f;
        G = 0.0f;
        B = 0.5f + t * 4.0f;
    }
    else if (t < 0.375f)
    {
        R = 0.0f;
        G = (t - 0.125f) * 4.0f;
        B = 1.0f;
    }
    else if (t < 0.625f)
    {
        R = (t - 0.375f) * 4.0f;
        G = 1.0f;
        B = 1.0f - (t - 0.375f) * 4.0f;
    }
    else if (t < 0.875f)
    {
        R = 1.0f;
        G = 1.0f - (t - 0.625f) * 4.0f;
        B = 0.0f;
    }
    else
    {
        R = 1.0f - (t - 0.875f) * 4.0f;
        G = 0.0f;
        B = 0.0f;
    }

    return FLinearColor(
        FMath::Clamp(R, 0.0f, 1.0f),
        FMath::Clamp(G, 0.0f, 1.0f),
        FMath::Clamp(B, 0.0f, 1.0f),
        1.0f
    );
}