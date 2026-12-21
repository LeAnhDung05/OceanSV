#include "FingerPose.h"
#include "FingerSkin.h"
#include "../World/Scenery.h"
#include "ControlRig.h"
#include "Rigs/RigHierarchy.h"

namespace oceanhand
{
UControlRig* EvaluateGrip(UObject* Owner,bool Spear)
{
    const auto Path=Spear?TEXT("/Game/OceanRigs/CR_Giao_Trai.CR_Giao_Trai_C"):TEXT("/Game/OceanRigs/CR_Riu_Phai.CR_Riu_Phai_C");
    UClass* Type=LoadClass<UControlRig>(nullptr,Path);
    if(!Type) return nullptr;
    auto* Rig=NewObject<UControlRig>(Owner,Type);
    Rig->Initialize();
    Rig->Evaluate_AnyThread();
    return Rig;
}

// Poses only need evaluating when the held item changes. The mesh then follows
// the existing per-frame wrist motion, including swings, recovery and breathing.
void PoseGrip(scenery::Mesh& Hand,int32 First,bool Spear,UControlRig* Rig)
{
    static const FHands Hands=[](){ FHands Result; if(!Result.Load()) return FHands{}; return Result; }();
    const FBinding& Bind=Hands.Bind[Spear?1:0];
    if(!Rig || !Rig->GetHierarchy() || First+Bind.Vertices.Num()!=Hand.P.Num()) return;
    const auto* H=Rig->GetHierarchy();
    FTransform Delta[Joints+1];
    Delta[0]=FTransform::Identity;
    bool Moved=false;
    for(int32 I=1;I<=Joints;++I)
    {
        FRigElementKey Key(Bone(I),ERigElementType::Bone);
        if(!H->Contains(Key)) return;
        const FTransform Pose=H->GetGlobalTransform(Key);
        Delta[I]=FTransform(-Bind.Pivots[I])*Pose;
        if(!Delta[I].Equals(FTransform::Identity,.00001)) Moved=true;
    }
    if(!Moved) return;
    for(int32 I=0;I<Bind.Vertices.Num();++I)
    {
        const int32 J=First+I;
        const FSkinVertex& V=Bind.Vertices[I];
        FVector P=FVector::ZeroVector,N=P,T=P;
        for(int32 K=0;K<4;++K)
        {
            double Weight=V.Weights[K];
            if(Weight==0.) continue;
            const FTransform& D=Delta[V.Bones[K]];
            P+=Weight*D.TransformPosition(Hand.P[J]);
            N+=Weight*D.TransformVectorNoScale(Hand.N[J]);
            T+=Weight*D.TransformVectorNoScale(Hand.Tangents[J].TangentX);
        }
        Hand.P[J]=P;
        Hand.N[J]=N.GetSafeNormal();
        Hand.Tangents[J].TangentX=(T-Hand.N[J]*FVector::DotProduct(T,Hand.N[J])).GetSafeNormal();
    }
}

void Mirror(scenery::Mesh& Hand)
{
    for(int32 I=0;I<Hand.P.Num();++I)
    {
        Hand.P[I].Y*=-1;
        Hand.N[I].Y*=-1;
        Hand.Tangents[I].TangentX.Y*=-1;
        Hand.Tangents[I].bFlipTangentY=!Hand.Tangents[I].bFlipTangentY;
    }
    for(int32 I=0;I<Hand.Indices.Num();I+=3) Swap(Hand.Indices[I+1],Hand.Indices[I+2]);
}
}
