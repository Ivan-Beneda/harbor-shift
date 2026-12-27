#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Logbook.h"
#include "Port.h"
#include "HarborHUD.generated.h"

enum class EHarborSheet { Play, Break, Logbook, Planner };
enum class EHarborGlyph
{
    None, Crane, Undo, Restart, Chart, Play, Stop, Sound, Muted,
    Left, Right, Down, Check, Close, Centre, OrbitLeft, OrbitRight, Lamp, Menu, Pause, Medal, Moon, Sun, Weight, Ledger
};
enum class EHarborCue { Select, Tip, Reject, Catch, Place, Clear, Drive };

UCLASS()
class HARBORSHIFT_API AHarborHUD final : public AHUD
{
    GENERATED_BODY()

public:
    AHarborHUD();
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY() TObjectPtr<UStaticMesh> BoxAsset;
    UPROPERTY() TObjectPtr<UStaticMesh> CylinderAsset;
    UPROPERTY() TObjectPtr<UStaticMesh> ConeAsset;
    UPROPERTY() TObjectPtr<UMaterialInterface> MaterialAsset;
    FPort Port;
    Harbor::Shift Game;
    Harbor::Logbook Book;
    Harbor::Logbook OtherBook;
    Harbor::Logbook BalanceBook;
    Harbor::Move NextMove;
    Harbor::Move Advice;
    EHarborSheet Sheet = EHarborSheet::Play;
    static constexpr int MenuCount = 9;
    int Cursor = 0;
    int Source = -1;
    int Frames = 0;
    int Remaining = 0;
    bool Slovak = false;
    bool Sound = true;
    bool Diagram = false;
    bool LargePrint = false;
    bool DidSave = false;
    bool NewBest = false;
    bool Clicking = false;
    bool Hover = false;
    bool FromBreak = false;
    bool Validation = false;
    bool ProfileReady = false;
    double SaveWait = -1.;
    void ReadProfile(int& First, int& Service);
    void SaveProfile();
    void Changed() { if (ProfileReady) SaveWait = .2; }
    float Scale = 1;
    float Wide = 1600;
    float High = 900;
    float Margin = 40;
    double Angle = FPort::HomeAngle;
    double Autowait = 0;
    double Flash = 0;
    FString Message;
    FVector2D Mouse = FVector2D::ZeroVector;

    FString T(const TCHAR* SK, const TCHAR* EN) const;
    void Load(int Number, unsigned Variation = 0);
    void Visit(int Number);
    void ResetView();
    void Demo();
    void Advance();
    void SaveResult();
    void Cancel();
    void Select(int Bay);
    void Transfer(Harbor::Move Move);
    void Back();
    void Hint();
    void Input(double Dt);
    void Open(EHarborSheet Page);
    void MenuAction(int Row);
    void Notice(FString Line);
    void Cue(EHarborCue Kind);
    void VerifyFrame();
    void BalanceCheck();
#if !UE_BUILD_SHIPPING
    Harbor::Word CheckState = 0;
    Harbor::Move CheckMove;
    double CheckTide = 0;
    void BoardCheck();
    void WatchCheck();
    void BalanceFilm();
    void ProfileCheck(bool Reading);
    TArray<int16> FilmAudio;
    void Showcase();
#endif
    bool Free() const;
    bool Missed() const;
    void ChangeService(bool Weight = false);
    void Gauge();
    void Planner();
    void OpenPlanner();
    void Compare(int Index);
    TArray<Harbor::Move> CandidateMoves;
    FString BalanceTip() const;
    FString BalanceName(int Index) const;
    void UpdateService();
    void Timetable();
    bool Playing() const;
    bool Finished() const;

    void Interface();
    void Header();
    void Bolt(float X,float Y);
    void StripesTape(float X,float Y,float W,float H,uint32 Ink,uint32 Base);
    void Chassis(float X,float Y,float W,float H,uint32 Face,bool Screws=false);
    void Led(int Value,float X,float Y,float Height,int Digits,uint32 RGB);
    void Logotype(float X,float Y);
    void Signal(float X,float Y,uint32 RGB);
    void Manual(float X,float Y,float W,float H);
    void Readout(float X,float Y,float W,float H);
    float LampHeat = 0;
    float RailNudge = 0;
    double ArrivalTime = 0;
    void Footer();
    void MarkBays();
    void Plan();
    void Menu();
    void Picker();
    void Result();
    void Badge(int Bay, float X, float Y, bool Hot);
    void Shade(float X, float Y, float W, float H);
    void Solid(float X, float Y, float W, float H, uint32 RGB, float Alpha=1.0f);
    void Panel(float X, float Y, float W, float H, uint32 RGB);
    void Line(float X1, float Y1, float X2, float Y2, float Thickness, uint32 RGB);
    void Icon(EHarborGlyph Shape, float X, float Y, uint32 RGB, float Size=1);
    void Label(const FString& Value, float X, float Y, float Size, uint32 RGB,
        bool Center=false, bool Bold=true, float Limit=0);
    bool Button(EHarborGlyph Shape, const FString& Title, const FString& Key,
        float X, float Y, float W, float H, bool Active=false, bool Enabled=true);
    bool Hit(float X, float Y, float W, float H) const;
    bool Click(bool Hot);
};
