#include "HarborHUD.h"

// The same hand-drawn cap alphabet and segmented counter geometry are used
// in the browser. The rest of the text uses a measured multilingual font.
namespace Instrument
{
constexpr uint32 Rim = 0x080F12;
constexpr uint32 Seal = 0x142126;
constexpr uint32 Rail = 0x445159;
constexpr uint32 Chrome = 0xA3B4B5;
constexpr uint32 Lens = 0x071A1D;
constexpr uint32 Milk = 0xF5F0DC;
constexpr uint32 Yellow = 0xFFBB37;
constexpr uint32 Teal = 0x57E3CC;
}

void AHarborHUD::Bolt(float X,float Y)
{
    using namespace Instrument;
    Solid(X-4,Y-6,8,13,Rim);
    Solid(X-6,Y-4,12,9,Rim);
    Solid(X-4,Y-4,8,8,Chrome);
    Solid(X-3,Y-3,6,7,0x697980);
    Line(X-3,Y+2,X+3,Y-2,1.9f,Seal);
}

void AHarborHUD::StripesTape(float X,float Y,float W,float H,uint32 Ink,uint32 Base)
{
    Solid(X,Y,W,H,Base);
    const float Step = H*1.52f;
    for (float I=H*.75f; I<W-H*.5f; I+=Step)
        Line(X+I-H*.53f,Y+H-.4f,X+I+H*.13f,Y+.4f,H*.56f,Ink);
}

void AHarborHUD::Chassis(float X,float Y,float W,float H,uint32 Face,bool Screws)
{
    using namespace Instrument;
    Panel(X,Y+3,W,H,Rim);
    Panel(X,Y,W,H,Seal);
    Panel(X+2,Y+2,W-4,H-4,Rail);
    Panel(X+3,Y+3,W-6,H-7,Face);
    Solid(X+7,Y+2,W-14,1,Chrome,.68f);
    Solid(X+7,Y+H-5,W-14,2,Rim,.56f);
    if (Screws)
        for (const float L : {X+16,X+W-16})
            for (const float V : {Y+16,Y+H-16}) Bolt(L,V);
}

void AHarborHUD::Readout(float X,float Y,float W,float H)
{
    using namespace Instrument;
    Solid(X,Y,W,H,Rail);
    Solid(X,Y,W,H-2,Rim);
    Solid(X+3,Y+4,W-6,H-7,Lens);
    Solid(X+3,Y+4,W-6,H*.36f,0x487377,.12f);
    Solid(X+4,Y+5,W-8,1,Chrome,.25f);
}

void AHarborHUD::Manual(float X,float Y,float W,float H)
{
    using namespace Instrument;
    Solid(X+4,Y+4,W,H,Rim,.7f);
    Solid(X,Y,W,H,0xBDB394);
    Solid(X,Y,W-2,H-4,Milk);
    Solid(X+2,Y+5,4,H-12,0xE2D9BB);
    Solid(X+W-7,Y+3,4,H-8,0xEAE3CD);
    Solid(X+8,Y+3,W-16,2,0xFFFEF8);
    for (int I=0; I<30; ++I)
    {
        const float Height = Y+7.f+FMath::Fmod(I*73.42f,H-16);
        const float Left = FMath::Fmod(I*431.6f,W*.7f);
        Solid(X+Left+3,Height,W*.23f,1,0x8B7657,.052f);
    }
}

void AHarborHUD::Led(int Value,float X,float Y,float Height,int Digits,uint32 RGB)
{
    // Bit order is top, right upper/lower, foot, left lower/upper and waist.
    constexpr int Figure[10]{63,6,91,79,102,109,125,7,127,111};
    int Need = 1;
    for (int I=Value; I>9; I/=10) ++Need;
    const int Places = FMath::Max(Digits,Need);
    const float H = FMath::Min(Height,Height*3.f/Places);
    const float Half = H*.253f;
    const float Space = H*.76f;
    const float Width = H*.147f;
    for (int Index=0; Index<Places; ++Index)
    {
        const int Bits = Value<0 ? 64 : Figure[Value%10];
        const float C = X+Space*((Places-1)*.5f-Index);
        const float Rad = H*.5f;
        const auto Part = [&](int Mask,float U,float V,float P,float Q)
        {
            const bool On = (Bits&Mask) && LampHeat>.06f;
            Line(C+U,Y+V,C+P,Y+Q,Width,On?RGB:0x1D3D3F);
        };
        Part(1,-Half+Width*.4f,-Rad,Half-Width*.4f,-Rad);
        Part(2,Half,-Rad+Width*.5f,Half,-Width*.32f);
        Part(4,Half,Width*.32f,Half,Rad-Width*.5f);
        Part(8,-Half+Width*.4f,Rad,Half-Width*.4f,Rad);
        Part(16,-Half,Width*.32f,-Half,Rad-Width*.5f);
        Part(32,-Half,-Rad+Width*.5f,-Half,-Width*.32f);
        Part(64,-Half+Width*.45f,0,Half-Width*.45f,0);
        // Add a flag and a foot to 1 so the live segment reads as a
        // numeral even when the off-state bars are hard to see.
        if (Bits==6 && LampHeat>.06f)
        {
            Line(C-Half*.5f,Y-Rad*.61f,C+Half,Y-Rad,Width,RGB);
            Line(C-Half*.6f,Y+Rad,C+Half+Width*.52f,Y+Rad,Width,RGB);
        }
        if (Value>=0) Value/=10;
    }
}

