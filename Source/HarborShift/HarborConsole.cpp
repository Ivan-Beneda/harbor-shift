#include "HarborHUD.h"

#include "Application/SlateApplicationBase.h"
#include "CanvasItem.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/SlateRenderer.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

namespace HarborUI
{
constexpr uint32 Night = 0x102935;
constexpr uint32 Offshore = 0x0A192F;
constexpr uint32 Deep = 0x0B202C;
constexpr uint32 Blue = 0x213F4C;
constexpr uint32 Edge = 0x385966;
constexpr uint32 Glow = 0x32616D;
constexpr uint32 White = 0xFFF9EE;
constexpr uint32 Mist = 0xBED1D5;
constexpr uint32 Sand = 0xFFC44C;
constexpr uint32 Mint = 0x70DCC3;
constexpr uint32 Dim = 0x79949F;
constexpr uint32 Rust = 0xFF9275;
constexpr uint32 Stripes[]{White,0xFF7050,0x37D8C6,0xFFC63E,0xB4A3FF};
constexpr int Stages = Harbor::Logbook::Count;

}

bool AHarborHUD::Hit(float X,float Y,float W,float H) const
{
    return Mouse.X >= X && Mouse.X < X+W && Mouse.Y >= Y && Mouse.Y < Y+H;
}

bool AHarborHUD::Click(bool Hot)
{
    Hover |= Hot;
    if (!Hot || !Clicking) return false;
    Clicking = false;
    return true;
}

void AHarborHUD::Solid(float X, float Y, float W, float H, uint32 RGB, float Alpha)
{
    FLinearColor Color = FPort::Ink(RGB);
    Color.A = Alpha;
    DrawRect(Color, X*Scale, Y*Scale, W*Scale, H*Scale);
}

void AHarborHUD::Panel(float X,float Y,float W,float H,uint32 RGB)
{
    Solid(X+5,Y,W-10,H,RGB);
    Solid(X+2,Y+2,W-4,H-4,RGB);
    Solid(X,Y+5,W,H-10,RGB);
}

void AHarborHUD::Shade(float X,float Y,float W,float H)
{
    Solid(0,0,Wide,High,HarborUI::Deep,.61f);
    Panel(X,Y+7,W,H,HarborUI::Deep);
    Panel(X,Y,W,H,HarborUI::Night);
    Solid(X+4,Y,W-8,4,HarborUI::Sand);
}

void AHarborHUD::Line(float X1,float Y1,float X2,float Y2,float Thickness,uint32 RGB)
{
    DrawLine(X1*Scale,Y1*Scale,X2*Scale,Y2*Scale,FPort::Ink(RGB),Thickness*Scale);
}

