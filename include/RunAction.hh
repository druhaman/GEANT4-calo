#ifndef RunAction_h
#define RunAction_h 1

#include "G4Accumulable.hh"
#include "G4UserRunAction.hh"
#include "globals.hh"

// -----------------------------------------------------------------------------
// RunAction — действия в начале и в конце «запуска» (run = /run/beamOn N).
//  * открывает/закрывает выходной файл с таблицей (ntuple) событий;
//  * считает среднее и RMS полного сигнала в сцинтилляторах и печатает итог.
// -----------------------------------------------------------------------------
class RunAction : public G4UserRunAction
{
  public:
    RunAction();
    ~RunAction() override = default;

    void BeginOfRunAction(const G4Run*) override;
    void EndOfRunAction(const G4Run*) override;

    // Вызывается из EventAction в конце каждого события.
    void AddEvent(G4double eSci, G4double eAbs);

  private:
    G4Accumulable<G4double> fSumSci = 0.;
    G4Accumulable<G4double> fSumSci2 = 0.;
    G4Accumulable<G4double> fSumAbs = 0.;
};

#endif
