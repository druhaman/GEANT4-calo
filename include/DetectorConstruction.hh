#ifndef DetectorConstruction_h
#define DetectorConstruction_h 1

#include "G4VUserDetectorConstruction.hh"
#include "globals.hh"

class G4GenericMessenger;
class G4LogicalVolume;

// Число слоёв калориметра. Оно фиксировано, т.к. от него зависит число
// столбцов в выходной таблице (ntuple).
constexpr G4int kNofLayers = 10;

// -----------------------------------------------------------------------------
// DetectorConstruction — описывает геометрию и материалы:
//   Мир (воздух) -> Калориметр -> 10 x Слой -> [Поглотитель(Fe) + Сцинтиллятор(PbWO4)]
// Толщины слоёв можно менять командами во время работы программы:
//   /calo/absThickness   5 cm
//   /calo/scintThickness 1 cm
//   /run/reinitializeGeometry
// -----------------------------------------------------------------------------
class DetectorConstruction : public G4VUserDetectorConstruction
{
  public:
    DetectorConstruction();
    ~DetectorConstruction() override;

    G4VPhysicalVolume* Construct() override;

    const G4LogicalVolume* GetAbsorberLV() const { return fAbsorberLV; }
    const G4LogicalVolume* GetScintLV() const { return fScintLV; }

  private:
    void DefineMaterials();
    void DefineCommands();

    G4double fCaloSizeXY = 0.;     // поперечный размер 20 см x 20 см
    G4double fAbsThickness = 0.;   // толщина железа в слое
    G4double fScintThickness = 0.; // толщина вольфрамата свинца в слое

    G4LogicalVolume* fAbsorberLV = nullptr;
    G4LogicalVolume* fScintLV = nullptr;

    G4GenericMessenger* fMessenger = nullptr;
};

#endif