void AHarborHUD::Icon(EHarborGlyph Shape, float X, float Y, uint32 RGB, float Size)
{
    using G = EHarborGlyph;
    const auto L = [&](float A, float B, float C, float D, float W = 2.4f)
    {
        Line(X+A*Size,Y+B*Size,X+C*Size,Y+D*Size,W*Size,RGB);
    };
    const auto Arc = [&](float A,float B,float R,float Start,float Finish)
    {
        const auto Point = [&](float AngleDeg)
        {
            const float Radians = FMath::DegreesToRadians(AngleDeg);
            return FVector2f(A+R*FMath::Cos(Radians),B+R*FMath::Sin(Radians));
        };
        auto Last = Point(Start);
        for (int I=1; I<=18; ++I)
        {
            const auto P = Point(FMath::Lerp(Start,Finish,float(I)/18));
            L(Last.X,Last.Y,P.X,P.Y,2.1f);
            Last = P;
        }
    };
    switch (Shape)
    {
        case G::Crane:
            L(-14,-10,14,-10,2.4f);
            L(-12,-13,12,-13,1.3f);
            L(-14,10,14,10,2);
            for (float S : {-1.f,1.f})
            {
                L(10*S,-10,13*S,10,1.8f); L(10*S,-10,7*S,10,1.8f);
                L(6*S,-9,6*S,-2,1.4f); L(6*S,-2,2*S,1,1.4f); L(2*S,1,2*S,-1,1.4f);
                L(5*S,2,5*S,8,1.3f); L(1.7f*S,3,1.7f*S,7,1.3f);
            }
            L(-5,2,5,2,1.5f); L(-5,8,5,8,1.5f); break;
        case G::Undo:
            L(-3,-11,-10,-4); L(-10,-4,-3,3); L(-10,-4,4,-4); Arc(4,2,6,-90,90); L(4,8,-3,8); break;
        case G::Restart:
            Arc(0,0,9,-132,186); L(-8,-11,-8,-3); L(-8,-3,0,-3); break;
        case G::Chart:
            L(-11,-4,0,-10); L(0,-10,11,-4); L(11,-4,0,2); L(0,2,-11,-4);
            for (int I : {0,5}) { L(-11,I,0,6+I,2); L(0,6+I,11,I,2); } break;
        case G::Play: L(-7,-10,10,0); L(10,0,-7,10); L(-7,10,-7,-10); break;
        case G::Stop: Solid(X-8*Size,Y-8*Size,16*Size,16*Size,RGB); break;
        case G::Sound:
        case G::Muted:
            L(-11,-4,-7,-4); L(-11,-4,-11,4); L(-11,4,-7,4); L(-7,-4,0,-10); L(0,-10,0,10); L(0,10,-7,4);
            if (Shape==G::Muted) { L(5,-4,12,4); L(5,4,12,-4); }
            else { Arc(1,0,6,-50,50); Arc(1,0,11,-47,47); } break;
        case G::Left: L(4,-8,-4,0); L(-4,0,4,8); break;
        case G::Right: L(-4,-8,4,0); L(4,0,-4,8); break;
        case G::Down: L(-8,-4,0,4); L(0,4,8,-4); break;
        case G::Check: L(-9,0,-3,7,3); L(-3,7,10,-7,3); break;
        case G::Close: L(-8,-8,8,8); L(-8,8,8,-8); break;
        case G::OrbitLeft: Arc(0,0,9,-143,147); L(-8,-11,-8,-4); L(-8,-4,-1,-4); break;
        case G::OrbitRight: Arc(0,0,9,33,323); L(8,-11,8,-4); L(8,-4,1,-4); break;
        case G::Centre:
            for (int S : {-1,1}) for (int J : {-1,1})
            {
                L(5*S,10*J,10*S,10*J); L(10*S,10*J,10*S,5*J);
            }
            Arc(0,0,4,0,360); break;
        case G::Lamp:
            Arc(0,-3,7.6f,140,400); L(-6,2,-3,6); L(6,2,3,6); L(-4,6,4,6); L(-3,10,3,10); break;
        case G::Menu: for (int I : {-7,0,7}) L(-10,I,10,I); break;
        case G::Pause: L(-4,-8,-4,8,4); L(4,-8,4,8,4); break;
        case G::Moon:
            Arc(0,0,10,15,259); Arc(6,-6,9,65,205);
            L(6,-11,6,-5,1.8f); L(3,-8,9,-8,1.8f); break;
        case G::Sun:
            Arc(0,0,6,0,360);
            for (float S : {-1.f,1.f})
            {
                L(0,9*S,0,12*S); L(9*S,0,12*S,0);
                L(6.5f*S,6.5f*S,8.5f*S,8.5f*S);
                L(-6.5f*S,6.5f*S,-8.5f*S,8.5f*S);
            }
            break;
        case G::Medal:
            Arc(0,-3,7,0,360); L(-5,1,-7,11,2); L(5,1,7,11,2);
            L(-7,11,0,7,2); L(0,7,7,11,2); L(-3,-3,-1,-1,1.6f); L(-1,-1,3,-5,1.6f); break;
        default: break;
    }
}

void AHarborHUD::Label(const FString& Value,float X,float Y,float Size,uint32 RGB,bool Center,bool Bold,float Limit)
{
    if (Value.IsEmpty()) return;
    // Canvas needs a concrete runtime UFont for its cache and blend mode.
    // Ask Slate for the final pixel size instead of stretching a 10 pt glyph.
    // Grow secondary type first, keeping the large headings and the actual
    // mouse targets steady. The final per-line limits still guard both locales.
    const float Factor = LargePrint ? 1.22f : Scale < .72f ? 1.1f : 1.f;
    const float Points = Size < 26.f ? FMath::Min(26.f,Size*Factor) : Size;
    const FSlateFontInfo Font(UEngine::GetLargeFont(), FMath::Max(6.f,Points*Scale*.75f),
        Bold?TEXT("Bold"):TEXT("Regular"));
    FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X*Scale),FMath::RoundToFloat(Y*Scale)),
        FText::AsCultureInvariant(Value),Font,FPort::Ink(RGB));
    if (Limit>0 && FSlateApplicationBase::IsInitialized() && FSlateApplicationBase::Get().GetRenderer())
    {
        const auto Measure = FSlateApplicationBase::Get().GetRenderer()->GetFontMeasureService();
        const double Width = Measure->Measure(Item.Text,Font).X;
        if (Width>Limit*Scale) Item.Scale = FVector2D(Limit*Scale/Width,Limit*Scale/Width);
    }
    Item.bCentreX = Center;
    Item.bCentreY = true;
    Canvas->DrawItem(Item);
}

bool AHarborHUD::Button(EHarborGlyph Shape,const FString& Title,const FString& Key,
    float X,float Y,float W,float H,bool Active,bool Enabled)
{
    using namespace HarborUI;
    const bool Hot = Enabled && Hit(X,Y,W,H);
    const uint32 Base = Active ? Hot ? 0xFFD476 : Sand : Hot ? Glow : Enabled ? Blue : 0x17323D;
    const uint32 Ink = Active ? Deep : Enabled ? White : Dim;
    const float Mid = Y+H*.5f;
    Panel(X,Y,W,H,Base);
    const bool WithIcon = Shape != EHarborGlyph::None;
    const float Left = X + (WithIcon ? 45 : 10);
    const float KeyW = Key.IsEmpty()?0:Key.Len()>3?61.f:Key.Len()>2?42.f:32.f;
    const float Right = X+W-KeyW-10;
    if (WithIcon) Icon(Shape,Title.IsEmpty()?X+W*.5f:X+25,Mid,Ink);
    Label(Title,(Left+Right)*.5f,Mid,20,Ink,true,true,Right-Left-6);
    if (!Key.IsEmpty())
    {
        Panel(Right,Mid-15,KeyW,30,Active?0xF5A724:Deep);
        Label(Key,Right+KeyW*.5f,Mid,16,Active?Deep:Enabled?Mist:Dim,true);
    }
    return Click(Hot);
}

