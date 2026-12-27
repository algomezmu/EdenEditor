// Diagnostic: #edn_actions dumps every registered input action and its first keyboard/mouse binding
// to the log ("[EDEN] ACTION name = key"), so the standalone Eden camera can use real action names.
// Client-side only. Remove once the input map for the editor is decided.

class EDN_InputProbe
{
	static int DumpActions()
	{
		InputManager input = GetGame().GetInputManager();
		if (!input)
			return 0;

		int count = input.GetActionCount();
		Print(string.Format("[EDEN] ACTIONS BEGIN (%1)", count), LogLevel.NORMAL);

		for (int i = 0; i < count; i++)
		{
			string name = input.GetActionName(i);
			array<string> keys = {};
			array<BaseContainer> filters = {};
			string key;
			if (input.GetActionKeybinding(name, keys, filters, EInputDeviceType.KEYBOARD) && !keys.IsEmpty())
				key = keys[0];
			else if (input.GetActionKeybinding(name, keys, filters, EInputDeviceType.MOUSE) && !keys.IsEmpty())
				key = keys[0];

			Print(string.Format("[EDEN] ACTION %1 = %2", name, key), LogLevel.NORMAL);
		}

		Print("[EDEN] ACTIONS END", LogLevel.NORMAL);
		return count;
	}
}

class EDN_ActionsCommand : ScrServerCommand
{
	override string GetKeyword()
	{
		return "edn_actions";
	}

	override bool IsServerSide()
	{
		return false;
	}

	override int RequiredChatPermission()
	{
		return 0;
	}

	override ref ScrServerCmdResult OnChatServerExecution(array<string> argv, int playerId)
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}

	override ref ScrServerCmdResult OnChatClientExecution(array<string> argv, int playerId)
	{
		int count = EDN_InputProbe.DumpActions();
		if (count == 0)
			return new ScrServerCmdResult("No input manager", EServerCmdResultType.OK);

		return new ScrServerCmdResult(string.Format("Dumped %1 actions to the log", count), EServerCmdResultType.OK);
	}

	override int RequiredRCONPermission()
	{
		return 0;
	}

	override ref ScrServerCmdResult OnRCONExecution(array<string> argv)
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}

	override ref ScrServerCmdResult OnUpdate()
	{
		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
	}
}
