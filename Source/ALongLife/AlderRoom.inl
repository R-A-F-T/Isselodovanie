// Included by AlderController.cpp only. A room never writes a guest's personal saves.
bool AAlderController::IsGuest() const { return GetNetMode()==NM_Client; }
bool AAlderController::InRoom() const { return IsGuest()||GetNetMode()==NM_ListenServer; }

void AAlderController::HostGame()
{
    if(InRoom()||!bRulesReady)return;
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("listen?game=/Script/ALongLife.AlderGameMode"));
}

void AAlderController::JoinGame(FString Address)
{
    if(InRoom()||!bRulesReady)return;
    FString IP,Port;
    if(!Address.Split(TEXT(":"),&IP,&Port)){IP=Address;Port=TEXT("7777");}
    auto ValidNumber=[](const FString& S,int32 MaxDigits,int32 MaxValue){
        if(S.IsEmpty()||S.Len()>MaxDigits)return false;
        for(const TCHAR Ch:S)if(Ch<'0'||Ch>'9')return false;
        return FCString::Atoi(*S)<=MaxValue;
    };
    TArray<FString> Parts;
    IP.ParseIntoArray(Parts,TEXT("."),false);
    bool Valid=Parts.Num()==4&&ValidNumber(Port,5,65535)&&FCString::Atoi(*Port)>0;
    for(const FString& Octet:Parts)Valid=Valid&&ValidNumber(Octet,3,255);
    if(!Valid){Tell(TEXT("Введите IPv4 хоста, например 192.168.1.15:7777."));return;}
    ClientTravel(IP+TEXT(":")+Port,TRAVEL_Absolute);
}

void AAlderController::LeaveGame()
{
    SaveLife();
    UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("game=/Script/ALongLife.AlderGameMode"));
}

AAlderController* AAlderController::ListenHost() const
{
    if(!HasAuthority()||!GetWorld())return nullptr;
    for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It){
        auto* PC=Cast<AAlderController>(It->Get());
        if(PC&&PC->IsLocalController()&&PC->bPlayingSession&&PC->Model)return PC;
    }
    return nullptr;
}

void AAlderController::ServerEnterRoom_Implementation()
{
    if(!PeerId.IsEmpty()||IsLocalController())return;
    if(auto* Host=ListenHost()){
        const FString Id=FString::Printf(TEXT("p%u"),GetUniqueID());
        const auto Joined=Host->Call(TEXT("lifeJoin"),{Str(Id)});
        if(Joined&&Joined->AsBool()){PeerId=Id;return;}
    }
    ClientReturnToMainMenuWithTextReason(FText::FromString(TEXT("В комнате нет свободных мест.")));
}

void AAlderController::DetachGuest()
{
    if(HasAuthority()&&!PeerId.IsEmpty()){
        if(auto* Host=ListenHost())Host->Call(TEXT("lifeLeave"),{Str(PeerId)});
        PeerId.Reset();
    }
}

void AAlderController::ServerSendControls_Implementation(int32 Sequence,int32 Bits,float Yaw,float DX,float DY,float Elevation)
{
    if(PeerId.IsEmpty()||Sequence<=ReceivedSequence||!FMath::IsFinite(Yaw)||!FMath::IsFinite(DX)||!FMath::IsFinite(DY)||!FMath::IsFinite(Elevation))return;
    ReceivedSequence=Sequence;
    if(auto* Host=ListenHost())Host->Call(TEXT("lifeInput"),{Str(PeerId),Num(int32(!!(Bits&1))-int32(!!(Bits&2))),
        Num(int32(!!(Bits&4))-int32(!!(Bits&8))),Num(Yaw),Flag(Bits&16),Flag(Bits&32),Flag(Bits&64),Num(DX),Num(DY),Flag(Bits&128),Num(Elevation)});
}

void AAlderController::ServerRequestAction_Implementation(const FString& Kind,const FString& A,const FString& B)
{
    const double Now=FPlatformTime::Seconds();
    // A rapid clutch / shift / release often arrives in the same LAN packet.
    const bool GearKey=Kind==TEXT("vehicle")&&(B==TEXT("rescue-clutch")||B==TEXT("rescue-unclutch")||
        B==TEXT("rescue-up")||B==TEXT("rescue-down"));
    const bool Photo=Kind==TEXT("action")&&A==TEXT("instant");
    if(PeerId.IsEmpty()||Kind.Len()>12||A.Len()>48||B.Len()>(Photo?960:180)||(Now<NextCommand&&!GearKey))return;
    NextCommand=Now+.025;
    if(auto* Host=ListenHost()){
        const auto Answer=AsObject(Host->Call(TEXT("lifePeerAction"),{Str(PeerId),Str(Kind),Str(A),Str(B)}));
        if(Answer){
            Host->bNeedsSave=true;
            ClientActionResult(Bool(Answer,TEXT("ok")),String(Answer,TEXT("message")));
            NextSnapshot=0.;
        }
    }
}

void AAlderController::ClientActionResult_Implementation(bool bOk,const FString& Message)
{
    if(!Message.IsEmpty())Tell(Message,bOk?2.f:3.f);
    bGuestDirty=true;
}

void AAlderController::ServerRoomAck_Implementation(){bWaitingForAck=false;}