void AHarborHUD::Signal(float X,float Y,uint32 RGB)
{
    using namespace Instrument;
    Panel(X-10,Y-10,20,20,Rim);
    Panel(X-8,Y-8,16,16,Rail);
    Panel(X-7,Y-7,14,14,RGB);
    Solid(X-4,Y-4,6,3,Milk,.74f);
    Solid(X-4,Y+3,9,3,Rim,.23f);
}

void AHarborHUD::Logotype(float X,float Y)
{
    using namespace Instrument;
    Panel(X,Y,61,57,Yellow);
    Solid(X+6,Y+7,49,6,Seal);
    Solid(X+8,Y+17,45,2,Seal);
    for (int S : {-1,1})
    {
        Line(X+30+16*S,Y+12,X+30+22*S,Y+49,4,Seal);
        Solid(X+26+22*S,Y+46,9,4,Seal);
    }
    Solid(X+28,Y+12,5,13,Seal);
    Line(X+31,Y+24,X+19,Y+31,3,Seal);
    Line(X+30,Y+24,X+42,Y+31,3,Seal);
    Solid(X+16,Y+30,29,17,Seal);
    for (int I=0; I<3; ++I) Solid(X+21+8*I,Y+33,3,11,Yellow);
    const FString Nameplate(TEXT("HARBORSHIFT"));
    for (int I=0; I<Nameplate.Len(); ++I)
    {
        const float Left=X+76+I*22+(I>=6?9:0);
        const float Top=Y+6;
        const uint32 Ink = I>=6?Yellow:Milk;
        auto Stroke = [&](std::initializer_list<FIntPoint> Points)
        {
            auto It = Points.begin();
            FIntPoint Last = *It;
            while (++It != Points.end())
            {
                Line(Left+Last.X*1.18f,Top+Last.Y*1.27f,Left+It->X*1.18f,Top+It->Y*1.27f,4.4f,Ink);
                Last = *It;
            }
        };
        switch (Nameplate[I])
        {
        case 'H': Stroke({{0,0},{0,20}}); Stroke({{12,0},{12,20}}); Stroke({{0,10},{12,10}}); break;
        case 'A': Stroke({{0,20},{0,3},{3,0},{9,0},{12,3},{12,20}}); Stroke({{0,11},{12,11}}); break;
        case 'R': Stroke({{0,20},{0,0},{9,0},{12,3},{12,8},{9,11},{0,11}}); Stroke({{6,11},{13,20}}); break;
        case 'B': Stroke({{0,20},{0,0},{9,0},{12,3},{12,7},{9,10},{12,13},{12,17},{9,20},{0,20}}); Stroke({{9,10},{0,10}}); break;
        case 'O': Stroke({{0,3},{3,0},{9,0},{12,3},{12,17},{9,20},{3,20},{0,17},{0,3}}); break;
        case 'S': Stroke({{12,4},{12,3},{9,0},{3,0},{0,3},{0,7},{3,10},{9,10},{12,13},{12,17},{9,20},{3,20},{0,17},{0,16}}); break;
        case 'I': Stroke({{1,0},{11,0}}); Stroke({{6,0},{6,20}}); Stroke({{1,20},{11,20}}); break;
        case 'F': Stroke({{0,20},{0,0},{12,0}}); Stroke({{0,10},{10,10}}); break;
        case 'T': Stroke({{0,0},{12,0}}); Stroke({{6,0},{6,20}}); break;
        }
    }
    Label(Book.Balance ? T(TEXT("PROTIVÁHA"),TEXT("COUNTERWEIGHT")) :
        Book.Night ? T(TEXT("NOČNÁ SLUŽBA"),TEXT("NIGHT WATCH")) :
        Book.Variation ? T(TEXT("OBMENA NÁKLADU"),TEXT("SHUFFLED CARGO")) :
        T(TEXT("DENNÁ ZMENA"),TEXT("DAY SHIFT")),X+76,Y+49,17,0xBDCCCD,false,true,178);
    StripesTape(X+264,Y+45,58,8,Yellow,Seal);
}
