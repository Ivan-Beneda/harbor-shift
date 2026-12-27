#include "HarborHUD.h"

#include "Application/SlateApplicationBase.h"
#include "CanvasItem.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/SlateRenderer.h"
#include "Engine/Canvas.h"
#include "InputCoreTypes.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

#include "InstrumentPalette.h"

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
    Chassis(X,Y,W,H,HarborUI::Night,true);
    StripesTape(X+36,Y+5,118,10,HarborUI::Sand,HarborUI::Deep);
    StripesTape(X+W-154,Y+5,118,10,HarborUI::Sand,HarborUI::Deep);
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
        case G::Weight:
            Arc(0,-7,4,0,360); L(-8,-3,8,-3); L(8,-3,11,10);
            L(11,10,-11,10); L(-11,10,-8,-3);
            L(-5,3,5,3,1.8f); L(0,0,0,6,1.8f); break;
        case G::Ledger:
            L(-9,-11,9,-11); L(9,-11,9,11); L(9,11,-9,11); L(-9,11,-9,-11);
            for (int I : {-5,0,5}) { L(-12,I,-7,I,1.6f); L(-3,I,5,I,1.6f); }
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
    const uint32 Base = Active ? Hot ? 0xFFD476 : Sand : Hot ? Glow : Enabled ? Blue : 0x222C2F;
    const uint32 Ink = Active ? Deep : Enabled ? White : Dim;
    const bool Pressed = Hot && PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
    const float ShiftY = Pressed ? 2 : 0;
    const float Mid = Y+H*.5f+ShiftY;
    Panel(X,Y,W,H+4,0x080F12);
    Panel(X+1,Y+1+ShiftY,W-2,H+1-ShiftY,Active?0x9E6C19:0x142126);
    Panel(X+2,Y+2+ShiftY,W-4,H-4,Base);
    Solid(X+6,Y+2+ShiftY,W-12,2,Active?White:Enabled?0x829497:Edge,.75f);
    Solid(X+6,Y+H-4+ShiftY,W-12,2,Deep,.33f);
    if (Hot && !Pressed) Solid(X+6,Y+H-5,W-12,3,Active?Deep:Mint);
    const bool WithIcon = Shape != EHarborGlyph::None;
    const float Left = X + (WithIcon ? 41 : 10);
    const float KeyW = Key.IsEmpty()?0:Key.Len()>3?59.f:Key.Len()>2?40.f:28.f;
    const float Right = X+W-KeyW-10;
    if (WithIcon) Icon(Shape,Title.IsEmpty()?X+W*.5f:X+24,Mid,Ink,.9f);
    Label(Title,(Left+Right)*.5f,Mid,20,Ink,true,true,Right-Left-6);
    if (!Key.IsEmpty())
    {
        Solid(Right,Mid-14,KeyW,29,Active?0xDF9716:Deep);
        Solid(Right,Mid+13,KeyW,2,Active?White:Edge,.55f);
        Label(Key,Right+KeyW*.5f,Mid,16,Active?Deep:Enabled?Mist:Dim,true,true,KeyW-4);
    }
    return Click(Hot);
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
    Solid(0,Y-6,Wide,6,Deep,.5f);
    Solid(0,Y,Wide,108,Night);
    Solid(0,Y,Wide,3,Edge);
    Solid(0,Y+3,Wide,3,Deep);
    Readout(Margin,Y+14,R-Margin-764,83);
    for (float At : {Margin-18,R+18})
        for (float Top : {Y+20,Y+86}) Bolt(At,Top);
    const uint32 Light = Flash>0 || Missed()?Rust:Tip || Finished()?Mint:Sand;
    Signal(Margin+27,Y+38,Light);
    StripesTape(Margin+14,Y+62,28,10,Light,Deep);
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
        for (int I=0; I<24; ++I)
            Solid(Margin+48+I*18,Y+84,15,4,Port.Progress*24>I?Sand:Edge);
    }
    else if (Missed())
    {
        Kicker = T(TEXT("MIMO LIMITU"),TEXT("MISSED WINDOW"));
        Copy = T(TEXT("Do limitu sa už nezmestíš. Vráť ťah."),TEXT("The route no longer fits. Undo the last lift."));
    }
    else if (Tip)
    {
        Kicker = Book.Balance && Remaining > Game.Hint().Distance ?
            (Slovak ? FString::Printf(TEXT("ROZBOR     /     ZVOLENÁ CESTA  %d"),Remaining) :
                FString::Printf(TEXT("PREVIEW     /     CHOSEN ROUTE  %d"),Remaining)) :
            (Slovak ? FString::Printf(TEXT("TIP     /     DO CIEĽA OSTÁVA ŤAHOV  %d"),Remaining) :
            FString::Printf(TEXT("HINT     /     LIFTS TO GO  %d"),Remaining));
        Copy = (Slovak ? FString::Printf(TEXT("Presuň kontajner z móla %d na mólo %d."),
            Advice.From+1,Advice.To+1) :
            FString::Printf(TEXT("Move the top container from bay %d to bay %d."),
            Advice.From+1,Advice.To+1));
    }
    else if (Book.Balance && Source>=0)
    {
        const int Bars = Game.Board().At(Game.State,Source,Game.Board().Height(Game.State,Source)-1);
        Kicker = Slovak ? FString::Printf(TEXT("MÓLO  %d     /     VÝŠKA  %d     /     ROZSAH  0 – 6"),Source+1,Game.Notch) :
            FString::Printf(TEXT("BAY  %d     /     HEIGHT  %d     /     RANGE  0 – 6"),Source+1,Game.Notch);
        Copy = Slovak ? FString::Printf(TEXT("Doľava  −%d     /     Doprava  +%d     /     Vyber cieľ."),Bars,Bars) :
            FString::Printf(TEXT("Left  −%d     /     Right  +%d     /     Choose a destination."),Bars,Bars);
    }
    else if (Book.Balance)
    {
        Kicker = T(TEXT("PROTIVÁHA     /     "),TEXT("COUNTERWEIGHT     /     ")) +
            BalanceName(Game.Level).ToUpper() + TEXT("     /     0 – 6");
        Copy = BalanceTip();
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
    Label(Kicker,Margin+50,Y+38,18,Light,false,true,R-Margin-832);
    Label(Copy,Margin+50,Y+67,22,White,false,true,R-Margin-832);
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
    // Number plate and destination mark occupy separate engraved fields.
    Panel(X-66,Y-25,132,55,Deep);
    Panel(X-65,Y-26,130,51,Base);
    Solid(X-59,Y-23,118,2,Bright?White:Edge,.7f);
    Solid(X-58,Y+19,116,3,Accent);
    Solid(X-58,Y-17,41,33,Bright?Deep:0x091A1D);
    Led(Bay+1,X-37,Y-1,21,1,Bright?Base:White);
    if (Spare)
        Label(T(TEXT("Rezerva"),TEXT("Spare")),X+18,Y,18,Ink,true,true,78);
    else for (int I=0; I<=Bay; ++I) Solid(X+14+(I-Bay*.5f)*13,Y-12,7,24,Accent);
    if (Book.Balance && Open)
    {
        const int N = Game.Preview({Source,Bay});
        const bool Fits = Harbor::Counterweight::Fits(N);
        Solid(X-66,Y-60,132,37,Fits?Mint:Rust);
        if (!Fits) StripesTape(X-66,Y-65,132,7,Deep,Rust);
        else if (Target) Solid(X-66,Y-65,132,7,White);
        Icon(Fits?EHarborGlyph::Weight:EHarborGlyph::Close,X-43,Y-40,Deep,.74f);
        Label(FString::Printf(TEXT("%d %+d = %d"),Game.Notch,N-Game.Notch,N),X+15,Y-40,19,Deep,true,true,91);
    }
    else if (Closed)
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
    Chassis(X,Y,W,H,0x142F34,true);
    for (float I=25; I<W-20; I+=24) Solid(X+I,Y+94,1,H-112,0xBEE9DF,.07f);
    for (float I=94; I<H-12; I+=24) Solid(X+21,Y+I,W-42,1,0xBEE9DF,.07f);
    Solid(X+28,Y+94,W-56,2,0x679996);
    Label(T(TEXT("Plán móla"),TEXT("Cargo plan")),X+38,Y+39,30,White);
    Label(Book.Balance?T(TEXT("Vľavo odčítaj pruhy, vpravo pripočítaj. Traf označenú výšku."),
        TEXT("Left subtracts stripes, right adds. Finish at the marked height.")):
        Book.Night?T(TEXT("Uzavreté mólo neprijíma ani nevydáva náklad."),TEXT("A closed bay cannot send or receive cargo.")):
        T(TEXT("Presúvať môžeš len horný kontajner."),TEXT("Only the top container can move.")),X+39,Y+76,20,Mist,false,false,W-150);
    if (Button(G::Close,TEXT(""),TEXT(""),X+W-85,Y+25,48,48)) Diagram = false;
    for (int Bay=0; Bay<Board.Bays(); ++Bay)
    {
        const float CX = X+146+196*Bay;
        const bool Hot = Free() && Hit(CX-93,Y+108,186,H-130);
        Solid(CX-91,Y+108,182,H-130,Hot?Glow:Blue,.77f);
        for (int J=0; J<=Board.Depth; ++J)
            Solid(CX-91,Bottom-93*J,9,2,0xACD7D1);
        for (int J=0; J<Board.Depth; ++J)
        {
            const int Hue = Board.At(Game.State,Bay,J);
            const float CY = Bottom-42-J*93;
            Panel(CX-81,CY-40,162,80,Deep);
            if (!Hue)
            {
                Solid(CX-15,CY-2,30,4,Edge);
                Solid(CX-2,CY-15,4,30,Edge);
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

void AHarborHUD::Interface()
{
    Header();
    if (Playing() && !Finished())
    {
        if (Diagram) Plan();
        else MarkBays();
    }
    Footer();
    if (Sheet==EHarborSheet::Planner) Planner();
    else if (Sheet==EHarborSheet::Logbook) Picker();
    else if (Sheet==EHarborSheet::Break) Menu();
    else if (Finished()) Result();
}
