// Eden-style editor interface, built entirely from script (no .layout files).
//   Top bar   : SAVE / MISSIONS (named saves dialog) / NEW, MULTI, EXPORT, PLAY AS (Backspace returns), camera up / down.
//   Left      : ENTITIES tree (sections per side / vehicles / objects / waypoints, editor groups) and the
//               attributes of the selection (move / rotate / copy / delete / group / link).
//   Right     : CREATE panel with category tabs, side tabs and the list of placeable prefabs.
//   Bottom    : status line.
// Mouse interaction in the viewport lives in EDN_Interact; this class only forwards viewport events.

class EDN_Row
{
	string m_sName;
	string m_sText;
	string m_sName2;
	string m_sText2;
	int m_iIndent;
}

// One line of the CREATE list: a source header (Vanilla / mod), a sub-section header or a prefab.
class EDN_PalRow
{
	string m_sText;
	string m_sKey;
	int m_iPal = -1;
	int m_iLevel;
	string m_sNote;		// small text at the right end
	string m_sName;		// widget name, for rows that are neither a header nor a prefab
}

class EDN_EdenUI : ScriptedWidgetEventHandler
{
	protected static ref EDN_EdenUI s_Instance;

	protected const float TOP_H = 40;
	protected const float BOTTOM_H = 28;
	protected const float LEFT_W = 330;
	protected const float RIGHT_W = 400;
	protected const float ROW_H = 22;
	protected const float ATTR_H = 396;
	protected const float BAR_W = 10;
	protected static const ResourceName FONT = "{3E7733BAC8C831F6}UI/Fonts/RobotoCondensed/RobotoCondensed_Regular.fnt";

	protected int m_iTab;
	protected bool m_bShownPlaying;
	protected int m_iSide;
	protected int m_iLeftScroll;
	protected int m_iRightScroll;
	protected static int s_iInList;		// the selected object that the list has already been moved to
	protected ref array<ref EDN_LinkEnd> m_aLinks = {};	// what the selected object is linked to
	protected int m_iLinkScroll;
	protected float m_fLinksY;		// where they start
	protected float m_fW;
	protected float m_fH;

	protected Widget m_wRoot;
	protected Widget m_wList;
	protected Widget m_wPalList;
	protected ref array<bool> m_aSecCollapsed = {};
	protected ref array<int> m_aGroupCollapsed = {};
	protected ref array<ref EDN_Row> m_aRows = {};
	protected ref array<ref EDN_PalRow> m_aPalRows = {};
	protected ref array<string> m_aSrcClosed = {};
	protected ref array<string> m_aGrpOpen = {};

	// Missions dialog (named saves)
	protected bool m_bDialog;
	protected bool m_bDlgFocus;
	protected string m_sDlgName;
	protected string m_sDlgSelected;
	protected string m_sDlgMsg;
	protected string m_sDlgConfirm;
	protected int m_iDlgScroll;
	protected ref array<string> m_aDlgNames = {};
	protected SCR_EditBoxComponent m_wDlgEdit;

	// Properties window of a trigger / effect / marker (id of the item, 0 = closed)
	protected int m_iWin;
	protected bool m_bWinFocus;
	protected SCR_EditBoxComponent m_wWinEdit;
	protected string m_sEquipSearch;
	protected int m_iEquipPage;
	static int s_iWantWin;

	// SOLDIERS window
	protected bool m_bSoldiers;
	protected bool m_bLeave;		// "leave the game?" is open
	protected bool m_bNew;			// "remove the whole mission?" is open
	protected bool m_bCheck;		// the list of problems before START is open
	protected bool m_bWinMore;		// second page of the window of a trigger
	protected SCR_EditBoxComponent m_wWinNote;
	protected string m_sWinNoteShown;
	protected bool m_bTeam;			// the window with the editors is open
	protected int m_iTeamPlayers;
	protected int m_iDownTick;		// a mouse button is down since then
	protected int m_iClearTick;		// NEW was pressed once
	protected bool m_bSoTurn;		// the mouse turns the soldier of the picture
	protected bool m_bSoMods;		// the list of mods is open
	protected string m_sSoSource;	// only equipment of this mod
	protected int m_iTurnX;
	protected int m_iTurnY;
	protected ItemPreviewWidget m_wSoLook;
	protected int m_iSoldier;		// the chosen one
	protected bool m_bSoSquads;		// the window shows the own groups
	protected int m_iSquad;			// the chosen group
	protected int m_iMember;		// its marked soldier
	protected bool m_bSoPlain;		// the list on the right shows the characters, not the configured soldiers
	protected ref EDN_Soldier m_PlainLook;	// a plain character for the picture
	protected string m_sSoBoxModel;		// type of the next box
	protected int m_iSoBox;			// box whose offer is being set, 0 = none
	protected int m_iSoKind;		// list on the right: a kind of EDN_Gear, 99 = characters
	protected int m_iSoPage;
	protected string m_sSoSearch;
	protected bool m_bSoFocus;
	protected bool m_bSoFiles;		// the right side shows EXPORT / IMPORT
	protected string m_sSoFile;		// name typed for the file
	protected string m_sSoAsk;		// file that exists already: EXPORT once more overwrites it
	protected string m_sSoNote;
	protected SCR_EditBoxComponent m_wSoFile;
	protected bool m_bSoNameFocus;
	protected SCR_EditBoxComponent m_wSoName;
	protected SCR_EditBoxComponent m_wSoEdit;
	protected TextWidget m_wSoBusy;
	protected string m_sSoNameShown;	// what the name field was filled with
	protected string m_sWinTextShown;

	// Search bars above the ENTITIES and CREATE lists
	protected string m_sLeftSearch;
	protected string m_sRightSearch;
	protected SCR_EditBoxComponent m_wLeftEdit;
	protected SCR_EditBoxComponent m_wRightEdit;
	protected bool m_bLeftWrite;
	protected bool m_bRightWrite;
	protected int m_iLeftVisible;
	protected float m_fLeftListW;
	protected int m_iRightVisible;
	protected int m_iBarDrag;		// 1 = scroll bar of ENTITIES held, 2 = CREATE
	protected float m_fLeftListY;
	protected float m_fLeftListH;
	protected float m_fRightListY;
	protected float m_fRightListH;

	// CREATE panel: what the list shows, and the preview below it
	protected int m_iView;			// 0 = everything, 1 = favourites, 2 = recent
	protected bool m_bPickSource;
	protected string m_sSource;		// only this mod (empty = all)
	protected float m_fPreviewH;
	protected int m_iHover = -1;
	protected int m_iHoverTick;
	protected int m_iShown = -1;
	protected int m_iPreviewTick;
	protected TextWidget m_wInfoName;
	protected TextWidget m_wInfoFile;
	protected TextWidget m_wInfoFrom;
	protected TextWidget m_wInfoNone;
	protected TextWidget m_wCatalog;

	//------------------------------------------------------------------------------------------------
	void EDN_EdenUI()
	{
		for (int i = 0; i < 11; i++)
		{
			m_aSecCollapsed.Insert(false);
		}
	}

	//------------------------------------------------------------------------------------------------
	static bool IsOpen()
	{
		return s_Instance && s_Instance.m_wRoot;
	}

