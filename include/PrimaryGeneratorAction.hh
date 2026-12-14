#ifndef PrimaryGeneratorAction_h
#define PrimaryGeneratorAction_h 1

#include "G4VUserPrimaryGeneratorAction.hh"
#include "globals.hh"

class G4ParticleGun;
class G4GenericMessenger;

// -----------------------------------------------------------------------------
// PrimaryGeneratorAction — источник: параллельный пучок частиц сечением
// 2 см x 2 см, летящий вдоль оси +z на калориметр.
// Тип частицы и энергия задаются стандартными командами:
//   /gun/particle e-      (или pi-, pi0, gamma, proton ...)
//   /gun/energy   15 GeV
// Размер пятна пучка: /calo/beamSize 2 cm
// -----------------------------------------------------------------------------
class PrimaryGeneratorAction : public G4VUserPrimaryGeneratorAction
{
  public:
    PrimaryGeneratorAction();
    ~PrimaryGeneratorAction() override;

    // Вызывается Geant4 в начале КАЖДОГО события: здесь создаём первичную частицу.
    void GeneratePrimaries(G4Event* event) override;

  private:
    G4ParticleGun* fParticleGun = nullptr;
    G4double fBeamSize = 0.;
    G4GenericMessenger* fMessenger = nullptr;
};

#endif
