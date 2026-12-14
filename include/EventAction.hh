#ifndef EventAction_h
#define EventAction_h 1

#include "DetectorConstruction.hh"

#include "G4UserEventAction.hh"
#include "globals.hh"

#include <array>

class RunAction;

// -----------------------------------------------------------------------------
// EventAction — действия в начале и в конце каждого события.
// Хранит энерговыделение в каждом слое (отдельно в Fe и в PbWO4), которое
// SteppingAction накапливает шаг за шагом; в конце события пишет строку в ntuple.
// -----------------------------------------------------------------------------
class EventAction : public G4UserEventAction
{
  public:
    explicit EventAction(RunAction* runAction) : fRunAction(runAction) {}
    ~EventAction() override = default;

    void BeginOfEventAction(const G4Event*) override;
    void EndOfEventAction(const G4Event*) override;

    void AddAbs(G4int layer, G4double edep) { fEabs[layer] += edep; }
    void AddSci(G4int layer, G4double edep) { fEsci[layer] += edep; }

  private:
    RunAction* fRunAction = nullptr;
    std::array<G4double, kNofLayers> fEabs{};
    std::array<G4double, kNofLayers> fEsci{};
};

#endif
