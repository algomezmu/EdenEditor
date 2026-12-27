// Chat commands: type #edn_play / #edn_stop in the chat.

class EDN_PlayCommand : ScrServerCommand
{
	override string GetKeyword()
	{
		return "edn_play";
	}

	override bool IsServerSide()
	{
		return true;
	}

	override int RequiredChatPermission()
	{
		return 0;
	}

	override ref ScrServerCmdResult OnChatServerExecution(array<string> argv, int playerId)
	{
		return new ScrServerCmdResult(EDN_Scenario.Play(), EServerCmdResultType.OK);
	}

	override ref ScrServerCmdResult OnChatClientExecution(array<string> argv, int playerId)
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}

	override int RequiredRCONPermission()
	{
		return 0;
	}

	override ref ScrServerCmdResult OnRCONExecution(array<string> argv)
	{
		return new ScrServerCmdResult(EDN_Scenario.Play(), EServerCmdResultType.OK);
	}

	override ref ScrServerCmdResult OnUpdate()
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}
}

class EDN_StopCommand : ScrServerCommand
{
	override string GetKeyword()
	{
		return "edn_stop";
	}

	override bool IsServerSide()
	{
		return true;
	}

	override int RequiredChatPermission()
	{
		return 0;
	}

	override ref ScrServerCmdResult OnChatServerExecution(array<string> argv, int playerId)
	{
		return new ScrServerCmdResult(EDN_Scenario.Stop(), EServerCmdResultType.OK);
	}

	override ref ScrServerCmdResult OnChatClientExecution(array<string> argv, int playerId)
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}

	override int RequiredRCONPermission()
	{
		return 0;
	}

	override ref ScrServerCmdResult OnRCONExecution(array<string> argv)
	{
		return new ScrServerCmdResult(EDN_Scenario.Stop(), EServerCmdResultType.OK);
	}

	override ref ScrServerCmdResult OnUpdate()
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}
}
