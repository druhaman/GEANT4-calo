// =============================================================================
//  calo.cc — точка входа (main) программы моделирования сэмплинг-калориметра.
//
//  Запуск:
//    ./calo                 — интерактивный режим с 3D-визуализацией (vis.mac)
//    ./calo task1.mac       — пакетный режим: выполнить макрос и выйти
//    ./calo task1.mac -t 4  — то же, но в 4 потоках
// =============================================================================
#include "ActionInitialization.hh"
#include "DetectorConstruction.hh"

#include "FTFP_BERT.hh"
#include "G4RunManagerFactory.hh"
#include "G4Threading.hh"
#include "G4UIExecutive.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "Randomize.hh"

#include <filesystem>
#include <string>

int main(int argc, char **argv)
{

  G4String macro;
  G4int nThreads = G4Threading::G4GetNumberOfCores();
  for (G4int i = 1; i < argc; ++i)
  {
    G4String arg = argv[i];
    if (arg == "-t" && i + 1 < argc)
      nThreads = std::stoi(argv[++i]);
    else
      macro = arg;
  }

  // Каталог для выходных файлов (CSV с данными по событиям).
  std::filesystem::create_directories("out");

  // Без макроса — интерактивная сессия (окно Qt или терминал).
  G4UIExecutive *ui = nullptr;
  if (macro.empty())
    ui = new G4UIExecutive(argc, argv);

  auto runManager = G4RunManagerFactory::CreateRunManager(G4RunManagerType::Default);
  runManager->SetNumberOfThreads(nThreads);

  // 1) геометрия и материалы детектора
  runManager->SetUserInitialization(new DetectorConstruction());
  // 2) физика: готовый «список физических процессов» FTFP_BERT —
  runManager->SetUserInitialization(new FTFP_BERT);
  // 3) пользовательские действия: источник частиц, сбор данных
  runManager->SetUserInitialization(new ActionInitialization());

  auto visManager = new G4VisExecutive("Quiet");
  visManager->Initialize();

  auto UImanager = G4UImanager::GetUIpointer();
  if (!ui)
  {
    // Пакетный режим
    UImanager->ApplyCommand("/control/execute " + macro);
  }
  else
  {
    // Интерактивный режим
    UImanager->ApplyCommand("/control/execute vis.mac");
    ui->SessionStart();
    delete ui;
  }

  delete visManager;
  delete runManager;
  return 0;
}