void AAlderController::PublishRoom(double Now)
{
    // One in-flight packet per guest bounds memory on a slow connection.
    for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It){
        auto* PC=Cast<AAlderController>(It->Get());
        if(!PC||PC->PeerId.IsEmpty()||PC->bWaitingForAck||Now<PC->NextSnapshot)continue;
        const auto Data=Call(TEXT("lifePeerSnapshot"),{Str(PC->PeerId)});
        FString Payload;
        if(!Data||!Data->TryGetString(Payload)||Payload.IsEmpty())continue;
        const FTCHARToUTF8 Utf8(*Payload);
        int64 PackedSize=0;
        if(Utf8.Length()>512*1024 || !FCompression::CompressMemoryBound(NAME_Zlib,PackedSize,int64(Utf8.Length()),0))continue;
        TArray<uint8> Packed;
        Packed.SetNumUninitialized(int32(PackedSize));
        if(!FCompression::CompressMemory(NAME_Zlib,Packed.GetData(),PackedSize,Utf8.Get(),int64(Utf8.Length()),COMPRESS_BiasSpeed,0))continue;
        PC->bWaitingForAck=true;
        PC->NextSnapshot=Now+1./24.;
        // Send bounded reliable fragments. Large inventories must not disconnect guests.
        for(int32 Offset=0;Offset<PackedSize;Offset+=8192){
            const int32 Count=FMath::Min(8192,int32(PackedSize)-Offset);
            TArray<uint8> Part;
            Part.Append(Packed.GetData()+Offset,Count);
            PC->ClientRoomSnapshot(Part,Utf8.Length(),Offset==0,Offset+Count==PackedSize);
        }
    }
}

void AAlderController::InterpolateRoom(double Now)
{
    const double Alpha=FMath::Clamp((Now-PoseStart)/PoseDuration,0.,1.);
    for(const FRoomPose& P:RoomPoses){
        if(!P.Object)continue;
        const FVector At=FMath::Lerp(P.From,P.To,Alpha);
        P.Object->SetNumberField(TEXT("x"),At.X);
        P.Object->SetNumberField(TEXT("z"),At.Y);
        P.Object->SetNumberField(TEXT("heading"),At.Z);
    }
    if(Alpha>=1.)RoomPoses.Reset();
}

void AAlderController::ClientRoomSnapshot_Implementation(const TArray<uint8>& Part,int32 RawSize,bool bFirstChunk,bool bFinalChunk)
{
    if(!IsGuest()||!bRulesReady)return;
    if(bFirstChunk)RoomBytes.Reset();
    if(Part.Num()>8192||RoomBytes.Num()+Part.Num()>512*1024||RawSize<=0||RawSize>512*1024){LeaveGame();return;}
    RoomBytes.Append(Part);
    if(!bFinalChunk)return;
    ServerRoomAck();
    TArray<uint8> Raw;
    Raw.SetNumUninitialized(RawSize+1);
    if(!FCompression::UncompressMemory(NAME_Zlib,Raw.GetData(),int64(RawSize),RoomBytes.GetData(),int64(RoomBytes.Num()))){LeaveGame();return;}
    Raw[RawSize]=0;
    const FString Payload=UTF8_TO_TCHAR(reinterpret_cast<const char*>(Raw.GetData()));
    FObj Snapshot;
    if(!IsGuest()||!bRulesReady||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Payload),Snapshot)
       ||!Child(Snapshot,TEXT("state")))return;
    const bool bFirst=!bPlayingSession;
    if(bFirst){
        const auto Seed=Number(Child(Snapshot,TEXT("state")),TEXT("seed"));
        WorldData=AsObject(Call(TEXT("lifePreview"),{Num(Seed)}));
        if(!WorldData){LeaveGame();return;}
        if(Landscape)Landscape->Destroy();
        Landscape=GetWorld()->SpawnActor<AAlderLandscape>();
        if(!Landscape){LeaveGame();return;}
        BuiltSeed=static_cast<uint32>(Seed);
        Landscape->SetIndieLook(bIndieLook);
        Landscape->Build(WorldData,static_cast<int32>(BuiltSeed));
    }
    const FObj Old=State;
    if(!AcceptSnapshot(Snapshot))return;
    RoomPoses.Reset();
    const double Now=FPlatformTime::Seconds();
    PoseDuration=FMath::Clamp(Now-PoseStart,.016,.085);
    PoseStart=Now;
    if(Old){
        auto QueuePose=[this](const FObj& A,const FObj& B){
            if(!A||!B||String(A,TEXT("id"))!=String(B,TEXT("id")))return;
            const FVector From(Number(A,TEXT("x")),Number(A,TEXT("z")),Number(A,TEXT("heading")));
            FVector To(Number(B,TEXT("x")),Number(B,TEXT("z")),Number(B,TEXT("heading")));
            if(FVector::Dist2D(From,To)>6.)return;
            To.Z=From.Z+FMath::UnwindRadians(To.Z-From.Z);
            RoomPoses.Add(FRoomPose{B,From,To});
        };
        if(!AtTable()&&!Seated()&&String(Child(Old,TEXT("drive")),TEXT("id"))==String(Child(State,TEXT("drive")),TEXT("id")))
            QueuePose(Child(Old,TEXT("player")),Child(State,TEXT("player")));
        for(const TCHAR* Key:{TEXT("vehicles"),TEXT("traffic")}){
            const auto Prev=Array(Field(Old,Key)),Next=Array(Field(State,Key));
            for(int32 I=0;I<FMath::Min(Prev.Num(),Next.Num());++I)QueuePose(AsObject(Prev[I]),AsObject(Next[I]));
        }
    }
    if(bFirst){
        bPlayingSession=true;
        Heading=Number(Child(State,TEXT("player")),TEXT("heading"));Pitch=0.;
        OpenPanel(TEXT("Play"));
        Tell(TEXT("Вы в комнате · B — предложить или принять предмет."));
    }
    if(bGuestDirty){++Revision;bGuestDirty=false;}
}