void AHarborHUD::Header()
{
    using namespace HarborUI;
    using G = EHarborGlyph;
    const bool Live = Playing();
    const float R = Wide-Margin;
    Solid(0,0,Wide,87,Book.Night?Offshore:Night);
    Solid(0,87,Wide,4,Book.Night?Mint:Sand);
    Icon(G::Crane,Margin+26,45,Sand,1.92f);
    Label(TEXT("Harbor Shift"),Margin+72,43,36,White);
    const float X = R-1002;
    if (Button(G::Left,TEXT(""),TEXT(""),X,15,54,56,false,Live && Game.Level>0)) Visit(Game.Level-1);
    if (Button(G::Right,TEXT(""),TEXT(""),X+248,15,54,56,false,Live && Game.Level<Stages-1)) Visit(Game.Level+1);
    const bool Hot = Live && Hit(X+56,15,190,56);
    Panel(X+56,15,190,56,Hot?Glow:Blue);
    Label(Book.Night?T(TEXT("NOČNÁ"),TEXT("NIGHT WATCH")):
        Book.Variation?T(TEXT("OBMENA"),TEXT("SHUFFLE")):T(TEXT("ZMENA"),TEXT("SHIFT")),X+76,30,17,Mist,false,true,127);
    Label(FString::Printf(TEXT("%02d / %02d"),Game.Level+1,Stages),X+76,54,25,White);
    Icon(G::Down,X+219,43,White);
    if (Click(Hot)) Open(EHarborSheet::Logbook);

    const int Best = Book.Best[Game.Level];
    const auto Score = [&](const FString& Caption,int N,float At,uint32 Hue)
    {
        Label(Caption,At,29,17,Mist,false,true,105);
        Label(N>=0?FString::FromInt(N):FString(TEXT("–")),At,56,28,Hue);
    };
    Score(T(TEXT("ŤAHY"),TEXT("LIFTS")),Game.Turns(),R-647,White);
    Score(Book.Night?T(TEXT("LIMIT"),TEXT("LIMIT")):T(TEXT("MINIMUM"),TEXT("PAR")),Game.Par,R-535,Sand);
    if (Book.Night) Score(T(TEXT("HOTOVO"),TEXT("CLEARED")),Book.Finished(),R-407,Mint);
    else Score(T(TEXT("REKORD"),TEXT("BEST")),Best && !Book.Variation?Best:-1,R-407,White);
    if (Button(Sound?G::Sound:G::Muted,TEXT(""),TEXT(""),R-295,17,54,52,false,Live)) MenuAction(5);
    if (Button(G::None,Slovak?TEXT("EN"):TEXT("SK"),TEXT(""),R-231,17,64,52,false,Live)) MenuAction(6);
    if (Button(G::Menu,TEXT("Menu"),TEXT("Esc"),R-157,17,157,52,false,Live)) Open(EHarborSheet::Break);

    if (Button(G::Chart,T(TEXT("Plán"),TEXT("Plan")),TEXT("V"),Margin,112,142,50,Diagram && !Finished(),Live && !Finished()))
        Diagram = !Diagram;
    if (Button(Book.Night?G::Sun:G::Moon,Book.Night?T(TEXT("Denná zmena"),TEXT("Day shift")):
        T(TEXT("Nočná služba"),TEXT("Night watch")),TEXT("N"),Margin+154,112,236,50,false,Live))
        ChangeService();
    if (Book.Night && !Finished()) Timetable();
    if (Button(G::OrbitLeft,TEXT(""),TEXT(""),R-160,112,52,50,false,Live)) Angle = FMath::Max(-32.,Angle-9.);
    if (Button(G::Centre,TEXT(""),TEXT(""),R-106,112,52,50,false,Live)) Angle = FPort::HomeAngle;
    if (Button(G::OrbitRight,TEXT(""),TEXT(""),R-52,112,52,50,false,Live)) Angle = FMath::Min(32.,Angle+9.);
}

void AHarborHUD::Timetable()
{
    using namespace HarborUI;
    const auto& W = Harbor::Watches[Game.Level];
    const int N = static_cast<int>(W.Signals.size());
    const float Width = 194 + 39*N;
    const float Left = (Wide-Width)*.5f+114;
    Panel(Left,110,Width,54,Offshore);
    Icon(EHarborGlyph::Close,Left+26,137,Rust,.85f);
    Label(T(TEXT("UZÁVERA MÓLA"),TEXT("BAY CLOSED")),Left+47,137,17,White,false,true,127);
    for (int I=0; I<N; ++I)
    {
        const float CX = Left+196+39*I;
        const bool Now = Game.Turns()==I;
        const bool Past = Game.Turns()>I;
        if (Now) Panel(CX-17,116,34,41,Rust);
        else if (!Past) Panel(CX-17,116,34,41,Blue);
        Label(FString::FromInt(W.Closed(I)+1),CX,137,Now?25:22,Now?Deep:Past?Mist:White,true);
        if (Past) Line(CX-12,149,CX+12,125,2.6f,Mint);
    }
}

