#include "ActionInitialization.hh"

#include "DetectorConstruction.hh"
#include "EventAction.hh"
#include "PrimaryGeneratorAction.hh"
#include "RunAction.hh"
#include "SteppingAction.hh"

#include "G4RunManager.hh"

void ActionInitialization::BuildForMaster() const
{
  // Главный поток только собирает итоговую статистику запуска.
  SetUserAction(new RunAction());
}

void ActionInitialization::Build() const
{
  // Геометрия общая для всех потоков — берём её у менеджера запуска.
  auto detector = static_cast<const DetectorConstruction*>(
    G4RunManager::GetRunManager()->GetUserDetectorConstruction());

  SetUserAction(new PrimaryGeneratorAction());
  auto runAction = new RunAction();
  SetUserAction(runAction);
  auto eventAction = new EventAction(runAction);
  SetUserAction(eventAction);
  SetUserAction(new SteppingAction(detector, eventAction));
}
