#include "HarborMode.h"
#include "HarborHUD.h"

AHarborMode::AHarborMode()
{
    DefaultPawnClass = nullptr;
    HUDClass = AHarborHUD::StaticClass();
}
