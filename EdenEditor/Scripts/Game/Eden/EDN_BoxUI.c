// The window a player sees at a box with configured soldiers.
class EDN_BoxUI : EDN_EdenUI
{
	protected static ref EDN_BoxUI s_Box;
	protected static int s_iWanted;
	protected static int s_iClosedTick;

	protected int m_iBox;
	protected int m_iChosen;
	protected int m_iFirst;
	protected string m_sNote;

	//------------------------------------------------------------------------------------------------
	static void Show(int boxId)
	{
		s_iWanted = boxId;
		EDN_EdenMenu.Show();
		s_iWanted = 0;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsWanted()
	{
		return s_iWanted > 0;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsOpenBox()
	{
		return s_Box != null;
	}

	//------------------------------------------------------------------------------------------------
	static bool TakesKeys()
	{
		return s_Box || EDN_SpawnUI.IsOpenList() || (s_iClosedTick > 0 && System.GetTickCount() - s_iClosedTick < 400);
	}

	//------------------------------------------------------------------------------------------------
	static void OpenIn(Widget parent)
	{
		s_Box = new EDN_BoxUI();
		s_Box.m_iBox = s_iWanted;
		EDN_Box box = EDN_Boxes.FindBox(s_iWanted);
		if (box && !box.m_aOffer.IsEmpty())
			s_Box.m_iChosen = box.m_aOffer[0];
		s_Box.Draw(parent);
	}

	//------------------------------------------------------------------------------------------------
	static void CloseBox()
	{
		if (s_Box && s_Box.m_wRoot)
			s_Box.m_wRoot.RemoveFromHierarchy();
		s_Box = null;
		s_iClosedTick = System.GetTickCount();
	}

	//------------------------------------------------------------------------------------------------
	// The mission ended, or the answer of the server arrived.
	static void Tell(string text)
	{
		if (!s_Box)
			return;

		s_Box.m_sNote = text;
		s_Box.Redraw();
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
		EDN_Box box = EDN_Boxes.FindBox(m_iBox);
		if (!box)
			return;

		Widget host = MakeWindowHost("edn_bx_block", 0.35);
		float dw = 1040;
		float dh = 620;
		float dx = (m_fW - dw) * 0.5;
		float dy = (m_fH - dh) * 0.5;
		Color white = new Color(1, 1, 1, 1);
		Color dim = new Color(0.75, 0.75, 0.75, 1);
		MakeBlock(host, dx, dy, dw, dh, new Color(0.12, 0.12, 0.12, 0.97));
		MakeBlock(host, dx, dy, dw, 42, new Color(0.20, 0.20, 0.20, 1));
		MakeText(host, "CHOOSE A SOLDIER", dx + 18, dy, 500, 42, 20, false, white);
		MakeButton(host, "edn_bx_close", "CLOSE", dx + dw - 126, dy + 6, 114, 30);

		// The soldiers of this box
		int rows = 14;
		m_iFirst = Math.ClampInt(m_iFirst, 0, Math.Max(0, box.m_aOffer.Count() - rows));
		for (int i = 0; i < rows && m_iFirst + i < box.m_aOffer.Count(); i++)
		{
			EDN_BoxOffer row = EDN_Boxes.FindOffer(box.m_aOffer[m_iFirst + i]);
			if (row)
				MakeButton(host, "edn_bx_sel_" + row.m_iId, EDN_Lang.RAW + row.m_sName, dx + 18, dy + 56 + i * 34, 300, 32, 16, true);
		}
		if (box.m_aOffer.Count() > rows)
		{
			MakeButton(host, "edn_bx_up", "UP", dx + 18, dy + 540, 148, 30, 14);
			MakeButton(host, "edn_bx_dn", "DN", dx + 170, dy + 540, 148, 30, 14);
		}

		EDN_BoxOffer chosen = EDN_Boxes.FindOffer(m_iChosen);
		if (!chosen)
			return;

		float cx = dx + 340;
		MakeText(host, EDN_Lang.RAW + chosen.m_sName, cx, dy + 52, 660, 32, 22, false, white);
		MakeText(host, "WHAT HE HAS", cx, dy + 88, 300, 24, 14, false, dim);
		array<string> pieces = {};
		chosen.m_sItems.Split(",", pieces, true);
		string left;
		string right;
		foreach (int p, string piece : pieces)
		{
			if (p < 19)
				left += piece + ",";
			else
				right += piece + ",";
		}
		MakeItemLines(host, left, cx, dy + 114, 330, 19);
		MakeItemLines(host, right, cx + 345, dy + 114, 330, 19);

		float bx = cx;
		if (box.m_iUse & EDN_Boxes.EQUIP)
		{
			MakeButton(host, "edn_bx_equip", "TAKE HIS EQUIPMENT", bx, dy + dh - 60, 330, 42, 17);
			bx += 345;
		}
		if (box.m_iUse & EDN_Boxes.RECRUIT)
			MakeButton(host, "edn_bx_join", "HE COMES WITH ME", bx, dy + dh - 60, 330, 42, 17);
		MakeText(host, m_sNote, cx, dy + dh - 92, 670, 26, 15, false, new Color(1, 0.8, 0.3, 1));
	}

	//------------------------------------------------------------------------------------------------
	override protected Color GetBaseColor(string name)
	{
		if (name == "edn_bx_equip" || name == "edn_bx_join")
			return new Color(0.15, 0.55, 0.25, 1);
		if (Is(name, "edn_bx_sel_") && Num(name, "edn_bx_sel_") == m_iChosen)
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
	override bool OnClick(Widget w, int x, int y, int button)
	{
		string name = w.GetName();
		if (button != 0 || !Is(name, "edn_bx_") || name == "edn_bx_block")
			return true;

		if (name == "edn_bx_close")
		{
			GetGame().GetCallqueue().CallLater(EDN_EdenMenu.Hide, 0, false);
			return true;
		}

		if (name == "edn_bx_equip" || name == "edn_bx_join")
		{
			int use = EDN_Boxes.EQUIP;
			if (name == "edn_bx_join")
				use = EDN_Boxes.RECRUIT;
			GetGame().GetCallqueue().CallLater(EDN_Boxes.Ask, 0, false, m_iBox, m_iChosen, use);
			return true;
		}

		if (Is(name, "edn_bx_sel_"))
		{
			m_iChosen = Num(name, "edn_bx_sel_");
			m_sNote = string.Empty;
		}
		else if (name == "edn_bx_up")
			m_iFirst -= 5;
		else if (name == "edn_bx_dn")
			m_iFirst += 5;
		GetGame().GetCallqueue().CallLater(Redraw, 0, false);
		return true;
	}
}
