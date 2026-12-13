// Included inside FAlderScenery. A free slot is reused on leave/rejoin, so a
// long session doesn't allocate components for every name ever seen.
struct FFriendSlot
{
    FString Id;
    FAvatarPose Pose;
};
TArray<FFriendSlot> Visitors;

void ResetFriends()
{
    Visitors.Reset();
}

void UpdateFriends(const JPtr& State,float Dt)
{
    const JPtr Local=Obj(State,TEXT("player"));
    const double X=Num(Local,TEXT("x")),Z=Num(Local,TEXT("z"));
    TSet<FString> Live;
    for(const auto& V:Array(State,TEXT("friends"))){
        const JPtr Person=V->AsObject(),Player=Obj(Person,TEXT("player"));
        const FString Id=Str(Player,TEXT("id"));
        if(!Player||Id.IsEmpty()||Live.Contains(Id))continue;
        if(Id==TEXT("local")&&!Flag(State,TEXT("thirdPerson")))continue;
        if(FMath::Square(X-Num(Player,TEXT("x")))+FMath::Square(Z-Num(Player,TEXT("z")))>160.*160.)continue;
        auto* Slot=Visitors.FindByPredicate([&](const FFriendSlot& S){return S.Id==Id;});
        if(!Slot)Slot=Visitors.FindByPredicate([](const FFriendSlot& S){return S.Id.IsEmpty();});
        if(!Slot){
            if(Visitors.Num()>=8)continue;
            Slot=&Visitors.AddDefaulted_GetRef();
        }
        Slot->Id=Id;Live.Add(Id);
        PoseAvatar(Slot->Pose,State,Person,Dt,nullptr,false,Id==TEXT("local")?0:GetTypeHash(Id));
    }
    for(auto& Slot:Visitors)if(!Slot.Id.IsEmpty()&&!Live.Contains(Slot.Id)){
        Slot.Id.Reset();HideAvatar(Slot.Pose);
    }
}