void AHarborHUD::Footer()
{
    using namespace HarborUI;
    using G = EHarborGlyph;
    const bool Live = Playing() && !Finished();
    const bool DemoOn = Book.Demonstrating;
    const bool Tip = Advice.Valid();
    const bool First = Game.Level == 0 && !Game.Turns() && !Book.Variation;
    const float R = Wide-Margin;
    const float Y = High-108;
    Solid(0,Y,Wide,108,Book.Night?Offshore:Night);
    FString Kicker;
    FString Copy;
    if (Finished())
    {
        Kicker = T(TEXT("HOTOVO"),TEXT("COMPLETE"));
        Copy = DemoOn ? T(TEXT("Kláves Enter ťa vráti k vlastnej hre."), TEXT("Press Enter to return to your position.")) :
            T(TEXT("Klávesom R si môžeš zmenu zopakovať."), TEXT("Press R to play this shift again."));
    }
    else if (Flash>0)
    {
        Kicker = T(TEXT("SKÚS TO ZNOVA"),TEXT("TRY AGAIN"));
        Copy = Message;
    }
    else if (DemoOn)
    {
        Kicker = T(TEXT("NAJKRATŠIE RIEŠENIE"),TEXT("SHORTEST SOLUTION"));
        Copy = T(TEXT("Zastav ukážku a pokračuj od svojho ťahu."),TEXT("Stop the demo to return to your position."));
    }
    else if (Port.Busy())
    {
        Kicker = T(TEXT("ŽERIAV V POHYBE"),TEXT("CRANE IN MOTION"));
        Copy = (Slovak ? FString::Printf(TEXT("Presun z móla %d na mólo %d."),
            Port.Last.From+1,Port.Last.To+1) :
            FString::Printf(TEXT("Moving cargo from bay %d to bay %d."),
            Port.Last.From+1,Port.Last.To+1));
        Solid(Margin,Y+87,239,3,Edge);
        Solid(Margin,Y+87,239*float(Port.Progress),3,Sand);
    }
    else if (Missed())
    {
        Kicker = T(TEXT("MIMO LIMITU"),TEXT("MISSED WINDOW"));
        Copy = T(TEXT("Do limitu sa už nezmestíš. Vráť ťah."),TEXT("The route no longer fits. Undo the last lift."));
    }
    else if (Tip)
    {
        Kicker = (Slovak ? FString::Printf(TEXT("TIP     /     DO CIEĽA OSTÁVA ŤAHOV  %d"),Remaining) :
            FString::Printf(TEXT("HINT     /     LIFTS TO GO  %d"),Remaining));
        Copy = (Slovak ? FString::Printf(TEXT("Presuň kontajner z móla %d na mólo %d."),
            Advice.From+1,Advice.To+1) :
            FString::Printf(TEXT("Move the top container from bay %d to bay %d."),
            Advice.From+1,Advice.To+1));
    }
    else if (Source>=0)
    {
        Kicker = (Slovak ? FString::Printf(TEXT("MÓLO  %d     /     VÝBER ZRUŠÍŠ PRAVÝM TLAČIDLOM"),Source+1) :
            FString::Printf(TEXT("BAY  %d     /     RIGHT-CLICK TO CANCEL"),Source+1));
        Copy = T(TEXT("Vyber cieľ pre horný kontajner."),TEXT("Choose an open bay for the top container."));
    }
    else if (Book.Night)
    {
        Kicker = Slovak ? FString::Printf(TEXT("NOČNÁ SLUŽBA     /     MÓLO %d JE UZAVRETÉ"),Port.Closed+1) :
            FString::Printf(TEXT("NIGHT WATCH     /     BAY %d CLOSED"),Port.Closed+1);
        Copy = T(TEXT("Dodrž limit ťahov. Každý ťah má vlastnú uzáveru."),
            TEXT("Finish in exactly the allotted lifts. Watch the closures."));
    }
    else
    {
        Kicker = (Slovak ? FString::Printf(TEXT("VYBER MÓLO     /     MYŠ ALEBO KLÁVESY  1 – %d"),Game.Board().Bays()) :
            FString::Printf(TEXT("CHOOSE A BAY     /     CLICK OR PRESS  1 – %d"),Game.Board().Bays()));
        if (First)
            Copy = (Slovak ? FString::Printf(TEXT("Vyber mólo %d a potom mólo s rovnakými pruhmi."), Game.Hint().Next.From+1) :
            FString::Printf(TEXT("Pick bay %d, then the bay with matching stripes."), Game.Hint().Next.From+1));
        else Copy = T(TEXT("Pruhy na kontajneri a na móle sa majú zhodovať."),TEXT("Match the stripes on the containers and the quay."));
    }
    Label(Kicker,Margin,Y+34,18,(Flash>0 || Missed())?Rust:Sand,false,true,R-Margin-775);
    Label(Copy,Margin,Y+67,23,White,false,true,R-Margin-775);
    if (Button(G::Undo,T(TEXT("Späť"),TEXT("Undo")),Missed()?TEXT("Enter"):TEXT("Z"),R-741,Y+24,152,60,Missed(),Playing() && !DemoOn && !Port.Busy() && Game.Turns()>0)) Back();
    if (Button(G::Restart,T(TEXT("Odznova"),TEXT("Restart")),TEXT("R"),R-577,Y+24,187,60,false,Playing() && !DemoOn)) Load(Game.Level,Book.Variation);
    if (Button(Tip?G::Check:G::Lamp,Tip?T(TEXT("Vykonať"),TEXT("Apply")):T(TEXT("Tip"),TEXT("Hint")),
        Tip?TEXT("Enter"):TEXT("H"),R-378,Y+24,190,60,Free(),Free()))
    {
        if (Tip) Transfer(Advice);
        else Hint();
    }
    if (Button(DemoOn?G::Stop:G::Play,DemoOn?T(TEXT("Stop"),TEXT("Stop")):T(TEXT("Ukážka"),TEXT("Demo")),
        TEXT("D"),R-176,Y+24,176,60,DemoOn,Live && (Free() || DemoOn || Missed()))) Demo();
}

