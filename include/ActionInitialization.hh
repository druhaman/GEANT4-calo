#ifndef ActionInitialization_h
#define ActionInitialization_h 1

#include "G4VUserActionInitialization.hh"

// -----------------------------------------------------------------------------
// ActionInitialization — «регистрирует» все пользовательские действия.
// В многопоточном режиме Build() вызывается для каждого рабочего потока
// (у каждого потока свои копии действий), BuildForMaster() — для главного.
// -----------------------------------------------------------------------------
class ActionInitialization : public G4VUserActionInitialization
{
  public:
    void BuildForMaster() const override;
    void Build() const override;
};

#endif
