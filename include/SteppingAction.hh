#ifndef SteppingAction_h
#define SteppingAction_h 1

#include "G4UserSteppingAction.hh"

class DetectorConstruction;
class EventAction;

// -----------------------------------------------------------------------------
// SteppingAction — вызывается на КАЖДОМ шаге каждой частицы.
// Если шаг сделан в поглотителе или сцинтилляторе, добавляет выделенную на
// этом шаге энергию к соответствующему слою.
// -----------------------------------------------------------------------------
class SteppingAction : public G4UserSteppingAction
{
  public:
    SteppingAction(const DetectorConstruction* det, EventAction* evt)
      : fDetector(det), fEventAction(evt) {}
    ~SteppingAction() override = default;

    void UserSteppingAction(const G4Step* step) override;

  private:
    const DetectorConstruction* fDetector = nullptr;
    EventAction* fEventAction = nullptr;
};

#endif