void AHarborHUD::Badge(int Bay,float X,float Y,bool Hot)
{
    using namespace HarborUI;
    const bool Spare = Bay==Game.Board().Bays()-1;
    const bool Selected = Source==Bay;
    const bool Target = Advice.To==Bay;
    const bool Closed = Port.Closed==Bay;
    const bool Open = !Closed && !Selected && Source>=0 &&
        Game.Board().Height(Game.State,Bay)<Game.Board().Depth;
    const bool Bright = Target || Selected || Closed;
    const uint32 Base = Closed?Rust:Target?Mint:Selected?Sand:Hot?Glow:Night;
    const uint32 Ink = Bright?Deep:White;
    const uint32 Accent = Bright?Deep:Stripes[Spare?0:Bay+1];
    Panel(X-66,Y-23,132,52,Deep);
    Panel(X-66,Y-26,132,51,Base);
    Label(FString::FromInt(Bay+1),X-34,Y,28,Ink,true);
    if (Spare)
        Label(T(TEXT("Rezerva"),TEXT("Spare")),X+18,Y,18,Ink,true,true,78);
    else for (int I=0; I<=Bay; ++I) Solid(X+14+(I-Bay*.5f)*13,Y-12,7,24,Accent);
    if (Closed)
    {
        Panel(X-66,Y-57,132,34,Offshore);
        Icon(EHarborGlyph::Close,X-48,Y-40,Rust,.7f);
        Label(T(TEXT("ZAVRETÉ"),TEXT("CLOSED")),X+11,Y-40,17,Rust,true,true,91);
    }
    else if (Bright)
    {
        const FString Direction = Selected?T(TEXT("ODTIAĽTO"),TEXT("FROM")):T(TEXT("SEM"),TEXT("TO"));
        Panel(X-57,Y-55,114,34,Base);
        Label(Direction,X,Y-39,17,Deep,true);
    }
    else if (Source>=0)
    {
        Panel(X-49,Y-54,98,33,Open?Mint:Deep);
        if (Open) Icon(EHarborGlyph::Down,X,Y-38,Deep,1.2f);
        else Label(T(TEXT("PLNÉ"),TEXT("FULL")),X,Y-38,17,Mist,true);
    }
}

void AHarborHUD::MarkBays()
{
    const int Count = Game.Board().Bays();
    FVector2D Labels[5]{};
    int Nearest = -1;
    double Best = 1.;
    const bool Active = Free() && Mouse.Y>160 && Mouse.Y<High-108;
    for (int I=0; I<Count; ++I)
    {
        const double Along = FPort::CargoAt(I,0,Count).Y;
        FVector2D Front, Top, Side, Base;
        const double Z = Game.Board().Height(Game.State,I)*FPort::Height;
        if (!PlayerOwner->ProjectWorldLocationToScreen({-234,Along,13},Front) ||
            !PlayerOwner->ProjectWorldLocationToScreen({-72,Along,Z+30},Top) ||
            !PlayerOwner->ProjectWorldLocationToScreen({-72,Along+133,21},Side) ||
            !PlayerOwner->ProjectWorldLocationToScreen({-72,Along,21},Base)) continue;
        Front /= Scale;
        Base /= Scale;
        Top /= Scale;
        const double Radius = FMath::Max(68.,FMath::Abs(Side.X/Scale-Base.X));
        Front.Y = FMath::Min(High-146., Front.Y);
        Labels[I] = Front;
        if (!Active) continue;
        if (Hit(float(Front.X)-66,float(Front.Y)-26,132,54))
        {
            Nearest = I;
            Best = -1;
        }
        // Test a narrow perspective-following column for the stack. On a
        // steep orbit, overlapping candidates go to the closest centre.
        const double A = FMath::Clamp((Mouse.Y-Top.Y)/FMath::Max(1.,Base.Y-Top.Y),0.,1.);
        const double Distance = FMath::Abs(Mouse.X - FMath::Lerp(Top.X,Base.X,A))/Radius;
        if (Distance<Best && Mouse.Y>Top.Y-45 && Mouse.Y<FMath::Max(Base.Y+50,Front.Y))
        {
            Best = Distance;
            Nearest = I;
        }
    }
    for (int I=0; I<Count; ++I) if (!Labels[I].IsZero())
        Badge(I,float(Labels[I].X),float(Labels[I].Y),Nearest==I);
    if (Click(Nearest>=0)) Select(Nearest);
}

