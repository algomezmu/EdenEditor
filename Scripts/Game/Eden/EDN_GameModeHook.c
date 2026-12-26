// Slice 1: proves the addon compiles and loads. Logs on the server and on every client.
modded class SCR_BaseGameMode
{
	override void OnGameStart()
	{
		super.OnGameStart();
		Print("[EDEN] addon loaded, game mode started", LogLevel.NORMAL);
	}
}
