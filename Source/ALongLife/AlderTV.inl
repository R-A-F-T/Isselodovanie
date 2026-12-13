// One local media decoder per listener. The host only publishes the power switch
// and its simulation timestamp. No remote file paths or audio/video are accepted.
struct FTelevisionRig {
    UProceduralMeshComponent *Display=nullptr,*TestCard=nullptr;
    UMaterialInstanceDynamic* ScreenMat=nullptr;
    bool bTried=false,bStarted=false;
    double ChannelStart=-1.,NextCheck=0.;
} Television;

void CloseTelevision(){
    if(Owner->EstatePlayer)Owner->EstatePlayer->Close();
    if(IsValid(Owner->EstateAudio.Get()))Owner->EstateAudio->Stop();
    Television.bTried=false;
    Television.bStarted=false;
}

void ResetTelevision(){
    CloseTelevision();
    Owner->EstatePlayer=nullptr;
    Owner->EstateAudio=nullptr;
    Owner->EstateVideo=nullptr;
    Owner->EstateSource=nullptr;
    Television=FTelevisionRig{};
}

void BuildTelevision(double GroundZ)
{
    auto& TV=Television;
    const FVector Centre(109.65,-98.72,GroundZ+4.334);
    constexpr double W=.469,H=.264;
    FBatch Panel,Card;
    Panel.Quad(Glass,FVector(0,-W,-H),FVector(0,W,-H),FVector(0,W,H),FVector(0,-W,H),FVector(-1,0,0),Ink(0xFFFFFF));
    auto& Part=Panel.Sections[Glass];
    for(int I=0;I<Part.P.Num();I++){
        // Geometry is already in Unreal cm. North is screen-left facing east.
        Part.UV[I]=FVector2D(.5-Part.P[I].X/(200.*W),.5-Part.P[I].Z/(200.*H));
    }
    TV.Display=Emit(Panel,nullptr,Centre);
    TV.Display->SetHiddenInGame(true);TV.Display->SetCastShadow(false);
    const uint32 Bars[]={0xE2E2D6,0xF5CD4C,0x4CD7D7,0x59B477,0xBC598E,0xC83C36,0x385FB1};
    for(int I=0;I<7;I++){
        const double Y=(I-3)*2.*W/7.;
        Card.Box(Glass,FVector(0,Y,H*.22),FVector(.005,2.*W/7.,H*1.56),Ink(Bars[I]));
        Card.Box(Glass,FVector(0,Y,-H*.78),FVector(.005,2.*W/7.,H*.44),Ink(0x161616*(I+1)));
    }
    TV.TestCard=Emit(Card,nullptr,Centre);
    TV.TestCard->SetHiddenInGame(true);TV.TestCard->SetCastShadow(false);
    if(auto* Shader=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Alder/Surfaces/M_Alder_Vapour.M_Alder_Vapour"),nullptr,LOAD_NoWarn)){
        if(auto* Phosphor=UMaterialInstanceDynamic::Create(Shader,Owner)){
            Phosphor->SetScalarParameterValue(TEXT("Opacity"),1.f);
            Phosphor->SetVectorParameterValue(TEXT("Color"),FLinearColor(1.7f,1.56f,1.45f,1.f));
            TV.TestCard->SetMaterial(Glass,Phosphor);
        }
    }
}

