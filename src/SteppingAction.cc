#include "SteppingAction.hh"

#include "DetectorConstruction.hh"
#include "EventAction.hh"

#include "G4Step.hh"
#include "G4TouchableHandle.hh"

void SteppingAction::UserSteppingAction(const G4Step *step)
{
  G4double edep = step->GetTotalEnergyDeposit();
  if (edep <= 0.)
    return;

  // В каком объёме находилась частица на этом шаге?
  const G4TouchableHandle &touchable = step->GetPreStepPoint()->GetTouchableHandle();
  const G4LogicalVolume *lv = touchable->GetVolume()->GetLogicalVolume();

  // Номер слоя = номер копии «материнского» объёма Layer
  if (lv == fDetector->GetScintLV())
  {
    fEventAction->AddSci(touchable->GetCopyNumber(1), edep);
  }
  else if (lv == fDetector->GetAbsorberLV())
  {
    fEventAction->AddAbs(touchable->GetCopyNumber(1), edep);
  }
}
