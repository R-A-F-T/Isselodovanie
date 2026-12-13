#include "AlderLandmarkBaker.h"
#include "AlderLandscape.h"
#include "AlderGeometry.h"
#include "AssetCompilingManager.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSourceData.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Materials/Material.h"
#include "MeshDescription.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace
{
bool SaveLandmark(UProceduralMeshComponent *Source, const FString &Name)
{
    const FString Path = TEXT("/Game/Alder/Landmarks/SM_") + Name;
    if (FPackageName::DoesPackageExist(Path))
        return true;
    const FString AssetName = FPackageName::GetLongPackageAssetName(Path);
    UPackage *Package = CreatePackage(*Path);
    UStaticMesh *Mesh = NewObject<UStaticMesh>(Package, *AssetName, RF_Public | RF_Standalone);
    auto &Model = Mesh->AddSourceModel();
    Model.BuildSettings.bRecomputeNormals = false;
    Model.BuildSettings.bRecomputeTangents = false;
    Model.BuildSettings.bGenerateLightmapUVs = false;
    Model.BuildSettings.DistanceFieldResolutionScale = 1.5f;
    Mesh->GetNaniteSettings().bEnabled = true;

    FMeshDescription Description;
    FStaticMeshAttributes Attr(Description);
    Attr.Register();
    auto UVs = Attr.GetVertexInstanceUVs();
    UVs.SetNumChannels(1);
    auto Positions = Attr.GetVertexPositions();
    auto Normals = Attr.GetVertexInstanceNormals();
    auto Tangents = Attr.GetVertexInstanceTangents();
    auto Colors = Attr.GetVertexInstanceColors();
    auto Signs = Attr.GetVertexInstanceBinormalSigns();
    auto Slots = Attr.GetPolygonGroupMaterialSlotNames();
    for (int32 SectionIndex = 0; SectionIndex < Source->GetNumSections(); ++SectionIndex)
    {
        const FProcMeshSection *Section = Source->GetProcMeshSection(SectionIndex);
        if (!Section || Section->ProcIndexBuffer.IsEmpty())
            continue;
        const FName Slot(*FString::Printf(TEXT("Surface_%d"), SectionIndex));
        const FString Family = AlderGeo::Family(SectionIndex);
        const FString MaterialPath = TEXT("/Game/Alder/Surfaces/M_Alder_") + Family + TEXT(".M_Alder_") + Family;
        auto *Material = LoadObject<UMaterialInterface>(nullptr, *MaterialPath);
        if (!Material)
            return false;
        Mesh->GetStaticMaterials().Emplace(Material, Slot, Slot);
        const FPolygonGroupID Group = Description.CreatePolygonGroup();
        Slots[Group] = Slot;
        TArray<FVertexID> Points;
        Points.Reserve(Section->ProcVertexBuffer.Num());
        for (const FProcMeshVertex &V : Section->ProcVertexBuffer)
        {
            FVertexID Point = Description.CreateVertex();
            Positions[Point] = FVector3f(V.Position);
            Points.Add(Point);
        }
        for (int32 Index = 0; Index + 2 < Section->ProcIndexBuffer.Num(); Index += 3)
        {
            TArray<FVertexInstanceID, TInlineAllocator<3>> Corners;
            for (int32 K = 0; K < 3; ++K)
            {
                const int32 VIndex = Section->ProcIndexBuffer[Index + K];
                const auto &V = Section->ProcVertexBuffer[VIndex];
                const FVertexInstanceID Corner = Description.CreateVertexInstance(Points[VIndex]);
                Normals[Corner] = FVector3f(V.Normal);
                Tangents[Corner] = FVector3f(V.Tangent.TangentX);
                Signs[Corner] = V.Tangent.bFlipTangentY ? -1.f : 1.f;
                const auto C = V.Color.ReinterpretAsLinear();
                Colors[Corner] = FVector4f(C.R, C.G, C.B, C.A);
                UVs.Set(Corner, 0, FVector2f(V.UV0));
                Corners.Add(Corner);
            }
            Description.CreatePolygon(Group, MakeArrayView(Corners));
        }
    }
    if (!Description.Triangles().Num())
        return false;
    Mesh->CreateMeshDescription(0, MoveTemp(Description));
    Mesh->CommitMeshDescription(0);
    Mesh->Build(false);
    FAssetCompilingManager::Get().FinishAllCompilation();
    FAssetRegistryModule::AssetCreated(Mesh);
    Package->MarkPackageDirty();
    const FString File = FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
    FSavePackageArgs Save;
    Save.TopLevelFlags = RF_Public | RF_Standalone;
    Save.SaveFlags = SAVE_NoError;
    return UPackage::SavePackage(Package, Mesh, *File, Save);
}
} // namespace

bool UAlderLandmarkBaker::BakeLandmarks()
{
    UWorld *Preview = UWorld::CreateWorld(EWorldType::EditorPreview, false);
    if (!Preview)
        return false;
    AAlderLandscape *Actor = Preview->SpawnActor<AAlderLandscape>();
    bool Success = (Actor != nullptr);
    if (Actor)
    {
        Actor->PrepareLandmarksForEditor();
        TArray<UProceduralMeshComponent *> Pieces;
        Actor->GetComponents(Pieces);
        for (const TCHAR *Name : {TEXT("Trestle"), TEXT("Headworks")})
        {
            const FName Tag(*(FString(TEXT("AlderBake_")) + Name));
            auto **Found = Pieces.FindByPredicate(
                [Tag](const UProceduralMeshComponent *Piece) { return Piece && Piece->ComponentHasTag(Tag); });
            if (!Found || !SaveLandmark(*Found, Name))
            {
                Success = false;
                break;
            }
        }
    }
    Preview->DestroyWorld(false);
    return Success;
}
