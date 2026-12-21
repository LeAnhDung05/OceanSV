#include "CoreMinimal.h"
#include "../OceanSurvival/Visuals/FingerSkin.h"
#include "../OceanSurvival/Visuals/IslandArt.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "MeshDescription.h"
#include "SkeletalMeshAttributes.h"
#include "StaticToSkeletalMeshConverter.h"
#include "Materials/Material.h"
#include "ReferenceSkeleton.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "ControlRig.h"
#include "ControlRigBlueprintFactory.h"
#include "ControlRigBlueprintEditorLibrary.h"
#include "Rigs/RigHierarchyController.h"
#include "RigVMModel/RigVMController.h"
#include "RigVMModel/Nodes/RigVMUnitNode.h"
#include "Units/Execution/RigUnit_BeginExecution.h"
#include "Units/Hierarchy/RigUnit_GetTransform.h"
#include "Units/Hierarchy/RigUnit_SetTransform.h"
#include "Kismet2/KismetEditorUtilities.h"

namespace grips
{
using namespace oceanhand;
const FString Folder=TEXT("/Game/OceanRigs/");
template<class T> T* Existing(const FString& Name)
{
    FString Asset=Folder+Name;
    if(!FPackageName::DoesPackageExist(Asset)) return nullptr;
    return LoadObject<T>(nullptr,*(Asset+TEXT(".")+Name));
}
template<class T> T* Create(const FString& Name)
{
    return NewObject<T>(CreatePackage(*(Folder+Name)),*Name,RF_Public|RF_Standalone|RF_Transactional);
}
bool Save(UObject* Obj,bool Announce=true)
{
    if(Announce) FAssetRegistryModule::AssetCreated(Obj);
    Obj->MarkPackageDirty();
    FSavePackageArgs Flags;
    Flags.TopLevelFlags=RF_Public|RF_Standalone;
    auto* Package=Obj->GetOutermost();
    FString Filename=FPackageName::LongPackageNameToFilename(Package->GetName(),FPackageName::GetAssetPackageExtension());
    return UPackage::SavePackage(Package,Obj,*Filename,Flags);
}

USkeletalMesh* Preview(const FString& Suffix,const FBinding& Binding,const island::Library& Library,bool Spear)
{
    FString Name=TEXT("SK_")+Suffix,SkelName=TEXT("Skeleton_")+Suffix;
    if(auto* Cached=Existing<USkeletalMesh>(Name)) return Cached;
    auto* Skeleton=Existing<USkeleton>(SkelName);
    bool NewSkeleton=!Skeleton;
    if(!Skeleton) Skeleton=Create<USkeleton>(SkelName);
    auto* Mesh=Create<USkeletalMesh>(Name);
    FReferenceSkeleton Ref;
    {
        FReferenceSkeletonModifier Edit(Ref,Skeleton);
        for(int32 I=0;I<=Joints;++I)
        {
            int32 P=Parent(I);
            Edit.Add(FMeshBoneInfo(Bone(I),Bone(I).ToString(),P), FTransform(
                I?Binding.Pivots[I]-Binding.Pivots[P]:FVector::ZeroVector));
        }
    }
    FMeshDescription Desc;
    FSkeletalMeshAttributes A(Desc);
    A.Register();
    auto Points=A.GetVertexPositions();
    auto Weights=A.GetVertexSkinWeights();
    auto Normals=A.GetVertexInstanceNormals();
    auto Colors=A.GetVertexInstanceColors();
    auto UV=A.GetVertexInstanceUVs();
    UV.SetNumChannels(4);
    const FName Slot=TEXT("Hand");
    FPolygonGroupID Group=Desc.CreatePolygonGroup();
    A.GetPolygonGroupMaterialSlotNames().Set(Group,Slot);
    auto Append=[&](const char* Key,int32 First,bool Skin)
    {
        using namespace UE::AnimationCore;
        const island::Part& Part=Library.parts.at(Key);
        int32 N=int32(Part.points.size())-First;
        if(Skin && N!=Binding.Vertices.Num()) return false;
        TArray<FVertexID> Ids;
        Ids.Reserve(N);
        for(int32 I=0;I<N;++I)
        {
            const auto& V=Part.points[First+I];
            const FVertexID Id=Desc.CreateVertex();
            Ids.Add(Id);
            Points.Set(Id,FVector3f(V.x,V.y,V.z));
            TArray<FBoneWeight> List;
            if(Skin)
            {
                auto& SkinPoint=Binding.Vertices[I];
                for(int32 K=0;K<4;++K)
                    if(SkinPoint.Weights[K]>.00001f) List.Emplace(SkinPoint.Bones[K],SkinPoint.Weights[K]);
            }
            else List.Emplace(0,1.f);
            Weights.Set(Id,FBoneWeights::Create(List));
        }
        for(size_t I=0;I<Part.indices.size();I+=3)
        {
            if(int32(Part.indices[I])<First) continue;
            FVertexInstanceID Corners[3];
            for(int32 K=0;K<3;++K)
            {
                int32 Ix=int32(Part.indices[I+(K?3-K:K)]);
                auto& V=Part.points[Ix];
                auto Id=Desc.CreateVertexInstance(Ids[Ix-First]);
                Corners[K]=Id;
                Normals.Set(Id,FVector3f(V.nx,V.ny,V.nz));
                Colors.Set(Id,FVector4f(V.r,V.g,V.b,1.f));
                UV.Set(Id,0,FVector2f(V.u,V.v));
                UV.Set(Id,1,FVector2f(V.kind,0));
                UV.Set(Id,2,FVector2f(V.x*.01f,V.y*.01f));
                UV.Set(Id,3,FVector2f::ZeroVector);
            }
            Desc.CreateTriangle(Group,Corners);
        }
        return true;
    };
    if(!Append(Spear?"Thrust":"Grip",Spear?int32(Library.parts.at("Grip").points.size()):0,true) ||
       !Append(Spear?"Spear":"Axe",0,false)) return nullptr;
    auto* Material=LoadObject<UMaterial>(nullptr,TEXT("/Game/OceanMaterials/M_Tropics15.M_Tropics15"));
    if(!Material) return nullptr;
    TArray<FSkeletalMaterial> Materials;
    Materials.Emplace(Material,true,false,Slot,Slot);
    FStaticToSkeletalMeshConverter::FInitializationParams Options;
    Options.Materials=Materials;
    const FMeshDescription* Lods[]={&Desc};
    if(!FStaticToSkeletalMeshConverter::InitializeSkeletalMeshFromMeshDescriptions(Mesh,Lods,Ref,Options)) return nullptr;
    Mesh->SetSkeleton(Skeleton);
    if(!Skeleton->MergeAllBonesToBoneTree(Mesh)) return nullptr;
    Mesh->SetHasVertexColors(true);
    if(NewSkeleton)
    {
        Skeleton->SetPreviewMesh(Mesh);
        if(!Save(Skeleton)) return nullptr;
    }
    return Save(Mesh)?Mesh:nullptr;
}

bool MakeRig(const FString& Suffix, USkeletalMesh* Mesh, const FBinding& Grip)
{
    const FString Name=TEXT("CR_")+Suffix;
    if(Existing<UControlRigBlueprint>(Name)) return true;
    auto* BP=UControlRigBlueprintFactory::CreateNewControlRigAsset(Folder+Name);
    if(!BP) return false;
    auto* H=BP->GetHierarchyController();
    H->ImportBones(Mesh->GetRefSkeleton(),NAME_None,false,false,false,false);
    const FLinearColor Colors[]={{1,.23,.05},{.05,.85,.98},{.58,.2,1},{.38,1,.04},{1,.08,.4}};
    const bool Spear=Suffix==TEXT("Giao_Trai");
    const FVector OnHandle=Spear?FVector(42.4,18.3,-13.46):FVector(46.12618,17.36182,-15.46904);
    const FVector Axis=(Spear?FVector(.932,-.832,.174):FVector(-.0204529,-.12196632,.99232348)).GetSafeNormal();
    FRigElementKey Keys[Joints+1];
    for(int32 I=1;I<=Joints;++I)
    {
        FRigControlSettings S;
        S.ControlType=ERigControlType::Rotator;
        S.ShapeName=TEXT("Sphere_Solid");
        // Keep the pivot inside the finger and lift only its clickable
        // handle above the dorsal skin, facing away from the tool axis.
        FVector Radius=Grip.Pivots[I]-OnHandle;
        Radius-=Axis*FVector::DotProduct(Radius,Axis);
        const FVector Marker=Radius.GetSafeNormal()*(I<4?1.54:1.24);
        S.ShapeColor=Colors[(I-1)/3];
        const int32 P=Parent(I);
        Keys[I]=H->AddControl(Control(I),Keys[P],S,FRigControlValue::Make(FRotator::ZeroRotator),
            FTransform(Grip.Pivots[I]-Grip.Pivots[P]),FTransform(FQuat::Identity,Marker,FVector(.103)),false,false);
        if(!Keys[I].IsValid()) return false;
    }
    BP->PropagateHierarchyFromBPToInstances();
    BP->SetPreviewMesh(Mesh);
    auto* VM=BP->GetOrCreateController();
    URigVMUnitNode* Previous=nullptr;
    for(auto* N:VM->GetGraph()->GetNodes())
        if(auto* Unit=Cast<URigVMUnitNode>(N))
            if(Unit->GetScriptStruct()==FRigUnit_BeginExecution::StaticStruct()) Previous=Unit;
    if(!Previous) Previous=VM->AddUnitNode(FRigUnit_BeginExecution::StaticStruct(),TEXT("Execute"),FVector2D::ZeroVector,TEXT("Start"),false);
    if(!Previous) return false;
    for(int32 I=1;I<=Joints;++I)
    {
        const int Digit=(I-1)/3;
        const float X=I*360.f+Digit*178.f;
        if(I%3==1)
        {
            const TCHAR* Labels[]={TEXT("Ngón cái"),TEXT("Ngón trỏ"),TEXT("Ngón giữa"),TEXT("Ngón áp út"),TEXT("Ngón út")};
            FLinearColor Tint=Colors[Digit]*.45f;
            Tint.A=1.f;
            VM->AddCommentNode(Labels[Digit],FVector2D(X-191,-87),FVector2D(1200,711),Tint,FString(),false);
        }
        FRigUnit_GetTransform R;
        R.Item=Keys[I];
        auto* Get=VM->AddUnitNode(R,TEXT("Execute"),FVector2D(X-160,330),TEXT("Read_")+Bone(I).ToString(),false);
        FRigUnit_SetTransform W;
        W.Item=FRigElementKey(Bone(I),ERigElementType::Bone);
        auto* Set=VM->AddUnitNode(W,TEXT("Execute"),FVector2D(X,0),TEXT("Pose_")+Bone(I).ToString(),false);
        if(!Get || !Set || !VM->AddLink(Previous->GetNodePath()+TEXT(".ExecuteContext"),Set->GetNodePath()+TEXT(".ExecuteContext"),false)
           || !VM->AddLink(Get->GetNodePath()+TEXT(".Transform"),Set->GetNodePath()+TEXT(".Value"),false)) return false;
        Previous=Set;
    }
    BP->RecompileVM();
    FKismetEditorUtilities::CompileBlueprint(BP);
    return BP->Status!=BS_Error && Save(BP,false);
}
}

bool PrepareOceanRigs()
{
    oceanhand::FHands Hands;
    island::Library Models;
    TArray<uint8> Raw;
    if(!Hands.Load() || !FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Art/Island.osm"))) ||
       !Models.read(Raw.GetData(),Raw.Num())) return false;
    for(int I=0;I<2;++I)
    {
        const FString Name=I?TEXT("Giao_Trai"):TEXT("Riu_Phai");
        auto* Mesh=grips::Preview(Name,Hands.Bind[I],Models,I!=0);
        if(!Mesh || !grips::MakeRig(Name,Mesh,Hands.Bind[I])) return false;
        UE_LOG(LogTemp,Display,TEXT("Ready CR_%s"),*Name);
    }
    return true;
}
