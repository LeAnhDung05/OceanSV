#pragma once
#include "CoreMinimal.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace oceanhand
{
constexpr int32 Joints=15;
inline FName Bone(int32 Id)
{
    if(Id==0) return TEXT("Wrist");
    const TCHAR* Digits[]={TEXT("Thumb"),TEXT("Index"),TEXT("Middle"),TEXT("Ring"),TEXT("Pinky")};
    return FName(*FString::Printf(TEXT("%s_%02d"),Digits[(Id-1)/3],1+(Id-1)%3));
}
inline FName Control(int32 Id) { return FName(*(Bone(Id).ToString()+TEXT("_CTRL"))); }
inline int32 Parent(int32 Id) { return !Id?INDEX_NONE:((Id-1)%3?Id-1:0); }
struct FSkinVertex
{
    uint8 Bones[4];
    float Weights[4];
};
static_assert(sizeof(FSkinVertex)==20);
struct FBinding
{
    FVector Pivots[Joints+1]{};
    TArray<FSkinVertex> Vertices;
};
struct FHands
{
    FBinding Bind[2];
    bool Load()
    {
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Art/Fingers.osf"))) ||
           Bytes.Num()<4 || FMemory::Memcmp(Bytes.GetData(),"OSF1",4)!=0) return false;
        int32 Cursor=4;
        auto Read=[&](void* Dest,int32 Num){
            if(Num>Bytes.Num()-Cursor) return false;
            FMemory::Memcpy(Dest,Bytes.GetData()+Cursor,Num);
            Cursor+=Num;
            return true;
        };
        for(FBinding& Grip:Bind)
        {
            int32 Count=0;
            if(!Read(&Count,4) || Count<1 || Count>100000) return false;
            for(int32 J=1;J<=Joints;++J)
            {
                float P[3];
                if(!Read(P,sizeof P)) return false;
                Grip.Pivots[J]=FVector(P[0],P[1],P[2]);
                if(Grip.Pivots[J].ContainsNaN() || Grip.Pivots[J].Size()>200.) return false;
            }
            Grip.Vertices.SetNumUninitialized(Count);
            if(!Read(Grip.Vertices.GetData(),Count*sizeof(FSkinVertex))) return false;
            for(auto& V:Grip.Vertices)
            {
                float Sum=0.f;
                for(int K=0;K<4;++K)
                {
                    if(V.Bones[K]>Joints || !FMath::IsFinite(V.Weights[K]) || V.Weights[K]<0) return false;
                    Sum+=V.Weights[K];
                }
                if(FMath::Abs(Sum-1.f)>.0001f) return false;
            }
        }
        return Cursor==Bytes.Num();
    }
};
}
