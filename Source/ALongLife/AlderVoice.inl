// Local-network voice, separate from reliable state snapshots. U is strictly
// push-to-talk. Closing the window or any in-game sheet stops the input tap.
void AAlderController::TalkStart(){
    if(!InRoom()||!bPlayingSession||Panel!=TEXT("Play"))return;
#if PLATFORM_MAC
    const FString Error=AlderTalk::Start(MicSession);
    Tell(Error.IsEmpty()?TEXT("Микрофон включён, пока зажата U"):Error,3.f);
#else
    Tell(TEXT("Передача голоса пока доступна на Mac."));
#endif
}
void AAlderController::TalkStop(){
#if PLATFORM_MAC
    AlderTalk::Stop(MicSession);
#endif
}
void AAlderController::TalkTick(){
#if PLATFORM_MAC
    if(!MicSession)return;
    if(!InRoom()||!IsInputKeyDown(EKeys::U)||Panel!=TEXT("Play")){TalkStop();return;}
    TArray<uint8> Packet;
    for(int I=0;I<3&&AlderTalk::Read(MicSession,Packet);++I)ServerVoice(Packet);
#endif
}
void AAlderController::ServerVoice_Implementation(const TArray<uint8>& Packet){
    if(Packet.Num()!=360||!InRoom()||(!IsLocalController()&&PeerId.IsEmpty()))return;
    const double Now=FPlatformTime::Seconds();
    if(VoiceWindow+1.<Now){VoiceWindow=Now;VoiceFrames=0;}
    if(++VoiceFrames>42)return;
    auto* Host=ListenHost();
    if(!Host)return;
    const FString Sender=IsLocalController()?FString(TEXT("host")):PeerId;
    const auto Levels=AsObject(Host->Call(TEXT("lifeVoice"),{Str(Sender)}));
    for(auto It=GetWorld()->GetPlayerControllerIterator();It;++It){
        auto* PC=Cast<AAlderController>(It->Get());
        if(!PC||PC==this)continue;
        const FString Id=PC==Host?FString(TEXT("host")):PC->PeerId;
        const float Gain=float(Number(Levels,*Id));
        if(Gain>.02f)PC->ClientVoice(Bool(Child(Levels,TEXT("vhf")),*Id)?FString(TEXT("FM-"))+Sender:Sender,Packet,Gain);
    }
}
void AAlderController::ClientVoice_Implementation(const FString& Speaker,const TArray<uint8>& Packet,float Gain){
    if(!bPlayingSession||!bSoundOn||Packet.Num()!=360||!Soundscape)return;
    Soundscape->QueueVoice(Speaker,Packet,Gain);
}