void StartTelevision()
{
    auto& TV=Television;
    TV.bTried=true;
    const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Movies/Dacha.mp4"));
    if(!FPaths::FileExists(File)){
        UE_LOG(LogTemp,Display,TEXT("Dacha TV: no local Content/Movies/Dacha.mp4, displaying test card"));
        return;
    }
    if(!TV.ScreenMat){
        auto* Shader=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Alder/Surfaces/M_Alder_Television.M_Alder_Television"),nullptr,LOAD_NoWarn);
        if(!Shader)return;
        TV.ScreenMat=UMaterialInstanceDynamic::Create(Shader,Owner);
        if(!TV.ScreenMat)return;
        Owner->RuntimeMaterials.Add(TV.ScreenMat);
        Owner->EstatePlayer=NewObject<UMediaPlayer>(Owner);
        Owner->EstateVideo=NewObject<UMediaTexture>(Owner);
        Owner->EstateVideo->NewStyleOutput=true;
        Owner->EstateVideo->SRGB=true;
        Owner->EstateVideo->SetMediaPlayer(Owner->EstatePlayer.Get());
        Owner->EstateVideo->UpdateResource();
        Owner->EstateSource=NewObject<UFileMediaSource>(Owner);
        Owner->EstateAudio=Make<UMediaSoundComponent>();
        Owner->EstateAudio->SetRelativeLocation(Unreal(FVector(109.65,-98.72,Garden.GroundZ+4.334))*100.);
        Owner->EstateAudio->SetVolumeMultiplier(0.f);
        Owner->EstateAudio->SetMediaPlayer(Owner->EstatePlayer.Get());
        TV.ScreenMat->SetTextureParameterValue(TEXT("Programme"),Owner->EstateVideo.Get());
        TV.Display->SetMaterial(Glass,TV.ScreenMat);
    }
    Owner->EstatePlayer->PlayOnOpen=true;
    Owner->EstateSource->SetFilePath(File);
    if(!Owner->EstatePlayer->OpenSource(Owner->EstateSource.Get())){
        UE_LOG(LogTemp,Warning,TEXT("Dacha TV: local file could not be opened"));
        return;
    }
    Owner->EstateAudio->Start();
    TV.bStarted=true;
}

void UpdateTelevision(const JPtr& State,const JPtr& EstateData,const JPtr& Person)
{
    auto& TV=Television;
    if(!TV.Display||!TV.TestCard)return;
    const double Range=FMath::Sqrt(FMath::Square(Num(Person,TEXT("x"))-109.65)+FMath::Square(Num(Person,TEXT("z"))+98.72));
    const bool bWanted=Flag(EstateData,TEXT("tv"))&&!Flag(State,TEXT("preview"))&&Range<22.;
    const double Began=Num(EstateData,TEXT("tvStart"));
    if(TV.bTried&&(!bWanted||Began!=TV.ChannelStart))CloseTelevision();
    if(!bWanted){
        TV.Display->SetHiddenInGame(true);TV.TestCard->SetHiddenInGame(true);return;
    }
    if(!TV.bTried){
        TV.ChannelStart=Began;
        TV.NextCheck=0.;
        StartTelevision();
    }
    const bool bReady=TV.bStarted&&Owner->EstatePlayer&&Owner->EstatePlayer->IsReady();
    TV.Display->SetHiddenInGame(!bReady);
    TV.TestCard->SetHiddenInGame(bReady);
    if(!bReady)return;
    const double Now=Num(State,TEXT("elapsed"));
    if(Now>=TV.NextCheck){
        TV.NextCheck=Now+1.5;
        auto* Player=Owner->EstatePlayer.Get();
        Player->SetLooping(true);
        const double Duration=Player->GetDuration().GetTotalSeconds();
        if(Duration>.2&&Duration<86400.){
            const double TargetTime=FMath::Fmod(FMath::Max(0.,Now-Began),Duration);
            const double Error=FMath::Abs(Player->GetTime().GetTotalSeconds()-TargetTime);
            if(Error>.45&&Duration-Error>.45)Player->Seek(FTimespan::FromSeconds(TargetTime));
        }
        if(!Player->IsPlaying())Player->Play();
    }
    const float RoomVolume=Flag(Person,TEXT("upstairs"))?.21f:.045f;
    const float Gain=Flag(State,TEXT("soundOn"))?RoomVolume*float(1.-Ease(7.,21.,Range)):0.f;
    Owner->EstateAudio->SetVolumeMultiplier(Gain);
}