void AHarborHUD::Plan()
{
    using namespace HarborUI;
    using G = EHarborGlyph;
    const auto& Board = Game.Board();
    const float W = Board.Bays()*196.f+96;
    const float H = Board.Depth*93.f+246;
    const float X = (Wide-W)*.5f;
    const float Y = (High-H)*.5f;
    const float Bottom = Y+H-130;
    Solid(0,164,Wide,High-272,Deep,.22f);
    Panel(X,Y+6,W,H,Deep);
    Panel(X,Y,W,H,Night);
    Label(T(TEXT("Plán móla"),TEXT("Cargo plan")),X+38,Y+39,30,White);
    Label(Book.Night?T(TEXT("Uzavreté mólo neprijíma ani nevydáva náklad."),TEXT("A closed bay cannot send or receive cargo.")):
        T(TEXT("Presúvať môžeš len horný kontajner."),TEXT("Only the top container can move.")),X+39,Y+76,20,Mist,false,false,W-150);
    if (Button(G::Close,TEXT(""),TEXT(""),X+W-85,Y+25,48,48)) Diagram = false;
    for (int Bay=0; Bay<Board.Bays(); ++Bay)
    {
        const float CX = X+146+196*Bay;
        const bool Hot = Free() && Hit(CX-93,Y+108,186,H-130);
        Panel(CX-91,Y+108,182,H-130,Hot?Glow:Blue);
        for (int J=0; J<Board.Depth; ++J)
        {
            const int Hue = Board.At(Game.State,Bay,J);
            const float CY = Bottom-42-J*93;
            Panel(CX-81,CY-40,162,80,Deep);
            if (!Hue)
            {
                Solid(CX-15,CY-2,30,4,Edge);
                continue;
            }
            Panel(CX-81,CY-40,162,74,FPort::Paint[Hue]);
            for (int K=-6; K<=6; ++K) Solid(CX+K*12,CY-34,4,61,Night,.2f);
            Panel(CX-37,CY-24,74,43,Night);
            for (int K=0; K<Hue; ++K)
                Solid(CX-3+(K-(Hue-1)*.5f)*12,CY-15,6,25,White);
        }
        Badge(Bay,CX,Bottom+65,Hot);
        if (Click(Hot)) Select(Bay);
    }
}