	//------------------------------------------------------------------------------------------------
	// True while a dialog / window is up or a search box is being typed in: the viewport and the
	// keyboard shortcuts (camera, Delete) are suspended.
	static bool IsDialogOpen()
	{
		if (!s_Instance)
			return false;

		if (s_Instance.m_bDialog || s_Instance.m_iWin > 0 || s_Instance.m_bSoldiers || s_Instance.m_bLeave || s_Instance.m_bCheck || s_Instance.m_bNew || s_Instance.m_bTeam)
			return true;

		return s_Instance.IsTyping();
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsTyping()
	{
		if (m_wLeftEdit && m_wLeftEdit.IsInWriteMode())
			return true;
		if (m_wRightEdit && m_wRightEdit.IsInWriteMode())
			return true;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// A trigger / effect / marker asks for its properties window (after being placed or after a pick).
	static void WantTrigger(int id)
	{
		s_iWantWin = id;
		EDN_Interact.MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	// parent may be null: the overlay is then a top-level widget of the workspace.
	static void Open(Widget parent)
	{
		Close();
		s_Instance = new EDN_EdenUI();
		s_Instance.Build(parent);
		Print("[EDEN] UI: overlay built.", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	static void Close()
	{
		if (!s_Instance)
			return;

		if (s_Instance.m_wRoot)
			s_Instance.m_wRoot.RemoveFromHierarchy();

		s_Instance = null;
		EDN_Preview.Free();
		EDN_Model.Free();
		EDN_Interact.Reset();
	}

	//------------------------------------------------------------------------------------------------
	// Called every frame by the game mode: rebuilds the overlay when the model changed.
	static void Tick()
	{
		if (!s_Instance || !s_Instance.m_wRoot)
			return;

		// The mouse wheel reaches us as an input action, not as a widget event.
		InputManager input = GetGame().GetInputManager();
		if (input)
		{
			float wheel = input.GetActionValue("ManualCameraSpeedAdjust");
			if (wheel != 0 && WheelOverUi())
				s_Instance.ScrollAt(wheel);
		}

		if (s_iWantWin > 0)
		{
			int want = s_iWantWin;
			s_iWantWin = 0;
			s_Instance.OpenWindow(want);
		}

		EDN_Catalog.Update();
		s_Instance.PollSearch();
		s_Instance.PollBars();
		s_Instance.PollSoldiers();
		s_Instance.UpdatePreview();
		EDN_Live.Update();
		s_Instance.PollTeam();

		// START / STOP / end of the scenario change the top bar.
		bool playing = EDN_Scenario.IsPlaying();
		if (playing != s_Instance.m_bShownPlaying)
		{
			s_Instance.m_bShownPlaying = playing;
			EDN_Interact.MarkDirty();
		}

		// The change of another editor must not take away the button that is being pressed.
		if (s_Instance.m_iDownTick != 0 && System.GetTickCount() - s_Instance.m_iDownTick < 1500)
			return;

		if (EDN_Interact.ConsumeDirty())
		{
			EDN_Live.Touch();
			s_Instance.RebuildAll();
		}
	}

	//------------------------------------------------------------------------------------------------
	// True while the cursor is over a scrollable panel (or the missions dialog is open): the wheel scrolls it
	// instead of changing the camera speed.
	static bool WheelOverUi()
	{
		if (!s_Instance || !s_Instance.m_wRoot)
			return false;

		if (s_Instance.m_bDialog || s_Instance.m_iWin > 0 || s_Instance.m_bSoldiers || s_Instance.m_bLeave || s_Instance.m_bCheck || s_Instance.m_bNew || s_Instance.m_bTeam)
			return true;

		return s_Instance.WhichPanel() != 0;
	}

	//------------------------------------------------------------------------------------------------
	// The cursor is over something that is not the map. Without the editor on screen there is no panel.
	static bool CoversMouse()
	{
		if (!s_Instance || !s_Instance.m_wRoot)
			return false;

		if (s_Instance.WhichPanel() != 0)
			return true;

		int mx;
		int my;
		WidgetManager.GetMousePos(mx, my);
		float uy = GetGame().GetWorkspace().DPIUnscale(my);
		return uy < TOP_H || uy > s_Instance.m_fH - BOTTOM_H;
	}

	//------------------------------------------------------------------------------------------------
	// 1 = left list, 2 = right list, 3 = preview, 0 = viewport.
	protected int WhichPanel()
	{
		int mx;
		int my;
		WidgetManager.GetMousePos(mx, my);
		float ux = GetGame().GetWorkspace().DPIUnscale(mx);
		float uy = GetGame().GetWorkspace().DPIUnscale(my);
		if (uy < TOP_H || uy > m_fH - BOTTOM_H)
			return 0;
		if (ux < LEFT_W && uy > m_fLinksY && !m_aLinks.IsEmpty())
			return 4;
		if (ux < LEFT_W)
			return 1;
		if (ux > m_fW - RIGHT_W && uy > m_fH - BOTTOM_H - m_fPreviewH)
			return 3;
		if (ux > m_fW - RIGHT_W)
			return 2;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void ScrollAt(float wheel)
	{
		int step = 3;
		if (wheel > 0)
			step = -3;

		if (m_iWin > 0 || m_bLeave || m_bCheck || m_bNew || m_bTeam)
			return;

		if (m_bSoldiers)
		{
			if (step > 0)
				m_iSoPage++;
			else
				m_iSoPage--;
		}
		else if (m_bDialog)
		{
			m_iDlgScroll += step;
		}
		else
		{
			int panel = WhichPanel();
			if (panel == 1)
			{
				m_iLeftScroll += step;
				FillLeftRows();
			}
			else if (panel == 2)
			{
				m_iRightScroll += step;
				FillRightRows();
			}
			else if (panel == 3)
				EDN_Preview.Zoom(wheel);
			else if (panel == 4)
			{
				if (step > 0)
					m_iLinkScroll++;
				else
					m_iLinkScroll--;
				EDN_Interact.MarkDirty();
			}
			return;
		}
		EDN_Interact.MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	protected void RebuildAll()
	{
		Widget parent = null;
		if (m_wRoot)
			parent = m_wRoot.GetParent();

		// Keep what was typed in the name field.
		if (m_bDialog && m_wDlgEdit)
			m_sDlgName = m_wDlgEdit.GetValue();
		m_wDlgEdit = null;

		CommitWindowText();
		CommitSoldierText();
		m_wSoName = null;
		m_wSoEdit = null;
		m_wSoFile = null;
		m_wSoBusy = null;
		if (m_wLeftEdit)
		{
			m_sLeftSearch = m_wLeftEdit.GetValue();
			m_bLeftWrite = m_wLeftEdit.IsInWriteMode();
		}
		if (m_wRightEdit)
		{
			m_sRightSearch = m_wRightEdit.GetValue();
			m_bRightWrite = m_wRightEdit.IsInWriteMode();
		}
		m_wLeftEdit = null;
		m_wRightEdit = null;
		m_wWinEdit = null;
		m_wWinNote = null;

		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
		Build(parent);
	}

	//------------------------------------------------------------------------------------------------
	protected void Build(Widget parent)
	{
		WorkspaceWidget ws = GetGame().GetWorkspace();
		if (!ws)
			return;

		m_fW = ws.DPIUnscale(ws.GetWidth());
		m_fH = ws.DPIUnscale(ws.GetHeight());
		Print(string.Format("[EDEN] UI: workspace %1 x %2 units (native %3 x %4)", m_fW, m_fH, ws.GetWidth(), ws.GetHeight()), LogLevel.NORMAL);

		// Full-screen container (does not draw anything itself).
		m_wRoot = ws.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 100, parent);
		if (!m_wRoot)
		{
			Print("[EDEN] UI: could not create the root widget.", LogLevel.ERROR);
			return;
		}
		m_wRoot.SetName("edn_root");
		FrameSlot.SetPos(m_wRoot, 0, 0);
		FrameSlot.SetSize(m_wRoot, m_fW, m_fH);

		// Full-screen invisible button below all panels: receives the viewport mouse events.
		Widget view = ws.CreateWidget(WidgetType.ButtonWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND, new Color(1, 1, 1, 0), 1, m_wRoot);
		view.SetName("edn_view");
		FrameSlot.SetPos(view, 0, 0);
		FrameSlot.SetSize(view, m_fW, m_fH);
		view.AddHandler(this);
		EDN_Canvas.Attach(m_wRoot, m_fW, m_fH);

		EDN_Interact.SetUiRect(LEFT_W, RIGHT_W, TOP_H, BOTTOM_H);

		EDN_Preview.CloseBox();
		BuildTop();
		if (m_bDialog)
			BuildDialog();
		if (m_iWin > 0)
			BuildWindow();
		m_wSoLook = null;
		if (m_bSoldiers)
			BuildSoldiers();
		if (m_bLeave)
			BuildLeave();
		if (m_bCheck)
			BuildCheck();
		if (m_bNew)
			BuildNew();
		if (m_bTeam)
			BuildTeam();
		BuildLeft();
		BuildRight();
		BuildBottom();
		if (EDN_Interact.s_bMenu)
			BuildMenu();
	}

	//------------------------------------------------------------------------------------------------
	// Right-click quick menu for the primary selection: orders, spawn point settings, trigger target.
	protected void BuildMenu()
	{
		EDN_Item primary = EDN_Scenario.GetPrimary();
		if (!primary)
			return;

		array<string> names = {};
		array<string> labels = {};
		if (primary.m_iCat == EDN_ECat.UNIT || primary.m_iCat == EDN_ECat.GROUP)
		{
			names.Insert("edn_cm_stance");
			labels.Insert("STANCE: " + EDN_Scenario.StanceName(primary.m_iStance));
			names.Insert("edn_cm_speed");
			labels.Insert("SPEED: " + EDN_Scenario.SpeedName(primary.m_iSpeed));
			names.Insert("edn_cm_behav");
			labels.Insert("BEHAVIOUR: " + EDN_Scenario.BehaviorName(primary.m_iBehavior));
			names.Insert("edn_cm_skill");
			labels.Insert(EDN_Lang.RAW + EDN_Lang.Tr("DIFFICULTY") + ": " + EDN_Lang.Tr(EDN_Skill.Name(primary.m_iSkill)));
			names.Insert("edn_cm_seat");
			labels.Insert("SEAT: " + EDN_Crew.SeatName(primary.m_iSeat));
			names.Insert("edn_cm_inveh");
			labels.Insert("IN A VEHICLE: " + EDN_Crew.UnitPolicyName(primary.m_iCrew));
			if (primary.m_iVehicle > 0)
			{
				names.Insert("edn_cm_leave");
				labels.Insert("GET OUT NOW");
			}
			if (primary.m_iCat == EDN_ECat.UNIT)
			{
				names.Insert("edn_cm_class");
				labels.Insert("CONFIGURED SOLDIER: " + EDN_Soldiers.NameOf(primary.m_iClass));
				names.Insert("edn_cm_mkclass");
				labels.Insert("CHANGE HIS EQUIPMENT...");
				names.Insert("edn_cm_role");
				labels.Insert("ROLE: " + EDN_Scenario.NameOf(primary));
				names.Insert("edn_cm_dead");
				if (primary.m_bDead)
					labels.Insert("STATE: DEAD");
				else
					labels.Insert("STATE: ALIVE");
			}
		}
		else if (primary.m_iCat == EDN_ECat.VEHICLE)
		{
			names.Insert("edn_cm_policy");
			labels.Insert("CREW: " + EDN_Crew.PolicyName(primary.m_iCrew));
			names.Insert("edn_cm_fill");
			labels.Insert("ADD DRIVER AND GUNNERS");
			names.Insert("edn_cm_fillall");
			labels.Insert("FILL ALL SEATS");
			names.Insert("edn_cm_leave");
			labels.Insert("EVERYBODY OUT");
			names.Insert("edn_cm_lock");
			if (primary.m_bLocked)
				labels.Insert("VEHICLE: LOCKED");
			else
				labels.Insert("VEHICLE: UNLOCKED");
			names.Insert("edn_cm_crew");
			labels.Insert("SELECT CREW");
		}
		else if (primary.m_iCat == EDN_ECat.WAYPOINT && EDN_Orders.CanWait(primary))
		{
			names.Insert("edn_cm_wait");
			labels.Insert("STAYS THERE: " + EDN_Orders.WaitName(primary.m_fDelay));
		}
		else if (primary.m_iCat == EDN_ECat.SYSTEM)
		{
			names.Insert("edn_cm_edit");
			labels.Insert("EDIT...");
			names.Insert("edn_cm_faction");
			labels.Insert("FACTION: " + EDN_Scenario.SideName(primary.m_iSide));
			names.Insert("edn_cm_loadout");
			labels.Insert("LOADOUT: " + EDN_Scenario.LoadoutLabel(primary));
		}
		else if (primary.m_iCat == EDN_ECat.OBJECT)
		{
			names.Insert("edn_cm_edit");
			labels.Insert("EQUIPMENT...");
			names.Insert("edn_cm_offer");
			labels.Insert(string.Format("SOLDIERS IN THE BOX: %1", primary.m_aOffer.Count()));
		}
		else if (EDN_Scenario.IsDataOnly(primary))
		{
			names.Insert("edn_cm_edit");
			labels.Insert("EDIT...");
			if (primary.m_iCat == EDN_ECat.EFFECT)
			{
				names.Insert("edn_cm_fire");
				labels.Insert("FIRE NOW (test)");
			}
		}
		names.Insert("edn_cm_focus");
		labels.Insert("GO TO (F)");
		names.Insert("edn_cm_copy");
		labels.Insert("COPY");
		names.Insert("edn_cm_del");
		labels.Insert("DELETE");
		names.Insert("edn_cm_close");
		labels.Insert("CLOSE");

		float mw = 310;
		float rowH = 28;
		float mh = names.Count() * rowH + 8;
		float mx = Math.Clamp(EDN_Interact.s_fMenuX, LEFT_W + 4, m_fW - RIGHT_W - mw - 4);
		float my = Math.Clamp(EDN_Interact.s_fMenuY, TOP_H + 4, m_fH - BOTTOM_H - mh - 4);
		MakeBlock(m_wRoot, mx, my, mw, mh, new Color(0.12, 0.12, 0.12, 1));
		for (int i = 0; i < names.Count(); i++)
		{
			MakeButton(m_wRoot, names[i], labels[i], mx + 4, my + 4 + i * rowH, mw - 8, rowH - 2, 14, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Quick menu actions apply to every selected object that the setting makes sense for.
	protected bool OnMenuClick(string name)
	{
		array<EDN_Item> items = {};
		EDN_Scenario.GetSelectedItems(items);
		EDN_Item primary = EDN_Scenario.GetPrimary();
		if (!primary)
			return false;

		if (name == "edn_cm_close")
		{
			EDN_Interact.s_bMenu = false;
		}
		else if (name == "edn_cm_copy")
		{
			EDN_Interact.s_bMenu = false;
			EDN_Interact.SetStatus(string.Format("Copied %1 object(s).", EDN_Scenario.DuplicateSelected()));
		}
		else if (name == "edn_cm_del")
		{
			EDN_Interact.s_bMenu = false;
			EDN_Interact.SetStatus(string.Format("Deleted %1 object(s).", EDN_Scenario.DeleteSelected()));
		}
		else if (name == "edn_cm_stance" || name == "edn_cm_speed" || name == "edn_cm_behav")
		{
			int value;
			if (name == "edn_cm_stance")
				value = primary.m_iStance + 1;
			else if (name == "edn_cm_speed")
				value = primary.m_iSpeed + 1;
			else
				value = primary.m_iBehavior + 1;

			int limit = 4;
			if (name == "edn_cm_behav")
				limit = 3;
			if (value >= limit)
				value = 0;

			foreach (EDN_Item unit : items)
			{
				if (unit.m_iCat != EDN_ECat.UNIT && unit.m_iCat != EDN_ECat.GROUP)
					continue;

				SetOrder(unit, name, value);

				// The orders belong to the whole group: every member follows.
				if (unit.m_iGroup <= 0)
					continue;

				for (int k = 0; k < EDN_Scenario.Count(); k++)
				{
					EDN_Item mate = EDN_Scenario.Get(k);
					if (mate.m_iCat == EDN_ECat.UNIT && mate.m_iGroup == unit.m_iGroup)
						SetOrder(mate, name, value);
				}
			}
		}
		else if (name == "edn_cm_skill")
		{
			int level = primary.m_iSkill + 1;
			if (level > EDN_Skill.EXPERT)
				level = EDN_Skill.MISSION;
			foreach (EDN_Item soldier : items)
			{
				if (soldier.m_iCat == EDN_ECat.UNIT || soldier.m_iCat == EDN_ECat.GROUP)
					soldier.m_iSkill = level;
			}
			if (level == EDN_Skill.MISSION)
				EDN_Interact.SetStatus(Say("The difficulty of the mission (SYSTEMS tab).", "La dificultad de la misión (pestaña SISTEMAS)."));
			else
				EDN_Interact.SetStatus(EDN_Skill.About(level));
		}
		else if (name == "edn_cm_seat" || name == "edn_cm_inveh")
		{
			int next = primary.m_iSeat + 1;
			if (name == "edn_cm_inveh")
				next = primary.m_iCrew + 1;
			if (next > 3 || (name == "edn_cm_inveh" && next > 2))
				next = 0;

			foreach (EDN_Item passenger : items)
			{
				if (passenger.m_iCat != EDN_ECat.UNIT && passenger.m_iCat != EDN_ECat.GROUP)
					continue;

				if (name == "edn_cm_inveh")
				{
					passenger.m_iCrew = next;
					continue;
				}
				passenger.m_iSeat = next;
				if (passenger.m_iVehicle > 0)
					EDN_Scenario.Respawn(passenger);
			}
			if (name == "edn_cm_inveh" && next == EDN_Crew.UNIT_DROP)
				EDN_Interact.SetStatus("In combat this soldier gets out when he is a passenger; a driver or gunner stays.");
		}
		else if (name == "edn_cm_policy")
		{
			int policy = primary.m_iCrew + 1;
			if (policy >= EDN_Crew.POLICY_COUNT)
				policy = 0;
			foreach (EDN_Item carrier : items)
			{
				if (carrier.m_iCat == EDN_ECat.VEHICLE)
					carrier.m_iCrew = policy;
			}
			EDN_Interact.SetStatus(EDN_Crew.PolicyHelp(policy));
		}
		else if (name == "edn_cm_fill" || name == "edn_cm_fillall")
		{
			int filled = 0;
			foreach (EDN_Item empty : items)
			{
				if (empty.m_iCat == EDN_ECat.VEHICLE)
					filled += EDN_Scenario.FillCrew(empty, name == "edn_cm_fillall");
			}
			if (filled == 0)
				EDN_Interact.SetStatus("No free seat for them.");
			else
				EDN_Interact.SetStatus(string.Format("%1 soldiers added to the vehicle.", filled));
		}
		else if (name == "edn_cm_leave")
		{
			EDN_Interact.s_bMenu = false;
			EDN_Interact.SetStatus(string.Format("%1 unit(s) got out of their vehicle.", EDN_Scenario.GetOutSelected()));
		}
		else if (name == "edn_cm_focus")
		{
			EDN_Interact.s_bMenu = false;
			EDN_Interact.FocusSelection();
		}
		else if (name == "edn_cm_role")
		{
			foreach (EDN_Item soldier : items)
			{
				EDN_Scenario.CycleRole(soldier);
			}
		}
		else if (name == "edn_cm_class")
		{
			if (EDN_Soldiers.Count() == 0)
			{
				EDN_Interact.SetStatus("There are no configured soldiers yet: make one with SOLDIERS (top bar).");
				return true;
			}

			// The next one of the list; after the last one, a plain character again.
			EDN_Soldier nextSoldier = EDN_Soldiers.Get(0);
			for (int s = 0; s < EDN_Soldiers.Count(); s++)
			{
				if (EDN_Soldiers.Get(s).m_iId != primary.m_iClass)
					continue;
				nextSoldier = null;
				if (s + 1 < EDN_Soldiers.Count())
					nextSoldier = EDN_Soldiers.Get(s + 1);
			}
			foreach (EDN_Item recruit : items)
			{
				EDN_Soldiers.Assign(recruit, nextSoldier);
			}
		}
		else if (name == "edn_cm_mkclass")
		{
			EDN_Interact.s_bMenu = false;
			if (!EDN_Soldiers.Find(primary.m_iClass))
			{
				EDN_Soldier made = EDN_Soldiers.Add(primary.m_sPrefab, primary.m_iSide, primary.m_sLabel);
				if (!made)
				{
					EDN_Interact.SetStatus("The list of soldiers is full.");
					return true;
				}
				EDN_Soldiers.Assign(primary, made);
			}
			OpenSoldiers(primary.m_iClass, 0);
		}
		else if (name == "edn_cm_offer")
		{
			OpenSoldiers(m_iSoldier, primary.m_iId);
		}
		else if (name == "edn_cm_faction")
		{
			int side = primary.m_iSide + 1;
			if (side > 4)
				side = 0;

			foreach (EDN_Item point : items)
			{
				if (point.m_iCat == EDN_ECat.SYSTEM)
					EDN_Scenario.SetSpawnFaction(point, side);
			}
		}
		else if (name == "edn_cm_loadout")
		{
			if (primary.m_iSide > 3)
				EDN_Interact.SetStatus("LOADOUT: pick a faction first.");
			else
			{
				foreach (EDN_Item spawn : items)
				{
					if (spawn.m_iCat == EDN_ECat.SYSTEM)
						EDN_Scenario.CycleLoadout(spawn);
				}
			}
		}
		else if (name == "edn_cm_dead")
		{
			bool dead = !primary.m_bDead;
			foreach (EDN_Item corpse : items)
			{
				if (corpse.m_iCat == EDN_ECat.UNIT)
					corpse.m_bDead = dead;
			}
		}
		else if (name == "edn_cm_lock")
		{
			bool locked = !primary.m_bLocked;
			foreach (EDN_Item car : items)
			{
				if (car.m_iCat == EDN_ECat.VEHICLE)
					car.m_bLocked = locked;
			}
		}
		else if (name == "edn_cm_crew")
		{
			EDN_Interact.s_bMenu = false;
			int crewCount = 0;
			for (int c = 0; c < EDN_Scenario.Count(); c++)
			{
				EDN_Item crew = EDN_Scenario.Get(c);
				if ((crew.m_iCat != EDN_ECat.UNIT && crew.m_iCat != EDN_ECat.GROUP) || crew.m_iVehicle != primary.m_iId)
					continue;

				if (crewCount == 0)
					EDN_Scenario.SelectOnly(crew.m_iId);
				else
					EDN_Scenario.Toggle(crew.m_iId);
				crewCount++;
			}

			if (crewCount == 0)
				EDN_Interact.SetStatus("This vehicle has no crew.");
			else
				EDN_Interact.SetStatus(string.Format("%1 crew member(s) selected.", crewCount));
		}
		else if (name == "edn_cm_edit")
		{
			EDN_Interact.s_bMenu = false;
			OpenWindow(primary.m_iId);
		}
		else if (name == "edn_cm_wait")
		{
			float stay = EDN_Orders.NextWait(primary.m_fDelay);
			foreach (EDN_Item stop : items)
			{
				if (EDN_Orders.CanWait(stop))
				{
					stop.m_fDelay = stay;
					EDN_Orders.Prepare(stop);
				}
			}
		}
		else if (name == "edn_cm_fire")
		{
			EDN_Interact.s_bMenu = false;
			EDN_Effects.Launch(primary);
			EDN_Interact.SetStatus("Effect fired.");
		}
		else
			return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetOrder(EDN_Item unit, string menuName, int value)
	{
		if (menuName == "edn_cm_stance")
			unit.m_iStance = value;
		else if (menuName == "edn_cm_speed")
			unit.m_iSpeed = value;
		else
			unit.m_iBehavior = value;
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildTop()
	{
		float w = m_fW;
		float bh = TOP_H - 12;
		MakeBlock(m_wRoot, 0, 0, w, TOP_H, new Color(0.10, 0.10, 0.10, 0.96));
		MakeButton(m_wRoot, "edn_leave", "EXIT", 4, 6, 56, bh);

		float x = 84;
		MakeButton(m_wRoot, "edn_save", "SAVE", x - 20, 6, 78, bh);
		MakeButton(m_wRoot, "edn_load", "MISSIONS", x + 62, 6, 96, bh);
		MakeButton(m_wRoot, "edn_clear", "NEW", x + 162, 6, 62, bh);
		MakeButton(m_wRoot, "edn_multi", "MULTI", x + 228, 6, 62, bh);

		MakeButton(m_wRoot, "edn_undo", "UNDO", x + 296, 6, 82, bh);
		MakeButton(m_wRoot, "edn_redo", "REDO", x + 382, 6, 82, bh);

		string missionName = EDN_Scenario.GetName();
		if (missionName.IsEmpty())
			missionName = "(not saved)";
		MakeText(m_wRoot, "Mission: " + missionName, x + 480, 0, Math.Max(60, w * 0.5 - 155 - x - 490), TOP_H, 14, false, new Color(0.75, 0.85, 1, 1));

		float cx = w * 0.5;
		if (EDN_Scenario.IsPlaying())
		{
			// START pressed again goes back into the game; only STOP ends it.
			EDN_EdenGameMode running = EDN_EdenGameMode.GetEden();
			if (running && running.HasSoldierWaiting())
				MakeButton(m_wRoot, "edn_start", "BACK TO SOLDIER", cx - 155, 6, 150, bh);
			else
				MakeButton(m_wRoot, "edn_start", "JOIN", cx - 155, 6, 150, bh);
			MakeButton(m_wRoot, "edn_stop", "STOP", cx + 5, 6, 150, bh);
		}
		else
		{
			MakeButton(m_wRoot, "edn_start", "START", cx - 155, 6, 150, bh);
			MakeButton(m_wRoot, "edn_join", "JOIN", cx + 5, 6, 150, bh);
		}
		MakeButton(m_wRoot, "edn_playas", "PLAY AS", cx + 165, 6, 150, bh);
		MakeButton(m_wRoot, "edn_cleanmap", "CLEAN MAP", cx + 325, 6, 130, bh);
		MakeButton(m_wRoot, "edn_soldiers", "SOLDIERS", cx + 459, 6, 100, bh);
		EDN_EdenGameMode team = EDN_EdenGameMode.GetEden();
		if (team && team.IsSession())
			MakeButton(m_wRoot, "edn_team", string.Format("EDITORS (%1)", EDN_Team.PeerCount() + 1), cx + 563, 6, 112, bh, 14);

		string state = "EDITING";
		if (EDN_Scenario.IsPlaying())
			state = "LIVE EDIT";
		MakeText(m_wRoot, state, w - 150, 0, 140, TOP_H, 16, true, new Color(1, 0.65, 0.15, 1));
		MakeButton(m_wRoot, "edn_lang", EDN_Lang.ButtonLabel(), w - 260, 6, 100, bh);
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildLeft()
	{
		float panelH = m_fH - TOP_H - BOTTOM_H;
		MakeBlock(m_wRoot, 0, TOP_H, LEFT_W, panelH, new Color(0.14, 0.14, 0.14, 0.90));
		MakeBlock(m_wRoot, 0, TOP_H, LEFT_W, 30, new Color(0.20, 0.20, 0.20, 0.98));
		string countText = EDN_Scenario.Count().ToString();
		if (!EDN_View.IsAll())
			countText = EDN_View.CountShown().ToString() + "/" + countText;
		MakeText(m_wRoot, string.Format("ENTITIES (%1)", countText), 12, TOP_H, 150, 30, 15, false, new Color(1, 1, 1, 1));
		MakeButton(m_wRoot, "edn_lines", EDN_Links.LinesLabel(), LEFT_W - 166, TOP_H + 3, 158, 24, 12);

		m_wLeftEdit = MakeSearch(8, TOP_H + 34, LEFT_W - 16, m_sLeftSearch, "edn_ed_left", "edn_lclr", "Search placed objects");
		if (m_wLeftEdit && m_bLeftWrite)
			m_wLeftEdit.ActivateWriteMode(true);
		m_bLeftWrite = false;

		// Which kinds of objects are shown
		float viewW = (LEFT_W - 16) / 3;
		MakeButton(m_wRoot, "edn_vw_all", Say("SHOW ALL", "VER TODO"), 8, TOP_H + 70, viewW - 2, 21, 11);
		for (int v = 0; v < EDN_View.COUNT; v++)
		{
			int cell = v + 1;
			int line = cell / 3;
			MakeButton(m_wRoot, "edn_vw_" + v, EDN_View.Name(v), 8 + (cell - line * 3) * viewW, TOP_H + 70 + line * 23, viewW - 2, 21, 11);
		}

		float listY = TOP_H + 142;
		float listH = panelH - 142 - ATTR_H;
		int visible = Math.Floor(listH / ROW_H);
		m_iLeftVisible = visible;
		m_fLeftListW = LEFT_W;
		m_fLeftListY = listY;
		m_fLeftListH = listH;

		EDN_Links.Of(EDN_Scenario.GetPrimary(), m_aLinks);
		MoveListToSelection();
		// Wheel catcher below the rows
		Widget wheel = GetGame().GetWorkspace().CreateWidget(WidgetType.ButtonWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND, new Color(1, 1, 1, 0), 4, m_wRoot);
		wheel.SetName("edn_lwheel");
		FrameSlot.SetPos(wheel, 0, listY);
		FrameSlot.SetSize(wheel, LEFT_W, listH);
		wheel.AddHandler(this);

		m_wList = GetGame().GetWorkspace().CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 5, m_wRoot);
		FrameSlot.SetPos(m_wList, 0, listY);
		FrameSlot.SetSize(m_wList, LEFT_W, listH);

		FillLeftRows();
		BuildAttributes();
	}

	//------------------------------------------------------------------------------------------------
	// The next time that the UI is built, the ENTITIES list moves to the selected object.
	static void ShowInList()
	{
		s_iInList = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Something of the list itself was clicked: it stays where it is.
	protected void KeepList()
	{
		s_iInList = 0;
		m_iLinkScroll = 0;
		EDN_Item primary = EDN_Scenario.GetPrimary();
		if (primary)
			s_iInList = primary.m_iId;
	}

	//------------------------------------------------------------------------------------------------
	// Builds the rows. When another object was selected, its section opens and its row goes to the middle.
	protected void MoveListToSelection()
	{
		EDN_Item primary = EDN_Scenario.GetPrimary();
		if (!primary || primary.m_iId == s_iInList)
		{
			if (!primary)
				s_iInList = 0;
			BuildRows();
			return;
		}

		s_iInList = primary.m_iId;
		m_iLinkScroll = 0;
		m_aSecCollapsed[EDN_Scenario.SectionOf(primary)] = false;
		int closed = m_aGroupCollapsed.Find(primary.m_iGroup);
		if (closed >= 0)
			m_aGroupCollapsed.RemoveOrdered(closed);
		BuildRows();

		string wanted = "edn_sel_" + primary.m_iId;
		for (int i = 0; i < m_aRows.Count(); i++)
		{
			if (m_aRows[i].m_sName == wanted)
			{
				m_iLeftScroll = i - m_iLeftVisible / 2;
				return;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsLinked(string rowName)
	{
		foreach (EDN_LinkEnd end : m_aLinks)
		{
			if (rowName == "edn_sel_" + end.m_iId)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// (Re)creates the rows of the ENTITIES list inside m_wList (also used while typing in the search box).
	protected void FillLeftRows()
	{
		ClearChildren(m_wList);
		m_iLeftScroll = Math.ClampInt(m_iLeftScroll, 0, Math.Max(0, m_aRows.Count() - m_iLeftVisible));
		MakeBar(m_wList, "edn_lbar", LEFT_W - BAR_W - 2, m_fLeftListH, m_iLeftScroll, m_iLeftVisible, m_aRows.Count());

		for (int r = 0; r < m_iLeftVisible; r++)
		{
			int index = m_iLeftScroll + r;
			if (index >= m_aRows.Count())
				break;

			EDN_Row row = m_aRows[index];
			float x = 6 + row.m_iIndent * 14;
			float w = LEFT_W - 12 - BAR_W - row.m_iIndent * 14;
			float y = r * ROW_H;
			if (row.m_sName2.IsEmpty())
			{
				MakeButton(m_wList, row.m_sName, row.m_sText, x, y, w, ROW_H - 2, 14, true);
				if (IsLinked(row.m_sName))
					MakeBlock(m_wList, x - 6, y, 5, ROW_H - 2, new Color(1, 0.6, 0.1, 1));
			}
			else
			{
				MakeButton(m_wList, row.m_sName, row.m_sText, x, y, 30, ROW_H - 2, 13);
				MakeButton(m_wList, row.m_sName2, row.m_sText2, x + 32, y, w - 32, ROW_H - 2, 14, true);
			}
		}

		if (m_aRows.IsEmpty())
		{
			string empty = "Nothing placed yet. Pick an item in CREATE, then click the terrain.";
			if (!m_sLeftSearch.IsEmpty())
				empty = "No entity matches the search.";
			MakeNote(m_wList, empty, 10, 6, LEFT_W - 34, 40, 13, false, new Color(0.65, 0.65, 0.65, 1));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void ClearChildren(Widget parent)
	{
		if (!parent)
			return;

		Widget child = parent.GetChildren();
		while (child)
		{
			Widget next = child.GetSibling();
			child.RemoveFromHierarchy();
			child = next;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Search boxes: when the text changes only the rows are rebuilt, so the box keeps the keyboard focus.
	protected void PollSearch()
	{
		if (m_wLeftEdit)
		{
			string left = m_wLeftEdit.GetValue();
			if (left != m_sLeftSearch)
			{
				m_sLeftSearch = left;
				m_iLeftScroll = 0;
				BuildRows();
				FillLeftRows();
			}
		}

		if (m_wRightEdit)
		{
			string right = m_wRightEdit.GetValue();
			bool grown = EDN_Catalog.ConsumeChanged();
			if (right != m_sRightSearch || grown)
			{
				if (right != m_sRightSearch)
				{
					m_sRightSearch = right;
					m_iRightScroll = 0;
					m_bPickSource = false;
				}
				BuildPalRows();
				FillRightRows();
			}
			if (m_wCatalog)
				m_wCatalog.SetText(CatalogText());
		}

		if (m_wWinEdit && m_iWin > 0)
		{
			EDN_Item winItem = EDN_Scenario.Find(m_iWin);
			if (winItem && winItem.m_iCat == EDN_ECat.OBJECT)
			{
				string winTyped = m_wWinEdit.GetValue();
				if (winTyped != m_sEquipSearch)
				{
					m_sEquipSearch = winTyped;
					m_iEquipPage = 0;
					m_bWinFocus = m_wWinEdit.IsInWriteMode();
					EDN_Interact.MarkDirty();
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildAttributes()
	{
		float ay = m_fH - BOTTOM_H - ATTR_H;
		MakeBlock(m_wRoot, 0, ay, LEFT_W, ATTR_H, new Color(0.17, 0.17, 0.17, 0.98));
		MakeText(m_wRoot, "SELECTION", 12, ay + 2, 200, 24, 14, false, new Color(1, 1, 1, 1));

		EDN_Item primary = EDN_Scenario.GetPrimary();
		string line1 = "Nothing selected";
		string line2 = string.Empty;
		string line3 = string.Empty;
		if (primary)
		{
			line1 = string.Format("%1  %2   (%3 selected)", primary.m_iId, EDN_Scenario.NameOf(primary), EDN_Scenario.SelectedCount());
			line2 = string.Format("Pos %1  %2  %3    Yaw %4", Math.Round(primary.m_vPos[0]), Math.Round(primary.m_vPos[1]), Math.Round(primary.m_vPos[2]), Math.Round(primary.m_fYaw));
			if (primary.m_iGroup > 0)
				line3 = string.Format("Group %1", primary.m_iGroup);
			else if (primary.m_iCat == EDN_ECat.WAYPOINT && primary.m_iLink != 0)
				line3 = string.Format("Linked to %1", primary.m_iLink);
			else if (primary.m_iCat == EDN_ECat.TRIGGER)
			{
				if (primary.m_iType == 1)
					line3 = string.Format("Destroy trigger: %1 object(s) to destroy", primary.m_aWatch.Count());
				else
					line3 = string.Format("Area trigger %1 m   unit filter: %2", Math.Round(primary.m_fRadius), primary.m_aWatch.Count());
			}
			else if (primary.m_iCat == EDN_ECat.UNIT && primary.m_bDead)
				line3 = "Dead";
			else if (primary.m_iCat == EDN_ECat.VEHICLE && primary.m_bLocked)
				line3 = "Locked";

			else if (primary.m_iCat == EDN_ECat.VEHICLE)
				line3 = string.Format("%1 people inside", EDN_Scenario.CrewCount(primary));

			if (primary.m_iVehicle > 0)
				line3 = string.Format("%1 In vehicle %2", line3, primary.m_iVehicle);
			if (primary.m_bMissing)
				line3 = "Its mod is not loaded";
		}
		MakeText(m_wRoot, line1, 12, ay + 26, LEFT_W - 20, 20, 14, false, new Color(0.9, 0.9, 0.9, 1));
		MakeText(m_wRoot, line2, 12, ay + 46, LEFT_W - 20, 20, 13, false, new Color(0.7, 0.7, 0.7, 1));
		MakeText(m_wRoot, line3, 12, ay + 64, LEFT_W - 20, 20, 13, false, new Color(0.7, 0.7, 0.7, 1));

		float bw = (LEFT_W - 16 - 12) / 4;
		float y = ay + 90;
		MakeButton(m_wRoot, "edn_rotl", "ROT -15", 8, y, bw, 26, 13);
		MakeButton(m_wRoot, "edn_rotr", "ROT +15", 8 + (bw + 4), y, bw, 26, 13);
		MakeButton(m_wRoot, "edn_dup", "COPY", 8 + (bw + 4) * 2, y, bw, 26, 13);
		MakeButton(m_wRoot, "edn_del", "DELETE", 8 + (bw + 4) * 3, y, bw, 26, 13);
		y += 30;
		MakeButton(m_wRoot, "edn_group", "GROUP", 8, y, bw, 26, 11);
		MakeButton(m_wRoot, "edn_ungroup", "UNGROUP", 8 + (bw + 4), y, bw, 26, 11);
		MakeButton(m_wRoot, "edn_link", "LINK WP", 8 + (bw + 4) * 2, y, bw, 26, 11);
		MakeButton(m_wRoot, "edn_selgrp", "SEL GRP", 8 + (bw + 4) * 3, y, bw, 26, 11);

		y += 30;
		MakeButton(m_wRoot, "edn_getout", "GET OUT", 8, y, bw, 26, 13);
		if (primary && EDN_Scenario.IsDataOnly(primary))
			MakeButton(m_wRoot, "edn_edit", "EDIT...", 8 + (bw + 4), y, bw * 2 + 4, 26, 13);
		else if (primary && primary.m_iCat == EDN_ECat.SYSTEM)
			MakeButton(m_wRoot, "edn_edit", "EDIT...", 8 + (bw + 4), y, bw * 2 + 4, 26, 13);
		else if (primary && primary.m_iCat == EDN_ECat.OBJECT)
			MakeButton(m_wRoot, "edn_edit", "EQUIPMENT...", 8 + (bw + 4), y, bw * 2 + 4, 26, 13);
		y += 30;
		if (primary && primary.m_iCat == EDN_ECat.VEHICLE)
		{
			MakeButton(m_wRoot, "edn_cm_policy", "CREW: " + EDN_Crew.PolicyName(primary.m_iCrew), 8, y, LEFT_W - 16, 26, 13);
			MakeButton(m_wRoot, "edn_cm_fill", "DRIVER + GUNNERS", 8, y + 30, bw * 2 + 4, 26, 12);
			MakeButton(m_wRoot, "edn_cm_fillall", "FILL ALL SEATS", 8 + (bw + 4) * 2, y + 30, bw * 2 + 4, 26, 13);
		}
		else if (primary && (primary.m_iCat == EDN_ECat.UNIT || primary.m_iCat == EDN_ECat.GROUP))
		{
			MakeButton(m_wRoot, "edn_cm_inveh", "IN A VEHICLE: " + EDN_Crew.UnitPolicyName(primary.m_iCrew), 8, y, LEFT_W - 16, 26, 13);
			MakeButton(m_wRoot, "edn_cm_seat", "SEAT: " + EDN_Crew.SeatName(primary.m_iSeat), 8, y + 30, LEFT_W - 16, 26, 13);
		}
		y += 62;
		m_fLinksY = y;
		if (!m_aLinks.IsEmpty())
		{
			BuildLinks(y);
			return;
		}
		Color hint = new Color(0.6, 0.6, 0.6, 1);
		MakeText(m_wRoot, "Click: select   Drag: move", 12, y, LEFT_W - 20, 16, 12, false, hint);
		MakeText(m_wRoot, "Alt + drag: change altitude", 12, y + 16, LEFT_W - 20, 16, 12, false, hint);
		MakeText(m_wRoot, "Drop a unit on a vehicle: sit inside", 12, y + 32, LEFT_W - 20, 16, 12, false, hint);
		MakeText(m_wRoot, "Orange handle: rotate (Shift: 15 deg)", 12, y + 48, LEFT_W - 20, 16, 12, false, hint);
		MakeText(m_wRoot, "Shift+click or MULTI: multi-select", 12, y + 64, LEFT_W - 20, 16, 12, false, hint);
		MakeText(m_wRoot, "Right click: menu (in this list: go there)   Del: delete", 12, y + 80, LEFT_W - 20, 16, 12, false, hint);
		MakeText(m_wRoot, "Ctrl+Z / Ctrl+Y: undo / redo   F: go to", 12, y + 96, LEFT_W - 20, 16, 12, false, hint);
	}

	//------------------------------------------------------------------------------------------------
	// What the selected object is linked to: a click goes there, the two buttons walk through all of them.
	protected void BuildLinks(float y)
	{
		int visible = 5;
		int count = m_aLinks.Count();
		m_iLinkScroll = Math.ClampInt(m_iLinkScroll, 0, Math.Max(0, count - visible));

		MakeText(m_wRoot, string.Format("LINKED TO (%1)", count), 12, y, 150, 24, 13, false, new Color(1, 0.7, 0.25, 1));
		MakeText(m_wRoot, "Tab", LEFT_W - 150, y, 50, 24, 12, true, new Color(0.6, 0.6, 0.6, 1));
		MakeButton(m_wRoot, "edn_lk_prev", "<", LEFT_W - 92, y, 40, 22, 14);
		MakeButton(m_wRoot, "edn_lk_next", ">", LEFT_W - 48, y, 40, 22, 14);

		for (int i = 0; i < visible && m_iLinkScroll + i < count; i++)
		{
			EDN_LinkEnd end = m_aLinks[m_iLinkScroll + i];
			string text = string.Format("%1  %2  %3", end.m_sHow, end.m_iId, EDN_Scenario.NameOf(EDN_Scenario.Find(end.m_iId)));
			MakeButton(m_wRoot, "edn_lk_go_" + end.m_iId, text, 8, y + 26 + i * 24, LEFT_W - 28, 22, 13, true);
		}
		if (count <= visible)
			return;

		// Only shows the place: the mouse wheel moves these lines.
		float size = Math.Max(16, 118.0 * visible / count);
		MakeBlock(m_wRoot, LEFT_W - 16, y + 26, BAR_W, 118, new Color(0.08, 0.08, 0.08, 1));
		MakeBlock(m_wRoot, LEFT_W - 15, y + 26 + (118 - size) * m_iLinkScroll / (count - visible), BAR_W - 2, size, new Color(0.45, 0.45, 0.45, 1));
	}

	//------------------------------------------------------------------------------------------------
	protected void AddItemRow(EDN_Item item, int indent)
	{
		EDN_Row row = new EDN_Row();
		row.m_sName = "edn_sel_" + item.m_iId;
		row.m_iIndent = indent;

		string text = string.Format("%1  %2", item.m_iId, EDN_Scenario.NameOf(item));
		if (item.m_bDead)
			text = text + "  (dead)";
		if (item.m_bLocked)
			text = text + "  (locked)";
		if (item.m_iVehicle > 0)
			text = text + string.Format("  (in %1)", item.m_iVehicle);
		if (item.m_bMissing)
			text = text + "  (mod not loaded)";
		if (item.m_iCat == EDN_ECat.MARKER)
			text = text + "  \"" + EDN_Markers.Caption(item) + "\"";
		if (item.m_iCat == EDN_ECat.SYSTEM && !item.m_sText.IsEmpty())
			text = text + "  \"" + item.m_sText + "\"";
		if (item.m_bOff && EDN_Lang.IsSpanish())
			text = text + "  (apagado al empezar)";
		else if (item.m_bOff)
			text = text + "  (off at the start)";
		if (item.m_iCat == EDN_ECat.WAYPOINT)
		{
			if (item.m_iLink != 0)
				text = text + "  -> " + item.m_iLink;
			else
				text = text + "  (not linked)";

			for (int t = 0; t < EDN_Scenario.Count(); t++)
			{
				EDN_Item gate = EDN_Scenario.Get(t);
				if (gate.m_iCat == EDN_ECat.TRIGGER && gate.m_iEffect == EDN_Triggers.EFFECT_RELEASE && gate.m_iLink == item.m_iId)
					text = text + string.Format("  [locked by %1]", gate.m_iId);
			}
		}
		row.m_sText = text;
		m_aRows.Insert(row);
	}

	//------------------------------------------------------------------------------------------------
	// Case-insensitive "contains" (every word of the search must appear).
	protected static bool MatchesSearch(string text, string search)
	{
		if (search.IsEmpty())
			return true;

		string haystack = text;
		haystack.ToLower();
		string needle = search;
		needle.ToLower();
		needle.Trim();

		array<string> words = {};
		needle.Split(" ", words, true);
		foreach (string word : words)
		{
			if (haystack.IndexOf(word) < 0)
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Flattens the entity tree into rows so the list can be scrolled.
	protected void BuildRows()
	{
		m_aRows.Clear();
		bool searching = !m_sLeftSearch.IsEmpty();
		for (int sec = 0; sec < 11; sec++)
		{
			array<EDN_Item> items = {};
			for (int i = 0; i < EDN_Scenario.Count(); i++)
			{
				EDN_Item candidate = EDN_Scenario.Get(i);
				if (EDN_View.InList(candidate) && EDN_Scenario.SectionOf(candidate) == sec && MatchesSearch(string.Format("%1 %2 %3 %4 %5", candidate.m_iId, candidate.m_sLabel, candidate.m_sText, EDN_Scenario.SectionName(sec), EDN_Scenario.NameOf(candidate)), m_sLeftSearch))
					items.Insert(candidate);
			}
			if (items.IsEmpty())
				continue;

			bool secClosed = m_aSecCollapsed[sec] && !searching;
			string mark = "[-] ";
			if (secClosed)
				mark = "[+] ";

			EDN_Row head = new EDN_Row();
			head.m_sName = "edn_sec_" + sec;
			head.m_sText = string.Format("%1%2 (%3)", mark, EDN_Scenario.SectionName(sec), items.Count());
			m_aRows.Insert(head);
			if (secClosed)
				continue;

			array<int> done = {};
			foreach (EDN_Item first : items)
			{
				if (first.m_iGroup <= 0 || done.Find(first.m_iGroup) >= 0)
					continue;

				done.Insert(first.m_iGroup);
				array<EDN_Item> members = {};
				foreach (EDN_Item other : items)
				{
					if (other.m_iGroup == first.m_iGroup)
						members.Insert(other);
				}

				bool collapsed = m_aGroupCollapsed.Find(first.m_iGroup) >= 0 && !searching;
				EDN_Row groupRow = new EDN_Row();
				groupRow.m_sName = "edn_gc_" + first.m_iGroup;
				groupRow.m_sName2 = "edn_gs_" + first.m_iGroup;
				groupRow.m_sText = "[-]";
				if (collapsed)
					groupRow.m_sText = "[+]";
				groupRow.m_sText2 = string.Format("GROUP %1 (%2)", first.m_iGroup, members.Count());
				groupRow.m_iIndent = 1;
				m_aRows.Insert(groupRow);

				if (collapsed)
					continue;

				foreach (EDN_Item member : members)
				{
					AddItemRow(member, 2);
				}
			}

			foreach (EDN_Item loose : items)
			{
				if (loose.m_iGroup <= 0)
					AddItemRow(loose, 1);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void AddPal(int index, int level, string note)
	{
		EDN_PalRow row = new EDN_PalRow();
		row.m_iPal = index;
		row.m_iLevel = level;
		row.m_sText = EDN_Palette.Shown(index);
		row.m_sNote = note;
		if (EDN_Favourites.Is(index))
			row.m_sText = "* " + row.m_sText;
		// It is translated already.
		if (EDN_Palette.GetCat(index) <= EDN_ECat.OBJECT)
			row.m_sText = EDN_Lang.RAW + row.m_sText;
		m_aPalRows.Insert(row);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddHead(string text, string key, int level)
	{
		EDN_PalRow row = new EDN_PalRow();
		row.m_sText = text;
		row.m_sKey = key;
		row.m_iLevel = level;
		if (key.IsEmpty())
			row.m_sName = "edn_sec_none";
		m_aPalRows.Insert(row);
	}

	//------------------------------------------------------------------------------------------------
	protected string SideTag(int index)
	{
		string label;
		string prefab;
		int cat;
		int side;
		EDN_Palette.Get(index, label, prefab, cat, side);
		if (cat != EDN_ECat.UNIT && cat != EDN_ECat.GROUP)
			return string.Empty;

		array<string> names = {"BLUFOR", "OPFOR", "INDFOR", "CIV"};
		if (side < 0 || side > 3)
			return "?";
		return names[side];
	}

	//------------------------------------------------------------------------------------------------
	// Where a found entry comes from: side, sub-section and mod.
	protected string NoteOf(int index)
	{
		string note = SideTag(index);
		string group = EDN_Palette.GetGroup(index);
		if (!group.IsEmpty())
		{
			if (!note.IsEmpty())
				note += ", ";
			note += EDN_Words.Name(group);
		}
		if (EDN_Palette.GetSource(index) != EDN_Palette.VANILLA && m_sSource.IsEmpty())
		{
			if (!note.IsEmpty())
				note += ", ";
			note += EDN_Palette.GetSource(index);
		}
		return note;
	}

	//------------------------------------------------------------------------------------------------
	// Search: first what matches in the open tab, then everything else that matches.
	protected void BuildPalSearch()
	{
		const int limit = 250;
		BuildSquadRows(m_sRightSearch);
		array<int> here = {};
		int total = EDN_Palette.Search(m_sRightSearch, m_iTab, -1, m_sSource, limit, here);
		if (total > 0)
		{
			AddHead(string.Format("%1 (%2)", EDN_Palette.TabName(m_iTab), total), string.Empty, 0);
			foreach (int index : here)
			{
				AddPal(index, 0, NoteOf(index));
			}
			if (total > here.Count())
				AddHead(string.Format("... %1 more: add another word", total - here.Count()), string.Empty, 0);
		}

		for (int cat = 0; cat < 9; cat++)
		{
			if (cat == m_iTab)
				continue;

			array<int> found = {};
			int count = EDN_Palette.Search(m_sRightSearch, cat, -1, m_sSource, 60, found);
			if (count == 0)
				continue;

			AddHead(string.Format("%1 (%2)", EDN_Palette.TabName(cat), count), string.Empty, 0);
			foreach (int other : found)
			{
				AddPal(other, 0, NoteOf(other));
			}
			if (count > found.Count())
				AddHead(string.Format("... %1 more: open that tab", count - found.Count()), string.Empty, 0);
		}
	}

	//------------------------------------------------------------------------------------------------
	// The groups of the mission maker, of every side. search: only the ones that match, and nothing when none does.
	protected void BuildSquadRows(string search)
	{
		array<ref EDN_PalRow> rows = {};
		array<string> sides = {"BLUFOR", "OPFOR", "INDFOR", "CIV", "?"};
		for (int i = 0; i < EDN_Squads.Count(); i++)
		{
			EDN_Squad squad = EDN_Squads.Get(i);
			if (!search.IsEmpty() && !MatchesSearch(squad.m_sName, search))
				continue;

			EDN_PalRow row = new EDN_PalRow();
			row.m_sName = "edn_mysq_" + squad.m_iId;
			row.m_sText = EDN_Lang.RAW + squad.m_sName;
			row.m_sNote = string.Format("%1 (%2)", sides[Math.ClampInt(EDN_Squads.SideOf(squad), 0, 4)], squad.m_aMembers.Count());
			row.m_iLevel = 1;
			rows.Insert(row);
		}
		if (!search.IsEmpty() && rows.IsEmpty())
			return;

		string key = "S|own groups";
		bool open = m_aSrcClosed.Find(key) < 0 || !search.IsEmpty();
		if (!search.IsEmpty())
			key = string.Empty;
		string mark;
		if (!key.IsEmpty())
			mark = Mark(open);
		AddHead(EDN_Lang.RAW + mark + EDN_Lang.Tr(Say("MY GROUPS", "MIS GRUPOS")) + " (" + rows.Count() + ")", key, 0);
		if (!open)
			return;

		foreach (EDN_PalRow entry : rows)
		{
			m_aPalRows.Insert(entry);
		}
		if (rows.IsEmpty())
		{
			EDN_PalRow make = new EDN_PalRow();
			make.m_sName = "edn_mysqnew";
			make.m_sText = Say("Make a group...", "Crear un grupo...");
			make.m_iLevel = 1;
			m_aPalRows.Insert(make);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildSourceRows()
	{
		array<string> sources = {};
		EDN_Palette.GetSources(sources);
		for (int i = 0; i <= sources.Count(); i++)
		{
			string name = "ALL MODS";
			string source;
			if (i > 0)
			{
				source = sources[i - 1];
				name = source;
			}

			EDN_PalRow row = new EDN_PalRow();
			row.m_sName = "edn_src_" + i;
			row.m_sText = name;
			row.m_sNote = EDN_Palette.CountOf(source).ToString();
			m_aPalRows.Insert(row);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static string Mark(bool open)
	{
		if (open)
			return "[-] ";
		return "[+] ";
	}

	//------------------------------------------------------------------------------------------------
	// Flattens the CREATE list into rows: source (Vanilla / mod) > section > sub-section > prefab.
	protected void BuildPalRows()
	{
		m_aPalRows.Clear();
		if (m_bPickSource)
		{
			BuildSourceRows();
			return;
		}

		if (m_iView > 0)
		{
			array<int> chosen = {};
			EDN_Favourites.GetList(m_iView == 2, chosen);
			foreach (int entry : chosen)
			{
				if (MatchesSearch(EDN_Palette.GetLabel(entry) + " " + EDN_Palette.Shown(entry), m_sRightSearch))
					AddPal(entry, 0, EDN_Palette.TabName(EDN_Palette.GetCat(entry)) + " " + SideTag(entry));
			}
			return;
		}

		if (!m_sRightSearch.IsEmpty())
		{
			BuildPalSearch();
			return;
		}

		if (m_iTab == EDN_ECat.GROUP)
			BuildSquadRows(string.Empty);

		array<ref EDN_PalSource> tree = EDN_Palette.GetTree(m_iTab, m_iSide);
		foreach (EDN_PalSource source : tree)
		{
			if (!m_sSource.IsEmpty() && source.m_sName != m_sSource)
				continue;

			string srcKey = string.Format("S|%1|%2|%3", m_iTab, m_iSide, source.m_sName);
			bool srcOpen = m_aSrcClosed.Find(srcKey) < 0;
			string srcTitle = source.m_sName;
			srcTitle.ToUpper();
			AddHead(string.Format("%1%2 (%3)", Mark(srcOpen), srcTitle, source.m_iTotal), srcKey, 0);
			if (!srcOpen)
				continue;

			string lastTop;
			bool topOpen = true;
			foreach (EDN_PalGroup group : source.m_aGroups)
			{
				// Entries without a sub-section are right below the source.
				if (group.m_sName.IsEmpty())
				{
					foreach (int direct : group.m_aItems)
					{
						AddPal(direct, 1, string.Empty);
					}
					continue;
				}

				// "Props: Military - Sandbags": Props is a section of its own.
				string shown = group.m_sName;
				int level = 1;
				int colon = shown.IndexOf(": ");
				if (colon > 0)
				{
					string top = shown.Substring(0, colon);
					shown = shown.Substring(colon + 2, shown.Length() - colon - 2);
					level = 2;
					if (top != lastTop)
					{
						lastTop = top;
						int topTotal = 0;
						foreach (EDN_PalGroup sibling : source.m_aGroups)
						{
							if (sibling.m_sName.StartsWith(top + ": "))
								topTotal += sibling.m_aItems.Count();
						}
						string topKey = string.Format("G|%1|%2|%3|%4", m_iTab, m_iSide, source.m_sName, top);
						topOpen = m_aGrpOpen.Find(topKey) >= 0;
						AddHead(string.Format("%1%2 (%3)", Mark(topOpen), EDN_Words.Name(top), topTotal), topKey, 1);
					}
					if (!topOpen)
						continue;
				}

				string groupKey = string.Format("G|%1|%2|%3|%4", m_iTab, m_iSide, source.m_sName, group.m_sName);
				bool open = m_aGrpOpen.Find(groupKey) >= 0;
				AddHead(string.Format("%1%2 (%3)", Mark(open), EDN_Words.Name(shown), group.m_aItems.Count()), groupKey, level);
				if (!open)
					continue;

				foreach (int index : group.m_aItems)
				{
					AddPal(index, level + 1, string.Empty);
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void FillRightRows()
	{
		ClearChildren(m_wPalList);
		m_iHover = -1;
		m_iRightScroll = Math.ClampInt(m_iRightScroll, 0, Math.Max(0, m_aPalRows.Count() - m_iRightVisible));
		MakeBar(m_wPalList, "edn_rbar", RIGHT_W - BAR_W - 2, m_fRightListH, m_iRightScroll, m_iRightVisible, m_aPalRows.Count());

		for (int r = 0; r < m_iRightVisible; r++)
		{
			int index = m_iRightScroll + r;
			if (index >= m_aPalRows.Count())
				break;

			EDN_PalRow palRow = m_aPalRows[index];
			string palName = "edn_ph_" + index;
			if (palRow.m_iPal >= 0)
				palName = "edn_pal_" + palRow.m_iPal;
			else if (!palRow.m_sName.IsEmpty())
				palName = palRow.m_sName;

			float indent = 8 + palRow.m_iLevel * 12;
			float w = RIGHT_W - 8 - BAR_W - indent;
			float y = r * ROW_H;
			if (palRow.m_sNote.IsEmpty())
			{
				MakeButton(m_wPalList, palName, palRow.m_sText, indent, y, w, ROW_H - 2, 14, true);
				continue;
			}

			// The name gets the room it needs, up to two thirds; the note is cut to the rest.
			Widget frame = MakeButton(m_wPalList, palName, string.Empty, indent, y, w, ROW_H - 2, 14, true);
			TextWidget text = MakeText(frame, palRow.m_sText, 8, 0, w - 16, ROW_H - 2, 14, false, new Color(1, 1, 1, 1));
			float textW;
			float textH;
			text.GetTextSize(textW, textH);
			textW = Math.Min(GetGame().GetWorkspace().DPIUnscale(textW) + 4, (w - 16) * 0.68);
			if (textW < 10)
				textW = (w - 16) * 0.6;
			FrameSlot.SetSize(text, textW, ROW_H - 2);
			text.ElideText(1, textW);
			MakeText(frame, palRow.m_sNote, 8 + textW + 8, 0, w - 16 - textW - 8, ROW_H - 2, 12, true, new Color(0.62, 0.68, 0.75, 1));
		}

		if (m_aPalRows.IsEmpty())
		{
			string empty = "Nothing in this category.";
			if (m_iView == 1)
				empty = "No favourites yet. Pick an entry and press ADD TO FAVOURITES.";
			else if (m_iView == 2)
				empty = "Nothing placed yet.";
			if (!m_sRightSearch.IsEmpty())
				empty = "No entry matches the search.";
			MakeNote(m_wPalList, empty, 12, 6, RIGHT_W - 34, 40, 13, false, new Color(0.65, 0.65, 0.65, 1));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected string CatalogText()
	{
		if (EDN_Catalog.IsBusy())
			return EDN_Lang.Tr(string.Format("Reading mods... %1 %%", EDN_Catalog.Percent()));
		return EDN_Lang.Tr(string.Format("%1 entries", EDN_Palette.Count()));
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildRight()
	{
		float rx = m_fW - RIGHT_W;
		float panelH = m_fH - TOP_H - BOTTOM_H;
		m_fPreviewH = Math.Clamp(panelH * 0.32, 230, 330);
		MakeBlock(m_wRoot, rx, TOP_H, RIGHT_W, panelH, new Color(0.14, 0.14, 0.14, 0.90));
		MakeBlock(m_wRoot, rx, TOP_H, RIGHT_W, 30, new Color(0.20, 0.20, 0.20, 0.98));
		MakeText(m_wRoot, "CREATE", rx + 12, TOP_H, 120, 30, 15, false, new Color(1, 1, 1, 1));
		m_wCatalog = MakeText(m_wRoot, CatalogText(), rx + RIGHT_W - 232, TOP_H, 220, 30, 12, true, new Color(0.65, 0.65, 0.65, 1));

		float tw = (RIGHT_W - 16 - 8) / 3;
		for (int t = 0; t < 9; t++)
		{
			int row = t / 3;
			int col = t - row * 3;
			float tx = rx + 8 + col * (tw + 4);
			float ty = TOP_H + 34 + row * 28;
			MakeButton(m_wRoot, "edn_tab_" + t, EDN_Palette.TabName(t), tx, ty, tw, 24, 13);
		}

		float y = TOP_H + 34 + 84 + 4;
		bool sides = m_iTab == EDN_ECat.UNIT || m_iTab == EDN_ECat.GROUP;
		if (sides)
		{
			float sw = (RIGHT_W - 16 - 12) / 4;
			array<string> names = {"BLUFOR", "OPFOR", "INDFOR", "CIV"};
			for (int s = 0; s < 4; s++)
			{
				MakeButton(m_wRoot, "edn_side_" + s, names[s], rx + 8 + s * (sw + 4), y, sw, 24, 12);
			}
			y += 30;
		}

		m_wRightEdit = MakeSearch(rx + 8, y, RIGHT_W - 16, m_sRightSearch, "edn_ed_right", "edn_rclr", "Search every category and mod");
		if (m_wRightEdit && m_bRightWrite)
			m_wRightEdit.ActivateWriteMode(true);
		m_bRightWrite = false;
		y += 36;

		string sourceText = "MOD: ALL";
		if (!m_sSource.IsEmpty())
			sourceText = "MOD: " + m_sSource;
		float fw = (RIGHT_W - 16 - 12) * 0.2;
		MakeButton(m_wRoot, "edn_source", sourceText, rx + 8, y, RIGHT_W - 16 - 12 - fw * 3, 24, 12);
		array<string> views = {"LIST", "FAVOUR.", "RECENT"};
		for (int v = 0; v < 3; v++)
		{
			MakeButton(m_wRoot, "edn_shw_" + v, views[v], rx + RIGHT_W - 8 - (3 - v) * fw - (2 - v) * 4, y, fw, 24, 12);
		}
		y += 28;

		if (m_iTab == EDN_ECat.SYSTEM && m_sRightSearch.IsEmpty() && m_iView == 0 && !m_bPickSource)
			y = BuildSky(rx + 8, y + 4, RIGHT_W - 16);

		float listY = y + 2;
		float listH = m_fH - BOTTOM_H - m_fPreviewH - listY;
		m_iRightVisible = Math.Floor(listH / ROW_H);
		m_fRightListY = listY;
		m_fRightListH = listH;

		Widget wheel = GetGame().GetWorkspace().CreateWidget(WidgetType.ButtonWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND, new Color(1, 1, 1, 0), 4, m_wRoot);
		wheel.SetName("edn_rwheel");
		FrameSlot.SetPos(wheel, rx, listY);
		FrameSlot.SetSize(wheel, RIGHT_W, listH);
		wheel.AddHandler(this);

		m_wPalList = GetGame().GetWorkspace().CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 5, m_wRoot);
		FrameSlot.SetPos(m_wPalList, rx, listY);
		FrameSlot.SetSize(m_wPalList, RIGHT_W, listH);

		BuildPalRows();
		FillRightRows();
		BuildPreview(rx, m_fH - BOTTOM_H - m_fPreviewH);
	}

	//------------------------------------------------------------------------------------------------
	// Text in the two languages. Short words like DAY do not go through the table: they would change other texts too.
	protected static string Say(string english, string spanish)
	{
		return EDN_Lang.Say(english, spanish);
	}

	//------------------------------------------------------------------------------------------------
	// SYSTEMS tab: the hour of the mission. Returns where the list begins.
	protected float BuildSky(float x, float y, float w)
	{
		MakeBlock(m_wRoot, x, y, w, 200, new Color(0.17, 0.20, 0.25, 0.98));
		string hour = Say("AS THE MAP", "LA DEL MAPA");
		if (EDN_Sky.IsSet())
			hour = EDN_Lang.RAW + EDN_Sky.Text();
		MakeText(m_wRoot, Say("HOUR OF THE MISSION", "HORA DE LA PARTIDA"), x + 8, y + 2, 190, 26, 13, false, new Color(0.8, 0.8, 0.8, 1));
		MakeText(m_wRoot, hour, x + w - 128, y + 2, 120, 26, 15, true, new Color(1, 0.75, 0.3, 1));

		array<string> names = {Say("MAP", "MAPA"), Say("DAWN", "ALBA"), Say("DAY", "DÍA"), Say("DUSK", "OCASO"), Say("NIGHT", "NOCHE")};
		float bw = (w - 8 - 16) / 5;
		foreach (int i, string label : names)
		{
			MakeButton(m_wRoot, "edn_sky_" + i, label, x + 4 + i * (bw + 4), y + 30, bw, 25, 12);
		}

		array<string> steps = {"-1 h", "-15 min", "+15 min", "+1 h"};
		float sw = (w - 8 - 12) / 4;
		foreach (int s, string step : steps)
		{
			MakeButton(m_wRoot, "edn_skym_" + s, EDN_Lang.RAW + step, x + 4 + s * (sw + 4), y + 58, sw, 25, 12);
		}

		string runs = Say("CLOCK RUNS: NO", "PASA EL TIEMPO: NO");
		if (EDN_Sky.Runs())
			runs = Say("CLOCK RUNS: YES", "PASA EL TIEMPO: SÍ");
		MakeButton(m_wRoot, "edn_skyr", runs, x + 4, y + 86, w - 8, 25, 12);
		MakeButton(m_wRoot, "edn_skyv", Say("SPEED OF TIME", "VELOCIDAD DEL TIEMPO") + string.Format(": x%1", EDN_Sky.Speed()), x + 4, y + 114, w - 8, 25, 12);
		string keep = Say("AFTER DYING: EQUIPMENT OF THE SPAWN POINT", "AL MORIR: EQUIPO DEL PUNTO DE APARICIÓN");
		if (EDN_Rules.s_bKeepKit)
			keep = Say("AFTER DYING: LAST EQUIPMENT FROM A BOX", "AL MORIR: ÚLTIMO EQUIPO DE UNA CAJA");
		MakeButton(m_wRoot, "edn_skyk", keep, x + 4, y + 142, w - 8, 25, 11);
		MakeButton(m_wRoot, "edn_skyd", Say("DIFFICULTY", "DIFICULTAD") + ": " + EDN_Lang.Tr(EDN_Skill.Name(EDN_Rules.s_iSkill)), x + 4, y + 170, w - 8, 25, 12);
		return y + 204;
	}

	//------------------------------------------------------------------------------------------------
	protected bool OnSkyClick(string name)
	{
		if (name == "edn_skyd")
		{
			EDN_Rules.s_iSkill++;
			if (EDN_Rules.s_iSkill > EDN_Skill.EXPERT)
				EDN_Rules.s_iSkill = EDN_Skill.EASY;
			EDN_Interact.SetStatus(EDN_Skill.About(EDN_Rules.s_iSkill) + " " + EDN_Lang.Tr(Say("For all the soldiers of the computer, yours too. Right-click a unit to give it another one.", "Para todos los soldados de la IA, también los aliados. Clic derecho en una unidad para darle otra.")));
			EDN_Interact.MarkDirty();
			return true;
		}
		if (name == "edn_skyk")
		{
			EDN_Rules.s_bKeepKit = !EDN_Rules.s_bKeepKit;
			if (EDN_Rules.s_bKeepKit)
				EDN_Interact.SetStatus(Say("Who took equipment from a box appears with it again, complete.", "Quien cogió equipo de una caja reaparece con él, completo."));
			else
				EDN_Interact.SetStatus(Say("Everybody appears again with the equipment of the spawn point.", "Todos reaparecen con el equipo del punto de aparición."));
			EDN_Interact.MarkDirty();
			return true;
		}

		if (Is(name, "edn_sky_"))
		{
			int part = Num(name, "edn_sky_");
			if (part == 0)
				EDN_Sky.Clear();
			else if (part == 1)
				EDN_Sky.Set(EDN_Sky.Dawn());
			else if (part == 2)
				EDN_Sky.Set(12 * 60);
			else if (part == 3)
				EDN_Sky.Set(EDN_Sky.Dusk());
			else
				EDN_Sky.Set(0);
		}
		else if (Is(name, "edn_skym_"))
		{
			array<int> minutes = {-60, -15, 15, 60};
			EDN_Sky.Move(minutes[Num(name, "edn_skym_")]);
		}
		else if (name == "edn_skyv")
		{
			if (!EDN_Sky.IsSet())
				EDN_Sky.Move(0);
			EDN_Sky.SetSpeed(EDN_Sky.NextSpeed(EDN_Sky.Speed()));
		}
		else
		{
			// It only means something with an hour of its own.
			if (!EDN_Sky.IsSet())
				EDN_Sky.Move(0);
			EDN_Sky.ToggleRuns();
		}

		if (EDN_Sky.IsSet())
			EDN_Interact.SetStatus(Say("Hour of the mission: ", "Hora de la partida: ") + EDN_Sky.Text() + ".");
		else
			EDN_Interact.SetStatus(Say("The mission has the hour of the map.", "La partida tiene la hora del mapa."));
		EDN_Interact.MarkDirty();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Picture and data of the entry under the mouse, or of the one that is being placed.
	protected void BuildPreview(float x, float y)
	{
		MakeBlock(m_wRoot, x, y, RIGHT_W, m_fPreviewH, new Color(0.17, 0.17, 0.17, 0.98));
		float picture = m_fPreviewH - 108;
		MakeBlock(m_wRoot, x + 8, y + 6, RIGHT_W - 16, picture, new Color(0.07, 0.08, 0.09, 1));
		EDN_Preview.Attach(m_wRoot, x + 8, y + 6, RIGHT_W - 16, picture);
		m_wInfoNone = MakeText(m_wRoot, "Point at an entry to see it here", x + 16, y + 6, RIGHT_W - 32, picture, 13, false, new Color(0.55, 0.55, 0.55, 1));
		m_wInfoNone.SetFlags(WidgetFlags.CENTER);

		float ty = y + 10 + picture;
		m_wInfoName = MakeText(m_wRoot, string.Empty, x + 12, ty, RIGHT_W - 24, 22, 15, false, new Color(1, 1, 1, 1));
		m_wInfoFrom = MakeText(m_wRoot, string.Empty, x + 12, ty + 21, RIGHT_W - 24, 18, 12, false, new Color(0.62, 0.75, 0.9, 1));
		m_wInfoFile = MakeText(m_wRoot, string.Empty, x + 12, ty + 38, RIGHT_W - 24, 18, 11, false, new Color(0.6, 0.6, 0.6, 1));

		float half = (RIGHT_W - 20) * 0.5;
		string favourite = "ADD TO FAVOURITES";
		if (m_iShown >= 0 && EDN_Favourites.Is(m_iShown))
			favourite = "REMOVE FAVOURITE";
		MakeButton(m_wRoot, "edn_fav", favourite, x + 8, y + m_fPreviewH - 34, half, 28, 13);
		MakeButton(m_wRoot, "edn_none", "NO TOOL", x + 12 + half, y + m_fPreviewH - 34, half, 28, 13);

		int shown = m_iShown;
		m_iShown = -1;
		if (EDN_Interact.s_iArmed >= 0)
			shown = EDN_Interact.s_iArmed;
		if (shown >= 0)
			ShowEntry(shown);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetInfo(TextWidget widget, string text)
	{
		if (!widget)
			return;
		widget.SetText(text);
		widget.ElideText(1, RIGHT_W - 24);
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowEntry(int index)
	{
		if (index == m_iShown || index < 0 || index >= EDN_Palette.Count())
			return;

		m_iShown = index;
		int cat = EDN_Palette.GetCat(index);
		string prefab = EDN_Palette.GetPrefab(index);
		string title = EDN_Lang.Tr(EDN_Palette.Shown(index));
		string from = EDN_Palette.GetSource(index);
		string note = SideTag(index);
		if (!note.IsEmpty())
			from += "  |  " + note;
		if (!EDN_Palette.GetGroup(index).IsEmpty())
			from += "  |  " + EDN_Words.Name(EDN_Palette.GetGroup(index));

		bool drawn = false;
		if (cat <= EDN_ECat.OBJECT)
		{
			string nice = EDN_Catalog.NiceName(prefab);
			if (!nice.IsEmpty() && nice != title)
				title = nice + "  (" + title + ")";
			if (cat == EDN_ECat.GROUP)
			{
				array<ResourceName> members = {};
				EDN_Preview.GroupMembers(EDN_Scenario.Resolve(prefab), members);
				from += "  |  " + EDN_Lang.Tr(string.Format("%1 soldiers", members.Count()));
			}
			drawn = EDN_Preview.Show(EDN_Scenario.Resolve(prefab), cat);
			SetInfo(m_wInfoFile, EDN_Palette.PathOf(prefab));
		}
		else
		{
			EDN_Preview.Show(string.Empty, cat);
			SetInfo(m_wInfoFile, string.Empty);
		}

		if (EDN_Interact.s_iArmed == index)
			title = EDN_Lang.Tr("Placing: ") + title;
		SetInfo(m_wInfoName, title);
		SetInfo(m_wInfoFrom, from);
		if (m_wInfoNone)
		{
			m_wInfoNone.SetVisible(!drawn);
			m_wInfoNone.SetText(EDN_Lang.Tr("No picture for this entry"));
		}
	}

	//------------------------------------------------------------------------------------------------
	// Every frame. The entry has to be under the mouse for a moment: loading a picture takes time.
	protected void UpdatePreview()
	{
		int now = System.GetTickCount();
		float slice = Math.Clamp((now - m_iPreviewTick) * 0.001, 0, 0.1);
		m_iPreviewTick = now;
		if (m_iHover >= 0 && now - m_iHoverTick > 90)
			ShowEntry(m_iHover);
		EDN_Preview.Update(slice);
	}

	//------------------------------------------------------------------------------------------------
	// Search box with a hint inside and a button that empties it.
	protected SCR_EditBoxComponent MakeSearch(float x, float y, float w, string value, string editName, string clearName, string hint)
	{
		SCR_EditBoxComponent edit = MakeEdit(m_wRoot, x, y, w - 34, 30, value, false, editName);
		if (edit)
			edit.SetPlaceholderText(EDN_Lang.Tr(hint));
		MakeButton(m_wRoot, clearName, "X", x + w - 30, y, 30, 30, 14);
		return edit;
	}

	//------------------------------------------------------------------------------------------------
	// The edit box of the game insists on its own height and would cover what is below.
	protected static void LimitHeight(Widget widget, float height)
	{
		SizeLayoutWidget sized = SizeLayoutWidget.Cast(widget);
		if (sized && sized.IsHeightOverride() && sized.GetHeightOverride() > height)
			sized.SetHeightOverride(height);

		Widget child = widget.GetChildren();
		while (child)
		{
			LimitHeight(child, height);
			child = child.GetSibling();
		}
	}


	//------------------------------------------------------------------------------------------------
	// Scroll bar at the right side of a list; nothing when everything fits.
	protected void MakeBar(Widget parent, string name, float x, float h, int scroll, int visible, int total)
	{
		if (total <= visible)
			return;

		MakePanel(parent, x, 0, BAR_W, h, new Color(0.08, 0.08, 0.08, 1));
		float size = Math.Max(24, h * visible / total);
		float at = (h - size) * scroll / (total - visible);
		MakePanel(parent, x + 1, at, BAR_W - 2, size, new Color(0.45, 0.45, 0.45, 1));
		Widget hit = GetGame().GetWorkspace().CreateWidget(WidgetType.ButtonWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND, new Color(1, 1, 1, 0), 6, parent);
		hit.SetName(name);
		FrameSlot.SetPos(hit, x - 2, 0);
		FrameSlot.SetSize(hit, BAR_W + 4, h);
		hit.AddHandler(this);
	}

	//------------------------------------------------------------------------------------------------
	// While the mouse button is held on a scroll bar, the list follows the mouse.
	protected void PollBars()
	{
		if (m_iBarDrag == 0)
			return;

		int mx;
		int my;
		WidgetManager.GetMousePos(mx, my);
		float ux = GetGame().GetWorkspace().DPIUnscale(mx);
		float uy = GetGame().GetWorkspace().DPIUnscale(my);
		if (Debug.KeyState(KeyCode.KC_ESCAPE) != 0 || (ux > LEFT_W + 60 && ux < m_fW - RIGHT_W - 60))
		{
			m_iBarDrag = 0;
			return;
		}

		if (m_iBarDrag == 1)
		{
			int left = BarScroll(uy - m_fLeftListY, m_fLeftListH, m_iLeftVisible, m_aRows.Count());
			if (left == m_iLeftScroll)
				return;
			m_iLeftScroll = left;
			FillLeftRows();
		}
		else
		{
			int right = BarScroll(uy - m_fRightListY, m_fRightListH, m_iRightVisible, m_aPalRows.Count());
			if (right == m_iRightScroll)
				return;
			m_iRightScroll = right;
			FillRightRows();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static int BarScroll(float y, float h, int visible, int total)
	{
		if (total <= visible)
			return 0;
		float size = Math.Max(24, h * visible / total);
		return Math.ClampInt(Math.Round((y - size * 0.5) / Math.Max(1, h - size) * (total - visible)), 0, total - visible);
	}

	//------------------------------------------------------------------------------------------------
	// The configured soldiers a spawn point offers.
	protected static string OfferText(EDN_Item item)
	{
		if (item.m_aOffer.IsEmpty())
			return Say("THE CHARACTER OF THE SPAWN POINT", "EL PERSONAJE DEL PUNTO");

		string text = EDN_Lang.RAW;
		foreach (int i, int id : item.m_aOffer)
		{
			EDN_Soldier soldier = EDN_Soldiers.Find(id);
			if (!soldier || i > 2)
				continue;
			if (i > 0)
				text += ", ";
			text += soldier.m_sName;
		}
		if (item.m_aOffer.Count() > 3)
			text += string.Format(" (+%1)", item.m_aOffer.Count() - 3);
		return text;
	}

	//------------------------------------------------------------------------------------------------
	// NEW removes the whole mission: it asks first.
	protected void BuildNew()
	{
		Widget host = MakeWindowHost("edn_nw_block", 0.45);
		float dw = 560;
		float dh = 190;
		float dx = (m_fW - dw) * 0.5;
		float dy = (m_fH - dh) * 0.5;
		Color white = new Color(1, 1, 1, 1);
		MakeBlock(host, dx, dy, dw, dh, new Color(0.14, 0.14, 0.14, 1));
		MakeBlock(host, dx, dy, dw, 36, new Color(0.20, 0.20, 0.20, 1));
		MakeText(host, Say("REMOVE THE WHOLE MISSION?", "¿BORRAR LA MISIÓN ENTERA?"), dx + 16, dy, dw - 32, 36, 18, false, white);
		MakeText(host, Say("Objects on the map: ", "Objetos en el mapa: ") + EDN_Scenario.Count().ToString(), dx + 16, dy + 52, dw - 32, 24, 15, false, white);
		MakeText(host, Say("What is not saved is lost, for all the editors.", "Lo que no esté guardado se pierde, para todos los editores."), dx + 16, dy + 80, dw - 32, 24, 15, false, new Color(1, 0.75, 0.3, 1));
		MakeButton(host, "edn_nw_save", "SAVE FIRST", dx + 16, dy + dh - 52, 168, 36, 15);
		MakeButton(host, "edn_nw_yes", Say("REMOVE IT", "BORRARLA"), dx + 196, dy + dh - 52, 168, 36, 15);
		MakeButton(host, "edn_nw_no", Say("CANCEL", "CANCELAR"), dx + 376, dy + dh - 52, 168, 36, 15);
	}

	//------------------------------------------------------------------------------------------------
	protected bool OnNewClick(string name)
	{
		if (name == "edn_nw_block")
			return true;

		m_bNew = false;
		if (name == "edn_nw_save")
		{
			OpenDialog();
		}
		else if (name == "edn_nw_yes")
		{
			EDN_Scenario.Clear();
			EDN_Interact.SetStatus("New scenario.");
		}
		EDN_Interact.MarkDirty();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// What does not fit together in the mission. It can be started all the same.
	protected void BuildCheck()
	{
		int count = EDN_Check.s_aIds.Count();
		int rows = Math.Min(count, 12);
		Widget host = MakeWindowHost("edn_ck_block", 0.45);
		float dw = 860;
		float dh = 136 + rows * 32;
		float dx = (m_fW - dw) * 0.5;
		float dy = (m_fH - dh) * 0.5;
		Color white = new Color(1, 1, 1, 1);
		MakeBlock(host, dx, dy, dw, dh, new Color(0.14, 0.14, 0.14, 1));
		MakeBlock(host, dx, dy, dw, 36, new Color(0.20, 0.20, 0.20, 1));
		MakeText(host, Say("BEFORE YOU START", "ANTES DE EMPEZAR"), dx + 16, dy, dw - 32, 36, 18, false, white);
		MakeText(host, Say("This will probably not work as you want. Click one to go there.", "Esto seguramente no funcionará como quieres. Pulsa uno para ir allí."), dx + 16, dy + 42, dw - 32, 24, 14, false, new Color(1, 0.75, 0.3, 1));
		for (int i = 0; i < rows; i++)
		{
			MakeButton(host, "edn_ck_go_" + EDN_Check.s_aIds[i], EDN_Check.s_aTexts[i], dx + 16, dy + 72 + i * 32, dw - 32, 29, 14, true);
		}
		if (count > rows)
			MakeText(host, EDN_Lang.RAW + string.Format("+%1", count - rows), dx + dw - 100, dy + dh - 46, 84, 30, 14, true, white);
		MakeButton(host, "edn_ck_start", Say("START ANYWAY", "EMPEZAR IGUALMENTE"), dx + 16, dy + dh - 50, 240, 36, 15);
		MakeButton(host, "edn_ck_back", Say("BACK TO THE EDITOR", "VOLVER AL EDITOR"), dx + 266, dy + dh - 50, 240, 36, 15);
	}

	//------------------------------------------------------------------------------------------------
	protected bool OnCheckClick(string name)
	{
		if (name == "edn_ck_block")
			return true;

		m_bCheck = false;
		EDN_Interact.MarkDirty();
		if (name == "edn_ck_start")
		{
			EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
			if (mode && !EDN_Scenario.IsPlaying())
			{
				string result = mode.StartSession();
				if (!result.IsEmpty())
					EDN_Interact.SetStatus(result);
			}
		}
		else if (Is(name, "edn_ck_go_"))
		{
			int id = Num(name, "edn_ck_go_");
			if (EDN_Scenario.Find(id))
			{
				EDN_Scenario.SelectOnly(id);
				EDN_Interact.FocusSelection();
				ShowInList();
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildLeave()
	{
		Widget host = MakeWindowHost("edn_lv_block", 0.45);
		float dw = 560;
		float dh = 190;
		float dx = (m_fW - dw) * 0.5;
		float dy = (m_fH - dh) * 0.5;
		Color white = new Color(1, 1, 1, 1);
		MakeBlock(host, dx, dy, dw, dh, new Color(0.14, 0.14, 0.14, 1));
		MakeBlock(host, dx, dy, dw, 36, new Color(0.20, 0.20, 0.20, 1));
		MakeText(host, "LEAVE THE GAME?", dx + 16, dy, dw - 32, 36, 18, false, white);
		MakeText(host, "What is not saved in a mission is lost.", dx + 16, dy + 52, dw - 32, 24, 15, false, white);
		if (EDN_Scenario.IsPlaying() && Replication.IsServer())
			MakeText(host, "The mission is running: it ends for all the players.", dx + 16, dy + 80, dw - 32, 24, 15, false, new Color(1, 0.75, 0.3, 1));
		MakeButton(host, "edn_lv_save", "SAVE FIRST", dx + 16, dy + dh - 52, 168, 36, 15);
		MakeButton(host, "edn_lv_yes", "LEAVE", dx + 196, dy + dh - 52, 168, 36, 15);
		MakeButton(host, "edn_lv_no", "STAY", dx + 376, dy + dh - 52, 168, 36, 15);
	}

	//------------------------------------------------------------------------------------------------
	protected bool OnLeaveClick(string name)
	{
		if (name == "edn_lv_block")
			return true;

		m_bLeave = false;
		if (name == "edn_lv_save")
		{
			OpenDialog();
		}
		else if (name == "edn_lv_yes")
		{
			Print("[EDEN] The editor leaves the game.", LogLevel.NORMAL);
			GameStateTransitions.RequestGameplayEndTransition();
		}
		EDN_Interact.MarkDirty();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Who edits the mission. The host of a game decides which players may; on a dedicated server the admins do.
	protected void BuildTeam()
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (!mode)
			return;

		bool host = Replication.IsServer();
		array<int> ids = {};
		array<string> names = {};
		if (host)
		{
			PlayerManager manager = GetGame().GetPlayerManager();
			array<int> players = {};
			manager.GetPlayers(players);
			m_iTeamPlayers = players.Count();
			foreach (int playerId : players)
			{
				if (mode.IsAdminPlayer(playerId))
					continue;
				ids.Insert(playerId);
				names.Insert(manager.GetPlayerName(playerId));
			}
		}
		else
		{
			for (int i = 0; i < EDN_Team.PeerCount(); i++)
			{
				ids.Insert(EDN_Team.GetPeer(i).m_iPlayer);
				names.Insert(EDN_Team.GetPeer(i).m_sName);
			}
		}

		Widget panel = MakeWindowHost("edn_tm_block", 0.45);
		int shown = Math.ClampInt(ids.Count(), 1, 12);
		float dw = 640;
		float dh = 170 + shown * 34;
		float dx = (m_fW - dw) * 0.5;
		float dy = (m_fH - dh) * 0.5;
		Color white = new Color(1, 1, 1, 1);
		MakeBlock(panel, dx, dy, dw, dh, new Color(0.14, 0.14, 0.14, 1));
		MakeBlock(panel, dx, dy, dw, 36, new Color(0.20, 0.20, 0.20, 1));
		MakeText(panel, "EDITORS", dx + 16, dy, dw - 32, 36, 18, false, white);
		string help = "The admins of the server edit the mission together.";
		if (host)
			help = "Choose which players may edit the mission with you.";
		MakeText(panel, help, dx + 16, dy + 46, dw - 32, 24, 15, false, white);
		MakeText(panel, "What somebody has selected cannot be changed by the others.", dx + 16, dy + 70, dw - 32, 24, 14, false, new Color(0.75, 0.75, 0.75, 1));

		float y = dy + 106;
		if (ids.IsEmpty())
			MakeText(panel, "Nobody else is here.", dx + 16, y, dw - 32, 28, 15, false, new Color(0.75, 0.75, 0.75, 1));
		for (int k = 0; k < ids.Count() && k < 12; k++)
		{
			int id = ids[k];
			EDN_Peer peer = null;
			for (int p = 0; p < EDN_Team.PeerCount(); p++)
			{
				if (EDN_Team.GetPeer(p).m_iPlayer == id)
					peer = EDN_Team.GetPeer(p);
			}

			string state = "ONLY PLAYS";
			if (peer && peer.m_bPlays)
				state = "EDITOR, IN THE GAME";
			else if (peer)
				state = "EDITING";
			MakeText(panel, EDN_Lang.RAW + names[k], dx + 16, y, 190, 28, 15, false, white);
			MakeText(panel, state, dx + 212, y, 160, 28, 14, false, new Color(0.75, 0.85, 1, 1));
			if (host)
			{
				string may = "CAN EDIT: NO";
				if (EDN_Team.IsAllowed(id))
					may = "CAN EDIT: YES";
				MakeButton(panel, "edn_tm_may_" + id.ToString(), may, dx + 376, y, 150, 28, 14);
			}
			if (peer && !peer.m_bPlays)
				MakeButton(panel, "edn_tm_go_" + id.ToString(), "GO TO", dx + 534, y, 90, 28, 14);
			y += 34;
		}
		MakeButton(panel, "edn_tm_close", "DONE", dx + dw - 136, dy + dh - 48, 120, 34, 15);
	}

	//------------------------------------------------------------------------------------------------
	protected bool OnTeamClick(string name)
	{
		if (name == "edn_tm_block")
			return true;

		if (Is(name, "edn_tm_may_"))
		{
			int playerId = Num(name, "edn_tm_may_");
			EDN_Team.Allow(playerId, !EDN_Team.IsAllowed(playerId));
		}
		else if (Is(name, "edn_tm_go_"))
		{
			int wanted = Num(name, "edn_tm_go_");
			EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
			for (int i = 0; i < EDN_Team.PeerCount(); i++)
			{
				if (mode && EDN_Team.GetPeer(i).m_iPlayer == wanted)
					mode.FocusCamera(EDN_Team.GetPeer(i).m_vCam, 14);
			}
			m_bTeam = false;
		}
		else
			m_bTeam = false;
		EDN_Interact.MarkDirty();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Players come and go while the window is open.
	protected void PollTeam()
	{
		if (m_bTeam && Replication.IsServer() && GetGame().GetPlayerManager().GetPlayerCount() != m_iTeamPlayers)
			EDN_Interact.MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	// Missions dialog: type a name + SAVE (asks before overwriting), or pick a saved mission to LOAD / DELETE.
	//------------------------------------------------------------------------------------------------
	protected void OpenDialog()
	{
		m_bDialog = true;
		m_bDlgFocus = true;
		m_iDlgScroll = 0;
		m_sDlgMsg = string.Empty;
		m_sDlgConfirm = string.Empty;
		m_sDlgSelected = EDN_Scenario.GetName();
		m_sDlgName = m_sDlgSelected;
		EDN_Interact.s_bMenu = false;

		if (m_sDlgName.IsEmpty())
		{
			array<string> existing = {};
			EDN_Scenario.GetNames(existing);
			int number = existing.Count() + 1;
			m_sDlgName = "Mission " + number;
			while (EDN_Scenario.Exists(m_sDlgName))
			{
				number++;
				m_sDlgName = "Mission " + number;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildDialog()
	{
		WorkspaceWidget ws = GetGame().GetWorkspace();
		m_wDlgEdit = null;

		// Dimmed backdrop + full-screen click blocker (the viewport and the panels stay untouched).
		Widget back = ws.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 10, m_wRoot);
		FrameSlot.SetPos(back, 0, 0);
		FrameSlot.SetSize(back, m_fW, m_fH);
		MakePanel(back, 0, 0, m_fW, m_fH, new Color(0, 0, 0, 0.6));
		Widget blocker = ws.CreateWidget(WidgetType.ButtonWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND, new Color(1, 1, 1, 0), 1, back);
		blocker.SetName("edn_dlg_block");
		FrameSlot.SetPos(blocker, 0, 0);
		FrameSlot.SetSize(blocker, m_fW, m_fH);
		blocker.AddHandler(this);

		Widget host = ws.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 11, m_wRoot);
		FrameSlot.SetPos(host, 0, 0);
		FrameSlot.SetSize(host, m_fW, m_fH);

		float dw = 560;
		float dh = 600;
		float dx = (m_fW - dw) * 0.5;
		float dy = (m_fH - dh) * 0.5;
		MakeBlock(host, dx, dy, dw, dh, new Color(0.14, 0.14, 0.14, 1));
		MakeBlock(host, dx, dy, dw, 36, new Color(0.20, 0.20, 0.20, 1));
		MakeText(host, "MISSIONS", dx + 16, dy, 300, 36, 18, false, new Color(1, 1, 1, 1));

		// Name field
		MakeText(host, "Name", dx + 16, dy + 46, 60, 32, 14, false, new Color(0.8, 0.8, 0.8, 1));
		MakeBlock(host, dx + 76, dy + 46, dw - 92, 32, new Color(0.04, 0.04, 0.04, 1));

		// The game's own edit box (a raw EditBoxWidget draws no text without a style).
		Widget field;
		array<string> layouts = {
			"{0022F0B45ADBC5AC}UI/layouts/WidgetLibrary/EditBox/WLib_EditBox.layout"
		};
		foreach (string layout : layouts)
		{
			field = ws.CreateWidgets(layout, host);
			if (field)
			{
				Print("[EDEN] UI: edit box layout loaded: " + layout, LogLevel.NORMAL);
				break;
			}
		}

		if (field)
		{
			FrameSlot.SetPos(field, dx + 76, dy + 46);
			FrameSlot.SetSize(field, dw - 92, 32);
			LimitHeight(field, 32);
			m_wDlgEdit = SCR_EditBoxComponent.Cast(field.FindHandler(SCR_EditBoxComponent));

			Widget dlgHit = ws.CreateWidget(WidgetType.ButtonWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND, new Color(1, 1, 1, 0), 6, host);
			dlgHit.SetName("edn_ed_dlg");
			FrameSlot.SetPos(dlgHit, dx + 76, dy + 46);
			FrameSlot.SetSize(dlgHit, dw - 92, 32);
			dlgHit.AddHandler(this);
		}

		if (m_wDlgEdit)
		{
			m_wDlgEdit.UseLabel(false);
			m_wDlgEdit.SetPlaceholderText(EDN_Lang.Tr("Type here"));
			m_wDlgEdit.SetValue(m_sDlgName);
			if (m_bDlgFocus)
			{
				m_wDlgEdit.ActivateWriteMode(true);
				m_bDlgFocus = false;
			}
		}
		else
			Print("[EDEN] UI: could not create the edit box.", LogLevel.ERROR);

		// Actions
		float bw = (dw - 32 - 24) / 4;
		float by = dy + 88;
		MakeButton(host, "edn_dlg_save", "SAVE", dx + 16, by, bw, 30);
		MakeButton(host, "edn_dlg_load", "LOAD", dx + 16 + (bw + 8), by, bw, 30);
		MakeButton(host, "edn_dlg_del", "DELETE", dx + 16 + (bw + 8) * 2, by, bw, 30);
		MakeButton(host, "edn_dlg_close", "CLOSE", dx + 16 + (bw + 8) * 3, by, bw, 30);
		MakeText(host, m_sDlgMsg, dx + 16, dy + 124, dw - 32, 22, 13, false, new Color(1, 0.75, 0.3, 1));

		// List of saved missions
		m_aDlgNames.Clear();
		EDN_Scenario.GetNames(m_aDlgNames);
		MakeText(host, string.Format("Saved missions (%1)", m_aDlgNames.Count()), dx + 16, dy + 150, 300, 24, 14, false, new Color(1, 1, 1, 1));
		MakeButton(host, "edn_dlg_refresh", "REFRESH", dx + dw - 226, dy + 151, 110, 22, 13);
		MakeButton(host, "edn_dlg_up", "UP", dx + dw - 112, dy + 151, 44, 22, 13);
		MakeButton(host, "edn_dlg_dn", "DN", dx + dw - 60, dy + 151, 44, 22, 13);

		float listY = dy + 180;
		int visible = 10;
		int maxScroll = Math.Max(0, m_aDlgNames.Count() - visible);
		m_iDlgScroll = Math.ClampInt(m_iDlgScroll, 0, maxScroll);
		for (int r = 0; r < visible; r++)
		{
			int index = m_iDlgScroll + r;
			if (index >= m_aDlgNames.Count())
				break;

			string rowText = m_aDlgNames[index];
			if (rowText == EDN_Scenario.GetName())
				rowText = rowText + "   (open now)";
			MakeButton(host, "edn_dlg_row_" + index, rowText, dx + 16, listY + r * 26, dw - 32, 24, 14, true);
		}
		if (m_aDlgNames.IsEmpty())
			MakeText(host, "No saved missions yet. Type a name and press SAVE.", dx + 16, listY, dw - 32, 24, 13, false, new Color(0.65, 0.65, 0.65, 1));

		// Missions of somebody else
		float shareY = dy + 446;
		MakeText(host, "Import and share", dx + 16, shareY, 300, 24, 14, false, new Color(1, 1, 1, 1));
		float sw = (dw - 32 - 16) / 3;
		EDN_EdenGameMode mapMode = EDN_EdenGameMode.GetEden();
		// The sample was made for Arland.
		if (!mapMode || mapMode.GetMapName().IsEmpty())
			MakeButton(host, "edn_dlg_sample", "SAMPLE MISSION", dx + 16, shareY + 28, sw, 30);
		MakeButton(host, "edn_dlg_paste", "PASTE MISSION", dx + 16 + sw + 8, shareY + 28, sw, 30);
		MakeButton(host, "edn_dlg_copy", "COPY MISSION", dx + 16 + (sw + 8) * 2, shareY + 28, sw, 30);
		MakeText(host, "Mission files: copy the .edn file to the folder below and press REFRESH.", dx + 16, shareY + 66, dw - 32, 22, 12, false, new Color(0.6, 0.6, 0.6, 1));
		MakeText(host, "Documents/My Games/ArmaReforger/profile/" + FilePath.StripPath(EDN_Scenario.SaveDir().Substring(9, EDN_Scenario.SaveDir().Length() - 9)), dx + 16, shareY + 86, dw - 32, 22, 12, false, new Color(0.9, 0.8, 0.5, 1));

		MakeText(host, "Click a mission to select it. Saving over an existing name asks first.", dx + 16, dy + dh - 26, dw - 32, 22, 12, false, new Color(0.6, 0.6, 0.6, 1));
	}

	//------------------------------------------------------------------------------------------------
	protected static string OtherMapText(string other)
	{
		return Say("This mission was made for ", "Esta misión es del mapa ") + string.Format("%1 (%2: %3). ", other, NowText(), EDN_Rules.MapName()) + AgainText();
	}

	//------------------------------------------------------------------------------------------------
	protected static string NowText()
	{
		if (EDN_Lang.IsSpanish())
			return "ahora estás en";
		return "you are in";
	}

	//------------------------------------------------------------------------------------------------
	protected static string AgainText()
	{
		if (EDN_Lang.IsSpanish())
			return "Pulsa otra vez para cargarla igualmente.";
		return "Press again to load it all the same.";
	}

	//------------------------------------------------------------------------------------------------
	protected static string PastedMap()
	{
		array<string> lines = {};
		System.ImportFromClipboard().Split("\n", lines, true);
		return EDN_Rules.OtherMap(lines);
	}

	//------------------------------------------------------------------------------------------------
	protected bool OnDialogClick(string name)
	{
		if (m_wDlgEdit)
			m_sDlgName = m_wDlgEdit.GetValue();

		if (name == "edn_dlg_block")
			return true;

		string typed = EDN_Scenario.CleanName(m_sDlgName);
		string target = m_sDlgSelected;
		if (EDN_Scenario.Exists(typed))
			target = typed;

		if (name == "edn_dlg_close")
		{
			m_bDialog = false;
		}
		else if (name == "edn_dlg_refresh")
		{
			EDN_Scenario.ScanFolder();
			array<string> fresh = {};
			EDN_Scenario.GetNames(fresh);
			m_sDlgMsg = string.Format("List refreshed: %1 mission(s).", fresh.Count());
		}
		else if (name == "edn_dlg_up")
		{
			m_iDlgScroll -= 3;
		}
		else if (name == "edn_dlg_dn")
		{
			m_iDlgScroll += 3;
		}
		else if (Is(name, "edn_dlg_row_"))
		{
			int picked = Num(name, "edn_dlg_row_");
			if (picked >= 0 && picked < m_aDlgNames.Count())
			{
				m_sDlgSelected = m_aDlgNames[picked];
				m_sDlgName = m_sDlgSelected;
				m_sDlgConfirm = string.Empty;
				m_sDlgMsg = string.Empty;
			}
		}
		else if (name == "edn_dlg_save")
		{
			if (typed.IsEmpty())
			{
				m_sDlgMsg = "Type a name first.";
			}
			else if (EDN_Scenario.Exists(typed) && m_sDlgConfirm != "save:" + typed)
			{
				m_sDlgConfirm = "save:" + typed;
				m_sDlgMsg = string.Format("\"%1\" already exists: press SAVE again to overwrite it.", typed);
			}
			else
			{
				m_sDlgMsg = EDN_Scenario.SaveAs(typed);
				m_sDlgSelected = EDN_Scenario.GetName();
				m_sDlgName = m_sDlgSelected;
				m_sDlgConfirm = string.Empty;
				EDN_Interact.SetStatus(m_sDlgMsg);
			}
		}
		else if (name == "edn_dlg_load")
		{
			if (target.IsEmpty() || !EDN_Scenario.Exists(target))
			{
				m_sDlgMsg = "Pick a saved mission in the list first.";
			}
			else if (EDN_Scenario.IsPlaying())
			{
				m_sDlgMsg = "Stop the test first (it is running).";
			}
			else if (EDN_Team.PeerCount() > 0 && m_sDlgConfirm != "load:" + target && m_sDlgConfirm != "map:" + target)
			{
				m_sDlgConfirm = "load:" + target;
				m_sDlgMsg = "Somebody else is editing too: press LOAD again to change the mission for everybody.";
			}
			else
			{
				array<string> saved = {};
				EDN_Scenario.ReadFileLines(EDN_Scenario.NamePath(target), saved);
				string savedMap = EDN_Rules.OtherMap(saved);
				if (!savedMap.IsEmpty() && m_sDlgConfirm != "map:" + target)
				{
					m_sDlgConfirm = "map:" + target;
					m_sDlgMsg = OtherMapText(savedMap);
				}
				else
				{
					EDN_Interact.SetStatus(EDN_Scenario.LoadNamed(target));
					m_bDialog = false;
				}
			}
		}
		else if (name == "edn_dlg_copy")
		{
			System.ExportToClipboard(EDN_Scenario.ExportText());
			m_sDlgMsg = string.Format("Copied: %1 objects. Paste the text in a message or a file.", EDN_Scenario.Count());
		}
		else if (name == "edn_dlg_paste" || name == "edn_dlg_sample")
		{
			bool sample = name == "edn_dlg_sample";
			if (EDN_Scenario.IsPlaying())
			{
				m_sDlgMsg = "Stop the mission first (it is running).";
			}
			else if (!sample && !PastedMap().IsEmpty() && m_sDlgConfirm != "map:" + name)
			{
				m_sDlgConfirm = "map:" + name;
				m_sDlgMsg = OtherMapText(PastedMap());
			}
			else if (EDN_Scenario.Count() > 0 && m_sDlgConfirm != name && m_sDlgConfirm != "map:" + name)
			{
				// UNDO brings it back, but it may never have been saved.
				m_sDlgConfirm = name;
				m_sDlgMsg = "The mission you have open will be replaced: press again to go on.";
			}
			else
			{
				string incoming;
				string title = "Imported mission";
				if (sample)
				{
					incoming = EDN_SampleMission.Text();
					title = EDN_SampleMission.NAME;
				}
				else
					incoming = System.ImportFromClipboard();

				m_sDlgConfirm = string.Empty;
				if (EDN_Scenario.ImportText(incoming, title))
				{
					EDN_Interact.SetStatus(string.Format("Loaded \"%1\": %2 objects. SAVE keeps it.", title, EDN_Scenario.Count()));
					m_bDialog = false;
				}
				else
					m_sDlgMsg = "The clipboard has no mission: copy the whole text of the file first.";
			}
		}
		else if (name == "edn_dlg_del")
		{
			if (target.IsEmpty() || !EDN_Scenario.Exists(target))
			{
				m_sDlgMsg = "Pick a saved mission in the list first.";
			}
			else if (m_sDlgConfirm != "del:" + target)
			{
				m_sDlgConfirm = "del:" + target;
				m_sDlgMsg = string.Format("Press DELETE again to erase \"%1\" for good.", target);
			}
			else
			{
				m_sDlgMsg = EDN_Scenario.DeleteNamed(target);
				m_sDlgSelected = string.Empty;
				m_sDlgConfirm = string.Empty;
				EDN_Interact.SetStatus(m_sDlgMsg);
			}
		}
		else
			return false;

		EDN_Interact.MarkDirty();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Properties window of a trigger / effect / marker (opens after placing one, from the quick menu or
	// from the EDIT button; closes while picking objects in the viewport and comes back afterwards).
	//------------------------------------------------------------------------------------------------
	protected void OpenWindow(int id)
	{
		EDN_Item item = EDN_Scenario.Find(id);
		if (!item || (!EDN_Scenario.IsDataOnly(item) && item.m_iCat != EDN_ECat.OBJECT && item.m_iCat != EDN_ECat.SYSTEM))
			return;

		m_iWin = id;
		m_bWinMore = false;
		m_bWinFocus = item.m_iCat == EDN_ECat.MARKER;
		m_bDialog = false;
		EDN_Interact.s_bMenu = false;
		EDN_Interact.MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	protected void CommitWindowText()
	{
		if (!m_wWinEdit || m_iWin <= 0)
			return;

		EDN_Item item = EDN_Scenario.Find(m_iWin);
		if (!item)
			return;

		string typed = m_wWinEdit.GetValue();
		if (item.m_iCat == EDN_ECat.OBJECT)
		{
			m_sEquipSearch = typed;
			return;
		}

		if (m_wWinNote)
		{
			string note = m_wWinNote.GetValue();
			if (note != m_sWinNoteShown)
			{
				note.Replace(";", ",");
				item.m_sNote = note;
			}
		}

		// Only what was typed here: another editor may have changed the text in the meantime.
		if (typed == m_sWinTextShown)
			return;

		typed.Replace(";", ",");
		item.m_sText = typed;
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_EditBoxComponent MakeEdit(Widget host, float x, float y, float w, float h, string value, bool focus, string clickName = "")
	{
		MakeBlock(host, x, y, w, h, new Color(0.04, 0.04, 0.04, 1));
		Widget field = GetGame().GetWorkspace().CreateWidgets("{0022F0B45ADBC5AC}UI/layouts/WidgetLibrary/EditBox/WLib_EditBox.layout", host);
		if (!field)
		{
			Print("[EDEN] UI: could not create the edit box.", LogLevel.ERROR);
			return null;
		}

		FrameSlot.SetPos(field, x, y);
		FrameSlot.SetSize(field, w, h);
		LimitHeight(field, h);
		SCR_EditBoxComponent edit = SCR_EditBoxComponent.Cast(field.FindHandler(SCR_EditBoxComponent));
		if (edit)
		{
			edit.UseLabel(false);
			edit.SetPlaceholderText(EDN_Lang.Tr("Type here"));
			edit.SetValue(value);
			if (focus)
				edit.ActivateWriteMode(true);
		}

		// A click on the box starts typing.
		if (!clickName.IsEmpty())
		{
			Widget hit = GetGame().GetWorkspace().CreateWidget(WidgetType.ButtonWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND, new Color(1, 1, 1, 0), 6, host);
			hit.SetName(clickName);
			FrameSlot.SetPos(hit, x, y);
			FrameSlot.SetSize(hit, w, h);
			hit.AddHandler(this);
		}
		return edit;
	}

	//------------------------------------------------------------------------------------------------
	protected string NameList(notnull array<int> ids)
	{
		string result;
		int shown = 0;
		foreach (int id : ids)
		{
			EDN_Item item = EDN_Scenario.Find(id);
			if (!item)
				continue;

			if (shown >= 3)
			{
				result = result + string.Format(" (+%1 more)", ids.Count() - shown);
				break;
			}

			if (shown > 0)
				result = result + ", ";
			result = result + string.Format("%1 %2", item.m_iId, EDN_Scenario.TitleOf(item));
			shown++;
		}

		if (result.IsEmpty())
			return "(none)";
		return result;
	}

	//------------------------------------------------------------------------------------------------
	protected static float NextDelay(float current)
	{
		array<float> steps = {0, 1, 2, 3, 5, 10, 15, 30, 60, 120};
		foreach (float step : steps)
		{
			if (step > current + 0.01)
				return step;
		}
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildWindow()
	{
		EDN_Item item = EDN_Scenario.Find(m_iWin);
		if (!item)
		{
			m_iWin = 0;
			return;
		}

		WorkspaceWidget ws = GetGame().GetWorkspace();
		Widget back = ws.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 10, m_wRoot);
		FrameSlot.SetPos(back, 0, 0);
		FrameSlot.SetSize(back, m_fW, m_fH);
		MakePanel(back, 0, 0, m_fW, m_fH, new Color(0, 0, 0, 0.45));
		Widget blocker = ws.CreateWidget(WidgetType.ButtonWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND, new Color(1, 1, 1, 0), 1, back);
		blocker.SetName("edn_win_block");
		FrameSlot.SetPos(blocker, 0, 0);
		FrameSlot.SetSize(blocker, m_fW, m_fH);
		blocker.AddHandler(this);

		Widget host = ws.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 11, m_wRoot);
		FrameSlot.SetPos(host, 0, 0);
		FrameSlot.SetSize(host, m_fW, m_fH);

		float dw = 640;
		float dh = 300;
		string title = string.Format("%1  %2", item.m_iId, EDN_Scenario.NameOf(item));
		if (item.m_iCat == EDN_ECat.TRIGGER)
		{
			dh = 752;
			if (item.m_iType == 1)
				dh = 676;
			if (item.m_iEffect == EDN_Triggers.EFFECT_RELEASE)
				dh += 38;
			if (m_bWinMore)
				dh = 500;
			title = string.Format("TRIGGER %1", item.m_iId);
		}
		else if (item.m_iCat == EDN_ECat.EFFECT)
		{
			dh = 340;
			title = string.Format("EFFECT %1", item.m_iId);
		}
		else if (item.m_iCat == EDN_ECat.MARKER)
		{
			dh = 300;
			title = string.Format("MAP MARKER %1", item.m_iId);
		}
		else if (item.m_iCat == EDN_ECat.SYSTEM)
		{
			dh = 318;
			title = Say("SPAWN POINT ", "PUNTO DE APARICIÓN ") + item.m_iId.ToString();
		}
		else if (item.m_iCat == EDN_ECat.OBJECT)
		{
			dw = 780;
			dh = 666;
			title = string.Format("EQUIPMENT  %1  %2", item.m_iId, EDN_Scenario.NameOf(item));
		}

		float dx = (m_fW - dw) * 0.5;
		float dy = Math.Max(TOP_H + 4, (m_fH - dh) * 0.5);
		MakeBlock(host, dx, dy, dw, dh, new Color(0.14, 0.14, 0.14, 1));
		MakeBlock(host, dx, dy, dw, 36, new Color(0.20, 0.20, 0.20, 1));
		MakeText(host, title, dx + 16, dy, 360, 36, 18, false, new Color(1, 1, 1, 1));
		MakeButton(host, "edn_win_close", "DONE", dx + dw - 116, dy + 4, 104, 28);

		float lx = dx + 16;
		float cx = dx + 190;
		float cw = dw - 190 - 16;
		float y = dy + 48;
		Color dim = new Color(0.8, 0.8, 0.8, 1);
		Color hint = new Color(0.6, 0.6, 0.6, 1);

		if (item.m_iCat == EDN_ECat.TRIGGER)
		{
			string pageText = Say("MAP, SPAWN POINTS, HOUR >", "MAPA, APARICIÓN, HORA >");
			if (m_bWinMore)
				pageText = Say("< CONDITION AND EFFECTS", "< CONDICIÓN Y EFECTOS");
			MakeButton(host, "edn_win_page", pageText, dx + dw - 376, dy + 4, 252, 28, 13);
		}

		if (item.m_iCat == EDN_ECat.TRIGGER && m_bWinMore)
		{
			BuildTriggerMore(host, item, lx, cx, cw, y, dw - 32);
		}
		else if (item.m_iCat == EDN_ECat.SYSTEM)
		{
			MakeText(host, Say("NAME", "NOMBRE"), lx, y, 170, 30, 14, false, dim);
			m_wWinEdit = MakeEdit(host, cx, y, cw, 30, item.m_sText, false, "edn_ed_win");
			m_sWinTextShown = item.m_sText;
			y += 38;
			BuildAtStart(host, item, lx, cx, cw, y);
			y += 38;
			MakeText(host, Say("FACTION", "BANDO"), lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_side", EDN_Scenario.SideName(item.m_iSide), cx, y, cw, 30, 13);
			y += 38;
			MakeText(host, Say("APPEARS AS", "APARECE COMO"), lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_offer", OfferText(item), cx, y, cw, 30, 13);
			y += 32;
			MakeText(host, Say("One soldier: everybody gets his equipment. Several: each player chooses.", "Un soldado: todos salen con su equipo. Varios: cada jugador elige."), cx, y, cw, 22, 12, false, hint);
			y += 30;
			MakeNote(host, Say("With several spawn points switched on, the player chooses by this name. Triggers switch them on and off.", "Con varios puntos activos, el jugador elige por este nombre. Los disparadores los activan y desactivan."), lx, y, dw - 32, 40, 12, false, hint);
		}
		else if (item.m_iCat == EDN_ECat.TRIGGER)
		{
			MakeText(host, "TYPE", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_type0", "AREA (units inside)", cx, y, cw * 0.5 - 2, 30, 13);
			MakeButton(host, "edn_win_type1", "DESTROYED OBJECTS", cx + cw * 0.5 + 2, y, cw * 0.5 - 2, 30, 13);
			y += 38;

			if (item.m_iType == 0)
			{
				MakeText(host, "AREA RADIUS", lx, y, 170, 30, 14, false, dim);
				MakeButton(host, "edn_win_rad_m", "- 5 m", cx, y, 90, 30, 13);
				MakeText(host, string.Format("%1 m", Math.Round(item.m_fRadius)), cx + 94, y, cw - 188, 30, 14, false, new Color(1, 1, 1, 1));
				MakeButton(host, "edn_win_rad_p", "+ 5 m", cx + cw - 90, y, 90, 30, 13);
				y += 38;

				string actText = EDN_Triggers.ActivationName(item.m_iActivation);
				if (!item.m_aWatch.IsEmpty())
					actText = "(replaced by the unit filter)";
				MakeText(host, "ACTIVATED BY", lx, y, 170, 30, 14, false, dim);
				MakeButton(host, "edn_win_act", actText, cx, y, cw, 30, 13);
				y += 38;
			}

			string filterTitle = "UNIT FILTER";
			if (item.m_iType == 1)
				filterTitle = "OBJECTS TO DESTROY";
			MakeText(host, filterTitle, lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_watch", "PICK IN VIEW", cx, y, cw * 0.5 - 2, 30, 13);
			MakeButton(host, "edn_win_watchclr", "CLEAR LIST", cx + cw * 0.5 + 2, y, cw * 0.5 - 2, 30, 13);
			y += 32;
			MakeText(host, NameList(item.m_aWatch), cx, y, cw, 22, 12, false, hint);
			y += 26;

			string matchText = "ANY ONE of the list";
			if (item.m_bAll)
				matchText = "ALL of the list";
			if (item.m_iType == 1 && item.m_iLeft > 0)
				matchText = EDN_Lang.Say("LESS THAN ", "QUEDA MENOS DEL ") + item.m_iLeft.ToString() + "%" + LeftWord();
			MakeText(host, "MATCH", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_all", matchText, cx, y, cw, 30, 13);
			y += 38;

			string onceText = "EVERY TIME the condition starts";
			if (item.m_bOnce)
				onceText = "ONLY ONCE";
			MakeText(host, "REPEAT", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_once", onceText, cx, y, cw * 0.5 - 2, 30, 13);
			string delayText = "NO DELAY";
			if (item.m_fDelay > 0.1)
				delayText = string.Format("DELAY %1 s", Math.Round(item.m_fDelay));
			MakeButton(host, "edn_win_delay", delayText, cx + cw * 0.5 + 2, y, cw * 0.5 - 2, 30, 13);
			y += 38;

			MakeText(host, "THEN", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_eff", EDN_Triggers.EffectName(item.m_iEffect), cx, y, cw, 30, 13);
			y += 38;
			if (item.m_iEffect == EDN_Triggers.EFFECT_RELEASE)
			{
				string unlockText = "PICK THE WAYPOINT IN VIEW";
				EDN_Item unlockItem = EDN_Scenario.Find(item.m_iLink);
				if (unlockItem)
					unlockText = string.Format("UNLOCKS WAYPOINT %1 (change)", unlockItem.m_iId);
				MakeText(host, "WAYPOINT", lx, y, 170, 30, 14, false, dim);
				MakeButton(host, "edn_win_wp", unlockText, cx, y, cw, 30, 13);
				y += 38;
			}

			MakeText(host, "PRESET MESSAGE", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_msg", EDN_Triggers.MessageLabel(item.m_iMessage), cx, y, cw, 30, 13);
			y += 38;
			MakeText(host, "OR YOUR OWN TEXT", lx, y, 170, 30, 14, false, dim);
			m_wWinEdit = MakeEdit(host, cx, y, cw, 30, item.m_sText, false, "edn_ed_win");
			m_sWinTextShown = item.m_sText;
			y += 38;

			MakeText(host, "LAUNCH EFFECTS", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_fx", "PICK IN VIEW", cx, y, cw * 0.5 - 2, 30, 13);
			MakeButton(host, "edn_win_fxclr", "CLEAR LIST", cx + cw * 0.5 + 2, y, cw * 0.5 - 2, 30, 13);
			y += 32;
			MakeText(host, NameList(item.m_aFx), cx, y, cw, 22, 12, false, hint);
			y += 26;
			MakeText(host, "REVEAL UNITS", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_hide", "PICK IN VIEW", cx, y, cw * 0.5 - 2, 30, 13);
			MakeButton(host, "edn_win_hideclr", "CLEAR LIST", cx + cw * 0.5 + 2, y, cw * 0.5 - 2, 30, 13);
			y += 32;
			MakeText(host, NameList(item.m_aHide), cx, y, cw, 22, 12, false, hint);
			y += 26;
			MakeText(host, "SOLDIERS GET OUT", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_drop", "PICK VEHICLES IN VIEW", cx, y, cw * 0.5 - 2, 30, 13);
			MakeButton(host, "edn_win_dropclr", "CLEAR LIST", cx + cw * 0.5 + 2, y, cw * 0.5 - 2, 30, 13);
			y += 32;
			string whoText = Say("WHO: THE PASSENGERS", "QUIÉN: LOS PASAJEROS");
			if (item.m_bDropAll)
				whoText = Say("WHO: EVERYBODY", "QUIÉN: TODOS");
			MakeButton(host, "edn_win_dropwho", whoText, cx, y, cw * 0.5 - 2, 24, 12);
			MakeText(host, NameList(item.m_aDrop), cx + cw * 0.5 + 2, y, cw * 0.5 - 2, 24, 12, false, hint);
			y += 26;
			string boardText = NameList(item.m_aBoard);
			EDN_Item carrier = EDN_Scenario.Find(item.m_iBoardVehicle);
			if (carrier)
				boardText = string.Format("INTO %1 %2:  ", carrier.m_iId, carrier.m_sLabel) + boardText;
			else if (!item.m_aBoard.IsEmpty())
				boardText = "THE VEHICLE IS MISSING:  " + boardText;
			MakeText(host, "UNITS GET IN", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_board", "PICK UNITS AND VEHICLE", cx, y, cw * 0.5 - 2, 30, 13);
			MakeButton(host, "edn_win_boardclr", "CLEAR LIST", cx + cw * 0.5 + 2, y, cw * 0.5 - 2, 30, 13);
			y += 32;
			MakeText(host, boardText, cx, y, cw, 22, 12, false, hint);
			y += 26;
			MakeNote(host, "Listed units / groups are hidden when the mission starts and appear where they were placed when this trigger fires.", lx, y, dw - 32, 32, 12, false, hint);
			y += 32;
			MakeText(host, "Create effects in the CREATE panel (EFFECTS tab), then pick them here.", lx, y, dw - 32, 20, 12, false, hint);
		}
		else if (item.m_iCat == EDN_ECat.EFFECT)
		{
			MakeText(host, "KIND", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_kind", EDN_Effects.KindName(item.m_iFx), cx, y, cw, 30, 13);
			y += 38;
			if (EDN_Effects.IsBarrage(item.m_iFx))
			{
				MakeText(host, "SHELLS", lx, y, 170, 30, 14, false, dim);
				MakeButton(host, "edn_win_cnt_m", "- 1", cx, y, 90, 30, 13);
				MakeText(host, string.Format("%1 shells", item.m_iCount), cx + 94, y, cw - 188, 30, 14, false, new Color(1, 1, 1, 1));
				MakeButton(host, "edn_win_cnt_p", "+ 1", cx + cw - 90, y, 90, 30, 13);
				y += 38;
				MakeText(host, "SPREAD RADIUS", lx, y, 170, 30, 14, false, dim);
				MakeButton(host, "edn_win_rad_m", "- 5 m", cx, y, 90, 30, 13);
				MakeText(host, string.Format("%1 m", Math.Round(item.m_fRadius)), cx + 94, y, cw - 188, 30, 14, false, new Color(1, 1, 1, 1));
				MakeButton(host, "edn_win_rad_p", "+ 5 m", cx + cw - 90, y, 90, 30, 13);
				y += 38;
			}
			string startText = "WITH THE MISSION";
			if (item.m_iActivation == 1)
				startText = "ONLY BY HAND OR A TRIGGER";
			else if (!EDN_Effects.StartsAlone(item))
				startText = "WHEN ITS TRIGGER FIRES";
			MakeText(host, "STARTS", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_fxstart", startText, cx, y, cw, 30, 13);
			y += 38;
			if (EDN_Effects.IsSmoke(item.m_iFx))
			{
				string lastText = "UNTIL THE MISSION ENDS";
				if (item.m_fDelay != 0)
					lastText = "ONE GRENADE (about a minute)";
				MakeText(host, "SMOKE LASTS", lx, y, 170, 30, 14, false, dim);
				MakeButton(host, "edn_win_fxlast", lastText, cx, y, cw, 30, 13);
				y += 38;
			}
			MakeText(host, "TEST", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_fire", "FIRE NOW", cx, y, cw * 0.5 - 2, 30, 13);
			MakeButton(host, "edn_win_clean", "REMOVE LEFTOVERS", cx + cw * 0.5 + 2, y, cw * 0.5 - 2, 30, 13);
			y += 38;
			MakeText(host, "To launch it later, pick it in the window of a trigger.", lx, y, dw - 32, 20, 12, false, hint);
		}
		else if (item.m_iCat == EDN_ECat.OBJECT)
		{
			EDN_Equipment.Build();
			MakeText(host, EDN_Scenario.StorageInfo(item), lx, y, dw - 32, 22, 12, false, hint);
			y += 26;
			MakeText(host, "SEARCH", lx, y, 100, 30, 14, false, dim);
			m_wWinEdit = MakeEdit(host, lx + 90, y, 330, 30, m_sEquipSearch, m_bWinFocus, "edn_ed_win");
			m_bWinFocus = false;
			y += 38;

			array<int> found = {};
			EDN_Equipment.Search(m_sEquipSearch, found);
			int perPage = 12;
			int pages = Math.Max(1, (found.Count() + perPage - 1) / perPage);
			m_iEquipPage = Math.ClampInt(m_iEquipPage, 0, pages - 1);
			string catalogTitle = string.Format("CATALOG: %1 items, page %2 of %3", found.Count(), m_iEquipPage + 1, pages);
			if (EDN_Equipment.Count() == 0)
				catalogTitle = "No equipment list found for this scenario.";
			MakeText(host, catalogTitle, lx, y, 400, 24, 13, false, dim);
			MakeText(host, "IN THE BOX (at the start of the mission)", lx + 420, y, 330, 24, 13, false, dim);
			y += 28;

			for (int eqRow = 0; eqRow < perPage; eqRow++)
			{
				int eqAt = m_iEquipPage * perPage + eqRow;
				if (eqAt >= found.Count())
					break;

				MakeButton(host, "edn_win_eqadd_" + found[eqAt], EDN_Equipment.Name(found[eqAt]), lx, y + eqRow * 28, 400, 26, 12, true);
			}

			for (int eqLoot = 0; eqLoot < item.m_aLootPrefab.Count() && eqLoot < perPage; eqLoot++)
			{
				string eqLine = EDN_Equipment.NameOf(item.m_aLootPrefab[eqLoot]);
				MakeText(host, eqLine, lx + 420, y + eqLoot * 28, 280, 26, 12, false, new Color(1, 1, 1, 1));
				MakeButton(host, "edn_win_eqminus_" + eqLoot, "X", lx + 710, y + eqLoot * 28, 40, 26, 14);
			}

			y += perPage * 28 + 6;
			MakeButton(host, "edn_win_eqprev", "< PAGE", lx, y, 120, 30, 13);
			MakeButton(host, "edn_win_eqnext", "PAGE >", lx + 126, y, 120, 30, 13);
			MakeButton(host, "edn_win_eqclear", "EMPTY THE BOX", lx + 420, y, 330, 30, 13);
			y += 38;
			MakeButton(host, "edn_win_eqcopy", "COPY LIST (as text)", lx, y, 220, 30, 13);
			MakeButton(host, "edn_win_eqpaste", "PASTE LIST (adds)", lx + 226, y, 220, 30, 13);
			MakeButton(host, "edn_win_offer", string.Format("CONFIGURED SOLDIERS: %1", item.m_aOffer.Count()), lx + 460, y, 290, 30, 13);
			y += 38;
			MakeText(host, "COPY puts the list on the clipboard and in profile/EdenEquipment.txt; PASTE reads the clipboard (or that file).", lx, y, dw - 32, 20, 12, false, hint);
			y += 20;
			MakeText(host, "Click an item to add one. The prop needs an inventory; the items appear when the mission starts.", lx, y, dw - 32, 20, 12, false, hint);
		}
		else
		{
			MakeText(host, "KIND", lx, y, 170, 30, 14, false, dim);
			MakeButton(host, "edn_win_kind", EDN_Markers.KindName(item.m_iFx), cx, y, cw, 30, 13);
			y += 38;
			MakeText(host, "TEXT ON THE MAP", lx, y, 170, 30, 14, false, dim);
			m_wWinEdit = MakeEdit(host, cx, y, cw, 30, item.m_sText, m_bWinFocus, "edn_ed_win");
			m_sWinTextShown = item.m_sText;
			m_bWinFocus = false;
			y += 38;
			MakeText(host, Say("DESCRIPTION", "DESCRIPCIÓN"), lx, y, 170, 30, 14, false, dim);
			m_wWinNote = MakeEdit(host, cx, y, cw, 30, item.m_sNote, false, "edn_ed_winnote");
			m_sWinNoteShown = item.m_sNote;
			y += 38;
			BuildAtStart(host, item, lx, cx, cw, y);
			y += 42;
			MakeText(host, Say("The description is read with the mouse over the marker.", "La descripción se lee con el ratón encima del marcador."), lx, y, dw - 32, 20, 12, false, hint);
			y += 22;
			MakeText(host, "The marker appears on the map (M) while the scenario runs. Empty text = kind name.", lx, y, dw - 32, 20, 12, false, hint);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static string LeftWord()
	{
		if (EDN_Lang.IsSpanish())
			return " DE LA LISTA";
		return " OF THE LIST IS LEFT";
	}

	//------------------------------------------------------------------------------------------------
	// Spawn points, markers and triggers: how the mission starts.
	protected void BuildAtStart(Widget host, EDN_Item item, float lx, float cx, float cw, float y)
	{
		string text = Say("SWITCHED ON", "ACTIVO");
		if (item.m_iCat == EDN_ECat.MARKER)
			text = Say("ON THE MAP", "EN EL MAPA");
		if (item.m_bOff)
		{
			text = Say("OFF UNTIL A TRIGGER SWITCHES IT ON", "APAGADO HASTA QUE LO ACTIVE UN DISPARADOR");
			if (item.m_iCat == EDN_ECat.MARKER)
				text = Say("HIDDEN UNTIL A TRIGGER SHOWS IT", "OCULTO HASTA QUE LO MUESTRE UN DISPARADOR");
		}
		MakeText(host, Say("AT THE START", "AL EMPEZAR"), lx, y, 170, 30, 14, false, new Color(0.8, 0.8, 0.8, 1));
		MakeButton(host, "edn_win_off", text, cx, y, cw, 30, 13);
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildSwitchRow(Widget host, string title, int kind, notnull array<int> ids, float lx, float cx, float cw, float y)
	{
		MakeText(host, title, lx, y, 170, 30, 14, false, new Color(0.8, 0.8, 0.8, 1));
		MakeButton(host, "edn_win_sw_" + kind, "PICK IN VIEW", cx, y, cw * 0.5 - 2, 30, 13);
		MakeButton(host, "edn_win_swclr_" + kind, "CLEAR LIST", cx + cw * 0.5 + 2, y, cw * 0.5 - 2, 30, 13);
		MakeText(host, NameList(ids), cx, y + 32, cw, 22, 12, false, new Color(0.6, 0.6, 0.6, 1));
	}

	//------------------------------------------------------------------------------------------------
	static string ClockText(int minutes)
	{
		int hours = minutes / 60;
		int rest = minutes - hours * 60;
		return hours.ToString(2) + ":" + rest.ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	// Second page of a trigger: what it switches on and off, the hour and the speed of time.
	protected void BuildTriggerMore(Widget host, EDN_Item item, float lx, float cx, float cw, float y, float w)
	{
		Color dim = new Color(0.8, 0.8, 0.8, 1);
		Color hint = new Color(0.6, 0.6, 0.6, 1);
		BuildAtStart(host, item, lx, cx, cw, y);
		y += 40;
		BuildSwitchRow(host, Say("SWITCHES ON / SHOWS", "ACTIVA / MUESTRA"), 6, item.m_aOn, lx, cx, cw, y);
		y += 60;
		BuildSwitchRow(host, Say("SWITCHES OFF / HIDES", "DESACTIVA / QUITA"), 7, item.m_aOff, lx, cx, cw, y);
		y += 60;
		BuildSwitchRow(host, Say("OBJECTIVE DONE", "OBJETIVO CUMPLIDO"), 8, item.m_aDone, lx, cx, cw, y);
		y += 60;
		MakeNote(host, Say("For spawn points, map markers and other triggers. A done objective stays on the map, grey and with a tick.", "Para puntos de aparición, marcadores del mapa y otros disparadores. Un objetivo cumplido queda en el mapa, gris y con una marca."), lx, y, w, 34, 12, false, hint);
		y += 40;

		string hour = Say("DOES NOT CHANGE", "NO CAMBIA");
		if (item.m_iHour == 1)
			hour = Say("IT IS ", "SON LAS ") + ClockText(item.m_iMinutes);
		else if (item.m_iHour == 2)
			hour = Say("LATER BY ", "AVANZA ") + ClockText(item.m_iMinutes) + " h";
		MakeText(host, Say("HOUR", "HORA"), lx, y, 170, 30, 14, false, dim);
		MakeButton(host, "edn_win_hour", hour, cx, y, cw, 30, 13);
		y += 34;
		if (item.m_iHour != 0)
		{
			array<string> steps = {"-1 h", "-15 min", "+15 min", "+1 h"};
			float sw = (cw - 12) / 4;
			foreach (int s, string step : steps)
			{
				MakeButton(host, "edn_win_hstep_" + s, EDN_Lang.RAW + step, cx + s * (sw + 4), y, sw, 28, 12);
			}
		}
		y += 36;

		string clock = Say("DOES NOT CHANGE", "NO CAMBIA");
		if (item.m_iClock < 0)
			clock = Say("TIME STOPS", "SE PARA EL TIEMPO");
		else if (item.m_iClock > 0)
			clock = EDN_Lang.RAW + string.Format("x%1", item.m_iClock);
		MakeText(host, Say("SPEED OF TIME", "VELOCIDAD TIEMPO"), lx, y, 170, 30, 14, false, dim);
		MakeButton(host, "edn_win_clock", clock, cx, y, cw, 30, 13);
		y += 38;
		MakeText(host, Say("STOP brings back the hour of the mission.", "STOP devuelve la hora de la partida."), lx, y, w, 20, 12, false, hint);
	}

	//------------------------------------------------------------------------------------------------
	// Clicks on the settings that came with the second page. False when it was none of them.
	protected bool OnSwitchClick(string name, EDN_Item item)
	{
		if (name == "edn_win_page")
		{
			m_bWinMore = !m_bWinMore;
		}
		else if (name == "edn_win_off")
		{
			item.m_bOff = !item.m_bOff;
		}
		else if (name == "edn_win_side")
		{
			int side = item.m_iSide + 1;
			if (side > 4)
				side = 0;
			EDN_Scenario.SetSpawnFaction(item, side);
		}
		else if (Is(name, "edn_win_sw_"))
		{
			EDN_Interact.s_iArmed = -1;
			EDN_Interact.s_iLinkSource = item.m_iId;
			EDN_Interact.s_iPickKind = Num(name, "edn_win_sw_");
			m_iWin = 0;
			if (EDN_Interact.s_iPickKind == 8)
				EDN_Interact.SetStatus(Say("Click the map markers of the objectives that are done. Click empty ground (or right-click) when done.", "Pulsa los marcadores de los objetivos que quedan cumplidos. Pulsa en suelo vacío (o botón derecho) para terminar."));
			else
				EDN_Interact.SetStatus(Say("Click spawn points, map markers or triggers. Click empty ground (or right-click) when done.", "Pulsa puntos de aparición, marcadores o disparadores. Pulsa en suelo vacío (o botón derecho) para terminar."));
		}
		else if (Is(name, "edn_win_swclr_"))
		{
			int list = Num(name, "edn_win_swclr_");
			if (list == 6)
				item.m_aOn.Clear();
			else if (list == 7)
				item.m_aOff.Clear();
			else
				item.m_aDone.Clear();
		}
		else if (name == "edn_win_hour")
		{
			item.m_iHour++;
			if (item.m_iHour == 1)
				item.m_iMinutes = 360;
			else if (item.m_iHour == 2)
				item.m_iMinutes = 60;
			else
				item.m_iHour = 0;
		}
		else if (Is(name, "edn_win_hstep_"))
		{
			array<int> steps = {-60, -15, 15, 60};
			int minutes = item.m_iMinutes + steps[Num(name, "edn_win_hstep_")];
			if (minutes < 0)
				minutes += 1440;
			if (minutes >= 1440)
				minutes -= 1440;
			item.m_iMinutes = minutes;
		}
		else if (name == "edn_win_clock")
		{
			if (item.m_iClock == 0)
				item.m_iClock = -1;
			else if (item.m_iClock < 0)
				item.m_iClock = 1;
			else if (EDN_Sky.NextSpeed(item.m_iClock) == 1)
				item.m_iClock = 0;
			else
				item.m_iClock = EDN_Sky.NextSpeed(item.m_iClock);
		}
		else
			return false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool OnWindowClick(string name)
	{
		CommitWindowText();
		if (name == "edn_win_block")
			return true;

		EDN_Item item = EDN_Scenario.Find(m_iWin);
		if (!item)
		{
			m_iWin = 0;
			EDN_Interact.MarkDirty();
			return true;
		}

		if (OnSwitchClick(name, item))
		{
			EDN_Interact.MarkDirty();
			return true;
		}

		if (name == "edn_win_close")
		{
			m_iWin = 0;
		}
		else if (name == "edn_win_type0" || name == "edn_win_type1")
		{
			item.m_iType = Num(name, "edn_win_type");
		}
		else if (name == "edn_win_rad_m" || name == "edn_win_rad_p")
		{
			float step = 5;
			if (item.m_fRadius >= 50)
				step = 10;
			if (name == "edn_win_rad_m")
				step = -step;
			item.m_fRadius = Math.Clamp(item.m_fRadius + step, 5, 2000);
		}
		else if (name == "edn_win_act")
		{
			item.m_iActivation++;
			if (item.m_iActivation >= EDN_Triggers.ActivationCount())
				item.m_iActivation = 0;
		}
		else if (name == "edn_win_watch")
		{
			EDN_Interact.s_iArmed = -1;
			EDN_Interact.s_iLinkSource = item.m_iId;
			EDN_Interact.s_iPickKind = 1;
			m_iWin = 0;
			EDN_Interact.SetStatus("Click units, vehicles or objects to add / remove them. Click empty ground (or right-click) when done.");
		}
		else if (name == "edn_win_watchclr")
		{
			item.m_aWatch.Clear();
		}
		else if (name == "edn_win_all")
		{
			// Any one, all of them and, for things that get destroyed, less than a part of them is left.
			array<int> parts = {50, 30, 20, 10};
			int at = parts.Find(item.m_iLeft);
			if (item.m_iType != 1 || (!item.m_bAll && item.m_iLeft == 0))
			{
				item.m_bAll = !item.m_bAll;
				item.m_iLeft = 0;
			}
			else if (at + 1 < parts.Count())
			{
				item.m_bAll = false;
				item.m_iLeft = parts[at + 1];
			}
			else
				item.m_iLeft = 0;
		}
		else if (name == "edn_win_once")
		{
			item.m_bOnce = !item.m_bOnce;
		}
		else if (name == "edn_win_delay")
		{
			item.m_fDelay = NextDelay(item.m_fDelay);
		}
		else if (name == "edn_win_eff")
		{
			item.m_iEffect++;
			if (item.m_iEffect >= EDN_Triggers.EffectCount())
				item.m_iEffect = 0;
		}
		else if (name == "edn_win_wp")
		{
			EDN_Interact.s_iArmed = -1;
			EDN_Interact.s_iLinkSource = item.m_iId;
			EDN_Interact.s_iPickKind = 0;
			m_iWin = 0;
			EDN_Interact.SetStatus("Click the waypoint this trigger unlocks: its group waits there until the trigger fires.");
		}
		else if (name == "edn_win_msg")
		{
			item.m_iMessage++;
			if (item.m_iMessage >= EDN_Triggers.MessageCount())
				item.m_iMessage = 0;
		}
		else if (name == "edn_win_fx")
		{
			EDN_Interact.s_iArmed = -1;
			EDN_Interact.s_iLinkSource = item.m_iId;
			EDN_Interact.s_iPickKind = 2;
			m_iWin = 0;
			EDN_Interact.SetStatus("Click effect markers to add / remove them. Click empty ground (or right-click) when done.");
		}
		else if (name == "edn_win_fxclr")
		{
			item.m_aFx.Clear();
		}
		else if (name == "edn_win_kind")
		{
			if (item.m_iCat == EDN_ECat.EFFECT)
			{
				item.m_iFx++;
				if (item.m_iFx >= EDN_Effects.KindCount())
					item.m_iFx = 0;
				item.m_sLabel = EDN_Effects.KindName(item.m_iFx);
			}
			else
			{
				item.m_iFx++;
				if (item.m_iFx >= EDN_Markers.KindCount())
					item.m_iFx = 0;
				item.m_sLabel = "Map marker: " + EDN_Markers.KindName(item.m_iFx);
			}
		}
		else if (name == "edn_win_cnt_m" || name == "edn_win_cnt_p")
		{
			int shells = item.m_iCount + 1;
			if (name == "edn_win_cnt_m")
				shells = item.m_iCount - 1;
			item.m_iCount = Math.ClampInt(shells, 1, 40);
		}
		else if (name == "edn_win_fxstart")
		{
			item.m_iActivation = 1 - Math.ClampInt(item.m_iActivation, 0, 1);
		}
		else if (name == "edn_win_fxlast")
		{
			if (item.m_fDelay == 0)
				item.m_fDelay = 1;
			else
				item.m_fDelay = 0;
		}
		else if (name == "edn_win_fire")
		{
			EDN_Effects.Launch(item);
			EDN_Interact.SetStatus("Effect fired (REMOVE LEFTOVERS clears smoke and wrecks).");
		}
		else if (name == "edn_win_clean")
		{
			EDN_Effects.Cleanup();
			EDN_Interact.SetStatus("Effects removed.");
		}
		else if (name == "edn_win_hide")
		{
			EDN_Interact.s_iArmed = -1;
			EDN_Interact.s_iLinkSource = item.m_iId;
			EDN_Interact.s_iPickKind = 3;
			m_iWin = 0;
			EDN_Interact.SetStatus("Click units or groups to hide them until the trigger fires. Click empty ground (or right-click) when done.");
		}
		else if (name == "edn_win_drop")
		{
			EDN_Interact.s_iArmed = -1;
			EDN_Interact.s_iLinkSource = item.m_iId;
			EDN_Interact.s_iPickKind = 4;
			m_iWin = 0;
			EDN_Interact.SetStatus("Click vehicles: their soldiers get out when the trigger fires. Click empty ground (or right-click) when done.");
		}
		else if (name == "edn_win_board")
		{
			EDN_Interact.s_iArmed = -1;
			EDN_Interact.s_iLinkSource = item.m_iId;
			EDN_Interact.s_iPickKind = 5;
			m_iWin = 0;
			EDN_Interact.SetStatus("Click the vehicle and the units or groups that get into it. The vehicle waits for them. Click empty ground (or right-click) when done.");
		}
		else if (name == "edn_win_boardclr")
		{
			item.m_aBoard.Clear();
			item.m_iBoardVehicle = 0;
		}
		else if (name == "edn_win_offer")
		{
			OpenSoldiers(m_iSoldier, item.m_iId);
		}
		else if (name == "edn_win_dropwho")
		{
			item.m_bDropAll = !item.m_bDropAll;
			if (item.m_bDropAll)
				EDN_Interact.SetStatus(Say("Driver and gunners get out too. The crew forgets its route and fights on foot.", "Bajan también conductor y artilleros. La tripulación olvida su ruta y combate a pie."));
			else
				EDN_Interact.SetStatus(Say("Only the passengers get out. Driver and gunners stay and go on.", "Bajan solo los pasajeros. Conductor y artilleros se quedan y siguen."));
		}
		else if (name == "edn_win_dropclr")
		{
			item.m_aDrop.Clear();
		}
		else if (name == "edn_win_hideclr")
		{
			item.m_aHide.Clear();
		}
		else if (Is(name, "edn_win_eqadd_"))
		{
			int addIndex = Num(name, "edn_win_eqadd_");
			if (addIndex >= 0 && addIndex < EDN_Equipment.Count())
				EDN_Interact.SetStatus(EDN_Scenario.AddLoot(item, EDN_Equipment.Prefab(addIndex), EDN_Equipment.Name(addIndex)));
		}
		else if (Is(name, "edn_win_eqminus_"))
		{
			EDN_Scenario.ChangeLoot(item, Num(name, "edn_win_eqminus_"), -1);
		}
		else if (name == "edn_win_eqprev")
		{
			m_iEquipPage = Math.Max(0, m_iEquipPage - 1);
		}
		else if (name == "edn_win_eqnext")
		{
			m_iEquipPage++;
		}
		else if (name == "edn_win_eqclear")
		{
			item.m_aLootPrefab.Clear();
			item.m_aLootQty.Clear();
		}
		else if (name == "edn_win_eqcopy")
		{
			string listText = EDN_Scenario.LootText(item);
			System.ExportToClipboard(listText);
			EDN_Scenario.SaveLootFile(listText);
			EDN_Interact.SetStatus(string.Format("%1 kinds of equipment copied (clipboard and profile/EdenEquipment.txt).", item.m_aLootPrefab.Count()));
		}
		else if (name == "edn_win_eqpaste")
		{
			int pasted = EDN_Scenario.AddLootFromText(item, System.ImportFromClipboard());
			if (pasted == 0)
				pasted = EDN_Scenario.AddLootFromText(item, EDN_Scenario.LoadLootFile());
			EDN_Interact.SetStatus(string.Format("%1 lines of equipment added.", pasted));
		}
		else
			return false;

		EDN_Interact.MarkDirty();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// SOLDIERS window: configured soldiers, and which of them a box offers to the players.
	//------------------------------------------------------------------------------------------------
	protected void OpenSoldiers(int soldierId, int boxId)
	{
		m_bSoSquads = false;
		m_bSoPlain = false;
		EDN_Gear.Start();
		m_bSoldiers = true;
		m_iSoBox = boxId;
		m_bDialog = false;
		m_iWin = 0;
		m_iSoPage = 0;
		m_sSoSearch = string.Empty;
		m_iSoKind = EDN_Gear.WEAPON1;
		m_iSoldier = soldierId;
		if (!EDN_Soldiers.Find(m_iSoldier) && EDN_Soldiers.Count() > 0)
			m_iSoldier = EDN_Soldiers.Get(0).m_iId;
		EDN_Interact.s_bMenu = false;
		EDN_Interact.MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	protected void CloseSoldiers()
	{
		CommitSoldierText();
		m_bSoldiers = false;
		m_wSoName = null;
		m_wSoEdit = null;
		m_wSoFile = null;
		m_bSoTurn = false;
		EDN_Model.FaceFront();
		EDN_Model.Free();
	}

	//------------------------------------------------------------------------------------------------
	protected void CommitSoldierText()
	{
		if (m_wSoEdit)
			m_sSoSearch = m_wSoEdit.GetValue();
		if (m_wSoFile)
			m_sSoFile = m_wSoFile.GetValue();

		// Only what was typed here: another editor may have changed the name in the meantime.
		if (!m_wSoName || m_wSoName.GetValue() == m_sSoNameShown)
			return;

		if (m_bSoSquads)
		{
			EDN_Squad squad = EDN_Squads.Find(m_iSquad);
			string squadName = EDN_Soldiers.CleanName(m_wSoName.GetValue());
			if (squad && !squadName.IsEmpty())
				squad.m_sName = squadName;
			return;
		}

		EDN_Soldier soldier = EDN_Soldiers.Find(m_iSoldier);
		if (!soldier)
			return;

		string typed = EDN_Soldiers.CleanName(m_wSoName.GetValue());
		if (typed.IsEmpty() || typed == soldier.m_sName)
			return;

		soldier.m_sName = typed;
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			if (EDN_Scenario.Get(i).m_iClass == m_iSoldier)
				EDN_Scenario.Get(i).m_sLabel = typed;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void PollSoldiers()
	{
		if (!m_bSoldiers)
			return;

		TurnSoldier();
		EDN_Gear.Update();
		if (EDN_Gear.ConsumeChanged())
			EDN_Interact.MarkDirty();
		if (m_wSoBusy)
			m_wSoBusy.SetText(EDN_Lang.Tr(string.Format("Reading the equipment of the game and the mods: %1 %%", EDN_Gear.Percent())));

		if (!m_wSoEdit || m_wSoEdit.GetValue() == m_sSoSearch)
			return;

		m_sSoSearch = m_wSoEdit.GetValue();
		m_iSoPage = 0;
		m_bSoFocus = m_wSoEdit.IsInWriteMode();
		EDN_Interact.MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	// The picture follows the mouse while the button is held on it.
	protected void TurnSoldier()
	{
		if (!m_bSoTurn || !m_wSoLook)
			return;

		int mx;
		int my;
		WidgetManager.GetMousePos(mx, my);
		if (mx == m_iTurnX && my == m_iTurnY)
			return;

		EDN_Model.Turn((mx - m_iTurnX) * 0.5, (my - m_iTurnY) * 0.2);
		m_iTurnX = mx;
		m_iTurnY = my;
		EDN_Model.Draw(m_wSoLook);
	}

	//------------------------------------------------------------------------------------------------
	// Dims what is behind and swallows the clicks; returns the frame of the window.
	protected Widget MakeWindowHost(string blockName, float dim)
	{
		WorkspaceWidget ws = GetGame().GetWorkspace();
		Widget back = ws.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 10, m_wRoot);
		FrameSlot.SetPos(back, 0, 0);
		FrameSlot.SetSize(back, m_fW, m_fH);
		MakePanel(back, 0, 0, m_fW, m_fH, new Color(0, 0, 0, dim));
		Widget blocker = ws.CreateWidget(WidgetType.ButtonWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND, new Color(1, 1, 1, 0), 1, back);
		blocker.SetName(blockName);
		FrameSlot.SetPos(blocker, 0, 0);
		FrameSlot.SetSize(blocker, m_fW, m_fH);
		blocker.AddHandler(this);

		Widget host = ws.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 11, m_wRoot);
		FrameSlot.SetPos(host, 0, 0);
		FrameSlot.SetSize(host, m_fW, m_fH);
		return host;
	}

	//------------------------------------------------------------------------------------------------
	protected ItemPreviewWidget MakePicture(Widget host, float x, float y, float w, float h)
	{
		MakeBlock(host, x, y, w, h, new Color(0.08, 0.08, 0.08, 1));
		ItemPreviewWidget picture = ItemPreviewWidget.Cast(GetGame().GetWorkspace().CreateWidget(GameWidgetType.ItemPreviewWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.IGNORE_CURSOR, Color.White, 6, host));
		if (!picture)
			return null;

		float size = Math.Min(w, h);
		FrameSlot.SetPos(picture, x + (w - size) * 0.5, y + (h - size) * 0.5);
		FrameSlot.SetSize(picture, size, size);
		return picture;
	}

	//------------------------------------------------------------------------------------------------
	// "prefab:count,..." as lines "6 x Name".
	protected void MakeItemLines(Widget host, string items, float x, float y, float w, int limit)
	{
		array<string> pieces = {};
		items.Split(",", pieces, true);
		foreach (int i, string piece : pieces)
		{
			if (i == limit - 1 && pieces.Count() > limit)
			{
				MakeText(host, string.Format("(+%1 more)", pieces.Count() - i), x, y + i * 20, w, 20, 12, false, new Color(0.6, 0.6, 0.6, 1));
				return;
			}
			array<string> halves = {};
			piece.Split(":", halves, true);
			if (halves.Count() < 2)
				continue;
			string line = EDN_Gear.ShortName(halves[0]);
			if (halves[1] != "1")
				line = halves[1] + " x " + line;
			MakeText(host, EDN_Lang.RAW + line, x, y + i * 20, w, 20, 12, false, new Color(0.85, 0.85, 0.85, 1));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static string YesNo(bool value)
	{
		if (value)
			return "YES";
		return "NO";
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildSoldiers()
	{
		Widget host = MakeWindowHost("edn_so_block", 0.45);
		EDN_Item box = EDN_Scenario.Find(m_iSoBox);
		EDN_Soldier soldier = EDN_Soldiers.Find(m_iSoldier);

		// Without room for the picture the lists alone are shown.
		bool picture = m_fW >= 1580;
		float dw = 1150;
		if (picture)
			dw = 1560;
		float dh = 790;
		dh = 836;
		float dx = (m_fW - dw) * 0.5;
		float dy = Math.Max(TOP_H + 4, (m_fH - dh) * 0.5);
		Color white = new Color(1, 1, 1, 1);
		Color dim = new Color(0.8, 0.8, 0.8, 1);
		Color hint = new Color(0.6, 0.6, 0.6, 1);

		MakeBlock(host, dx, dy, dw, dh, new Color(0.14, 0.14, 0.14, 1));
		MakeBlock(host, dx, dy, dw, 36, new Color(0.20, 0.20, 0.20, 1));
		MakeText(host, "CONFIGURED SOLDIERS", dx + 16, dy, 400, 36, 18, false, white);
		MakeText(host, EDN_Interact.GetStatus(), dx + 430, dy, dw - 730, 36, 13, false, new Color(1, 0.75, 0.3, 1));
		MakeButton(host, "edn_so_files", "EXPORT / IMPORT", dx + dw - 282, dy + 4, 158, 28, 13);
		MakeButton(host, "edn_so_close", "DONE", dx + dw - 116, dy + 4, 104, 28);

		float top = dy + 46;
		MakeBlock(host, dx, dy + 36, dw, 44, new Color(0.17, 0.22, 0.17, 1));
		string boxName = EDN_Words.Name(EDN_Palette.LabelOf(EDN_Palette.PathOf(BoxModel())));
		bool spawn = box && box.m_iCat == EDN_ECat.SYSTEM;
		if (spawn)
			MakeText(host, Say("SPAWN POINT: ", "PUNTO DE APARICIÓN: ") + EDN_Scenario.TitleOf(box), dx + 16, dy + 43, 324, 30, 13, false, white);
		else
			MakeButton(host, "edn_so_kind_98", EDN_Lang.RAW + EDN_Lang.Tr("BOX:") + " " + boxName, dx + 16, dy + 43, 324, 30, 13, true);
		if (!box)
		{
			MakeButton(host, "edn_so_boxput", "PLACE THIS BOX ON THE MAP", dx + 350, dy + 43, 266, 30, 13);
			MakeText(host, "The players take the configured soldiers from it. Press BOX to choose another type.", dx + 640, dy + 43, dw - 656, 30, 13, false, dim);
			top += 44;
		}
		else
		{
			MakeButton(host, "edn_so_all", "OFFER ALL", dx + 350, dy + 43, 130, 30, 13);
			MakeButton(host, "edn_so_none", "OFFER NONE", dx + 486, dy + 43, 130, 30, 13);
			if (spawn)
				MakeText(host, Say("The players appear with the equipment of the soldiers marked YES.", "Los jugadores aparecen con el equipo de los soldados marcados con SÍ."), dx + 640, dy + 43, dw - 656, 30, 13, false, dim);
			else
				MakeButton(host, "edn_so_use1", "TAKE THE EQUIPMENT: " + YesNo(box.m_iOfferUse & EDN_Boxes.EQUIP), dx + 640, dy + 43, 240, 30, 13);
			if (!spawn)
				MakeButton(host, "edn_so_use2", "SOLDIER JOINS THE PLAYER: " + YesNo(box.m_iOfferUse & EDN_Boxes.RECRUIT), dx + 886, dy + 43, 250, 30, 13);
			top += 44;
		}

		if (m_bSoSquads)
		{
			BuildSquads(host, dx, dy, dw, dh, top, picture);
			return;
		}

		// 1. The soldiers
		float ax = dx + 16;
		if (box)
			MakeText(host, string.Format("SOLDIERS (%1)", EDN_Soldiers.Count()), ax, top, 160, 24, 14, false, dim);
		else
			MakeSoldierTabs(host, ax, top);
		string offered = "In the box";
		if (spawn)
			offered = Say("Offered", "Se ofrece");
		if (box)
			MakeText(host, offered, ax + 170, top, 80, 24, 12, true, dim);
		for (int i = 0; i < EDN_Soldiers.Count(); i++)
		{
			EDN_Soldier row = EDN_Soldiers.Get(i);
			float ry = top + 28 + i * 27;
			float rw = 250;
			if (box)
			{
				rw = 194;
				MakeButton(host, "edn_so_off_" + row.m_iId, YesNo(box.m_aOffer.Find(row.m_iId) >= 0), ax + 198, ry, 52, 25, 12);
			}
			MakeButton(host, "edn_so_sel_" + row.m_iId, EDN_Lang.RAW + row.m_sName, ax, ry, rw, 25, 13, true);
		}
		if (EDN_Soldiers.Count() == 0)
			MakeNote(host, "No soldiers yet. Press NEW, choose a character on the right and change what he wears and carries.", ax, top + 28, 250, 80, 13, false, hint);
		float ab = dy + dh - 76;
		MakeButton(host, "edn_so_new", "NEW", ax, ab, 80, 28, 13);
		MakeButton(host, "edn_so_copy", "COPY", ax + 85, ab, 80, 28, 13);
		MakeButton(host, "edn_so_del", "DELETE", ax + 170, ab, 80, 28, 13);
		MakeButton(host, "edn_so_place", "PLACE ON THE MAP", ax, ab + 32, 250, 28, 13);

		// 2. The chosen one
		float bx = dx + 284;
		float bw = 440;
		float y = top;
		if (soldier)
		{
			MakeText(host, "NAME", bx, y, 120, 28, 13, false, dim);
			m_wSoName = MakeEdit(host, bx + 124, y, bw - 124, 28, soldier.m_sName, m_bSoNameFocus, "edn_ed_soname");
			m_sSoNameShown = soldier.m_sName;
			m_bSoNameFocus = false;
			y += 32;
			MakeText(host, EDN_Gear.KindName(EDN_Gear.CHARACTER), bx, y, 120, 26, 13, false, dim);
			MakeButton(host, "edn_so_kind_99", EDN_Lang.RAW + EDN_Words.Name(EDN_Palette.LabelOf(EDN_Palette.PathOf(soldier.m_sBase))), bx + 124, y, bw - 124, 26, 12, true);
			y += 34;

			for (int slot = 0; slot < EDN_Gear.SLOT_COUNT; slot++)
			{
				string chosen = soldier.m_aSlots[slot];
				string text = "(nothing)";
				if (chosen.IsEmpty())
				{
					string worn = EDN_Model.WornPrefab(slot);
					if (!worn.IsEmpty())
						text = EDN_Lang.RAW + EDN_Gear.ShortName(worn);
				}
				else if (chosen != EDN_Soldiers.NOTHING)
				{
					text = EDN_Lang.RAW + EDN_Gear.ShortName(chosen);
				}
				Color tone = dim;
				if (!chosen.IsEmpty())
					tone = new Color(1, 0.75, 0.3, 1);
				MakeText(host, EDN_Gear.KindName(slot), bx, y, 120, 26, 13, false, tone);
				MakeButton(host, "edn_so_kind_" + slot, text, bx + 124, y, bw - 124, 26, 12, true);
				y += 28;
			}

			y += 6;
			MakeText(host, "ADD THINGS", bx, y, 120, 26, 13, false, dim);
			float kw = (bw - 124 - 12) / 4;
			for (int kind = EDN_Gear.AMMO; kind <= EDN_Gear.OTHER; kind++)
			{
				string kindText = EDN_Gear.KindName(kind);
				if (kind == EDN_Gear.AMMO)
					kindText = EDN_Gear.ShortKind(kind);
				else if (kind == EDN_Gear.OTHER)
					kindText = EDN_Gear.ShortKind(kind);
				MakeButton(host, "edn_so_kind_" + kind, kindText, bx + 124 + (kind - EDN_Gear.AMMO) * (kw + 4), y, kw, 26, 11);
			}
			y += 30;
			int shown = 8;
			for (int e = 0; e < soldier.m_aExtra.Count() && e < shown; e++)
			{
				MakeText(host, string.Format("%1 x", soldier.m_aExtraQty[e]), bx, y, 40, 24, 13, false, white);
				MakeText(host, EDN_Lang.RAW + EDN_Gear.ShortName(soldier.m_aExtra[e]), bx + 44, y, bw - 120, 24, 12, false, white);
				MakeButton(host, "edn_so_less_" + e, "-", bx + bw - 66, y, 30, 24, 14);
				MakeButton(host, "edn_so_more_" + e, "+", bx + bw - 32, y, 30, 24, 14);
				y += 26;
			}
			if (soldier.m_aExtra.IsEmpty())
				MakeText(host, "Nothing added to what he already carries.", bx, y, bw, 22, 12, false, hint);
			if (EDN_Model.IsReady() && EDN_Model.GetRefused() > 0)
				MakeText(host, string.Format("%1 things do not fit: give him a bigger backpack or fewer things.", EDN_Model.GetRefused()), bx, dy + dh - 34, bw, 22, 12, false, new Color(1, 0.4, 0.3, 1));
		}

		if (m_bSoFiles)
			BuildSoldierFiles(host, dx + 742, top, 392, dy + dh);
		else
			BuildSoldierChoices(host, soldier, dx + 742, top, 392, dy + dh);

		// 4. How he looks, and everything he has
		if (soldier)
			EDN_Model.Want(soldier);
		float px = dx + 1152;
		float pw = dw - 1152 - 16;
		if (picture && m_iSoKind == 98 && !m_bSoFiles)
		{
			MakeBlock(host, px, top, pw, 392, new Color(0.08, 0.08, 0.08, 1));
			EDN_Preview.ShowBox(host, px, top, pw, 392, EDN_Scenario.Resolve(BoxModel()));
			return;
		}
		if (!picture || !soldier)
			return;

		ItemPreviewWidget look = MakePicture(host, px, top, pw, 392);
		if (EDN_Model.IsReady())
			EDN_Model.Draw(look);
		else
			MakeText(host, "Getting dressed...", px + 10, top + 180, pw - 20, 24, 13, false, dim);
		m_wSoLook = look;
		Widget turn = GetGame().GetWorkspace().CreateWidget(WidgetType.ButtonWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND, new Color(1, 1, 1, 0), 8, host);
		turn.SetName("edn_so_look");
		FrameSlot.SetPos(turn, px, top);
		FrameSlot.SetSize(turn, pw, 392);
		turn.AddHandler(this);
		MakeText(host, "Drag to turn him", px, top + 368, pw - 8, 22, 12, true, hint).SetZOrder(7);
		MakeText(host, "ALL HE HAS", px, top + 398, pw, 24, 13, false, dim);
		int fit = Math.Floor((dy + dh - 12 - (top + 424)) / 20);
		MakeItemLines(host, EDN_Model.GetItems(), px, top + 424, pw, fit);
	}

	//------------------------------------------------------------------------------------------------
	// Own groups
	//------------------------------------------------------------------------------------------------
	protected void OpenSquads()
	{
		OpenSoldiers(m_iSoldier, 0);
		m_bSoSquads = true;
		m_bSoPlain = EDN_Soldiers.Count() == 0;
		m_iSoKind = 99;
		if (!EDN_Squads.Find(m_iSquad))
			ChooseSquad(0);
	}

	//------------------------------------------------------------------------------------------------
	// 0 = the first one
	protected void ChooseSquad(int id)
	{
		m_iSquad = id;
		m_iMember = 0;
		if (id == 0 && EDN_Squads.Count() > 0)
			m_iSquad = EDN_Squads.Get(0).m_iId;
	}

	//------------------------------------------------------------------------------------------------
	protected void ArmSquad(EDN_Squad squad)
	{
		if (!squad)
			return;

		int leader = EDN_Squads.PaletteOf(squad);
		if (squad.m_aMembers.IsEmpty())
		{
			EDN_Interact.SetStatus(Say("The group is empty: add soldiers to it first.", "El grupo está vacío: añádele soldados primero."));
			return;
		}
		if (leader < 0)
		{
			EDN_Interact.SetStatus(Say("Its characters belong to a mod that is not loaded.", "Sus personajes son de un mod que no está cargado."));
			return;
		}

		if (m_bSoldiers)
			CloseSoldiers();
		EDN_Interact.s_iArmed = leader;
		EDN_Interact.s_iPlaceSquad = squad.m_iId;
		EDN_Interact.s_iPlaceSoldier = 0;
		EDN_Interact.s_bPlaceBox = false;
		string hint = ": click the terrain. Hold Shift to place several.";
		if (EDN_Lang.IsSpanish())
			hint = ": haz clic en el terreno. Mantén Mayús para colocar varios.";
		EDN_Interact.SetStatus(Say("Placing ", "Colocando ") + squad.m_sName + hint);
	}

	//------------------------------------------------------------------------------------------------
	protected void MakeSoldierTabs(Widget host, float x, float y)
	{
		MakeButton(host, "edn_so_tab_0", Say("SOLDIERS", "SOLDADOS") + " (" + EDN_Soldiers.Count() + ")", x, y - 2, 123, 26, 12);
		MakeButton(host, "edn_so_tab_1", Say("GROUPS", "GRUPOS") + " (" + EDN_Squads.Count() + ")", x + 127, y - 2, 123, 26, 12);
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildSquads(Widget host, float dx, float dy, float dw, float dh, float top, bool picture)
	{
		Color dim = new Color(0.8, 0.8, 0.8, 1);
		Color hint = new Color(0.6, 0.6, 0.6, 1);
		Color gold = new Color(1, 0.75, 0.3, 1);
		if (!EDN_Squads.Find(m_iSquad))
			ChooseSquad(0);
		EDN_Squad squad = EDN_Squads.Find(m_iSquad);

		// 1. The groups
		float ax = dx + 16;
		MakeSoldierTabs(host, ax, top);
		for (int i = 0; i < EDN_Squads.Count(); i++)
		{
			EDN_Squad row = EDN_Squads.Get(i);
			MakeButton(host, "edn_so_sqsel_" + row.m_iId, EDN_Lang.RAW + row.m_sName + " (" + row.m_aMembers.Count() + ")", ax, top + 28 + i * 27, 250, 25, 13, true);
		}
		if (!squad)
			MakeNote(host, Say("No groups yet. Press NEW and add soldiers from the list on the right.", "Aún no hay grupos. Pulsa NUEVO y añade soldados de la lista de la derecha."), ax, top + 28, 250, 80, 13, false, hint);
		float ab = dy + dh - 76;
		MakeButton(host, "edn_so_new", "NEW", ax, ab, 80, 28, 13);
		MakeButton(host, "edn_so_copy", "COPY", ax + 85, ab, 80, 28, 13);
		MakeButton(host, "edn_so_del", "DELETE", ax + 170, ab, 80, 28, 13);
		MakeButton(host, "edn_so_place", "PLACE ON THE MAP", ax, ab + 32, 250, 28, 13);

		// 2. The soldiers of the chosen one
		float bx = dx + 284;
		float bw = 440;
		float y = top;
		if (squad)
		{
			MakeText(host, "NAME", bx, y, 120, 28, 13, false, dim);
			m_wSoName = MakeEdit(host, bx + 124, y, bw - 124, 28, squad.m_sName, m_bSoNameFocus, "edn_ed_soname");
			m_sSoNameShown = squad.m_sName;
			m_bSoNameFocus = false;
			y += 36;
			m_iMember = Math.ClampInt(m_iMember, 0, Math.Max(0, squad.m_aMembers.Count() - 1));
			foreach (int m, string member : squad.m_aMembers)
			{
				string rank = string.Format("%1", m + 1);
				Color tone = dim;
				if (m == 0)
				{
					rank = Say("LEADER", "LÍDER");
					tone = gold;
				}
				MakeText(host, rank, bx, y, 60, 26, 12, false, tone);
				MakeButton(host, "edn_so_mbsel_" + m, EDN_Lang.RAW + EDN_Squads.MemberName(member), bx + 64, y, bw - 64 - 226, 26, 12, true);
				MakeButton(host, "edn_so_mbkit_" + m, Say("EQUIPMENT", "EQUIPO"), bx + bw - 222, y, 72, 26, 12);
				MakeButton(host, "edn_so_mbup_" + m, Say("UP", "SUBIR"), bx + bw - 146, y, 66, 26, 12);
				MakeButton(host, "edn_so_mbdel_" + m, "-", bx + bw - 76, y, 36, 26, 14);
				MakeButton(host, "edn_so_mbadd_" + m, "+", bx + bw - 36, y, 36, 26, 14);
				y += 28;
			}
			if (squad.m_aMembers.IsEmpty())
				MakeNote(host, Say("Click a soldier on the right to add him. The first one is the leader.", "Haz clic en un soldado de la derecha para añadirlo. El primero es el líder."), bx, y, bw, 44, 13, false, hint);
			else
				MakeNote(host, Say("CAREFUL: changes to this list only count for the groups you place from now on. Those on the map stay as they are: delete them and place the group again.", "OJO: los cambios en esta lista solo valen para los grupos que coloques a partir de ahora. Los que ya están en el mapa siguen igual: bórralos y coloca el grupo otra vez."), bx, dy + dh - 60, bw, 50, 12, false, gold);
		}

		if (m_bSoFiles)
			BuildSoldierFiles(host, dx + 742, top, 392, dy + dh);
		else if (squad)
			BuildSquadChoices(host, dx + 742, top, 392, dy + dh);

		// 4. How the marked one looks
		if (!picture || !squad || squad.m_aMembers.IsEmpty())
			return;

		string shown = squad.m_aMembers[m_iMember];
		EDN_Soldier soldier = EDN_Squads.SoldierOf(shown);
		if (!soldier)
		{
			string prefab = EDN_Squads.BaseOf(shown);
			if (prefab.IsEmpty())
				return;
			if (!m_PlainLook || m_PlainLook.m_sBase != prefab)
			{
				m_PlainLook = new EDN_Soldier();
				m_PlainLook.m_sBase = prefab;
			}
			soldier = m_PlainLook;
		}
		EDN_Model.Want(soldier);
		float px = dx + 1152;
		float pw = dw - 1152 - 16;
		ItemPreviewWidget look = MakePicture(host, px, top, pw, 392);
		if (EDN_Model.IsReady())
			EDN_Model.Draw(look);
		else
			MakeText(host, "Getting dressed...", px + 10, top + 180, pw - 20, 24, 13, false, dim);
		MakeText(host, "ALL HE HAS", px, top + 398, pw, 24, 13, false, dim);
		int fit = Math.Floor((dy + dh - 12 - (top + 424)) / 20);
		MakeItemLines(host, EDN_Model.GetItems(), px, top + 424, pw, fit);
	}

	//------------------------------------------------------------------------------------------------
	// 3. Who can join: the configured soldiers, or any character
	protected void BuildSquadChoices(Widget host, float x, float top, float w, float bottom)
	{
		float half = w * 0.5 - 2;
		MakeButton(host, "edn_so_own", Say("MY SOLDIERS", "MIS SOLDADOS") + " (" + EDN_Soldiers.Count() + ")", x, top, half, 28, 12);
		MakeButton(host, "edn_so_plain", Say("ALL CHARACTERS", "TODOS LOS PERSONAJES"), x + half + 4, top, half, 28, 12);
		if (m_bSoPlain)
		{
			BuildSoldierChoices(host, null, x, top + 34, w, bottom);
			return;
		}

		for (int i = 0; i < EDN_Soldiers.Count(); i++)
		{
			EDN_Soldier soldier = EDN_Soldiers.Get(i);
			MakeButton(host, "edn_so_join_" + soldier.m_iId, EDN_Lang.RAW + soldier.m_sName, x, top + 38 + i * 27, w, 25, 12, true);
		}
		if (EDN_Soldiers.Count() == 0)
			MakeNote(host, Say("No configured soldiers yet: make them in the SOLDIERS tab.", "Aún no hay soldados configurados: créalos en la pestaña SOLDADOS."), x, top + 38, w, 44, 13, false, new Color(0.6, 0.6, 0.6, 1));
	}

	//------------------------------------------------------------------------------------------------
	protected void AddMember(EDN_Squad squad, string member)
	{
		if (!squad)
			return;

		if (squad.m_aMembers.Count() >= EDN_Squads.MAX_MEMBERS)
		{
			EDN_Interact.SetStatus(Say("The group is full.", "El grupo está lleno."));
			return;
		}
		m_iMember = squad.m_aMembers.Insert(member);
		WarnPlaced();
	}

	//------------------------------------------------------------------------------------------------
	// Opens the equipment of a member. A plain character becomes a configured soldier first.
	protected void EditMember(notnull EDN_Squad squad, int at)
	{
		m_iMember = at;
		string member = squad.m_aMembers[at];
		EDN_Soldier soldier = EDN_Squads.SoldierOf(member);
		string told = Say("Changes count for every soldier %1, also in other groups and on the map. GROUPS goes back.", "Los cambios valen para todos los soldados %1, también en otros grupos y en el mapa. GRUPOS vuelve atrás.");
		if (!soldier)
		{
			string prefab = EDN_Squads.BaseOf(member);
			if (prefab.IsEmpty())
				return;

			string label = EDN_Squads.MemberName(member);
			string name = label;
			for (int n = 2; EDN_Soldiers.HasName(name); n++)
			{
				name = label + " " + n;
			}
			soldier = EDN_Soldiers.Add(prefab, EDN_Squads.SideOfPrefab(prefab), name);
			if (!soldier)
			{
				EDN_Interact.SetStatus("The list of soldiers is full.");
				return;
			}
			squad.m_aMembers[at] = soldier.m_iId.ToString();
			told = Say("New configured soldier for this group: %1. Groups already on the map stay as they are. GROUPS goes back.", "Nuevo soldado configurado para este grupo: %1. Los grupos que ya están en el mapa siguen igual. GRUPOS vuelve atrás.");
		}
		m_wSoName = null;
		m_wSoEdit = null;
		OpenSoldiers(soldier.m_iId, 0);
		EDN_Interact.SetStatus(string.Format(told, soldier.m_sName));
	}

	//------------------------------------------------------------------------------------------------
	// The placed groups are units of their own: a change of the list does not reach them.
	protected void WarnPlaced()
	{
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			if (EDN_Scenario.Get(i).m_iCat != EDN_ECat.UNIT)
				continue;

			EDN_Interact.SetStatus(Say("List changed. The groups already on the map stay as they are.", "Lista cambiada. Los grupos que ya están en el mapa siguen igual."));
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	// False when the button is not about the groups.
	protected bool OnSquadClick(string name)
	{
		if (Is(name, "edn_so_tab_"))
		{
			m_wSoName = null;
			m_wSoEdit = null;
			bool files = m_bSoFiles;
			if (name == "edn_so_tab_1")
				OpenSquads();
			else
				OpenSoldiers(m_iSoldier, 0);
			m_bSoFiles = files;
			return true;
		}
		if (!m_bSoSquads)
			return false;

		// The box belongs to the soldiers.
		if (Is(name, "edn_so_kind_"))
		{
			m_bSoSquads = false;
			return false;
		}

		EDN_Squad squad = EDN_Squads.Find(m_iSquad);
		if (name == "edn_so_new" || name == "edn_so_copy")
		{
			EDN_Squad fresh;
			if (name == "edn_so_new")
				fresh = EDN_Squads.Add(EDN_Lang.Tr(Say("Group", "Grupo")) + " " + (EDN_Squads.Count() + 1));
			else if (squad)
				fresh = EDN_Squads.Duplicate(squad);
			else
				return true;

			if (!fresh)
			{
				EDN_Interact.SetStatus(Say("The list of groups is full.", "La lista de grupos está llena."));
				return true;
			}
			ChooseSquad(fresh.m_iId);
			m_bSoFiles = false;
			m_bSoNameFocus = name == "edn_so_new";
			return true;
		}
		if (name == "edn_so_del")
		{
			if (squad)
			{
				EDN_Squads.Drop(m_iSquad);
				ChooseSquad(0);
				EDN_Interact.SetStatus(Say("Group deleted. UNDO brings it back.", "Grupo borrado. DESHACER lo recupera."));
			}
			return true;
		}
		if (name == "edn_so_place")
		{
			ArmSquad(squad);
			return true;
		}
		if (Is(name, "edn_so_sqsel_"))
		{
			ChooseSquad(Num(name, "edn_so_sqsel_"));
			return true;
		}
		if (name == "edn_so_own" || name == "edn_so_plain")
		{
			m_bSoPlain = name == "edn_so_plain";
			m_iSoPage = 0;
			return true;
		}
		if (Is(name, "edn_so_join_"))
		{
			AddMember(squad, Num(name, "edn_so_join_").ToString());
			return true;
		}
		if (Is(name, "edn_so_pick_"))
		{
			string label;
			string prefab;
			int cat;
			int side;
			EDN_Palette.Get(Num(name, "edn_so_pick_"), label, prefab, cat, side);
			AddMember(squad, prefab);
			return true;
		}
		if (!Is(name, "edn_so_mb") || !squad)
			return false;

		array<string> actions = {"edn_so_mbsel_", "edn_so_mbup_", "edn_so_mbdel_", "edn_so_mbadd_", "edn_so_mbkit_"};
		foreach (int action, string prefix : actions)
		{
			if (!Is(name, prefix))
				continue;

			int at = Num(name, prefix);
			if (at < 0 || at >= squad.m_aMembers.Count())
				return true;

			if (action == 0)
				m_iMember = at;
			else if (action == 2)
			{
				squad.m_aMembers.RemoveOrdered(at);
				WarnPlaced();
			}
			else if (action == 3 && squad.m_aMembers.Count() < EDN_Squads.MAX_MEMBERS)
			{
				squad.m_aMembers.InsertAt(squad.m_aMembers[at], at + 1);
				WarnPlaced();
			}
			else if (action == 3)
				AddMember(squad, squad.m_aMembers[at]);
			else if (action == 4)
				EditMember(squad, at);
			else if (at > 0)
			{
				squad.m_aMembers.SwapItems(at, at - 1);
				m_iMember = at - 1;
				WarnPlaced();
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// 3, when EXPORT / IMPORT is on: the soldiers as files of their own, for other missions and other people
	protected void BuildSoldierFiles(Widget host, float x, float top, float w, float bottom)
	{
		Color dim = new Color(0.8, 0.8, 0.8, 1);
		Color hint = new Color(0.6, 0.6, 0.6, 1);
		float half = w * 0.5 - 2;
		MakeText(host, "EXPORT TO A FILE", x, top, w, 24, 14, false, dim);
		m_wSoFile = MakeEdit(host, x, top + 26, w, 28, m_sSoFile, false, "edn_ed_sofile");
		MakeButton(host, "edn_so_fall", "EXPORT ALL", x, top + 58, half, 28, 13);
		MakeButton(host, "edn_so_fone", "EXPORT THE CHOSEN ONE", x + half + 4, top + 58, half, 28, 13);

		MakeText(host, "WITHOUT FILES", x, top + 96, w, 24, 14, false, dim);
		MakeButton(host, "edn_so_fcopy", "COPY ALL AS TEXT", x, top + 122, half, 28, 13);
		MakeButton(host, "edn_so_fpaste", "PASTE SOLDIERS", x + half + 4, top + 122, half, 28, 13);
		MakeNote(host, m_sSoNote, x, top + 156, w, 40, 13, false, new Color(1, 0.75, 0.3, 1));

		array<string> names = {};
		EDN_Soldiers.FileNames(names);
		int perPage = Math.Floor((bottom - top - 330) / 27);
		int pages = Math.Max(1, (names.Count() + perPage - 1) / perPage);
		m_iSoPage = Math.ClampInt(m_iSoPage, 0, pages - 1);
		MakeText(host, "IMPORT: click a file", x, top + 200, w - 110, 24, 14, false, dim);
		MakeText(host, string.Format("Page %1 of %2", m_iSoPage + 1, pages), x + w - 110, top + 200, 110, 24, 12, true, dim);
		for (int r = 0; r < perPage && m_iSoPage * perPage + r < names.Count(); r++)
		{
			int at = m_iSoPage * perPage + r;
			MakeButton(host, "edn_so_file_" + at, EDN_Lang.RAW + names[at], x, top + 228 + r * 27, w, 25, 13, true);
		}
		if (names.IsEmpty())
			MakeText(host, "No files yet.", x, top + 228, w, 24, 13, false, hint);
		MakeNote(host, "The files are on this PC, in profile/EdenSoldiers. Importing adds to the list and changes nothing that is there.", x, bottom - 84, w, 38, 12, false, hint);
		MakeButton(host, "edn_so_prev", "< PAGE", x, bottom - 42, 120, 28, 13);
		MakeButton(host, "edn_so_next", "PAGE >", x + 126, bottom - 42, 120, 28, 13);
	}

	//------------------------------------------------------------------------------------------------
	// 3. What can be chosen for the marked slot
	// Model of the box: the one of the open box, or the one that is going to be placed.
	protected string BoxModel()
	{
		EDN_Item box = EDN_Scenario.Find(m_iSoBox);
		if (box)
			return box.m_sPrefab;
		if (m_sSoBoxModel.IsEmpty())
			m_sSoBoxModel = "Prefabs/Props/Military/Arsenal/ArsenalBoxes/US/ArsenalBox_US.et";
		return m_sSoBoxModel;
	}

	//------------------------------------------------------------------------------------------------
	protected void FindBoxes(string source, notnull array<int> found)
	{
		string props = "Prefabs/Props/";
		array<string> models = {
			"Military/Arsenal/ArsenalBoxes/US/ArsenalBox_US.et", "Military/Arsenal/ArsenalBoxes/USSR/ArsenalBox_USSR.et",
			"Military/Arsenal/ArsenalBoxes/FIA/ArsenalBox_FIA.et", "Military/SupplyBox/SupplyCrate/SupplyCrate_01/SupplyCrate_01_storage.et",
			"Military/AmmoBoxes/EquipmentBoxStack/US/EquipmentBoxStack_US_01_V1.et", "Military/AmmoBoxes/EquipmentBoxStack/FIA/EquipmentBoxStack_FIA_01_V1.et",
			"Crates/BoxWooden_01.et", "Crates/CrateWooden_01_plain.et", "Crates/CrateWooden_01_blue.et",
			"Crates/Crate_01_green.et", "Crates/Crate_01_brown.et", "Crates/Crate_01_ivory.et", "Crates/Crate_01_white.et",
			"Crates/Crate_01_yellow.et", "Crates/Crate_01_orange.et", "Crates/Crate_01_red.et",
			"Industrial/Pallets/MarsBox_01_green.et", "Industrial/Pallets/MarsBox_01_blue.et", "Industrial/Pallets/MarsBox_01_white.et", "Industrial/Pallets/MarsBox_01_wood.et",
			"Industrial/ToolBox_01/ToolBox_01_grey.et", "Industrial/ToolBox_01/ToolBox_01_red.et", "Industrial/ToolBox_02/ToolBox_02_lightblue.et",
			"Furniture/Chest_01.et"
		};
		foreach (string model : models)
		{
			int index = EDN_Palette.IndexOf(props + model);
			if (index >= 0 && (source.IsEmpty() || source == EDN_Palette.VANILLA))
				found.Insert(index);
		}

		// The mods: what is called like a box.
		array<int> objects = {};
		if (source != EDN_Palette.VANILLA)
			EDN_Palette.Search(string.Empty, EDN_ECat.OBJECT, -1, source, 20000, objects);
		foreach (int object : objects)
		{
			if (EDN_Palette.GetSource(object) != EDN_Palette.VANILLA && IsBoxName(EDN_Palette.GetPrefab(object)))
				found.Insert(object);
		}

		if (m_sSoSearch.IsEmpty())
			return;

		for (int i = found.Count() - 1; i >= 0; i--)
		{
			if (!MatchesSearch(EDN_Palette.GetLabel(found[i]) + " " + EDN_Palette.Shown(found[i]), m_sSoSearch))
				found.RemoveOrdered(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsBoxName(string prefab)
	{
		string name = FilePath.StripPath(prefab);
		name.ToLower();
		array<string> others = {"mailbox", "fusebox", "postbox", "sandbox", "letterbox", "junctionbox", "switchbox", "electric", "phonebox", "boxing", "crater"};
		foreach (string other : others)
		{
			if (name.Contains(other))
				return false;
		}
		return name.Contains("box") || name.Contains("crate") || name.Contains("chest") || name.Contains("arsenal");
	}

	//------------------------------------------------------------------------------------------------
	// What fits the marked slot. source: only of this mod.
	protected void FindChoices(string source, notnull array<int> found)
	{
		if (m_iSoKind == 98)
			FindBoxes(source, found);
		else if (m_iSoKind == 99)
			EDN_Palette.Search(m_sSoSearch, EDN_ECat.UNIT, -1, source, 5000, found);
		else
			EDN_Gear.Search(m_iSoKind, m_sSoSearch, source, found);
	}

	//------------------------------------------------------------------------------------------------
	// The mods, and how many things for the marked slot each one has
	protected void BuildSoldierMods(Widget host, float x, float y, float w)
	{
		array<string> sources = {};
		EDN_Palette.GetSources(sources);
		for (int i = 0; i <= sources.Count() && i < 24; i++)
		{
			string source;
			string text = EDN_Lang.Tr("ALL MODS");
			if (i > 0)
			{
				source = sources[i - 1];
				text = source;
			}
			array<int> found = {};
			FindChoices(source, found);
			MakeButton(host, "edn_so_mod_" + i, EDN_Lang.RAW + text, x, y + i * 27, w, 25, 12, true);
			MakeText(host, found.Count().ToString(), x + w - 80, y + i * 27, 72, 25, 11, true, new Color(0.65, 0.75, 0.9, 1)).SetZOrder(5);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildSoldierChoices(Widget host, EDN_Soldier soldier, float x, float top, float w, float bottom)
	{
		m_wSoBusy = null;
		if (!soldier && m_iSoKind != 98 && !m_bSoSquads)
			return;

		Color dim = new Color(0.8, 0.8, 0.8, 1);
		bool boxes = m_iSoKind == 98;
		bool characters = m_iSoKind == 99 || boxes;	// from the palette
		string title = EDN_Gear.KindName(m_iSoKind);
		if (characters)
			title = EDN_Gear.KindName(EDN_Gear.CHARACTER);
		if (boxes)
			title = "TYPES OF BOX";
		m_wSoEdit = MakeEdit(host, x, top, w - 170, 28, m_sSoSearch, m_bSoFocus, "edn_ed_so");
		m_bSoFocus = false;
		string modText = EDN_Lang.Tr("ALL MODS");
		if (!m_sSoSource.IsEmpty())
			modText = m_sSoSource;
		MakeButton(host, "edn_so_mods", EDN_Lang.RAW + modText, x + w - 166, top, 166, 28, 12);
		if (m_bSoMods)
		{
			BuildSoldierMods(host, x, top + 32, w);
			return;
		}

		array<int> found = {};
		FindChoices(m_sSoSource, found);

		int perPage = Math.Floor((bottom - top - 164) / 27);
		int pages = Math.Max(1, (found.Count() + perPage - 1) / perPage);
		m_iSoPage = Math.ClampInt(m_iSoPage, 0, pages - 1);
		MakeText(host, string.Format("%1: %2", EDN_Lang.Tr(title), found.Count()), x, top + 32, w - 110, 24, 13, false, dim);
		MakeText(host, string.Format("Page %1 of %2", m_iSoPage + 1, pages), x + w - 110, top + 32, 110, 24, 12, true, dim);

		float y = top + 58;
		if (m_iSoKind < EDN_Gear.SLOT_COUNT)
		{
			MakeButton(host, "edn_so_same", "AS THE CHARACTER", x, y, w * 0.5 - 2, 26, 12);
			MakeButton(host, "edn_so_bare", "NOTHING", x + w * 0.5 + 2, y, w * 0.5 - 2, 26, 12);
		}
		y += 30;

		for (int r = 0; r < perPage; r++)
		{
			int at = m_iSoPage * perPage + r;
			if (at >= found.Count())
				break;

			string line;
			string from;
			if (characters)
			{
				line = EDN_Palette.Shown(found[at]);
				from = SideTag(found[at]) + "  " + EDN_Palette.GetSource(found[at]);
				if (boxes)
					from = string.Empty;
			}
			else
			{
				line = EDN_Gear.Shown(EDN_Gear.Get(found[at]));
				from = EDN_Gear.Get(found[at]).m_sSource;
				if (from == EDN_Palette.VANILLA)
					from = string.Empty;
			}
			MakeButton(host, "edn_so_pick_" + found[at], EDN_Lang.RAW + line, x, y + r * 27, w, 25, 12, true);
			if (!from.IsEmpty())
				MakeText(host, from, x + w - 160, y + r * 27, 152, 25, 11, true, new Color(0.65, 0.75, 0.9, 1)).SetZOrder(5);
		}
		MakeButton(host, "edn_so_prev", "< PAGE", x, bottom - 42, 120, 28, 13);
		MakeButton(host, "edn_so_next", "PAGE >", x + 126, bottom - 42, 120, 28, 13);
		if (EDN_Gear.IsBusy())
			m_wSoBusy = MakeText(host, "...", x, bottom - 68, w, 22, 12, false, new Color(1, 0.75, 0.3, 1));
	}

	//------------------------------------------------------------------------------------------------
	protected bool OnSoldierClick(string name)
	{
		CommitSoldierText();
		if (name == "edn_so_block" || name == "edn_so_look")
			return true;
		if (OnSquadClick(name))
		{
			EDN_Interact.MarkDirty();
			return true;
		}

		EDN_Soldier soldier = EDN_Soldiers.Find(m_iSoldier);
		EDN_Item box = EDN_Scenario.Find(m_iSoBox);
		bool changed;
		if (name == "edn_so_close")
		{
			CloseSoldiers();
		}
		else if (name == "edn_so_new")
		{
			string prefab;
			string label;
			EDN_Palette.CrewPrefab(0, EDN_Crew.SEAT_CARGO, string.Empty, prefab, label);
			EDN_Soldier fresh = EDN_Soldiers.Add(prefab, 0, string.Format(EDN_Lang.Tr("Soldier %1"), EDN_Soldiers.Count() + 1));
			if (!fresh)
				EDN_Interact.SetStatus("The list of soldiers is full.");
			else
			{
				m_iSoldier = fresh.m_iId;
				m_iSoKind = 99;
				m_sSoSearch = string.Empty;
				m_wSoEdit = null;
				m_bSoNameFocus = true;
				if (box)
					box.m_aOffer.Insert(fresh.m_iId);
			}
		}
		else if (name == "edn_so_copy" && soldier)
		{
			EDN_Soldier copy = EDN_Soldiers.Duplicate(soldier);
			if (!copy)
				EDN_Interact.SetStatus("The list of soldiers is full.");
			else
			{
				m_iSoldier = copy.m_iId;
				if (box)
					box.m_aOffer.Insert(copy.m_iId);
			}
		}
		else if (name == "edn_so_del" && soldier)
		{
			EDN_Soldiers.Remove(m_iSoldier);
			m_iSoldier = 0;
			if (EDN_Soldiers.Count() > 0)
				m_iSoldier = EDN_Soldiers.Get(0).m_iId;
			EDN_Interact.SetStatus("Soldier deleted. UNDO brings him back.");
		}
		else if (name == "edn_so_place" && soldier)
		{
			int palette = EDN_Palette.IndexOf(EDN_Palette.PathOf(soldier.m_sBase));
			if (palette < 0)
			{
				EDN_Interact.SetStatus("His character belongs to a mod that is not loaded.");
			}
			else
			{
				CloseSoldiers();
				EDN_Interact.s_iArmed = palette;
				EDN_Interact.s_iPlaceSquad = 0;
				EDN_Interact.s_iPlaceSoldier = soldier.m_iId;
				EDN_Interact.s_bPlaceBox = false;
				EDN_Interact.SetStatus("Placing " + soldier.m_sName + ": click the terrain. Hold Shift to place several.");
			}
		}
		else if (name == "edn_so_boxput")
		{
			int boxIndex = EDN_Palette.IndexOf(EDN_Palette.PathOf(BoxModel()));
			if (EDN_Soldiers.Count() == 0)
				EDN_Interact.SetStatus("Make a soldier first (NEW): the box offers the configured soldiers.");
			else if (boxIndex >= 0)
			{
				CloseSoldiers();
				EDN_Interact.s_iArmed = boxIndex;
				EDN_Interact.s_iPlaceSquad = 0;
				EDN_Interact.s_iPlaceSoldier = 0;
				EDN_Interact.s_bPlaceBox = true;
				EDN_Interact.SetStatus("Placing the box: click the terrain.");
			}
		}
		else if (Is(name, "edn_so_sel_"))
		{
			m_iSoldier = Num(name, "edn_so_sel_");
			if (m_iSoKind == 98)
				m_iSoKind = EDN_Gear.WEAPON1;
		}
		else if (Is(name, "edn_so_off_") && box)
		{
			int offered = Num(name, "edn_so_off_");
			if (box.m_aOffer.Find(offered) >= 0)
				box.m_aOffer.RemoveItem(offered);
			else
				box.m_aOffer.Insert(offered);
		}
		else if ((name == "edn_so_all" || name == "edn_so_none") && box)
		{
			box.m_aOffer.Clear();
			for (int i = 0; i < EDN_Soldiers.Count() && name == "edn_so_all"; i++)
			{
				box.m_aOffer.Insert(EDN_Soldiers.Get(i).m_iId);
			}
		}
		else if (Is(name, "edn_so_use") && box)
		{
			int use = box.m_iOfferUse ^ Num(name, "edn_so_use");
			if (use == 0)
				EDN_Interact.SetStatus("One of the two has to stay on.");
			else
				box.m_iOfferUse = use;
		}
		else if (name == "edn_so_mods")
		{
			m_bSoMods = !m_bSoMods;
		}
		else if (Is(name, "edn_so_mod_"))
		{
			array<string> sources = {};
			EDN_Palette.GetSources(sources);
			int mod = Num(name, "edn_so_mod_");
			m_sSoSource = string.Empty;
			if (mod > 0 && mod <= sources.Count())
				m_sSoSource = sources[mod - 1];
			m_bSoMods = false;
			m_iSoPage = 0;
		}
		else if (Is(name, "edn_so_kind_"))
		{
			m_bSoFiles = false;
			m_bSoMods = false;
			m_iSoKind = Num(name, "edn_so_kind_");
			m_iSoPage = 0;
			m_sSoSearch = string.Empty;
			m_wSoEdit = null;
		}
		else if (name == "edn_so_files")
		{
			m_bSoFiles = !m_bSoFiles;
			m_iSoPage = 0;
			m_sSoNote = string.Empty;
			m_sSoAsk = string.Empty;
			m_wSoEdit = null;
			m_sSoSearch = string.Empty;
			if (m_sSoFile.IsEmpty())
				m_sSoFile = EDN_Lang.Tr("My soldiers");
		}
		else if (name == "edn_so_fall" || name == "edn_so_fone")
		{
			string fileName = EDN_Scenario.CleanName(m_sSoFile);
			int only = 0;
			if (name == "edn_so_fone")
				only = m_iSoldier;
			if (name == "edn_so_fone" && m_bSoSquads)
				only = m_iSquad;
			string ask = name + fileName;
			if (EDN_Soldiers.Count() + EDN_Squads.Count() == 0 || name == "edn_so_fone" && only == 0)
				m_sSoNote = "There are no soldiers to export.";
			else if (fileName.IsEmpty())
				m_sSoNote = "Type a name for the file first.";
			else if (FileIO.FileExists(EDN_Soldiers.FilePathOf(fileName)) && m_sSoAsk != ask)
			{
				m_sSoNote = "That file exists. Press the same button again to overwrite it.";
				m_sSoAsk = ask;
			}
			else
			{
				m_sSoAsk = string.Empty;
				m_sSoFile = fileName;
				if (EDN_Soldiers.ExportFile(fileName, only))
					m_sSoNote = string.Format(EDN_Lang.Tr("Exported: profile/EdenSoldiers/%1.txt"), fileName);
				else
					m_sSoNote = "The file cannot be written.";
			}
		}
		else if (name == "edn_so_fcopy")
		{
			System.ExportToClipboard(EDN_Soldiers.ExportText(0));
			m_sSoNote = string.Format(EDN_Lang.Tr("%1 soldiers copied as text. Send it to anybody who edits."), EDN_Soldiers.Count());
		}
		else if (name == "edn_so_fpaste")
		{
			m_sSoNote = EDN_Soldiers.ImportText(System.ImportFromClipboard());
		}
		else if (Is(name, "edn_so_file_"))
		{
			array<string> files = {};
			EDN_Soldiers.FileNames(files);
			int chosenFile = Num(name, "edn_so_file_");
			if (chosenFile >= 0 && chosenFile < files.Count())
				m_sSoNote = EDN_Soldiers.ImportFile(files[chosenFile]);
			if (!EDN_Soldiers.Find(m_iSoldier) && EDN_Soldiers.Count() > 0)
				m_iSoldier = EDN_Soldiers.Get(0).m_iId;
		}
		else if (name == "edn_so_prev")
		{
			m_iSoPage--;
		}
		else if (name == "edn_so_next")
		{
			m_iSoPage++;
		}
		else if ((name == "edn_so_same" || name == "edn_so_bare") && soldier && m_iSoKind < EDN_Gear.SLOT_COUNT)
		{
			soldier.m_aSlots[m_iSoKind] = string.Empty;
			if (name == "edn_so_bare")
				soldier.m_aSlots[m_iSoKind] = EDN_Soldiers.NOTHING;
			changed = true;
		}
		else if (Is(name, "edn_so_pick_") && m_iSoKind == 98)
		{
			string boxLabel;
			string boxPrefab;
			int boxCat;
			int boxSide;
			EDN_Palette.Get(Num(name, "edn_so_pick_"), boxLabel, boxPrefab, boxCat, boxSide);
			m_sSoBoxModel = boxPrefab;
			if (box && box.m_iCat == EDN_ECat.OBJECT && !EDN_Scenario.SetModel(box, boxPrefab, boxLabel))
				EDN_Interact.SetStatus("Could not place " + boxLabel + " (see log).");
		}
		else if (Is(name, "edn_so_pick_") && soldier)
		{
			int picked = Num(name, "edn_so_pick_");
			if (m_iSoKind == 99)
			{
				string baseLabel;
				string basePrefab;
				int baseCat;
				int baseSide;
				EDN_Palette.Get(picked, baseLabel, basePrefab, baseCat, baseSide);
				soldier.m_sBase = basePrefab;
				soldier.m_iSide = baseSide;
			}
			else if (picked >= 0 && picked < EDN_Gear.Count())
			{
				string gear = EDN_Gear.Get(picked).m_sPrefab;
				if (m_iSoKind < EDN_Gear.SLOT_COUNT)
					soldier.m_aSlots[m_iSoKind] = gear;
				else
					EDN_Soldiers.ChangeExtra(soldier, gear, 1);
			}
			changed = true;
		}
		else if ((Is(name, "edn_so_less_") || Is(name, "edn_so_more_")) && soldier)
		{
			int delta = 1;
			int extra;
			if (Is(name, "edn_so_less_"))
			{
				delta = -1;
				extra = Num(name, "edn_so_less_");
			}
			else
			{
				extra = Num(name, "edn_so_more_");
			}
			if (extra >= 0 && extra < soldier.m_aExtra.Count())
				EDN_Soldiers.ChangeExtra(soldier, soldier.m_aExtra[extra], delta);
			changed = true;
		}
		else if (!Is(name, "edn_so_"))
			return false;

		if (changed)
			EDN_Soldiers.Refresh(m_iSoldier);
		EDN_Interact.MarkDirty();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildBottom()
	{
		MakeBlock(m_wRoot, 0, m_fH - BOTTOM_H, m_fW, BOTTOM_H, new Color(0.10, 0.10, 0.10, 0.96));
		MakeText(m_wRoot, EDN_Interact.GetStatus(), 14, m_fH - BOTTOM_H, m_fW - 28, BOTTOM_H, 14, false, new Color(1, 0.75, 0.3, 1));
	}

	//------------------------------------------------------------------------------------------------
	// Widget helpers
	//------------------------------------------------------------------------------------------------
	protected Widget MakeBlock(Widget parent, float x, float y, float w, float h, Color color)
	{
		Widget panel = GetGame().GetWorkspace().CreateWidget(WidgetType.ImageWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND, color, 0, parent);
		FrameSlot.SetPos(panel, x, y);
		FrameSlot.SetSize(panel, w, h);
		return panel;
	}

	//------------------------------------------------------------------------------------------------
	protected Widget MakePanel(Widget parent, float x, float y, float w, float h, Color color)
	{
		Widget panel = GetGame().GetWorkspace().CreateWidget(WidgetType.ImageWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.IGNORE_CURSOR, color, 0, parent);
		FrameSlot.SetPos(panel, x, y);
		FrameSlot.SetSize(panel, w, h);
		return panel;
	}

	//------------------------------------------------------------------------------------------------
	protected TextWidget MakeText(Widget parent, string text, float x, float y, float w, float h, int fontSize, bool alignRight, Color color)
	{
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.VCENTER | WidgetFlags.NOWRAP | WidgetFlags.IGNORE_CURSOR;
		TextWidget tw = TextWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.TextWidgetTypeID, flags, color, 2, parent));
		FrameSlot.SetPos(tw, x, y);
		FrameSlot.SetSize(tw, w, h);
		tw.SetFont(FONT);
		tw.SetExactFontSize(fontSize + 1);
		tw.ClearFlags(WidgetFlags.CENTER);
		if (alignRight)
			tw.SetFlags(WidgetFlags.RALIGN);
		tw.SetText(EDN_Lang.Tr(text));
		tw.SetTextWrapping(false);
		tw.ElideText(1, w);
		return tw;
	}

	//------------------------------------------------------------------------------------------------
	// Text that may need more than one line.
	protected TextWidget MakeNote(Widget parent, string text, float x, float y, float w, float h, int fontSize, bool alignRight, Color color)
	{
		TextWidget tw = MakeText(parent, text, x, y, w, h, fontSize, alignRight, color);
		tw.ClearFlags(WidgetFlags.NOWRAP | WidgetFlags.VCENTER);
		tw.SetTextWrapping(true);
		tw.ElideText(Math.Max(1, Math.Floor(h / (fontSize + 3))), w);
		return tw;
	}

	//------------------------------------------------------------------------------------------------
	// A button is: a frame holding a background panel, a label and a transparent clickable button.
	protected Widget MakeButton(Widget parent, string name, string label, float x, float y, float w, float h, int fontSize = 15, bool left = false)
	{
		WorkspaceWidget ws = GetGame().GetWorkspace();

		Widget frame = ws.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 3, parent);
		FrameSlot.SetPos(frame, x, y);
		FrameSlot.SetSize(frame, w, h);

		Widget bg = MakePanel(frame, 0, 0, w, h, GetBaseColor(name));
		bg.SetName("bg");

		if (left)
		{
			MakeText(frame, label, 8, 0, w - 12, h, fontSize, false, new Color(1, 1, 1, 1));
		}
		else
		{
			TextWidget txt = MakeText(frame, label, 4, 0, w - 8, h, fontSize, false, new Color(1, 1, 1, 1));
			txt.SetFlags(WidgetFlags.CENTER);
		}

		Widget btn = ws.CreateWidget(WidgetType.ButtonWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND, new Color(1, 1, 1, 0), 4, frame);
		btn.SetName(name);
		FrameSlot.SetPos(btn, 0, 0);
		FrameSlot.SetSize(btn, w, h);
		btn.AddHandler(this);

		return frame;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Is(string name, string prefix)
	{
		return name.IndexOf(prefix) == 0;
	}

	//------------------------------------------------------------------------------------------------
	protected int Num(string name, string prefix)
	{
		return name.Substring(prefix.Length(), name.Length() - prefix.Length()).ToInt();
	}

	//------------------------------------------------------------------------------------------------
	protected Color SectionTint(int section)
	{
		switch (section)
		{
			case 0: return new Color(0.14, 0.24, 0.42, 1);
			case 1: return new Color(0.42, 0.15, 0.15, 1);
			case 2: return new Color(0.14, 0.34, 0.18, 1);
			case 3: return new Color(0.32, 0.18, 0.38, 1);
			case 4: return new Color(0.30, 0.30, 0.30, 1);
			case 5: return new Color(0.34, 0.26, 0.16, 1);
			case 6: return new Color(0.45, 0.28, 0.08, 1);
			case 7: return new Color(0.42, 0.38, 0.06, 1);
			case 8: return new Color(0.45, 0.20, 0.05, 1);
			case 9: return new Color(0.10, 0.38, 0.22, 1);
		}
		return new Color(0.12, 0.34, 0.34, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected Color GetBaseColor(string name)
	{
		if (name == "edn_playas" && EDN_Scenario.IsPlaying())
			return new Color(0.18, 0.18, 0.18, 1);
		Color blue = new Color(0.15, 0.40, 0.65, 1);
		Color green = new Color(0.15, 0.55, 0.25, 1);

		if (name == "edn_start" || name == "edn_join" || name == "edn_playas")
			return new Color(0.55, 0.32, 0.05, 1);
		if (name == "edn_del" || name == "edn_clear" || name == "edn_stop" || name == "edn_cleanmap" || name == "edn_leave" || name == "edn_lv_yes")
			return new Color(0.50, 0.12, 0.12, 1);
		if (name == "edn_multi" && EDN_Interact.s_bMulti)
			return blue;
		if (name == "edn_lines" && EDN_Links.Lines() != EDN_Links.LINES_ALL)
			return blue;
		if (name == "edn_vw_all" && EDN_View.IsAll())
			return blue;
		if (Is(name, "edn_vw_") && name != "edn_vw_all" && EDN_View.IsOn(Num(name, "edn_vw_")))
			return blue;
		if (Is(name, "edn_lk_go_"))
		{
			EDN_Item end = EDN_Scenario.Find(Num(name, "edn_lk_go_"));
			if (end)
				return SectionTint(EDN_Scenario.SectionOf(end));
		}
		if (name == "edn_link" && EDN_Interact.s_iLinkSource != 0)
			return green;
		if (name == "edn_dlg_save")
			return green;
		if (name == "edn_dlg_del")
			return new Color(0.50, 0.12, 0.12, 1);
		if (Is(name, "edn_so_sel_") && Num(name, "edn_so_sel_") == m_iSoldier && !m_bSoSquads)
			return blue;
		if (Is(name, "edn_so_sqsel_") && Num(name, "edn_so_sqsel_") == m_iSquad)
			return blue;
		if (Is(name, "edn_so_mbsel_") && Num(name, "edn_so_mbsel_") == m_iMember)
			return blue;
		if (name == "edn_so_tab_0" && !m_bSoSquads || name == "edn_so_tab_1" && m_bSoSquads)
			return blue;
		if (name == "edn_so_own" && !m_bSoPlain || name == "edn_so_plain" && m_bSoPlain)
			return blue;
		if (Is(name, "edn_mysq_") && EDN_Interact.s_iArmed >= 0 && Num(name, "edn_mysq_") == EDN_Interact.s_iPlaceSquad)
			return green;
		if (Is(name, "edn_so_kind_") && Num(name, "edn_so_kind_") == m_iSoKind)
			return blue;
		if (name == "edn_so_files" && m_bSoFiles)
			return blue;
		if (name == "edn_so_mods" && !m_sSoSource.IsEmpty())
			return blue;
		if (name == "edn_so_new")
			return green;
		if (name == "edn_so_del")
			return new Color(0.50, 0.12, 0.12, 1);
		if (Is(name, "edn_so_off_"))
		{
			EDN_Item offering = EDN_Scenario.Find(m_iSoBox);
			if (offering && offering.m_aOffer.Find(Num(name, "edn_so_off_")) >= 0)
				return green;
		}
		if (Is(name, "edn_dlg_row_"))
		{
			int rowIndex = Num(name, "edn_dlg_row_");
			if (rowIndex >= 0 && rowIndex < m_aDlgNames.Count() && m_aDlgNames[rowIndex] == m_sDlgSelected)
				return blue;
		}
		if (Is(name, "edn_tab_") && Num(name, "edn_tab_") == m_iTab)
			return blue;
		if (Is(name, "edn_side_") && Num(name, "edn_side_") == m_iSide)
			return blue;
		if (Is(name, "edn_shw_") && Num(name, "edn_shw_") == m_iView && !m_bPickSource)
			return blue;
		if (name == "edn_source" && (m_bPickSource || !m_sSource.IsEmpty()))
			return blue;
		if (name == "edn_sec_none" || (name == "edn_undo" && !EDN_History.CanUndo()) || (name == "edn_redo" && !EDN_History.CanRedo()))
			return new Color(0.18, 0.18, 0.18, 1);
		if (Is(name, "edn_pal_") && Num(name, "edn_pal_") == EDN_Interact.s_iArmed)
			return green;
		if (Is(name, "edn_sec_") || Is(name, "edn_gc_") || Is(name, "edn_gs_") || Is(name, "edn_ph_"))
			return new Color(0.20, 0.20, 0.20, 1);
		if (Is(name, "edn_sel_"))
		{
			int id = Num(name, "edn_sel_");
			if (EDN_Scenario.IsSelected(id))
				return blue;

			EDN_Item item = EDN_Scenario.Find(id);
			if (item)
				return SectionTint(EDN_Scenario.SectionOf(item));
		}
		return new Color(0.26, 0.26, 0.26, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected Color GetHoverColor(string name)
	{
		if (name == "edn_start" || name == "edn_join" || name == "edn_playas")
			return new Color(0.85, 0.50, 0.08, 1);
		if (name == "edn_del" || name == "edn_clear" || name == "edn_stop" || name == "edn_cleanmap" || name == "edn_leave" || name == "edn_lv_yes")
			return new Color(0.80, 0.20, 0.20, 1);
		return new Color(0.42, 0.42, 0.42, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetHover(Widget w, bool hover)
	{
		string name = w.GetName();
		if (Is(name, "edn_pal_"))
		{
			int pointed = Num(name, "edn_pal_");
			if (hover)
			{
				m_iHover = pointed;
				m_iHoverTick = System.GetTickCount();
			}
			else if (m_iHover == pointed)
				m_iHover = -1;
		}
		if (name == "edn_lbar" || name == "edn_rbar")
			return;
		if (name == "edn_view" || name == "edn_lwheel" || name == "edn_rwheel" || Is(name, "edn_ed_"))
			return;

		Widget frame = w.GetParent();
		if (!frame)
			return;

		Widget bg = frame.FindAnyWidget("bg");
		if (!bg)
			return;

		if (hover)
			bg.SetColor(GetHoverColor(name));
		else
			bg.SetColor(GetBaseColor(name));
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseEnter(Widget w, int x, int y)
	{
		SetHover(w, true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
	{
		string name = w.GetName();
		if (name == "edn_view")
			EDN_Interact.OnMouseLeave();
		else if (name == "edn_camup" || name == "edn_camdn")
			EDN_Interact.s_fCamVertical = 0;

		SetHover(w, false);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseButtonDown(Widget w, int x, int y, int button)
	{
		m_iDownTick = System.GetTickCount();
		string name = w.GetName();
		if (name == "edn_view")
		{
			if (IsTyping())
				GetGame().GetWorkspace().SetFocusedWidget(null);

			if (button == 0)
				EDN_Interact.OnMouseDown(x, y);
			else if (button == 1)
				EDN_Interact.OnRightDown(x, y);
			return true;
		}

		if (name == "edn_so_look" && button == 0)
		{
			m_bSoTurn = true;
			WidgetManager.GetMousePos(m_iTurnX, m_iTurnY);
			return true;
		}

		if (name == "edn_lbar" || name == "edn_rbar")
		{
			m_iBarDrag = 1;
			if (name == "edn_rbar")
				m_iBarDrag = 2;
			return true;
		}

		// Right click on a placed object of the list: the camera goes there.
		if (button == 1 && (Is(name, "edn_sel_") || Is(name, "edn_gs_")))
		{
			EDN_Interact.s_bMenu = false;
			if (Is(name, "edn_sel_"))
				EDN_Scenario.SelectOnly(Num(name, "edn_sel_"));
			else
				EDN_Scenario.SelectGroup(Num(name, "edn_gs_"), false);
			KeepList();
			EDN_Interact.FocusSelection();
			EDN_Interact.MarkDirty();
			return true;
		}

		if (name == "edn_camup")
			EDN_Interact.s_fCamVertical = 1;
		else if (name == "edn_camdn")
			EDN_Interact.s_fCamVertical = -1;
		else
			return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnMouseButtonUp(Widget w, int x, int y, int button)
	{
		string name = w.GetName();
		m_iBarDrag = 0;
		m_iDownTick = 0;
		m_bSoTurn = false;
		if (name == "edn_view")
		{
			if (button == 0)
				EDN_Interact.OnMouseUp();
			else if (button == 1)
				EDN_Interact.OnRightUp(x, y);
			return true;
		}

		if (name == "edn_camup" || name == "edn_camdn")
		{
			EDN_Interact.s_fCamVertical = 0;
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool OnClick(Widget w, int x, int y, int button)
	{
		string name = w.GetName();
		m_iDownTick = 0;
		if (Is(name, "edn_dlg_"))
			return OnDialogClick(name);
		if (Is(name, "edn_tm_"))
			return OnTeamClick(name);
		if (Is(name, "edn_win_"))
			return OnWindowClick(name);
		if (Is(name, "edn_so_"))
			return OnSoldierClick(name);
		if (Is(name, "edn_lv_"))
			return OnLeaveClick(name);
		if (Is(name, "edn_ck_"))
			return OnCheckClick(name);
		if (Is(name, "edn_nw_"))
			return OnNewClick(name);
		if (Is(name, "edn_sky") && button == 0)
			return OnSkyClick(name);

		if (Is(name, "edn_ed_"))
		{
			SCR_EditBoxComponent target = m_wWinEdit;
			if (name == "edn_ed_left")
				target = m_wLeftEdit;
			else if (name == "edn_ed_right")
				target = m_wRightEdit;
			else if (name == "edn_ed_dlg")
				target = m_wDlgEdit;
			else if (name == "edn_ed_so")
				target = m_wSoEdit;
			else if (name == "edn_ed_sofile")
				target = m_wSoFile;
			else if (name == "edn_ed_soname")
				target = m_wSoName;
			else if (name == "edn_ed_winnote")
				target = m_wWinNote;
			if (target)
				target.ActivateWriteMode(true);
			return true;
		}

		// Any other button ends the typing in the search boxes.
		if (m_wLeftEdit && m_wLeftEdit.IsInWriteMode())
			m_wLeftEdit.ActivateWriteMode(false);
		if (m_wRightEdit && m_wRightEdit.IsInWriteMode())
			m_wRightEdit.ActivateWriteMode(false);
		if (name == "edn_view" || name == "edn_camup" || name == "edn_camdn" || name == "edn_lwheel" || name == "edn_rwheel" || name == "edn_lbar" || name == "edn_rbar")
			return true;

		if (button != 0)
			return Is(name, "edn_sel_") || Is(name, "edn_gs_");

		EDN_Item primary = EDN_Scenario.GetPrimary();

		if (name == "edn_start" || name == "edn_stop" || name == "edn_join")
		{
			EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
			if (!mode)
				return true;

			if (name == "edn_start" && !EDN_Scenario.IsPlaying() && EDN_Check.Run() > 0)
			{
				m_bCheck = true;
				EDN_Interact.s_bMenu = false;
				EDN_Interact.MarkDirty();
				return true;
			}

			string result;
			if (name == "edn_start")
				result = mode.StartSession();
			else if (name == "edn_stop")
				result = mode.StopSession();
			else
				result = mode.JoinAsPlayer();

			if (!result.IsEmpty())
				EDN_Interact.SetStatus(result);
			EDN_Interact.MarkDirty();
			return true;
		}

		if (name == "edn_leave")
		{
			m_bLeave = true;
			EDN_Interact.s_bMenu = false;
			EDN_Interact.MarkDirty();
			return true;
		}

		if (name == "edn_team")
		{
			m_bTeam = true;
			EDN_Interact.s_bMenu = false;
			EDN_Interact.MarkDirty();
			return true;
		}

		if (name == "edn_cleanmap")
		{
			EDN_EdenGameMode cleanMode = EDN_EdenGameMode.GetEden();
			if (cleanMode)
			{
				string cleanResult = cleanMode.CleanMap();
				if (!cleanResult.IsEmpty())
					EDN_Interact.SetStatus(cleanResult);
			}
			EDN_Interact.MarkDirty();
			return true;
		}

		if (name == "edn_playas")
		{
			EDN_EdenGameMode playMode = EDN_EdenGameMode.GetEden();
			if (!playMode)
				return true;

			string playResult = playMode.EnterCharacter(primary);
			if (!playResult.IsEmpty())
				EDN_Interact.SetStatus(playResult);
			EDN_Interact.MarkDirty();
			return true;
		}

		// The running mission can be changed, but not swapped for another one.
		if (EDN_Scenario.IsPlaying() && name == "edn_clear")
		{
			EDN_Interact.SetStatus("The mission is running: press STOP first.");
			return true;
		}

		if (name == "edn_clear" && EDN_Team.PeerCount() > 0 && System.GetTickCount() - m_iClearTick > 6000)
		{
			m_iClearTick = System.GetTickCount();
			EDN_Interact.SetStatus("Somebody else is editing too: press NEW again to empty the mission for everybody.");
			return true;
		}

		if (name == "edn_save")
		{
			string current = EDN_Scenario.GetName();
			if (current.IsEmpty() || EDN_Team.HasForeignName())
				OpenDialog();
			else
				EDN_Interact.SetStatus(EDN_Scenario.SaveAs(current));
		}
		else if (name == "edn_load")
			OpenDialog();
		else if (name == "edn_lang")
			EDN_Lang.Toggle();
		else if (name == "edn_clear")
		{
			if (EDN_Scenario.Count() > 0)
			{
				m_bNew = true;
			}
			else
			{
				EDN_Scenario.Clear();
				EDN_Interact.SetStatus("New scenario.");
			}
		}
		else if (name == "edn_soldiers")
			OpenSoldiers(m_iSoldier, 0);
		else if (name == "edn_multi")
		{
			EDN_Interact.s_bMulti = !EDN_Interact.s_bMulti;
			if (EDN_Interact.s_bMulti)
				EDN_Interact.SetStatus("MULTI on: clicks add / remove objects from the selection.");
			else
				EDN_Interact.SetStatus("MULTI off.");
		}
		else if (name == "edn_vw_all" || Is(name, "edn_vw_"))
		{
			if (name == "edn_vw_all")
				EDN_View.ShowAll();
			else
				EDN_View.Toggle(Num(name, "edn_vw_"));
			m_iLeftScroll = 0;
			KeepList();
		}
		else if (name == "edn_lines")
			EDN_Links.NextLines();
		else if (name == "edn_lk_prev")
			EDN_Links.Step(-1);
		else if (name == "edn_lk_next")
			EDN_Links.Step(1);
		else if (Is(name, "edn_lk_go_"))
			EDN_Links.GoTo(Num(name, "edn_lk_go_"));
		else if (name == "edn_undo")
			EDN_Interact.SetStatus(EDN_History.Undo());
		else if (name == "edn_redo")
			EDN_Interact.SetStatus(EDN_History.Redo());
		else if (name == "edn_lclr")
		{
			if (m_wLeftEdit)
				m_wLeftEdit.SetValue(string.Empty);
		}
		else if (name == "edn_rclr")
		{
			if (m_wRightEdit)
				m_wRightEdit.SetValue(string.Empty);
			m_iRightScroll = 0;
		}
		else if (name == "edn_source")
		{
			m_bPickSource = !m_bPickSource;
			m_iRightScroll = 0;
		}
		else if (Is(name, "edn_src_"))
		{
			array<string> sources = {};
			EDN_Palette.GetSources(sources);
			int sourceIndex = Num(name, "edn_src_");
			m_sSource = string.Empty;
			if (sourceIndex > 0 && sourceIndex <= sources.Count())
				m_sSource = sources[sourceIndex - 1];
			m_bPickSource = false;
			m_iView = 0;
			m_iRightScroll = 0;
		}
		else if (Is(name, "edn_shw_"))
		{
			m_iView = Num(name, "edn_shw_");
			m_bPickSource = false;
			m_iRightScroll = 0;
		}
		else if (name == "edn_fav")
		{
			if (m_iShown < 0)
				EDN_Interact.SetStatus("Pick an entry of the list first.");
			else if (EDN_Favourites.Toggle(m_iShown))
				EDN_Interact.SetStatus("Added to the favourites: " + EDN_Palette.Shown(m_iShown));
			else
				EDN_Interact.SetStatus("Removed from the favourites: " + EDN_Palette.Shown(m_iShown));
		}
		else if (Is(name, "edn_sec_"))
		{
			int sec = Num(name, "edn_sec_");
			m_aSecCollapsed[sec] = !m_aSecCollapsed[sec];
		}
		else if (Is(name, "edn_gc_"))
		{
			int collapsedGroup = Num(name, "edn_gc_");
			int pos = m_aGroupCollapsed.Find(collapsedGroup);
			if (pos >= 0)
				m_aGroupCollapsed.RemoveOrdered(pos);
			else
				m_aGroupCollapsed.Insert(collapsedGroup);
		}
		else if (Is(name, "edn_gs_"))
		{
			EDN_Scenario.SelectGroup(Num(name, "edn_gs_"), EDN_Interact.s_bMulti);
			KeepList();
			EDN_Interact.SetStatus(string.Format("%1 objects selected.", EDN_Scenario.SelectedCount()));
		}
		else if (Is(name, "edn_sel_"))
		{
			int id = Num(name, "edn_sel_");
			if (EDN_Interact.s_bMulti)
				EDN_Scenario.Toggle(id);
			else
				EDN_Scenario.SelectOnly(id);
			KeepList();
			EDN_Interact.SetStatus(string.Format("%1 objects selected.", EDN_Scenario.SelectedCount()));
		}
		else if (Is(name, "edn_tab_"))
		{
			m_iTab = Num(name, "edn_tab_");
			m_iView = 0;
			m_bPickSource = false;
			m_iRightScroll = 0;
		}
		else if (Is(name, "edn_side_"))
		{
			m_iSide = Num(name, "edn_side_");
			m_iRightScroll = 0;
		}
		else if (name == "edn_mysqnew")
		{
			OpenSquads();
			OnSquadClick("edn_so_new");
		}
		else if (Is(name, "edn_mysq_"))
		{
			int squadId = Num(name, "edn_mysq_");
			EDN_Interact.s_iLinkSource = 0;
			if (EDN_Interact.s_iArmed >= 0 && EDN_Interact.s_iPlaceSquad == squadId)
			{
				EDN_Interact.s_iArmed = -1;
				EDN_Interact.SetStatus("No tool: click an object to select it.");
			}
			else
			{
				ArmSquad(EDN_Squads.Find(squadId));
			}
		}
		else if (Is(name, "edn_pal_"))
		{
			int palIndex = Num(name, "edn_pal_");
			EDN_Interact.s_iLinkSource = 0;
			EDN_Interact.s_iPlaceSquad = 0;
			EDN_Interact.s_iPlaceSoldier = 0;
			EDN_Interact.s_bPlaceBox = false;
			if (EDN_Interact.s_iArmed == palIndex)
			{
				// Selecting the armed entry again deselects it.
				EDN_Interact.s_iArmed = -1;
				EDN_Interact.SetStatus("No tool: click an object to select it.");
			}
			else
			{
				EDN_Interact.s_iArmed = palIndex;
				EDN_Interact.SetStatus("Placing " + EDN_Palette.Shown(palIndex) + ": click the terrain. Hold Shift to place several.");
			}
		}
		else if (Is(name, "edn_ph_"))
		{
			int headIndex = Num(name, "edn_ph_");
			if (headIndex >= 0 && headIndex < m_aPalRows.Count())
			{
				string key = m_aPalRows[headIndex].m_sKey;
				array<string> toggled = m_aSrcClosed;
				if (key.IndexOf("G|") == 0)
					toggled = m_aGrpOpen;

				int at = toggled.Find(key);
				if (at >= 0)
					toggled.RemoveOrdered(at);
				else
					toggled.Insert(key);
			}
		}
		else if (name == "edn_getout")
		{
			int gotOut = EDN_Scenario.GetOutSelected();
			EDN_Interact.SetStatus(string.Format("%1 unit(s) got out of their vehicle.", gotOut));
		}
		else if (name == "edn_edit")
		{
			if (primary && (EDN_Scenario.IsDataOnly(primary) || primary.m_iCat == EDN_ECat.OBJECT))
				OpenWindow(primary.m_iId);
		}
		else if (name == "edn_none")
		{
			EDN_Interact.s_iArmed = -1;
			EDN_Interact.SetStatus("No tool: click an object to select it.");
		}
		else if (name == "edn_rotl")
		{
			EDN_Scenario.RotateSelected(-15);
			EDN_Interact.SetStatus("Rotated -15.");
		}
		else if (name == "edn_rotr")
		{
			EDN_Scenario.RotateSelected(15);
			EDN_Interact.SetStatus("Rotated +15.");
		}
		else if (name == "edn_dup")
		{
			int copies = EDN_Scenario.DuplicateSelected();
			EDN_Interact.SetStatus(string.Format("Copied %1 object(s).", copies));
		}
		else if (name == "edn_del")
		{
			int removed = EDN_Scenario.DeleteSelected();
			EDN_Interact.SetStatus(string.Format("Deleted %1 object(s).", removed));
		}
		else if (name == "edn_group")
			EDN_Interact.SetStatus(EDN_Scenario.GroupSelected());
		else if (name == "edn_ungroup")
			EDN_Interact.SetStatus(EDN_Scenario.UngroupSelected());
		else if (name == "edn_selgrp")
		{
			if (primary && primary.m_iGroup > 0)
			{
				EDN_Scenario.SelectGroup(primary.m_iGroup, false);
				EDN_Interact.SetStatus(string.Format("Group %1 selected (%2 units).", primary.m_iGroup, EDN_Scenario.SelectedCount()));
			}
			else
			{
				EDN_Interact.SetStatus("The selected object is not in a group.");
			}
		}
		else if (Is(name, "edn_cm_"))
		{
			if (!OnMenuClick(name))
				return false;
		}
		else if (name == "edn_link")
		{
			if (primary && (primary.m_iCat == EDN_ECat.WAYPOINT || primary.m_iCat == EDN_ECat.TRIGGER))
			{
				EDN_Interact.s_iArmed = -1;
				EDN_Interact.s_iPickKind = 0;
				EDN_Interact.s_iLinkSource = primary.m_iId;
				if (primary.m_iCat == EDN_ECat.TRIGGER)
					EDN_Interact.SetStatus("Click the waypoint this trigger should release (anything else cancels).");
				else
					EDN_Interact.SetStatus("Click the unit or group that should follow this waypoint (anything else cancels).");
			}
			else
			{
				EDN_Interact.SetStatus("LINK WP: select a waypoint (or a trigger) first.");
			}
		}
		else
			return false;

		EDN_Interact.MarkDirty();
		return true;
	}
}

//------------------------------------------------------------------------------------------------
// Show the overlay whenever the editor menu opens.
modded class EditorMenuUI
{
	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		Print("[EDEN] UI: editor menu opened, building overlay.", LogLevel.NORMAL);
		EDN_EdenUI.Open(GetRootWidget());
	}

	override void OnMenuClose()
	{
		EDN_EdenUI.Close();
		super.OnMenuClose();
	}
}

//------------------------------------------------------------------------------------------------
// Fallback / manual toggle: type #edn_ui in the chat. Runs on the local client only.
class EDN_UiCommand : ScrServerCommand
{
	override string GetKeyword()
	{
		return "edn_ui";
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
		if (EDN_EdenUI.IsOpen())
			EDN_EdenUI.Close();
		else
			EDN_EdenUI.Open(null);

		return new ScrServerCmdResult(string.Empty, EServerCmdResultType.OK);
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
