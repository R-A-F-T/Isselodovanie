// Capture the game viewport alone, including its MiniDV viewfinder. The clip
// owns one reusable readback buffer and one thumbnail. No audio, no LAN state
// and no global screenshot delegate to interfere with the regular N key.
struct FAlderCameraClip
{
    AlderClip::Movie Film;
    TArray<FColor> Surface,Frame;
    TArray64<uint8> Jpeg;
    double Start=0.,Next=0.;
    FString Name;

    int32 TimeAt(double Now)const
    {
        return FMath::RoundToInt(FMath::Clamp(Now-Start,0.,double(AlderClip::Seconds))*AlderClip::TimeScale);
    }
    bool Capture(UGameViewportClient* Client,int32 Millis)
    {
        if(!Client||!FSlateApplication::IsInitialized())return false;
        const auto Widget=Client->GetGameViewportWidget();
        FIntVector Size(0,0,0);
        Surface.Reset();
        if(!Widget||!FSlateApplication::Get().TakeScreenshot(Widget.ToSharedRef(),Surface,Size)||
           Size.X<=0||Size.Y<=0||int64(Size.X)*Size.Y!=Surface.Num())return false;
        Frame.SetNumUninitialized(AlderClip::Width*AlderClip::Height);
        if(!AlderClip::FitFrame(Surface.GetData(),Size.X,Size.Y,Frame.GetData()))return false;
        const FImageView Image(Frame.GetData(),AlderClip::Width,AlderClip::Height,EGammaSpace::sRGB);
        Jpeg.Reset();
        return FImageUtils::CompressImage(Jpeg,TEXT("jpg"),Image,80)&&
            Film.Add(Jpeg.GetData(),std::size_t(Jpeg.Num()),Millis);
    }
    bool Save(double Now)
    {
        const auto& Bytes=Film.Finish(FMath::Max(100,TimeAt(Now)));
        if(Bytes.empty())return false;
        const auto Path=FPaths::ProjectSavedDir()/TEXT("Clips")/Name;
        const auto Temporary=Path+TEXT(".tmp");
        if(FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Bytes.data(),int64(Bytes.size())),*Temporary)&&
           IFileManager::Get().Move(*Path,*Temporary,false))return true;
        IFileManager::Get().Delete(*Temporary);
        return false;
    }
};

void AAlderController::RecordKey()
{
    if(Panel!=TEXT("Play")||!bPlayingSession)return;
    if(CameraClip){StopClip();return;}
    if(!Bool(State,TEXT("vhs"))){
        Tell(TEXT("Включите MiniDV в телефоне   ·   K"),2.f);
        return;
    }
    const auto Dir=FPaths::ProjectSavedDir()/TEXT("Clips");
    if(!IFileManager::Get().MakeDirectory(*Dir,true)){
        Tell(TEXT("Не удалось создать папку для видео."));return;
    }
    CameraClip=MakeShared<FAlderCameraClip>();
    CameraClip->Start=CameraClip->Next=FPlatformTime::Seconds();
    CameraClip->Name=FDateTime::Now().ToString(TEXT("%Y-%m-%d_%H-%M-%S"))+
        TEXT("_")+FGuid::NewGuid().ToString().Left(8)+TEXT(".mov");
}

void AAlderController::ClipTick(double Now)
{
    if(!CameraClip)return;
    if(!bPlayingSession||Panel!=TEXT("Play")||!Bool(State,TEXT("vhs"))){StopClip();return;}
    const auto Clip=CameraClip;
    const int32 Millis=Clip->TimeAt(Now);
    if(Millis>=AlderClip::Limit){StopClip();return;}
    State->SetBoolField(TEXT("recording"),true);
    State->SetNumberField(TEXT("clipSeconds"),Millis/1000.);
    if(Now<Clip->Next||Clip->Film.Full()||FScreenshotRequest::IsScreenshotRequested())return;
    const bool Success=Clip->Capture(GetWorld()?GetWorld()->GetGameViewport():nullptr,Millis);
    if(Clip!=CameraClip)return;
    if(!Success){StopClip(true,true);return;}
    // Schedule one readback at most per tick. Missed intervals lengthen the
    // preceding JPEG instead of blocking the game while catching up.
    const int32 NextSlot=(Millis*AlderClip::FramesPerSecond)/AlderClip::TimeScale+1;
    Clip->Next=Clip->Start+double(NextSlot)/AlderClip::FramesPerSecond;
}

void AAlderController::StopClip(bool bNotify,bool bInterrupted)
{
    if(!CameraClip)return;
    const auto Clip=MoveTemp(CameraClip);
    if(State)State->SetBoolField(TEXT("recording"),false);
    const bool Saved=Clip->Save(FPlatformTime::Seconds());
    if(!bNotify)return;
    if(Saved)Tell((bInterrupted?TEXT("Запись прервана   ·   Saved/Clips/"):TEXT("Видео   ·   Saved/Clips/"))+Clip->Name,4.f);
    else Tell(TEXT("Видео не записано. Проверьте окно игры и свободное место."),4.f);
}
