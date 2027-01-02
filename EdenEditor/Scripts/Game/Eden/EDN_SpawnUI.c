// The list a player sees when several spawn points are switched on: where does he want to appear.
// Also the list of configured soldiers when his spawn point offers several.
class EDN_SpawnUI : EDN_EdenUI
{
	static const string KITS = "KITS";

	protected static ref EDN_SpawnUI s_Spawn;
	protected static string s_sOffer;		// one line per spawn point: id;side;x;z;name. Or KITS and id;name
	protected static bool s_bWanted;
	protected static bool s_bTrying;

	protected int m_iFirst;

	//------------------------------------------------------------------------------------------------
	// Server: the spawn points for one player. Empty: the list goes away.
	static void Send(int playerId, string text)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (!pc)
			return;

		if (pc == GetGame().GetPlayerController())
			Offer(text);
		else
			pc.EDN_SendSpawns(text);
	}

	//------------------------------------------------------------------------------------------------
	static void Offer(string text)
	{
		s_sOffer = text;
		if (text.IsEmpty())
		{
			if (s_Spawn)
				GetGame().GetCallqueue().CallLater(EDN_EdenMenu.Hide, 0, false);
			return;
		}

		if (s_Spawn)
		{
			s_Spawn.Redraw();
			return;
		}

		if (!s_bTrying)
			TryOpen();
	}

	//------------------------------------------------------------------------------------------------
	// The editor may still be closing, or another window is in the way: it tries again until it is open.
	protected static void TryOpen()
	{
		s_bTrying = false;
		if (s_sOffer.IsEmpty() || s_Spawn)
			return;

		s_bWanted = true;
		EDN_EdenMenu.Show();
		s_bWanted = false;
		if (s_Spawn)
			return;

		s_bTrying = true;
		GetGame().GetCallqueue().CallLater(TryOpen, 300, false);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsWanted()
	{
		return s_bWanted;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsOpenList()
	{
		return s_Spawn != null;
	}

	//------------------------------------------------------------------------------------------------
	static void OpenIn(Widget parent)
	{
		s_Spawn = new EDN_SpawnUI();
		s_Spawn.Draw(parent);
	}

	//------------------------------------------------------------------------------------------------
	// Closed by the game and not by a choice: it comes back.
	static void CloseList()
	{
		if (s_Spawn && s_Spawn.m_wRoot)
			s_Spawn.m_wRoot.RemoveFromHierarchy();
		s_Spawn = null;
		if (!s_sOffer.IsEmpty() && !s_bTrying)
		{
			s_bTrying = true;
			GetGame().GetCallqueue().CallLater(TryOpen, 500, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Redraw()
	{
		if (!m_wRoot)
			return;

		Widget parent = m_wRoot.GetParent();
		m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
		Draw(parent);
	}

	//------------------------------------------------------------------------------------------------
	// "068 061", like the numbers at the edge of the map.
	protected static string Grid(string x, string z)
	{
		int column = x.ToInt() / 100;
		int row = z.ToInt() / 100;
		return column.ToString(3) + " " + row.ToString(3);
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw(Widget parent)
	{
		WorkspaceWidget ws = GetGame().GetWorkspace();
		m_fW = ws.DPIUnscale(ws.GetWidth());
		m_fH = ws.DPIUnscale(ws.GetHeight());
		m_wRoot = ws.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 100, parent);
		if (!m_wRoot)
			return;

		FrameSlot.SetPos(m_wRoot, 0, 0);
		FrameSlot.SetSize(m_wRoot, m_fW, m_fH);
		array<string> lines = {};
		s_sOffer.Split("\n", lines, true);

		bool kits = lines[0] == KITS;
		string title = EDN_Lang.Say("WHERE DO YOU WANT TO APPEAR?", "¿DÓNDE QUIERES APARECER?");
		if (kits)
		{
			lines.RemoveOrdered(0);
			title = EDN_Lang.Say("WHICH EQUIPMENT DO YOU WANT?", "¿QUÉ EQUIPO QUIERES LLEVAR?");
		}

		int rows = Math.Min(lines.Count(), 12);
		Widget host = MakeWindowHost("edn_sp_block", 0.35);
		float dw = 620;
		float dh = 74 + rows * 42;
		if (lines.Count() > rows)
			dh += 40;
		float dx = (m_fW - dw) * 0.5;
		float dy = (m_fH - dh) * 0.5;
		MakeBlock(host, dx, dy, dw, dh, new Color(0.12, 0.12, 0.12, 0.97));
		MakeBlock(host, dx, dy, dw, 42, new Color(0.20, 0.20, 0.20, 1));
		MakeText(host, title, dx + 18, dy, dw - 36, 42, 20, false, new Color(1, 1, 1, 1));

		m_iFirst = Math.ClampInt(m_iFirst, 0, Math.Max(0, lines.Count() - rows));
		for (int i = 0; i < rows; i++)
		{
			array<string> parts = {};
			lines[m_iFirst + i].Split(";", parts, false);
			if (kits && parts.Count() > 1)
				MakeButton(host, "edn_sp_kit_" + parts[0], EDN_Lang.RAW + parts[1], dx + 18, dy + 58 + i * 42, dw - 36, 38, 17, true);
			if (kits || parts.Count() < 4)
				continue;

			string name;
			if (parts.Count() > 4)
				name = parts[4];
			if (name.IsEmpty())
			{
				name = "Spawn point";
				if (EDN_Lang.IsSpanish())
					name = "Punto de aparición";
			}
			int side = parts[1].ToInt();
			string label = name + "     " + Grid(parts[2], parts[3]);
			if (side >= 0 && side < 4)
				label += "     " + EDN_Scenario.SideName(side);
			MakeButton(host, "edn_sp_go_" + parts[0], EDN_Lang.RAW + label, dx + 18, dy + 58 + i * 42, dw - 36, 38, 17, true);
		}
		if (lines.Count() > rows)
		{
			MakeButton(host, "edn_sp_up", "UP", dx + 18, dy + dh - 44, 140, 32, 14);
			MakeButton(host, "edn_sp_dn", "DN", dx + 166, dy + dh - 44, 140, 32, 14);
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected Color GetBaseColor(string name)
	{
		if (Is(name, "edn_sp_go_") || Is(name, "edn_sp_kit_"))
			return new Color(0.15, 0.40, 0.65, 1);
		return new Color(0.26, 0.26, 0.26, 1);
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseButtonDown(Widget w, int x, int y, int button)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseButtonUp(Widget w, int x, int y, int button)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		SetHover(w, false);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void Choose(int id, bool kit)
	{
		s_sOffer = string.Empty;
		EDN_EdenMenu.Hide();
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (!Replication.IsServer())
			pc.EDN_ChooseSpawn(id, kit);
		else if (mode)
			mode.SpawnPointChosen(pc.GetPlayerId(), id, kit);
	}

	//------------------------------------------------------------------------------------------------
	override bool OnClick(Widget w, int x, int y, int button)
	{
		string name = w.GetName();
		if (button != 0 || !Is(name, "edn_sp_") || name == "edn_sp_block")
			return true;

		if (Is(name, "edn_sp_go_"))
		{
			GetGame().GetCallqueue().CallLater(Choose, 0, false, Num(name, "edn_sp_go_"), false);
			return true;
		}

		if (Is(name, "edn_sp_kit_"))
		{
			GetGame().GetCallqueue().CallLater(Choose, 0, false, Num(name, "edn_sp_kit_"), true);
			return true;
		}

		if (name == "edn_sp_up")
			m_iFirst -= 5;
		else
			m_iFirst += 5;
		GetGame().GetCallqueue().CallLater(Redraw, 0, false);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_PlayerController
{
	// Server -> player: the spawn points he can choose from.
	void EDN_SendSpawns(string text)
	{
		Rpc(EDN_RpcSpawns, text);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void EDN_RpcSpawns(string text)
	{
		EDN_SpawnUI.Offer(text);
	}

	// Player -> server: the one he wants.
	void EDN_ChooseSpawn(int id, bool kit)
	{
		Rpc(EDN_RpcChooseSpawn, id, kit);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void EDN_RpcChooseSpawn(int id, bool kit)
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (mode)
			mode.SpawnPointChosen(GetPlayerId(), Math.Max(id, 0), kit);
	}
}
