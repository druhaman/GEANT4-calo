#include "PrimaryGeneratorAction.hh"

#include "G4Event.hh"
#include "G4GenericMessenger.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4SystemOfUnits.hh"
#include "Randomize.hh"

PrimaryGeneratorAction::PrimaryGeneratorAction()
{
  // по одной частице за событие.
  fParticleGun = new G4ParticleGun(1);
  fParticleGun->SetParticleDefinition(G4ParticleTable::GetParticleTable()->FindParticle("e-"));
  fParticleGun->SetParticleEnergy(15. * GeV);
  fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0., 0., 1.)); // вдоль +z

  fBeamSize = 2. * cm;

  fMessenger = new G4GenericMessenger(this, "/calo/", "Параметры калориметра");
  fMessenger->DeclarePropertyWithUnit("beamSize", "cm", fBeamSize,
                                      "Сторона квадратного пятна пучка");
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
  delete fMessenger;
  delete fParticleGun;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event *event)
{
  // Точка старта: случайная точка в квадрате beamSize x beamSize,
  // в 20 см перед передней гранью калориметра (она находится в z = 0).
  G4double x = (G4UniformRand() - 0.5) * fBeamSize;
  G4double y = (G4UniformRand() - 0.5) * fBeamSize;
  fParticleGun->SetParticlePosition(G4ThreeVector(x, y, -20. * cm));
  fParticleGun->GeneratePrimaryVertex(event);
}
