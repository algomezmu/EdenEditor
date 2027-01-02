// Mouse interaction of the editor viewport: place, select, move and rotate objects.
// The UI only forwards mouse events (OnMouseDown / OnMouseUp); the drag itself is polled every
// frame from EDN_EdenGameMode (Update) so it works with the real cursor position.
//
//  - armed palette item      : click on the terrain places one and disarms it
//  - click on an object      : selects it (Shift / MULTI adds to the selection)
//  - drag an object          : moves the whole selection over the terrain
//  - Alt + drag an object    : changes its altitude (it can be put anywhere in the air)
//  - drop a unit on a vehicle: the unit sits in the vehicle
//  - drag the orange handle  : rotates the selection (handle sits on the ring around the object)
//  - click on empty terrain  : clears the selection

enum EDN_EDrag
{
	NONE,
	PENDING,
	MOVE,
	ROTATE,
	ALTITUDE
}

class EDN_Interact
{
	protected static const float RAD2DEG = 57.29578;
	protected static const float DRAG_THRESHOLD = 6;

	static int s_iArmed = -1;			// palette index armed for placement
	static bool s_bPlaceBox;			// the armed prop is a box that offers every configured soldier
	static int s_iPlaceSquad;			// the group of EDN_Squads that is placed, the armed character is only its leader
	static int s_iPlaceSoldier;			// the armed character is placed as this configured soldier
	static bool s_bMulti;				// MULTI toggle: clicks add to the selection
	static int s_iLinkSource;			// waypoint / trigger id waiting for a target
	static int s_iPickKind;				// trigger pick: 0 waypoint to release, 1 units / objects that fire it, 2 effects it launches, 3 units hidden until it fires, 4 vehicles whose soldiers get out, 5 who gets into which vehicle
	static bool s_bMenu;				// right-click quick menu open
	static float s_fMenuX;				// where it was opened (UI units)
	static float s_fMenuY;
	static int s_iSlot = 1;				// save slot
	static float s_fCamVertical;		// +1 / -1 while the UP / DOWN buttons are held

	static float s_fUiLeft = 290;
	static float s_fUiRight = 300;
	static float s_fUiTop = 40;
	static float s_fUiBottom = 28;

	protected static bool s_bDirty;
	protected static string s_sStatus = "Ready.";
	protected static EDN_EDrag s_eDrag;
	protected static float s_fDownX;
	protected static float s_fDownY;
	protected static float s_fRightX;
	protected static float s_fRightY;
	protected static int s_iRightTick;
	protected static vector s_vGrab;
	protected static float s_fGrabAngle;
	protected static float s_fGrabY;
	protected static vector s_vPlaneNormal;
	protected static int s_iDragPrimary;
	protected static vector s_vCam;
	protected static ref array<int> s_aDragIds = {};
	protected static ref array<vector> s_aStartPos = {};
	protected static ref array<float> s_aStartYaw = {};

	protected static const float DRAG_REACH = 1500;
	protected static const float CARRY_MAX = 2;
	protected static bool s_bHeld;			// the real button was seen down during this drag
	protected static vector s_vDragCam;
	protected static vector s_vCarry;		// from the ground under the cursor to the object