void AHarborHUD::Menu()
{
    using namespace HarborUI;
    using G = EHarborGlyph;
    const float X = (Wide-1032)*.5f;
    const float Y = (High-640)*.5f;
    Shade(X,Y,1032,640);
    Label(T(TEXT("Prestávka"),TEXT("On break")),X+47,Y+62,42,White);
    Label(T(TEXT("AKO HRAŤ"),TEXT("YARD RULES")),X+48,Y+131,17,Sand);
    Label(T(TEXT("1.  Vyber horný kontajner."),TEXT("1.  Pick a top container.")),X+48,Y+178,22,White);
    Label(T(TEXT("2.  Vyber mólo s voľným miestom."),TEXT("2.  Pick a bay with room.")),X+48,Y+218,22,White);
    Label(T(TEXT("3.  Zoraď náklad podľa pruhov."),TEXT("3.  Match each bay’s stripe count.")),X+48,Y+258,22,White);
    Label(Book.Night?T(TEXT("Dodrž limit. Uzávery čítaj zľava doprava."),TEXT("Meet the limit. Read closures left to right.")):
        T(TEXT("Rezerva vpravo slúži na odkladanie."),TEXT("Use the spare bay on the right to park cargo.")),X+48,Y+315,20,Mist,false,false,443);
    Label(Book.Night?T(TEXT("Mólo s krížikom je na jeden ťah uzavreté."),TEXT("The marked bay is closed for one lift.")):
        T(TEXT("Nakoniec musí zostať prázdna."),TEXT("Leave it empty when you finish.")),X+48,Y+346,20,Mist,false,false,443);
    Solid(X+48,Y+389,428,2,Blue);
    Label(T(TEXT("OVLÁDANIE"),TEXT("CONTROLS")),X+48,Y+428,17,Sand);
    const auto Help = [&](int Row, const FString& Key, const FString& Action)
    {
        const float CY = Y+473+35*Row;
        Label(Key,X+48,CY,19,Mist,false,true,149);
        Label(Action,X+205,CY,19,White,false,false,285);
    };
    Help(0,TEXT("1 – 5"),T(TEXT("Výber móla"),TEXT("Pick a bay")));
    Help(1,TEXT("Q / E      C"),T(TEXT("Otáčanie a stred kamery"),TEXT("Orbit and centre camera")));
    Help(2,TEXT("V      H      D"),T(TEXT("Plán, tip, ukážka"),TEXT("Plan, hint, demo")));
    Help(3,TEXT("Z      R"),T(TEXT("Späť, odznova"),TEXT("Undo, restart")));
    Help(4,TEXT("N"),T(TEXT("Denná a nočná služba"),TEXT("Day shift and night watch")));

    const auto Yes = T(TEXT("Zap."),TEXT("On"));
    const auto No = T(TEXT("Vyp."),TEXT("Off"));
    const FString Captions[MenuCount]{
        T(TEXT("Pokračovať"),TEXT("Resume")),
        T(TEXT("Denník zmien"),TEXT("Shift log")),
        Book.Night?T(TEXT("Denná zmena"),TEXT("Day shift")):T(TEXT("Zamiešať náklad"),TEXT("Shuffle cargo")),
        Book.Night?T(TEXT("Odznova"),TEXT("Restart")):T(TEXT("Pôvodné rozloženie"),TEXT("Original layout")),
        T(TEXT("Obmedziť pohyb"),TEXT("Reduce motion")),
        T(TEXT("Zvuk"),TEXT("Sound")),
        T(TEXT("Jazyk"),TEXT("Language")),
        T(TEXT("Väčšie písmo"),TEXT("Large text")),
        T(TEXT("Ukončiť hru"),TEXT("Quit game"))
    };
    const FString Keys[MenuCount]{TEXT("Esc"),TEXT("Tab"),TEXT(""),TEXT(""),TEXT("M"),TEXT("S"),TEXT("L"),TEXT("T"),TEXT("")};
    for (int I=0; I<MenuCount; ++I)
    {
        const float CX = X+523;
        const float CY = Y+28+I*59;
        const bool Hot = Hit(CX,CY,462,56);
        const bool Focus = Cursor==I;
        const uint32 Ink = Focus?Deep:White;
        Panel(CX,CY,462,56,Focus?Sand:Hot?Glow:Blue);
        Label(Captions[I],CX+23,CY+28,21,Ink,false,true,I>=4 && I<=7?233:353);
        if (I>=4 && I<=7)
        {
            const FString Setting = I==6 ? T(TEXT("Slovenčina"),TEXT("English")) : (I==5?Sound:I==7?LargePrint:Port.Reduced)?Yes:No;
            Label(Setting,CX+323,CY+28,19,Focus?Deep:Mint,true,true,118);
        }
        if (!Keys[I].IsEmpty())
        {
            Panel(CX+391,CY+12,50,32,Focus?0xF5A724:Deep);
            Label(Keys[I],CX+416,CY+28,16,Focus?Deep:Mist,true);
        }
        else Icon(G::Right,CX+416,CY+28,Ink,.85f);
        if (Click(Hot)) { Cursor = I; MenuAction(I); return; }
    }
    const FString HelpText = Cursor==2 && Book.Night ?
        T(TEXT("Nočná služba zostane otvorená."),TEXT("Your night watch will stay open.")) :
        Cursor==2 || Cursor==3 ?
        T(TEXT("Nahradí aktuálne rozloženie a vynuluje ťahy."),TEXT("Replaces this layout and resets your lifts.")) :
        T(TEXT("Šípky vyberajú, Enter potvrdí výber."),TEXT("Use the arrows to choose and Enter to confirm."));
    Label(HelpText,X+754,Y+588,18,Mist,true,false,462);
}

