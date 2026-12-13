#include "Port.h"

#include "Dom/JsonObject.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace Brizka
{
using FDocument = TSharedPtr<FJsonObject>;

template <class Number>
Number Read(const uint8* Pos)
{
    Number Value;
    FMemory::Memcpy(&Value, Pos, sizeof(Number));
    return Value;
}

// This reader accepts the layout from Web/art/tug.py. The model uses a
// separate static, origin-centred mesh per material, with no textures.
struct FStream
{
    const uint8* At = nullptr;
    int32 Count = 0;
    FVector VectorAt(int32 I) const
    {
        const uint8* P = At + I * 12;
        // The glTF bow points along +X. The harbour channel runs along +Y.
        return FVector(-Read<float>(P + 8), Read<float>(P), Read<float>(P + 4));
    }
};

struct FBoat
{
    TArray<uint8> Bytes;
    FDocument Document;
    int32 Payload = 0;

    bool Open()
    {
        const FString Asset = FPaths::ProjectDir() / TEXT("Web/art/tug.glb");
        if (!FFileHelper::LoadFileToArray(Bytes, *Asset) || Bytes.Num() < 28 || Bytes.Num() > 1000000)
            return false;
        const uint8* P = Bytes.GetData();
        if (Read<uint32>(P) != 0x46546C67 || Read<uint32>(P + 4) != 2 ||
            Read<uint32>(P + 8) != uint32(Bytes.Num()) || Read<uint32>(P + 16) != 0x4E4F534A)
            return false;
        const uint32 Length = Read<uint32>(P + 12);
        if (Length > uint32(Bytes.Num() - 28)) return false;
        Payload = int32(Length) + 28;
        if (Read<uint32>(P + Payload - 4) != 0x004E4942 ||
            Read<uint32>(P + Payload - 8) != uint32(Bytes.Num() - Payload)) return false;

        FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(P + 20), int32(Length));
        FString Json(Text.Length(), Text.Get());
        auto Reader = TJsonReaderFactory<>::Create(Json);
        return FJsonSerializer::Deserialize(Reader, Document) && Document.IsValid();
    }

    bool Stream(int32 Index, bool Positions, FStream& Result) const
    {
        const auto& Refs = Document->GetArrayField(TEXT("accessors"));
        const auto& Views = Document->GetArrayField(TEXT("bufferViews"));
        if (!Refs.IsValidIndex(Index)) return false;
        const auto Ref = Refs[Index]->AsObject();
        const int32 V = Ref->GetIntegerField(TEXT("bufferView"));
        if (!Views.IsValidIndex(V)) return false;
        const auto Chunk = Views[V]->AsObject();
        int32 ChunkStart = 0, Offset = 0;
        Chunk->TryGetNumberField(TEXT("byteOffset"), ChunkStart);
        Ref->TryGetNumberField(TEXT("byteOffset"), Offset);
        if (ChunkStart < 0 || Offset < 0 || Chunk->HasField(TEXT("byteStride")) ||
            Ref->GetIntegerField(TEXT("componentType")) != (Positions ? 5126 : 5123) ||
            Ref->GetStringField(TEXT("type")) != (Positions ? TEXT("VEC3") : TEXT("SCALAR")))
            return false;
        const int32 Count = Ref->GetIntegerField(TEXT("count"));
        const int64 Size = int64(Count) * (Positions ? 12 : 2);
        const int64 Start = int64(Payload) + ChunkStart + Offset;
        if (Count < 1 || Start + Size > Bytes.Num() ||
            Offset + Size > Chunk->GetIntegerField(TEXT("byteLength"))) return false;
        Result = {Bytes.GetData() + Start, Count};
        return true;
    }

    int32 Build(UProceduralMeshComponent* Body, UMaterialInterface* Base) const
    {
        const auto& Meshes = Document->GetArrayField(TEXT("meshes"));
        const auto& Palette = Document->GetArrayField(TEXT("materials"));
        if (Meshes.Num() != 12 || Palette.Num() != 12) return 0;
        int32 Triangles = 0;
        for (int32 N = 0; N < Meshes.Num(); ++N)
        {
            const auto& Sections = Meshes[N]->AsObject()->GetArrayField(TEXT("primitives"));
            if (Sections.Num() != 1) return 0;
            const auto Part = Sections[0]->AsObject();
            const auto Fields = Part->GetObjectField(TEXT("attributes"));
            const int32 Finish = Part->GetIntegerField(TEXT("material"));
            FStream Points, Normals, Indices;
            if (!Stream(Fields->GetIntegerField(TEXT("POSITION")), true, Points) ||
                !Stream(Fields->GetIntegerField(TEXT("NORMAL")), true, Normals) ||
                !Stream(Part->GetIntegerField(TEXT("indices")), false, Indices) ||
                Points.Count != Normals.Count || Indices.Count % 3 || !Palette.IsValidIndex(Finish))
                return 0;
            FProcMeshSection Section;
            Section.bEnableCollision = false;
            Section.ProcVertexBuffer.Reserve(Points.Count);
            Section.ProcIndexBuffer.Reserve(Indices.Count);
            for (int32 I = 0; I < Points.Count; ++I)
            {
                auto& Vertex = Section.ProcVertexBuffer.AddDefaulted_GetRef();
                Vertex.Position = Points.VectorAt(I) * 112.0;
                Vertex.Normal = Normals.VectorAt(I).GetSafeNormal();
                FVector Along, Across;
                Vertex.Normal.FindBestAxisVectors(Along, Across);
                Vertex.Tangent = FProcMeshTangent(Along, false);
                Section.SectionLocalBox += Vertex.Position;
            }
            // The handedness change already gives Unreal clockwise triangles.
            for (int32 I = 0; I < Indices.Count; ++I)
            {
                const uint32 Id = Read<uint16>(Indices.At + 2 * I);
                if (Id >= uint32(Points.Count)) return 0;
                Section.ProcIndexBuffer.Add(Id);
            }
            const auto PBR = Palette[Finish]->AsObject()->GetObjectField(TEXT("pbrMetallicRoughness"));
            const auto& C = PBR->GetArrayField(TEXT("baseColorFactor"));
            if (C.Num() != 4) return 0;
            auto* Tint = UMaterialInstanceDynamic::Create(Base, Body);
            Tint->SetVectorParameterValue(TEXT("Color"),
                FLinearColor(float(C[0]->AsNumber()), float(C[1]->AsNumber()), float(C[2]->AsNumber())));
            Body->SetMaterial(N, Tint);
            Body->SetProcMeshSection(N, Section);
            Triangles += Indices.Count / 3;
        }
        return Triangles;
    }
};
}

int FPort::BuildTug()
{
    Brizka::FBoat Asset;
    if (!Asset.Open()) return 0;
    auto* Body = NewObject<UProceduralMeshComponent>(Tugboat);
    Tugboat->AddInstanceComponent(Body);
    Body->SetupAttachment(Tugboat->GetRootComponent());
    Body->SetMobility(EComponentMobility::Movable);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetCanEverAffectNavigation(false);
    const int32 Built = Asset.Build(Body, Surface);
    if (Built) Body->RegisterComponent();
    return Built;
}
