// Hosts the Eden overlay inside an existing, otherwise unused menu preset (WidgetLibraryMenu), so no
// chimeraMenus.conf override is needed. Opening it through the MenuManager is what gives the running
// game a mouse cursor and routes clicks to widgets.

modded class WidgetLibraryMenuUI
{
	protected bool m_bEdnHost;

	override void OnMenuOpen()
	{
		super.OnMenuOpen();

		Widget root = GetRootWidget();
		if (!root || !EDN_EdenMenu.IsHosting())
			return;

		m_bEdnHost = true;

		// Hide the widget library showcase.
		Widget child = root.GetChildren();
		while (child)
		{
			child.SetVisible(false);
			child = child.GetSibling();
		}

		if (EDN_BoxUI.IsWanted())
		{
			EDN_BoxUI.OpenIn(root);
			return;
		}

		if (EDN_SpawnUI.IsWanted())
		{
			EDN_SpawnUI.OpenIn(root);
			return;
		}

		Print("[EDEN] menu host opened", LogLevel.NORMAL);
		EDN_EdenUI.Open(root);
	}

	override void OnMenuClose()
	{
		if (m_bEdnHost && EDN_BoxUI.IsOpenBox())
		{
			EDN_BoxUI.CloseBox();
			EDN_EdenMenu.SetHosting(false);
		}
		else if (m_bEdnHost && EDN_SpawnUI.IsOpenList())
		{
			EDN_SpawnUI.CloseList();
			EDN_EdenMenu.SetHosting(false);
		}
		else if (m_bEdnHost)
		{
			EDN_EdenUI.Close();
			EDN_EdenMenu.SetHosting(false);
		}

		super.OnMenuClose();
	}

	override void OnBack()
	{
		if (m_bEdnHost && EDN_BoxUI.IsOpenBox())
		{
			EDN_EdenMenu.Hide();
			return;
		}

		if (m_bEdnHost && EDN_Interact.CancelDrag())
			return;

		if (m_bEdnHost)
		{
			MenuManager mm = GetGame().GetMenuManager();
			if (mm && !mm.FindMenuByPreset(ChimeraMenuPreset.PauseMenu))
				mm.OpenMenu(ChimeraMenuPreset.PauseMenu);
			return;
		}

		super.OnBack();
	}
}

class EDN_EdenMenu
{
	protected static bool s_bHosting;

	static bool IsHosting()
	{
		return s_bHosting;
	}

	static void SetHosting(bool value)
	{
		s_bHosting = value;
	}

	static void Hide()
	{
		MenuManager mm = GetGame().GetMenuManager();
		if (mm)
			mm.CloseMenuByPreset(ChimeraMenuPreset.WidgetLibraryMenu);
	}

	static void Show()
	{
		MenuManager mm = GetGame().GetMenuManager();
		if (!mm)
			return;

		if (mm.FindMenuByPreset(ChimeraMenuPreset.WidgetLibraryMenu))
			return;

		s_bHosting = true;
		MenuBase menu = mm.OpenMenu(ChimeraMenuPreset.WidgetLibraryMenu);
		if (!menu)
		{
			s_bHosting = false;
			Print("[EDEN] could not open the menu host", LogLevel.ERROR);
		}
	}
}
