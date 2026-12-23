int main(int Count, char** Args)
{
	Disk = Args[1]; const std::string What = Args[2]; for (int I = 3; I < Count; ++I) Line += std::string(Args[I]) + " ";
	ARCGameMode G; G.Load();
	const auto Tell = [&] { std::cout << RCNames::LevelId(G.Save->LevelIndex) << " "; };
	if (What == "record") { G.Save->BestTimes["paris"] = 58.3; G.SaveNow(); }
	if (What == "china") { for (int I = 0; I < RCNames::LevelCount; ++I) if (!std::strcmp(RCNames::LevelId(I), "china")) G.ChooseLevel(I); }
	if (What == "recorrer") for (int I = 0; I < RCNames::LevelCount; ++I) { G.ChooseLevel(I); Tell(); G.NextLevel(); Tell(); }
	if (What == "carreras") { for (int I = 0; I < RCNames::LevelCount; ++I) if (RCNames::LevelShown(I) && G.CanRace(I)) std::cout << RCNames::LevelId(I) << " "; return 0; }
	Tell(); for (auto& [K, V] : G.Save->BestTimes) std::cout << K << "=" << V << " ";
}
