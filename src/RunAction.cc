#include "RunAction.hh"

#include "DetectorConstruction.hh"

#include "G4AccumulableManager.hh"
#include "G4AnalysisManager.hh"
#include "G4Run.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4UnitsTable.hh"

#include <cmath>

RunAction::RunAction()
{
  // Регистрируем «накопители»: в многопоточном режиме Geant4 сам сложит
  // значения со всех потоков в конце запуска.
  auto accManager = G4AccumulableManager::Instance();
  accManager->Register(fSumSci);
  accManager->Register(fSumSci2);
  accManager->Register(fSumAbs);

  // --- Таблица событий (ntuple) ---------------------------------------------
  // Одна строка = одно событие (одна первичная частица).
  // Формат CSV — обычный текст, читается Python/Excel/ROOT.
  auto am = G4AnalysisManager::Instance();
  am->SetDefaultFileType("csv");
  am->SetVerboseLevel(0);
  am->SetFileName("out/calo");  // имя меняется командой /analysis/setFileName

  am->CreateNtuple("calo", "Energy deposits per event [GeV]");
  am->CreateNtupleDColumn("Esci");  // сумма по всем сцинтилляторам (сигнал)
  am->CreateNtupleDColumn("Eabs");  // сумма по всем поглотителям
  for (G4int i = 0; i < kNofLayers; ++i)
    am->CreateNtupleDColumn("Esci" + std::to_string(i));  // сцинтиллятор слоя i
  for (G4int i = 0; i < kNofLayers; ++i)
    am->CreateNtupleDColumn("Eabs" + std::to_string(i));  // поглотитель слоя i
  am->FinishNtuple();
}

void RunAction::BeginOfRunAction(const G4Run*)
{
  G4AccumulableManager::Instance()->Reset();
  G4AnalysisManager::Instance()->OpenFile();
}

void RunAction::AddEvent(G4double eSci, G4double eAbs)
{
  fSumSci += eSci;
  fSumSci2 += eSci * eSci;
  fSumAbs += eAbs;
}

void RunAction::EndOfRunAction(const G4Run* run)
{
  auto am = G4AnalysisManager::Instance();
  am->Write();
  am->CloseFile();

  G4AccumulableManager::Instance()->Merge();
  G4int n = run->GetNumberOfEvent();
  if (n == 0 || !IsMaster()) return;

  G4double mean = fSumSci.GetValue() / n;
  G4double rms = std::sqrt(std::max(0., fSumSci2.GetValue() / n - mean * mean));
  G4cout << "\n=================== Итог запуска ===================\n"
         << "  Событий: " << n << "\n"
         << "  Сигнал в сцинтилляторах: <E> = " << G4BestUnit(mean, "Energy")
         << ", RMS = " << G4BestUnit(rms, "Energy") << "\n"
         << "  Энергия в поглотителях:  <E> = " << G4BestUnit(fSumAbs.GetValue() / n, "Energy")
         << "\n====================================================\n"
         << G4endl;
}
