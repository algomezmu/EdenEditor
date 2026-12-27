// Undo / redo. After every change the whole scenario is kept as text (the format of the saves), so any action of the
// editor can be undone without knowing about it here.

class EDN_History
{
	protected static const int MAX_STEPS = 40;
	protected static const int QUIET_MS = 350;

	protected static ref array<string> s_aUndo = {};		// the last one is the state on screen
	protected static ref array<string> s_aRedo = {};
	protected static bool s_bPending = true;
	protected static int s_iTouched;

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_aUndo.Clear();
		s_aRedo.Clear();
		s_bPending = true;
		s_iTouched = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Something may have changed: it is looked at once the user is done with the action.
	static void Touch()
	{
		s_bPending = true;
		s_iTouched = System.GetTickCount();
	}

	//------------------------------------------------------------------------------------------------
	protected static string State()
	{
		array<string> lines = {};
		EDN_Scenario.GetLines(lines);
		return SCR_StringHelper.Join("\n", lines);
	}

	//------------------------------------------------------------------------------------------------
	static void Update()
	{
		if (!s_bPending || EDN_Scenario.IsPlaying() || EDN_Interact.IsDragging())
			return;
		if (System.GetTickCount() - s_iTouched < QUIET_MS)
			return;

		s_bPending = false;
		Keep();
	}

	//------------------------------------------------------------------------------------------------
	// The mission starts: a change of a moment ago is kept first.
	static void Commit()
	{
		if (!s_bPending || System.IsConsoleApp())
			return;

		s_bPending = false;
		Keep();
	}

	//------------------------------------------------------------------------------------------------
	protected static void Keep()
	{
		string state = State();
		if (!s_aUndo.IsEmpty() && s_aUndo[s_aUndo.Count() - 1] == state)
			return;

		s_aUndo.Insert(state);
		s_aRedo.Clear();
		if (s_aUndo.Count() > MAX_STEPS)
			s_aUndo.RemoveOrdered(0);
	}

	//------------------------------------------------------------------------------------------------
	// The mission is over: what was changed while it ran goes away. REDO brings it back. False when nothing was changed.
	static bool Revert()
	{
		if (s_aUndo.IsEmpty() || System.IsConsoleApp())
			return false;

		string now = State();
		if (now == s_aUndo[s_aUndo.Count() - 1])
			return false;

		s_aRedo.Clear();
		s_aRedo.Insert(now);
		s_bPending = false;
		Show(s_aUndo[s_aUndo.Count() - 1]);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static bool CanUndo()
	{
		return s_aUndo.Count() > 1;
	}

	//------------------------------------------------------------------------------------------------
	static bool CanRedo()
	{
		return !s_aRedo.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	static string Undo()
	{
		if (EDN_Scenario.IsPlaying())
			return "The mission is running: press STOP to edit.";

		Keep();
		if (!CanUndo())
			return "Nothing to undo.";

		s_aRedo.Insert(s_aUndo[s_aUndo.Count() - 1]);
		s_aUndo.RemoveOrdered(s_aUndo.Count() - 1);
		Show(s_aUndo[s_aUndo.Count() - 1]);
		return "Undone.";
	}

	//------------------------------------------------------------------------------------------------
	static string Redo()
	{
		if (EDN_Scenario.IsPlaying())
			return "The mission is running: press STOP to edit.";
		if (!CanRedo())
			return "Nothing to redo.";

		string state = s_aRedo[s_aRedo.Count() - 1];
		s_aRedo.RemoveOrdered(s_aRedo.Count() - 1);
		s_aUndo.Insert(state);
		Show(state);
		return "Redone.";
	}

	//------------------------------------------------------------------------------------------------
	protected static void Show(string state)
	{
		array<string> lines = {};
		state.Split("\n", lines, true);
		EDN_Scenario.Restore(lines);

		// The numbers may be written slightly differently after reading them.
		s_aUndo[s_aUndo.Count() - 1] = State();
	}
}
