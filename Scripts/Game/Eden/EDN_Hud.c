// Small on-screen texts that stay visible while the editor UI is hidden (PLAY AS):
// a permanent hint and temporary trigger messages.

class EDN_Hud
{
	protected static TextWidget s_wMessage;
	protected static TextWidget s_wHint;
	protected static float s_fMessageLeft;

	//------------------------------------------------------------------------------------------------
	protected static TextWidget Make(float y, int size, Color color)
	{
		WorkspaceWidget ws = GetGame().GetWorkspace();
		if (!ws)
			return null;

		float w = ws.DPIUnscale(ws.GetWidth());
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.VCENTER | WidgetFlags.NOWRAP | WidgetFlags.IGNORE_CURSOR | WidgetFlags.CENTER;
		TextWidget tw = TextWidget.Cast(ws.CreateWidget(WidgetType.TextWidgetTypeID, flags, color, 200, null));
		if (!tw)
			return null;

		FrameSlot.SetPos(tw, w * 0.5 - 600, y);
		FrameSlot.SetSize(tw, 1200, 44);
		tw.SetExactFontSize(size);
		return tw;
	}

	//------------------------------------------------------------------------------------------------
	static void ShowMessage(string text, float seconds)
	{
		if (!s_wMessage)
			s_wMessage = Make(110, 30, new Color(1, 0.9, 0.3, 1));

		if (!s_wMessage)
			return;

		s_wMessage.SetText(EDN_Lang.Tr(text));
		s_wMessage.SetVisible(true);
		s_fMessageLeft = seconds;
	}

	//------------------------------------------------------------------------------------------------
	static void ClearMessage()
	{
		s_fMessageLeft = 0;
		if (s_wMessage)
			s_wMessage.SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	static void SetHint(string text)
	{
		if (text.IsEmpty())
		{
			if (s_wHint)
				s_wHint.SetVisible(false);
			return;
		}

		if (!s_wHint)
			s_wHint = Make(50, 22, new Color(1, 1, 1, 0.9));

		if (!s_wHint)
			return;

		s_wHint.SetText(EDN_Lang.Tr(text));
		s_wHint.SetVisible(true);
	}

	//------------------------------------------------------------------------------------------------
	static void Update(float timeSlice)
	{
		if (s_fMessageLeft <= 0)
			return;

		s_fMessageLeft -= timeSlice;
		if (s_fMessageLeft <= 0 && s_wMessage)
			s_wMessage.SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	// Widgets die with the world: forget them when a new session starts.
	static void Reset()
	{
		if (s_wMessage)
			s_wMessage.RemoveFromHierarchy();
		if (s_wHint)
			s_wHint.RemoveFromHierarchy();

		s_wMessage = null;
		s_wHint = null;
		s_fMessageLeft = 0;
	}
}
