#if WITH_EDITOR
void AAlderLandscape::PrepareLandmarksForEditor()
{
    Scenery=MakeShared<FAlderScenery>(this);
    Scenery->Materials();
    Scenery->Landmarks(true);
}
#endif