	//------------------------------------------------------------------------------------------------
	static void SetStatus(string text)
	{
		s_sStatus = text;
		s_bDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	static string GetStatus()
	{
		return s_sStatus;
	}

	//------------------------------------------------------------------------------------------------
	static void MarkDirty()
	{
		s_bDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	// The UI is rebuilt only when something changed, and never while a click / drag is in progress
	// (rebuilding would destroy the button that has to receive the mouse-up).
	static bool ConsumeDirty()
	{
		if (!s_bDirty || s_eDrag != EDN_EDrag.NONE)
			return false;

		s_bDirty = false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// The real button: the events of the window only arrive while the cursor is over the map.
	protected static bool Held()
	{
		return (Debug.GetMouseState(MouseState.LEFT) & Debug.MB_PRESSED_MASK) != 0;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsDragging()
	{
		return s_eDrag != EDN_EDrag.NONE;
	}

	//------------------------------------------------------------------------------------------------
	static void SetUiRect(float left, float right, float top, float bottom)
	{
		s_fUiLeft = left;
		s_fUiRight = right;
		s_fUiTop = top;
		s_fUiBottom = bottom;
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_eDrag = EDN_EDrag.NONE;
		s_fCamVertical = 0;
		s_iArmed = -1;
		s_iLinkSource = 0;
		s_iPickKind = 0;
		s_bMenu = false;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Pressed(KeyCode key)
	{
		if (Debug.KeyState(key) == 0)
			return false;

		// Once per press, not on every frame that it is down.
		Debug.ClearKey(key);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Ctrl+Z undo, Ctrl+Y redo, Ctrl+D copy, F go to the selection, Tab / Shift+Tab next / previous linked object,
	// L lines. The same is on the buttons.
	protected static bool PollShortcuts()
	{
		if (s_eDrag != EDN_EDrag.NONE)
			return false;

		if (Debug.KeyState(KeyCode.KC_LCONTROL) == 0)
		{
			if (Pressed(KeyCode.KC_F))
				FocusSelection();
			else if (Pressed(KeyCode.KC_L))
				EDN_Links.NextLines();
			else if (Pressed(KeyCode.KC_TAB))
			{
				if (IsShift())
					EDN_Links.Step(-1);
				else
					EDN_Links.Step(1);
			}
			else
				return false;
			return true;
		}

		if (Pressed(KeyCode.KC_Z))
			SetStatus(EDN_History.Undo());
		else if (Pressed(KeyCode.KC_Y))
			SetStatus(EDN_History.Redo());
		else if (Pressed(KeyCode.KC_D))
			SetStatus(string.Format("Copied %1 object(s).", EDN_Scenario.DuplicateSelected()));
		else
			return false;

		s_bMenu = false;
		MarkDirty();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void FocusSelection()
	{
		EDN_Item item = EDN_Scenario.GetPrimary();
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (!item || !mode)
			return;

		float distance = 14;
		if (item.m_iCat == EDN_ECat.TRIGGER)
			distance = item.m_fRadius * 2.5;
		else if (item.m_iCat == EDN_ECat.OBJECT && item.m_Entity)
		{
			vector mins;
			vector maxs;
			item.m_Entity.GetWorldBounds(mins, maxs);
			distance = Math.Clamp(vector.Distance(mins, maxs) * 1.3, 4, 150);
		}
		mode.FocusCamera(EDN_Scenario.MarkerPos(item), distance);
	}

	//------------------------------------------------------------------------------------------------
	// Delete key: removes the selection.
	static void PollKeys()
	{
		if (EDN_EdenUI.IsDialogOpen())
			return;

		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;

		if (PollShortcuts())
			return;

		input.ActivateContext("EditorContext");
		input.ActivateContext("MapContext");
		if (!input.GetActionTriggered("EditorActionDelete") && !input.GetActionTriggered("MapMarkerDelete"))
			return;

		if (s_eDrag != EDN_EDrag.NONE || EDN_Scenario.SelectedCount() == 0)
			return;

		s_bMenu = false;
		int removed = EDN_Scenario.DeleteSelected();
		SetStatus(string.Format("Deleted %1 object(s) (Delete key).", removed));
	}

	//------------------------------------------------------------------------------------------------
	// Right button pressed / released on the viewport. A short click without movement opens the quick
	// menu of the object under the cursor; holding the button still looks around (camera).
	static void OnRightDown(int x, int y)
	{
		float ux;
		float uy;
		ToUnits(x, y, ux, uy);
		s_fRightX = ux;
		s_fRightY = uy;
		s_iRightTick = System.GetTickCount();
	}

	//------------------------------------------------------------------------------------------------
	static void OnRightUp(int x, int y)
	{
		float ux;
		float uy;
		ToUnits(x, y, ux, uy);
		float moved = Math.Sqrt(Math.Pow(ux - s_fRightX, 2) + Math.Pow(uy - s_fRightY, 2));
		int held = System.GetTickCount() - s_iRightTick;
		if (moved > DRAG_THRESHOLD || held > 350 || s_eDrag != EDN_EDrag.NONE)
			return;

		if (s_iArmed >= 0 || s_iLinkSource != 0)
		{
			s_iArmed = -1;
			if (s_iLinkSource != 0)
				EndPick();
			SetStatus("No tool: click an object to select it.");
			return;
		}

		EDN_Item picked = PickRay(ux, uy);
		if (!picked)
		{
			if (s_bMenu)
			{
				s_bMenu = false;
				MarkDirty();
			}
			return;
		}

		if (!EDN_Scenario.IsSelected(picked.m_iId))
			EDN_Scenario.SelectOnly(picked.m_iId);
		EDN_EdenUI.ShowInList();

		s_bMenu = true;
		s_fMenuX = ux;
		s_fMenuY = uy;
		SetStatus("Quick menu: " + EDN_Scenario.NameOf(picked));
	}

	//------------------------------------------------------------------------------------------------
	static void CloseMenu()
	{
		if (!s_bMenu)
			return;

		s_bMenu = false;
		MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsShift()
	{
		InputManager input = GetGame().GetInputManager();
		return input && input.GetActionValue("ManualCameraSpeedBoost") > 0.5;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsAlt()
	{
		InputManager input = GetGame().GetInputManager();
		return input && input.GetActionValue("ManualCameraModifier") > 0.5;
	}

	//------------------------------------------------------------------------------------------------
	// Intersection of the cursor ray with a vertical plane (horizontal normal) through a point.
	protected static bool RayVerticalPlane(float ux, float uy, vector point, vector normal, out vector hit)
	{
		vector dir;
		vector start = Ray(ux, uy, dir);
		float denom = vector.Dot(dir, normal);
		if (Math.AbsFloat(denom) < 0.0001)
			return false;

		float t = vector.Dot(point - start, normal) / denom;
		if (t < 0 || t > 6000)
			return false;

		hit = start + dir * t;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static vector Ray(float ux, float uy, out vector dir)
	{
		WorkspaceWidget ws = GetGame().GetWorkspace();
		vector start = ws.ProjScreenToWorld(ux, uy, dir, GetGame().GetWorld());
		dir.Normalize();
		return start;
	}

	//------------------------------------------------------------------------------------------------
	// Intersection of the cursor ray with the horizontal plane at the given height.
	protected static bool RayPlane(float ux, float uy, float planeY, out vector hit)
	{
		vector dir;
		vector start = Ray(ux, uy, dir);
		if (Math.AbsFloat(dir[1]) < 0.0001)
			return false;

		float t = (planeY - start[1]) / dir[1];
		if (t < 0 || t > 6000)
			return false;

		hit = start + dir * t;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Only the ground, nothing that stands on it. Far away an object would jump hundreds of metres with every pixel.
	protected static bool GroundHit(float ux, float uy, out vector hit)
	{
		vector dir;
		vector start = Ray(ux, uy, dir);
		TraceParam param = new TraceParam();
		param.Start = start;
		param.End = start + dir * DRAG_REACH;
		param.Flags = TraceFlags.WORLD;
		float f = GetGame().GetWorld().TraceMove(param, null);
		if (f >= 1)
			return false;

		hit = start + (param.End - start) * f;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool TerrainHit(float ux, float uy, out vector hit)
	{
		vector dir;
		vector start = Ray(ux, uy, dir);

		TraceParam param = new TraceParam();
		param.Start = start;
		param.End = start + dir * 3000;
		param.Flags = TraceFlags.WORLD | TraceFlags.ENTS;

		float f = GetGame().GetWorld().TraceMove(param, null);
		if (f >= 1)
			return false;

		hit = start + (param.End - start) * f;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool RayNear(vector start, vector dir, vector point, float radius)
	{
		float t = vector.Dot(point - start, dir);
		if (t <= 0)
			return false;

		return vector.Distance(start + dir * t, point) < Math.Max(radius, t * 0.02);
	}

	//------------------------------------------------------------------------------------------------
	protected static float PickRadius(EDN_Item item)
	{
		if (item.m_iCat == EDN_ECat.VEHICLE)
			return 3.5;
		if (item.m_iVehicle > 0)
			return 0.5;
		return 1.8;
	}

	//------------------------------------------------------------------------------------------------
	protected static EDN_Item PickRay(float ux, float uy)
	{
		return PickRayCat(ux, uy, -1, null);
	}

	//------------------------------------------------------------------------------------------------
	// cat < 0: any category. Items whose id is in exclude are ignored.
	protected static EDN_Item PickRayCat(float ux, float uy, int cat, array<int> exclude)
	{
		vector dir;
		vector start = Ray(ux, uy, dir);

		EDN_Item best;
		float bestScore = 1;
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (cat >= 0 && item.m_iCat != cat)
				continue;
			if (exclude && exclude.Find(item.m_iId) >= 0)
				continue;
			if (!EDN_View.InView(item))
				continue;

			vector center = EDN_Scenario.At(item) + Vector(0, 1.5, 0);
			if (item.m_iVehicle > 0)
				center = EDN_Scenario.MarkerPos(item);
			float t = vector.Dot(center - start, dir);
			if (t <= 0)
				continue;

			float radius = Math.Max(PickRadius(item), t * 0.02);
			float score = vector.Distance(start + dir * t, center) / radius;
			if (score < bestScore)
			{
				bestScore = score;
				best = item;
			}
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	protected static float GizmoRadius(EDN_Item item)
	{
		return Math.Clamp(vector.Distance(s_vCam, EDN_Scenario.At(item)) * 0.08, 2, 20);
	}

	//------------------------------------------------------------------------------------------------
	protected static vector HandlePos(EDN_Item item, float radius)
	{
		float rad = item.m_fYaw / RAD2DEG;
		return EDN_Scenario.At(item) + Vector(Math.Sin(rad) * radius, 0.3, Math.Cos(rad) * radius);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Cursor(out float ux, out float uy)
	{
		int mx;
		int my;
		WidgetManager.GetMousePos(mx, my);
		ToUnits(mx, my, ux, uy);
	}

	//------------------------------------------------------------------------------------------------
	protected static void ToUnits(int x, int y, out float ux, out float uy)
	{
		WorkspaceWidget ws = GetGame().GetWorkspace();
		ux = ws.DPIUnscale(x);
		uy = ws.DPIUnscale(y);
	}

	//------------------------------------------------------------------------------------------------
	// Left button pressed on the viewport (native pixels).
	static void OnMouseDown(int x, int y)
	{
		float ux;
		float uy;
		ToUnits(x, y, ux, uy);
		s_eDrag = EDN_EDrag.NONE;
		CloseMenu();

		if (s_iArmed >= 0)
		{
			PlaceArmed(ux, uy);
			return;
		}

		if (s_iLinkSource != 0)
		{
			TryLink(ux, uy);
			return;
		}

		bool add = IsShift() || s_bMulti;

		EDN_Item primary = EDN_Scenario.GetPrimary();
		if (primary && !add)
		{
			vector dir;
			vector start = Ray(ux, uy, dir);
			float radius = GizmoRadius(primary);
			if (RayNear(start, dir, HandlePos(primary, radius), radius * 0.3))
			{
				BeginDrag(EDN_EDrag.ROTATE, ux, uy, primary);
				SetStatus("Rotating: drag around the object, release to confirm.");
				return;
			}
		}

		EDN_Item picked = PickRay(ux, uy);
		if (picked && IsAlt() && !add)
		{
			if (!EDN_Scenario.IsSelected(picked.m_iId))
				EDN_Scenario.SelectOnly(picked.m_iId);

			BeginDrag(EDN_EDrag.ALTITUDE, ux, uy, picked);
			SetStatus("Altitude: drag up / down, release to confirm.");
			return;
		}

		if (picked)
		{
			if (add)
				EDN_Scenario.Toggle(picked.m_iId);
			else if (!EDN_Scenario.IsSelected(picked.m_iId))
				EDN_Scenario.SelectOnly(picked.m_iId);

			EDN_EdenUI.ShowInList();
			if (EDN_Scenario.IsSelected(picked.m_iId))
			{
				BeginDrag(EDN_EDrag.PENDING, ux, uy, picked);
				SetStatus(string.Format("Selected %1 (%2). Drag to move.", EDN_Scenario.NameOf(picked), EDN_Scenario.SelectedCount()));
			}
			else
			{
				SetStatus(string.Format("%1 objects selected.", EDN_Scenario.SelectedCount()));
			}
		}
		else if (!add)
		{
			EDN_Scenario.ClearSelection();
			SetStatus("Selection cleared.");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void BeginDrag(EDN_EDrag mode, float ux, float uy, EDN_Item anchor)
	{
		s_bHeld = Held();
		s_vDragCam = s_vCam;
		s_eDrag = mode;
		s_fDownX = ux;
		s_fDownY = uy;
		s_iDragPrimary = anchor.m_iId;

		s_aDragIds.Clear();
		s_aStartPos.Clear();
		s_aStartYaw.Clear();

		array<EDN_Item> items = {};
		EDN_Scenario.GetSelectedItems(items);
		foreach (EDN_Item item : items)
		{
			s_aDragIds.Insert(item.m_iId);
			s_aStartPos.Insert(EDN_Scenario.At(item));
			s_aStartYaw.Insert(item.m_fYaw);
		}

		vector grab;
		if (!RayPlane(ux, uy, EDN_Scenario.At(anchor)[1], grab))
			grab = EDN_Scenario.At(anchor);

		s_vGrab = grab;
		s_vCarry = EDN_Scenario.At(anchor) - grab;
		vector ground;
		if (GroundHit(ux, uy, ground))
			s_vCarry = EDN_Scenario.At(anchor) - ground;
		s_vCarry[1] = 0;
		s_fGrabAngle = Math.Atan2(grab[0] - EDN_Scenario.At(anchor)[0], grab[2] - EDN_Scenario.At(anchor)[2]) * RAD2DEG;

		if (mode == EDN_EDrag.ALTITUDE)
		{
			vector toCam = s_vCam - EDN_Scenario.At(anchor);
			toCam[1] = 0;
			if (toCam.Length() < 0.01)
				toCam = Vector(0, 0, 1);
			toCam.Normalize();
			s_vPlaneNormal = toCam;

			vector vgrab;
			if (!RayVerticalPlane(ux, uy, EDN_Scenario.At(anchor), s_vPlaneNormal, vgrab))
				vgrab = EDN_Scenario.At(anchor);
			s_fGrabY = vgrab[1];
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void PlaceArmed(float ux, float uy)
	{
		vector hit;
		if (!TerrainHit(ux, uy, hit))
		{
			SetStatus("Nothing under the cursor.");
			return;
		}

		string label;
		string prefab;
		int cat;
		int side;
		EDN_Palette.Get(s_iArmed, label, prefab, cat, side);

		if (cat == EDN_ECat.WAYPOINT)
		{
			// A waypoint needs somebody to walk it: a selected unit / group, the driver of a vehicle, or the waypoint of one.
			EDN_Item chosen = EDN_Scenario.GetPrimary();
			if (!EDN_Scenario.WalkerOf(chosen))
			{
				if (chosen && chosen.m_iCat == EDN_ECat.VEHICLE)
				{
					SetStatus("That vehicle has no driver: press DRIVER + GUNNERS first.");
					return;
				}
				SetStatus("Select a unit or group first (click it), then click the terrain to place its waypoint.");
				return;
			}
		}

		float yaw = Math.Repeat(Math.Atan2(hit[0] - s_vCam[0], hit[2] - s_vCam[2]) * RAD2DEG, 360);
		if (cat == EDN_ECat.UNIT)
		{
			// A ray that ends on a tree crown would leave the unit hanging in the air.
			float groundY = GetGame().GetWorld().GetSurfaceY(hit[0], hit[2]);
			if (hit[1] - groundY > 3)
				hit[1] = groundY;
		}
		EDN_Squad squad = EDN_Squads.Find(s_iPlaceSquad);
		if (squad && cat == EDN_ECat.UNIT)
		{
			int placed = EDN_Squads.Place(squad, hit, yaw);
			string note;
			if (placed < squad.m_aMembers.Count())
				note = " " + string.Format(EDN_Lang.Tr("%1 of them belong to mods that are not loaded."), squad.m_aMembers.Count() - placed);
			if (IsShift())
				note += " " + EDN_Lang.Tr("Shift: click again to place another one.");
			else
				s_iArmed = -1;
			SetStatus(EDN_Lang.RAW + string.Format(EDN_Lang.Tr("Your group %1 is placed: %2 soldiers."), squad.m_sName, placed) + note);
			return;
		}

		EDN_Item previous = EDN_Scenario.GetPrimary();
		EDN_Item item;
		if (cat == EDN_ECat.TRIGGER || cat == EDN_ECat.EFFECT || cat == EDN_ECat.MARKER)
			item = EDN_Scenario.PlaceData(label, cat, prefab.ToInt(), hit);
		else
			item = EDN_Scenario.Place(prefab, label, cat, side, hit, yaw);

		if (!item)
		{
			SetStatus("Could not place " + label + " (see log).");
			return;
		}

		string extra = string.Empty;
		if (cat == EDN_ECat.WAYPOINT && previous)
		{
			// A new waypoint goes to the unit / group that was selected (or to the one of the previous waypoint).
			EDN_Item owner = EDN_Scenario.WalkerOf(previous);
			if (owner)
			{
				EDN_Scenario.Link(item, owner);
				extra = string.Format(" Assigned to %1 %2.", owner.m_iId, owner.m_sLabel);
			}
		}

		EDN_Soldier configured = EDN_Soldiers.Find(s_iPlaceSoldier);
		if (configured && cat == EDN_ECat.UNIT)
		{
			EDN_Soldiers.Assign(item, configured);
			label = configured.m_sName;
		}

		if (s_bPlaceBox && cat == EDN_ECat.OBJECT)
		{
			for (int s = 0; s < EDN_Soldiers.Count(); s++)
			{
				item.m_aOffer.Insert(EDN_Soldiers.Get(s).m_iId);
			}
			extra = " " + EDN_Lang.Tr("It offers every configured soldier: right-click it to change that.");
		}

		EDN_Favourites.Used(s_iArmed);
		EDN_Scenario.SelectOnly(item.m_iId);
		EDN_View.Reveal(item);
		if (cat == EDN_ECat.WAYPOINT)
		{
			// The tool stays armed: the next waypoint continues the route of the same unit / group.
			if (extra.IsEmpty())
				extra = " Not assigned: select a unit first next time, or use LINK WP.";
			else
				extra = extra + " Click again for the next waypoint (Cycle closes the loop), right-click or NO TOOL to stop.";
		}
		else if (IsShift())
		{
			extra = extra + " Shift: click again to place another one.";
		}
		else
		{
			s_iArmed = -1;
		}

		SetStatus(string.Format("Placed %1.%2", label, extra));
		if (EDN_Scenario.IsDataOnly(item))
			EDN_EdenUI.WantTrigger(item.m_iId);
	}

	//------------------------------------------------------------------------------------------------
	protected static void TryLink(float ux, float uy)
	{
		EDN_Item waypoint = EDN_Scenario.Find(s_iLinkSource);
		if (!waypoint)
		{
			EndPick();
			SetStatus("Link cancelled.");
			return;
		}

		// Trigger lists: every click adds / removes one entry; a click on nothing ends the selection.
		if (s_iPickKind == 1 || s_iPickKind == 2 || s_iPickKind == 3 || s_iPickKind == 4 || s_iPickKind == 5 || s_iPickKind >= 6)
		{
			EDN_Item chosen;
			if (s_iPickKind == 1 || s_iPickKind == 3 || s_iPickKind == 5 || s_iPickKind >= 6)
				chosen = PickRay(ux, uy);
			else if (s_iPickKind == 4)
				chosen = PickRayCat(ux, uy, EDN_ECat.VEHICLE, null);
			else
				chosen = PickRayCat(ux, uy, EDN_ECat.EFFECT, null);

			if (!chosen)
			{
				EndPick();
				SetStatus("Selection finished.");
				return;
			}

			if (s_iPickKind == 1)
				SetStatus(EDN_Scenario.ToggleWatch(waypoint, chosen));
			else if (s_iPickKind == 3)
				SetStatus(EDN_Scenario.ToggleHide(waypoint, chosen));
			else if (s_iPickKind == 5)
				SetStatus(EDN_Scenario.ToggleBoard(waypoint, chosen));
			else if (s_iPickKind == 4)
				SetStatus(EDN_Scenario.ToggleDrop(waypoint, chosen));
			else if (s_iPickKind == 6)
				SetStatus(EDN_Scenario.ToggleSwitch(waypoint, chosen, waypoint.m_aOn, false));
			else if (s_iPickKind == 7)
				SetStatus(EDN_Scenario.ToggleSwitch(waypoint, chosen, waypoint.m_aOff, false));
			else if (s_iPickKind == 8)
				SetStatus(EDN_Scenario.ToggleSwitch(waypoint, chosen, waypoint.m_aDone, true));
			else
				SetStatus(EDN_Scenario.ToggleFx(waypoint, chosen));
			return;
		}

		s_iLinkSource = 0;
		EDN_Item target = PickRay(ux, uy);
		if (waypoint.m_iCat == EDN_ECat.TRIGGER)
			target = PickRayCat(ux, uy, EDN_ECat.WAYPOINT, null);

		if (!target)
		{
			SetStatus("Link cancelled (no unit or group under the cursor).");
			if (waypoint.m_iCat == EDN_ECat.TRIGGER)
				EDN_EdenUI.WantTrigger(waypoint.m_iId);
			return;
		}

		SetStatus(EDN_Scenario.Link(waypoint, target));
		if (waypoint.m_iCat == EDN_ECat.TRIGGER)
			EDN_EdenUI.WantTrigger(waypoint.m_iId);
	}

	//------------------------------------------------------------------------------------------------
	// Leaves the pick mode of a trigger and brings its window back.
	static void EndPick()
	{
		int source = s_iLinkSource;
		s_iLinkSource = 0;
		s_iPickKind = 0;
		if (source != 0)
			EDN_EdenUI.WantTrigger(source);
		MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	// Called every frame while editing.
	static void Update(vector cameraPos)
	{
		s_vCam = cameraPos;
		if (s_eDrag == EDN_EDrag.NONE)
			return;

		if (Held())
			s_bHeld = true;
		else if (s_bHeld)
		{
			OnMouseUp();
			return;
		}

		// Over a panel the object waits, and goes on when the cursor is back.
		if (EDN_EdenUI.CoversMouse())
			return;

		float ux;
		float uy;
		Cursor(ux, uy);

		if (s_eDrag == EDN_EDrag.PENDING)
		{
			if (Math.Sqrt(Math.Pow(ux - s_fDownX, 2) + Math.Pow(uy - s_fDownY, 2)) < DRAG_THRESHOLD && vector.Distance(cameraPos, s_vDragCam) < 1)
				return;

			s_eDrag = EDN_EDrag.MOVE;
		}

		BaseWorld world = GetGame().GetWorld();
		EDN_Item anchor = EDN_Scenario.Find(s_iDragPrimary);
		if (!anchor)
			return;

		if (s_eDrag == EDN_EDrag.MOVE)
		{
			vector hit;
			if (!GroundHit(ux, uy, hit))
				return;

			// Seen from another place, what was under the cursor at first may be far from the object: it comes closer.
			float moved = vector.Distance(cameraPos, s_vDragCam);
			s_vDragCam = cameraPos;
			float apart = s_vCarry.Length();
			if (moved > 0.01 && apart > CARRY_MAX)
				s_vCarry = s_vCarry * (Math.Max(CARRY_MAX, apart - moved) / apart);

			int first = s_aDragIds.Find(s_iDragPrimary);
			if (first < 0)
				return;
			vector delta = hit + s_vCarry - s_aStartPos[first];
			for (int i = 0; i < s_aDragIds.Count(); i++)
			{
				EDN_Item item = EDN_Scenario.Find(s_aDragIds[i]);
				if (!item)
					continue;

				vector start = s_aStartPos[i];
				float nx = start[0] + delta[0];
				float nz = start[2] + delta[2];
				float offset = start[1] - world.GetSurfaceY(start[0], start[2]);
				item.m_vPos = Vector(nx, world.GetSurfaceY(nx, nz) + offset, nz);
				item.m_vLive = item.m_vPos;
				EDN_Scenario.ApplyLive(item);
			}
		}
		else if (s_eDrag == EDN_EDrag.ALTITUDE)
		{
			vector vhit;
			if (!RayVerticalPlane(ux, uy, anchor.m_vPos, s_vPlaneNormal, vhit))
				return;

			float dy = vhit[1] - s_fGrabY;
			for (int k = 0; k < s_aDragIds.Count(); k++)
			{
				EDN_Item lifted = EDN_Scenario.Find(s_aDragIds[k]);
				if (!lifted)
					continue;

				vector from = s_aStartPos[k];
				float ground = world.GetSurfaceY(from[0], from[2]);
				lifted.m_vPos = Vector(from[0], Math.Max(from[1] + dy, ground), from[2]);
				lifted.m_vLive = lifted.m_vPos;
				EDN_Scenario.ApplyLive(lifted);
			}
		}
		else if (s_eDrag == EDN_EDrag.ROTATE)
		{
			vector point;
			if (!RayPlane(ux, uy, anchor.m_vPos[1], point))
				return;

			float angle = Math.Atan2(point[0] - anchor.m_vPos[0], point[2] - anchor.m_vPos[2]) * RAD2DEG;
			float change = angle - s_fGrabAngle;
			for (int j = 0; j < s_aDragIds.Count(); j++)
			{
				EDN_Item rotated = EDN_Scenario.Find(s_aDragIds[j]);
				if (!rotated)
					continue;

				float yaw = s_aStartYaw[j] + change;
				if (IsShift())
					yaw = Math.Round(yaw / 15) * 15;

				rotated.m_fYaw = Math.Repeat(yaw, 360);
				if (EDN_Scenario.IsPlaying() && rotated.m_iVehicle <= 0)
					rotated.m_vPos = s_aStartPos[j];
				EDN_Scenario.ApplyLive(rotated);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// The cursor left the map, for example because the camera turns with the other button: as long as the left button
	// is down the drag goes on.
	static void OnMouseLeave()
	{
		if (s_eDrag != EDN_EDrag.NONE && Held())
			return;
		OnMouseUp();
	}

	//------------------------------------------------------------------------------------------------
	// Esc: everything goes back to where it was. True when there was something to cancel.
	static bool CancelDrag()
	{
		if (s_eDrag == EDN_EDrag.NONE)
			return false;

		bool moved = s_eDrag != EDN_EDrag.PENDING;
		s_eDrag = EDN_EDrag.NONE;
		s_bDirty = true;
		if (!moved)
			return true;

		foreach (int i, int id : s_aDragIds)
		{
			EDN_Item item = EDN_Scenario.Find(id);
			if (!item)
				continue;

			item.m_vPos = s_aStartPos[i];
			item.m_vLive = item.m_vPos;
			item.m_fYaw = s_aStartYaw[i];
			EDN_Scenario.ApplyLive(item);
			EDN_Scenario.Settle(item);
		}
		SetStatus("Cancelled: everything is where it was.");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Left button released: confirm the drag.
	static void OnMouseUp()
	{
		if (s_eDrag == EDN_EDrag.MOVE)
		{
			float ux;
			float uy;
			Cursor(ux, uy);

			// Dropping units on a vehicle puts them inside.
			EDN_Item vehicle;
			if (!EDN_EdenUI.CoversMouse())
				vehicle = PickRayCat(ux, uy, EDN_ECat.VEHICLE, s_aDragIds);
			int boarded = 0;
			if (vehicle)
			{
				array<EDN_Item> dragged = {};
				foreach (int dragId : s_aDragIds)
				{
					EDN_Item draggedItem = EDN_Scenario.Find(dragId);
					if (draggedItem)
						dragged.Insert(draggedItem);
				}
				boarded = EDN_Scenario.BoardVehicle(vehicle, dragged);
			}

			foreach (int id : s_aDragIds)
			{
				EDN_Item moved = EDN_Scenario.Find(id);
				if (!moved)
					continue;
				if (boarded > 0 && (moved.m_iCat == EDN_ECat.UNIT || moved.m_iCat == EDN_ECat.GROUP))
					continue;

				// A unit dragged out of its vehicle gets out.
				bool leaves = moved.m_iVehicle > 0 && s_aDragIds.Find(moved.m_iVehicle) < 0;
				if (leaves)
				{
					moved.m_iVehicle = 0;
					EDN_Scenario.Rebuild(moved);
				}
				else
					EDN_Scenario.Settle(moved);
			}

			if (boarded > 0)
				SetStatus(string.Format("%1 unit(s) moved into %2.", boarded, vehicle.m_sLabel));
			else
				SetStatus(string.Format("%1 object(s) updated.", s_aDragIds.Count()));
		}
		else if (s_eDrag == EDN_EDrag.ROTATE || s_eDrag == EDN_EDrag.ALTITUDE)
		{
			foreach (int rid : s_aDragIds)
			{
				EDN_Scenario.Settle(EDN_Scenario.Find(rid));
			}
			SetStatus(string.Format("%1 object(s) updated.", s_aDragIds.Count()));
		}

		s_eDrag = EDN_EDrag.NONE;
		s_bDirty = true;
	}

	//------------------------------------------------------------------------------------------------
	// Blue link between group mates: a line plus dots every metre so it stays readable from far away.
	protected static void DrawGroupLink(vector from, vector to, int color, int flags)
	{
		EDN_Canvas.Line(color, from, to, 3);
	}

	//------------------------------------------------------------------------------------------------
	protected static void DrawSwitches(EDN_Item trigger, notnull array<int> ids, vector from, int color)
	{
		foreach (int id : ids)
		{
			EDN_Item item = EDN_Scenario.Find(id);
			if (item && EDN_Links.IsShown(trigger.m_iId, id))
				EDN_Canvas.Arrow(color, from, EDN_Scenario.MarkerPos(item));
		}
	}

	//------------------------------------------------------------------------------------------------
	// Markers, group / waypoint links and the move / rotate gizmo. Call every frame while editing.
	static void DrawEditor()
	{
		if (!EDN_Canvas.IsReady())
			return;

		EDN_Canvas.Begin();
		EDN_Links.BeginLines();
		int flags = 0;
		map<int, EDN_Item> leaders = new map<int, EDN_Item>();
		map<int, EDN_Item> lastWp = new map<int, EDN_Item>();
		map<int, EDN_Item> firstWp = new map<int, EDN_Item>();

		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (!EDN_View.InView(item))
			{
				// Not drawn, but the objects that are drawn still need to know their leader and the waypoint before.
				EDN_Item known;
				if (item.m_iCat == EDN_ECat.UNIT && item.m_iGroup > 0 && !leaders.Find(item.m_iGroup, known))
					leaders.Insert(item.m_iGroup, item);
				if (item.m_iCat == EDN_ECat.WAYPOINT && item.m_iLink != 0 && EDN_Scenario.Find(item.m_iLink))
				{
					if (!EDN_Scenario.IsCycle(item) && !firstWp.Find(item.m_iLink, known))
						firstWp.Insert(item.m_iLink, item);
					lastWp.Set(item.m_iLink, item);
				}
				continue;
			}
			int color = EDN_Scenario.SectionColor(EDN_Scenario.SectionOf(item));
			float radius = 0.4;
			bool selected = EDN_Scenario.IsSelected(item.m_iId);
			bool gone = item.m_bGone;
			if (EDN_Scenario.IsPlaying() && Replication.IsServer() && (item.m_iCat == EDN_ECat.UNIT || item.m_iCat == EDN_ECat.GROUP || item.m_iCat == EDN_ECat.VEHICLE))
				gone = EDN_Scenario.IsDestroyed(item);
			if ((item.m_bDead && item.m_iCat == EDN_ECat.UNIT) || (gone && EDN_Scenario.IsPlaying()))
				color = ARGB(200, 110, 110, 110);
			else if (item.m_bLocked && item.m_iCat == EDN_ECat.VEHICLE)
				color = ARGB(220, 255, 90, 90);
			else if (item.m_iCat == EDN_ECat.EFFECT)
				color = EDN_Effects.KindColor(item.m_iFx);
			else if (item.m_iCat == EDN_ECat.MARKER)
				color = EDN_Markers.KindColor(item.m_iFx);
			// Off at the start: the same colour, paler.
			if (item.m_bOff)
				color = (color & 0x00FFFFFF) | 0x60000000;
			if (selected)
			{
				color = ARGB(255, 255, 220, 0);
				radius = 0.7;
			}

			vector marker = EDN_Scenario.MarkerPos(item);
			float minPixels = 6;
			if (selected)
				minPixels = 9;
			if (item.m_iVehicle > 0)
			{
				radius = radius * 0.55;
				minPixels = minPixels * 0.7;
			}
			EDN_Canvas.Dot(color, marker, radius, minPixels);
			if (item.m_iVehicle > 0)
				EDN_Canvas.Line(color, EDN_Scenario.At(item) + Vector(0, 2.4, 0), marker);
			else
				EDN_Canvas.Line(color, EDN_Scenario.At(item) + Vector(0, 0.2, 0), marker);
			// Heading arrow on the ground
			float rad = item.m_fYaw / RAD2DEG;
			vector foot = EDN_Scenario.At(item) + Vector(0, 0.3, 0);
			EDN_Canvas.Arrow(color, foot, foot + Vector(Math.Sin(rad) * 1.6, 0, Math.Cos(rad) * 1.6));

			if (item.m_iCat == EDN_ECat.MARKER || item.m_iCat == EDN_ECat.EFFECT)
			{
				string caption = EDN_Markers.Caption(item);
				if (item.m_iCat == EDN_ECat.EFFECT)
					caption = EDN_Effects.KindName(item.m_iFx);
				EDN_Canvas.Text(EDN_Lang.Tr(caption), marker + Vector(0, 1.2, 0), color, 18);
			}

			bool circle = item.m_iCat == EDN_ECat.TRIGGER && item.m_iType == 0;
			if (item.m_iCat == EDN_ECat.EFFECT && EDN_Effects.IsBarrage(item.m_iFx))
				circle = true;
			if (circle)
			{
				vector circleStart = EDN_Scenario.At(item) + Vector(0, 0.5, item.m_fRadius);
				vector circlePrev = circleStart;
				for (int c = 1; c <= 48; c++)
				{
					float ca = c * 0.1308997;
					vector circleNext = EDN_Scenario.At(item) + Vector(Math.Sin(ca) * item.m_fRadius, 0.5, Math.Cos(ca) * item.m_fRadius);
					EDN_Canvas.Line(color, circlePrev, circleNext);
					circlePrev = circleNext;
				}
			}

			if (item.m_iCat == EDN_ECat.UNIT && item.m_iGroup > 0)
			{
				EDN_Item leader;
				if (!leaders.Find(item.m_iGroup, leader))
					leaders.Insert(item.m_iGroup, item);
				else if (EDN_Links.IsShown(item.m_iId, leader.m_iId))
					EDN_Canvas.Line(ARGB(200, 255, 255, 255), EDN_Scenario.At(leader) + Vector(0, 2.4, 0), marker);
			}

			if ((item.m_iCat == EDN_ECat.WAYPOINT || item.m_iCat == EDN_ECat.TRIGGER) && item.m_iLink != 0)
			{
				EDN_Item target = EDN_Scenario.Find(item.m_iLink);
				if (target)
				{
					// Waypoints of one unit / group form a chain: unit -> 1st -> 2nd -> ...
					EDN_Item before;
					if (item.m_iCat != EDN_ECat.WAYPOINT || !lastWp.Find(item.m_iLink, before))
						before = target;
					bool routeShown = EDN_Links.IsRouteShown(item, before, target);
					if (routeShown && before != target)
						EDN_Canvas.Arrow(ARGB(255, 255, 150, 30), EDN_Scenario.At(before) + Vector(0, 2.4, 0), marker);
					else if (routeShown)
						EDN_Canvas.Arrow(ARGB(255, 255, 150, 30), EDN_Scenario.At(target) + Vector(0, 2.4, 0), marker);

					if (item.m_iCat == EDN_ECat.WAYPOINT)
					{
						EDN_Item firstWaypoint;
						if (EDN_Scenario.IsCycle(item))
						{
							// A Cycle waypoint loops the route back to its first waypoint.
							if (firstWp.Find(item.m_iLink, firstWaypoint) && (routeShown || EDN_Links.IsShown(item.m_iId, firstWaypoint.m_iId)))
								EDN_Canvas.Arrow(ARGB(255, 255, 60, 255), marker, EDN_Scenario.At(firstWaypoint) + Vector(0, 3.2, 0));
						}
						else if (!firstWp.Find(item.m_iLink, firstWaypoint))
						{
							firstWp.Insert(item.m_iLink, item);
						}
						lastWp.Set(item.m_iLink, item);
					}
				}
			}

			if (item.m_iCat == EDN_ECat.TRIGGER)
			{
				foreach (int watchId : item.m_aWatch)
				{
					EDN_Item watched = EDN_Scenario.Find(watchId);
					if (watched && EDN_Links.IsShown(item.m_iId, watchId))
						EDN_Canvas.Arrow(ARGB(255, 255, 40, 40), marker, EDN_Scenario.MarkerPos(watched));
				}
				foreach (int fxId : item.m_aFx)
				{
					EDN_Item launched = EDN_Scenario.Find(fxId);
					if (launched && EDN_Links.IsShown(item.m_iId, fxId))
						EDN_Canvas.Arrow(ARGB(255, 255, 120, 20), marker, EDN_Scenario.MarkerPos(launched));
				}
				EDN_Item carrier = EDN_Scenario.Find(item.m_iBoardVehicle);
				if (carrier && EDN_Links.IsShown(item.m_iId, carrier.m_iId))
					EDN_Canvas.Arrow(ARGB(255, 120, 255, 120), marker, EDN_Scenario.MarkerPos(carrier));
				foreach (int boardId : item.m_aBoard)
				{
					EDN_Item rider = EDN_Scenario.Find(boardId);
					if (!EDN_Links.IsShown(item.m_iId, boardId) && !(carrier && EDN_Links.IsShown(boardId, carrier.m_iId)))
						continue;
					if (rider && carrier)
						EDN_Canvas.Arrow(ARGB(255, 120, 255, 120), EDN_Scenario.MarkerPos(rider), EDN_Scenario.MarkerPos(carrier));
					else if (rider)
						EDN_Canvas.Arrow(ARGB(255, 120, 255, 120), marker, EDN_Scenario.MarkerPos(rider));
				}
				DrawSwitches(item, item.m_aOn, marker, ARGB(255, 60, 255, 220));
				DrawSwitches(item, item.m_aOff, marker, ARGB(255, 150, 150, 150));
				DrawSwitches(item, item.m_aDone, marker, ARGB(255, 255, 255, 255));
				foreach (int dropId : item.m_aDrop)
				{
					EDN_Item dropped = EDN_Scenario.Find(dropId);
					if (dropped && EDN_Links.IsShown(item.m_iId, dropId))
						EDN_Canvas.Arrow(ARGB(255, 90, 200, 255), marker, EDN_Scenario.MarkerPos(dropped));
				}
			}
		}

		// A selected unit shows its whole group in blue: a line to every group mate and a blue halo on each.
		int groupBlue = ARGB(255, 0, 0, 255);
		map<int, bool> shownGroups = new map<int, bool>();
		int total = EDN_Scenario.Count();
		if (EDN_Links.Lines() == EDN_Links.LINES_OFF)
			total = 0;
		for (int s = 0; s < total; s++)
		{
			EDN_Item selUnit = EDN_Scenario.Get(s);
			if (selUnit.m_iCat != EDN_ECat.UNIT || selUnit.m_iGroup <= 0 || !EDN_Scenario.IsSelected(selUnit.m_iId))
				continue;

			vector selPos = EDN_Scenario.At(selUnit) + Vector(0, 2.4, 0);
			bool firstOfGroup = !shownGroups.Contains(selUnit.m_iGroup);
			shownGroups.Set(selUnit.m_iGroup, true);

			for (int g = 0; g < total; g++)
			{
				EDN_Item mate = EDN_Scenario.Get(g);
				if (mate.m_iCat != EDN_ECat.UNIT || mate.m_iGroup != selUnit.m_iGroup)
					continue;

				vector matePos = EDN_Scenario.At(mate) + Vector(0, 2.4, 0);
				if (firstOfGroup)
					DrawGroupLink(matePos, EDN_Scenario.At(mate), groupBlue, flags);
				if (mate.m_iId != selUnit.m_iId)
					DrawGroupLink(selPos, matePos, groupBlue, flags);
			}
		}

		// A selected group prefab shows its members the same way.
		for (int q = 0; q < total; q++)
		{
			EDN_Item selGroup = EDN_Scenario.Get(q);
			if (selGroup.m_iCat != EDN_ECat.GROUP || !selGroup.m_Entity || !EDN_Scenario.IsSelected(selGroup.m_iId))
				continue;

			vector groupPos = EDN_Scenario.At(selGroup) + Vector(0, 2.4, 0);
			array<IEntity> members = {};
			EDN_Scenario.GetUnits(selGroup.m_Entity, members);
			foreach (IEntity member : members)
			{
				vector memberPos = member.GetOrigin() + Vector(0, 2.2, 0);
				DrawGroupLink(memberPos, member.GetOrigin(), groupBlue, flags);
				DrawGroupLink(groupPos, memberPos, groupBlue, flags);
			}
		}

		EDN_Team.Draw();

		EDN_Item primary = EDN_Scenario.GetPrimary();
		if (!primary)
		{
			EDN_Canvas.End();
			return;
		}

		float ring = GizmoRadius(primary);
		vector previous = EDN_Scenario.At(primary) + Vector(0, 0.3, ring);
		for (int p = 1; p <= 32; p++)
		{
			float a = p * 0.19634954;
			vector current = EDN_Scenario.At(primary) + Vector(Math.Sin(a) * ring, 0.3, Math.Cos(a) * ring);
			EDN_Canvas.Line(ARGB(255, 255, 200, 0), previous, current);
			previous = current;
		}

		vector handle = HandlePos(primary, ring);
		EDN_Canvas.Line(ARGB(255, 255, 140, 0), EDN_Scenario.At(primary) + Vector(0, 0.3, 0), handle);
		EDN_Canvas.Dot(ARGB(255, 255, 120, 0), handle, ring * 0.12, 8);
		EDN_Canvas.End();
	}
}