void AHarborHUD::Picker()
{
    using namespace HarborUI;
    using G = EHarborGlyph;
    const float X = (Wide-1128)*.5f;
    const float Y = (High-678)*.5f;
    Shade(X,Y,1128,678);
    Label(Book.Night?T(TEXT("Nočná služba"),TEXT("Night watch")):T(TEXT("Denník zmien"),TEXT("Shift log")),X+46,Y+58,40,White);
    Icon(G::Check,X+488,Y+59,Mint);
    Label(Slovak?FString::Printf(TEXT("Hotovo  %d / %d"),Book.Finished(),Stages):
        FString::Printf(TEXT("Cleared  %d / %d"),Book.Finished(),Stages),X+512,Y+59,21,White);
    Icon(G::Medal,X+741,Y+59,Sand,1.3f);
    Label(Slovak?FString::Printf(TEXT("Na minimum  %d / %d"),Book.Finished(true),Stages):
        FString::Printf(TEXT("At par  %d / %d"),Book.Finished(true),Stages),X+766,Y+59,21,White);
    if (Button(G::Close,TEXT(""),TEXT(""),X+1030,Y+32,52,52))
    {
        Open(FromBreak?EHarborSheet::Break:EHarborSheet::Play);
        return;
    }
    for (int I=0; I<Stages; ++I)
    {
        const auto Stage = Harbor::Schedule[I];
        const float CY = Y+113+117*(I/3);
        if (I%3==0)
        {
            const int N = Stage.Colors+1;
            const FString Bays = Slovak ? (N==5 ? FString(TEXT("5 mól")) :
                FString::Printf(TEXT("%d móla"),N)) : FString::Printf(TEXT("%d bays"),N);
            Label(Bays,X+48,CY+36,23,White);
            Label(Slovak?FString::Printf(TEXT("%d vrstvy"),Stage.Depth) :
                FString::Printf(TEXT("%d tiers"),Stage.Depth),X+48,CY+70,19,Mist,false,false);
        }
        const float CX = X+187+304*(I%3);
        const bool Hot = Hit(CX,CY,288,101);
        const bool Current = I == Game.Level;
        const bool Focus = I == Cursor;
        const bool Parked = Book.InProgress(Game,I);
        const int Record = Book.Best[I];
        const uint32 Ink = Focus?Deep:White;
        const uint32 Soft = Focus?Night:Mist;
        Panel(CX,CY,288,101,Focus?Sand:Hot?Glow:Blue);
        Label(FString::Printf(TEXT("%02d"),I+1),CX+21,CY+32,29,Ink);
        if (Current || Parked)
        {
            const FString State = Current ? T(TEXT("TERAZ"),TEXT("CURRENT")) : T(TEXT("POKRAČOVAŤ"),TEXT("RESUME"));
            Label(State,CX+146,CY+32,15,Focus?Night:Mint,true,true,147);
        }
        if (Record)
            Icon(Record==Stage.Minimum?G::Medal:G::Check,CX+250,CY+31,Focus?Deep:Record==Stage.Minimum?Sand:Mint,1.25f);
        const auto Best = Record?FString::FromInt(Record):FString(TEXT("–"));
        Label(Slovak?FString::Printf(TEXT("Minimum  %d     Rekord  %s"),Stage.Minimum,*Best):
            FString::Printf(TEXT("Par  %d      Best  %s"),Stage.Minimum,*Best),CX+22,CY+71,19,Soft,false,true,250);
        if (Click(Hot)) { Visit(I); return; }
    }
    Label(T(TEXT("Šípky vyberajú   /   Enter otvorí zmenu   /   Esc späť"),
        TEXT("Arrows to select   /   Enter to open   /   Esc to return")),X+48,Y+618,18,White,false,true,492);
    Label(Book.Night?T(TEXT("Nočné výsledky platia do ukončenia hry."),TEXT("Night results last until you quit.")):
        T(TEXT("Rozpracované zmeny zostanú otvorené do konca hry."),
        TEXT("Unfinished shifts stay open until you quit.")),X+565,Y+618,18,Mist,false,false,518);
}

void AHarborHUD::Result()
{
    using namespace HarborUI;
    using G = EHarborGlyph;
    const float X = (Wide-704)*.5f;
    const float Y = High-452;
    const bool DemoOn = Book.Demonstrating;
    const bool Perfect = Game.Turns()==Game.Par;
    const auto Headline = DemoOn ? T(TEXT("Koniec ukážky"),TEXT("Demo complete")) :
        Perfect ? T(TEXT("Bez jediného ťahu navyše"),TEXT("Right on par")) :
        T(TEXT("Loď môže odplávať"),TEXT("Cleared for departure"));
    const auto Note = DemoOn ? T(TEXT("TVOJ POSTUP ZOSTAL ZACHOVANÝ"),TEXT("YOUR POSITION IS SAFE")) :
        Book.Night ? T(TEXT("NOČNÁ SLUŽBA     /     V LIMITE"),TEXT("NIGHT WATCH     /     ON SCHEDULE")) :
        NewBest ? T(TEXT("NOVÝ REKORD"),TEXT("NEW BEST")) :
        Book.Variation ? T(TEXT("ZAMIEŠANÝ NÁKLAD"),TEXT("SHUFFLED CARGO")) : T(TEXT("ZMENA HOTOVÁ"),TEXT("SHIFT CLEARED"));
    Panel(X,Y+6,704,301,Deep);
    Panel(X,Y,704,301,Night);
    Solid(X+4,Y,696,4,Sand);
    Icon(Perfect?G::Medal:G::Check,X+52,Y+46,Sand,1.5f);
    Label(Note,X+86,Y+46,17,Sand);
    Label(Headline,X+352,Y+102,38,White,true,true,635);
    Label(Slovak?FString::Printf(TEXT("Ťahy  %d      /      Minimum  %d"),Game.Turns(),Game.Par):
        FString::Printf(TEXT("Lifts  %d      /      Par  %d"),Game.Turns(),Game.Par),X+352,Y+157,23,Mist,true);
    if (Button(G::Chart,T(TEXT("Denník"),TEXT("Logbook")),TEXT("Tab"),X+34,Y+206,228,60)) Open(EHarborSheet::Logbook);
    const FString Next = DemoOn?T(TEXT("Späť k hre"),TEXT("Return to my position")):
        Game.Level==Stages-1?T(TEXT("Prvá zmena"),TEXT("First shift")):T(TEXT("Ďalšia zmena"),TEXT("Next shift"));
    if (Button(G::Right,Next,TEXT("Enter"),X+276,Y+206,394,60,true)) Advance();
}

void AHarborHUD::Interface()
{
    Header();
    if (Playing() && !Finished())
    {
        if (Diagram) Plan();
        else MarkBays();
    }
    Footer();
    if (Sheet==EHarborSheet::Logbook) Picker();
    else if (Sheet==EHarborSheet::Break) Menu();
    else if (Finished()) Result();
}
