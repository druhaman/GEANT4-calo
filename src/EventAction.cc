#include "EventAction.hh"

#include "RunAction.hh"

#include "G4AnalysisManager.hh"
#include "G4Event.hh"
#include "G4SystemOfUnits.hh"

void EventAction::BeginOfEventAction(const G4Event*)
{
  fEabs.fill(0.);
  fEsci.fill(0.);
}

void EventAction::EndOfEventAction(const G4Event*)
{
  G4double sumSci = 0., sumAbs = 0.;
  for (G4int i = 0; i < kNofLayers; ++i) {
    sumSci += fEsci[i];
    sumAbs += fEabs[i];
  }
  fRunAction->AddEvent(sumSci, sumAbs);

  // Записываем строку таблицы. Внутренние единицы Geant4 — МэВ, мм, нс;
  auto am = G4AnalysisManager::Instance();
  G4int col = 0;
  am->FillNtupleDColumn(col++, sumSci / GeV);
  am->FillNtupleDColumn(col++, sumAbs / GeV);
  for (G4int i = 0; i < kNofLayers; ++i) am->FillNtupleDColumn(col++, fEsci[i] / GeV);
  for (G4int i = 0; i < kNofLayers; ++i) am->FillNtupleDColumn(col++, fEabs[i] / GeV);
  am->AddNtupleRow();
}
