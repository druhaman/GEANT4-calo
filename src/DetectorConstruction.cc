#include "DetectorConstruction.hh"

#include "G4Box.hh"
#include "G4Colour.hh"
#include "G4GenericMessenger.hh"
#include "G4GeometryManager.hh"
#include "G4LogicalVolume.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4PhysicalVolumeStore.hh"
#include "G4RunManager.hh"
#include "G4SolidStore.hh"
#include "G4SystemOfUnits.hh"
#include "G4VisAttributes.hh"

DetectorConstruction::DetectorConstruction()
{
  // Геометрия по умолчанию
  fCaloSizeXY = 20. * cm;
  fAbsThickness = 2. * cm;
  fScintThickness = 5. * mm;
  DefineCommands();
}

DetectorConstruction::~DetectorConstruction()
{
  delete fMessenger;
}

void DetectorConstruction::DefineMaterials()
{
  auto nist = G4NistManager::Instance();
  nist->FindOrBuildMaterial("G4_Fe");
  nist->FindOrBuildMaterial("G4_PbWO4");
  nist->FindOrBuildMaterial("G4_AIR");
}

G4VPhysicalVolume *DetectorConstruction::Construct()
{
  // При повторном построении (после смены толщин) чистим старую геометрию.
  G4GeometryManager::GetInstance()->OpenGeometry();
  G4PhysicalVolumeStore::GetInstance()->Clean();
  G4LogicalVolumeStore::GetInstance()->Clean();
  G4SolidStore::GetInstance()->Clean();

  DefineMaterials();
  auto nist = G4NistManager::Instance();
  auto air = nist->FindOrBuildMaterial("G4_AIR");
  auto iron = nist->FindOrBuildMaterial("G4_Fe");
  auto pwo = nist->FindOrBuildMaterial("G4_PbWO4");

  const G4double layerThickness = fAbsThickness + fScintThickness;
  const G4double caloThickness = kNofLayers * layerThickness;

  // Размеры G4Box задаются ПОЛОВИНАМИ длин сторон.

  // --- Мир: воздух, с запасом вокруг калориметра --------------------------
  const G4double worldXY = 1.5 * fCaloSizeXY;
  const G4double worldZ = 2. * caloThickness + 1. * m;
  auto worldS = new G4Box("World", worldXY / 2, worldXY / 2, worldZ / 2);
  auto worldLV = new G4LogicalVolume(worldS, air, "World");
  auto worldPV = new G4PVPlacement(nullptr, {}, worldLV, "World", nullptr, false, 0, true);

  // --- Калориметр: передняя грань в z = 0, пучок летит вдоль +z ------------
  auto caloS = new G4Box("Calorimeter", fCaloSizeXY / 2, fCaloSizeXY / 2, caloThickness / 2);
  auto caloLV = new G4LogicalVolume(caloS, air, "Calorimeter");
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, caloThickness / 2), caloLV, "Calorimeter",
                    worldLV, false, 0, true);

  // --- Слой = поглотитель + сцинтиллятор ------------------------------------
  auto layerS = new G4Box("Layer", fCaloSizeXY / 2, fCaloSizeXY / 2, layerThickness / 2);
  auto layerLV = new G4LogicalVolume(layerS, air, "Layer");
  for (G4int i = 0; i < kNofLayers; ++i)
  {
    G4double z = -caloThickness / 2 + (i + 0.5) * layerThickness;
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, z), layerLV, "Layer", caloLV, false, i, true);
  }

  // Поглотитель (железо) — первым по ходу пучка
  auto absS = new G4Box("Absorber", fCaloSizeXY / 2, fCaloSizeXY / 2, fAbsThickness / 2);
  fAbsorberLV = new G4LogicalVolume(absS, iron, "Absorber");
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, -layerThickness / 2 + fAbsThickness / 2),
                    fAbsorberLV, "Absorber", layerLV, false, 0, true);

  // Сцинтиллятор (PbWO4) — за поглотителем
  auto sciS = new G4Box("Scintillator", fCaloSizeXY / 2, fCaloSizeXY / 2, fScintThickness / 2);
  fScintLV = new G4LogicalVolume(sciS, pwo, "Scintillator");
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, layerThickness / 2 - fScintThickness / 2),
                    fScintLV, "Scintillator", layerLV, false, 0, true);

  worldLV->SetVisAttributes(G4VisAttributes::GetInvisible());
  caloLV->SetVisAttributes(G4VisAttributes::GetInvisible());
  layerLV->SetVisAttributes(G4VisAttributes::GetInvisible());
  fAbsorberLV->SetVisAttributes(G4VisAttributes(G4Colour(0.2, 0.6, 0.2, 0.6)));
  fScintLV->SetVisAttributes(G4VisAttributes(G4Colour(0.1, 0.2, 0.9, 0.6)));

  G4cout << "\n------------------------------------------------------------\n"
         << "  Калориметр: " << kNofLayers << " слоёв x [" << fAbsThickness / cm
         << " см Fe + " << fScintThickness / cm << " см PbWO4], " << fCaloSizeXY / cm << " x "
         << fCaloSizeXY / cm << " см, глубина " << caloThickness / cm << " см\n"
         << "------------------------------------------------------------\n"
         << G4endl;

  return worldPV;
}

void DetectorConstruction::DefineCommands()
{
  fMessenger = new G4GenericMessenger(this, "/calo/", "Параметры калориметра");

  auto &absCmd = fMessenger->DeclarePropertyWithUnit("absThickness", "cm", fAbsThickness,
                                                     "Толщина поглотителя (Fe) в слое");
  absCmd.SetParameterName("t", false);
  absCmd.SetRange("t>0.");
  absCmd.SetToBeBroadcasted(false);

  auto &sciCmd = fMessenger->DeclarePropertyWithUnit("scintThickness", "cm", fScintThickness,
                                                     "Толщина сцинтиллятора (PbWO4) в слое");
  sciCmd.SetParameterName("t", false);
  sciCmd.SetRange("t>0.");
  sciCmd.SetToBeBroadcasted(false);
}
