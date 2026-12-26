// Editor markers drawn with widgets: the debug Shape primitives are not rendered by the retail game.
class EDN_Canvas
{
	protected static const int MAX_TEXTS = 40;

	protected static Widget s_wHost;
	protected static CanvasWidget s_wCanvas;
	protected static ref array<ref CanvasWidgetCommand> s_aCmds = {};
	protected static ref array<TextWidget> s_aTexts = {};
	protected static int s_iTextUsed;
	protected static float s_fW;
	protected static float s_fH;
	protected static float s_fScale = 1;

	//------------------------------------------------------------------------------------------------
	// Called when the overlay is (re)built: the layer sits above the viewport button and below the panels.
	static void Attach(Widget root, float w, float h)
	{
		WorkspaceWidget ws = GetGame().GetWorkspace();
		s_aTexts.Clear();
		s_iTextUsed = 0;
		s_fW = w;
		s_fH = h;

		s_wHost = ws.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 2, root);
		if (!s_wHost)
			return;

		s_wHost.SetName("edn_markers");
		FrameSlot.SetPos(s_wHost, 0, 0);
		FrameSlot.SetSize(s_wHost, w, h);

		s_wCanvas = CanvasWidget.Cast(ws.CreateWidget(WidgetType.CanvasWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 0, s_wHost));
		if (!s_wCanvas)
			return;

		FrameSlot.SetPos(s_wCanvas, 0, 0);
		FrameSlot.SetSize(s_wCanvas, w, h);
	}

	//------------------------------------------------------------------------------------------------
	static bool IsReady()
	{
		return s_wHost && s_wCanvas;
	}

	//------------------------------------------------------------------------------------------------
	static void Begin()
	{
		s_aCmds.Clear();
		s_iTextUsed = 0;
		s_fScale = GetGame().GetWorkspace().DPIScale(1);
	}

	//------------------------------------------------------------------------------------------------
	static void End()
	{
		if (!s_wCanvas)
			return;

		s_wCanvas.SetDrawCommands(s_aCmds);
		for (int i = s_iTextUsed; i < s_aTexts.Count(); i++)
		{
			if (s_aTexts[i])
				s_aTexts[i].SetVisible(false);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Screen position in UI units; false when the point is behind the camera.
	static bool Project(vector world, out float x, out float y)
	{
		vector screen = GetGame().GetWorkspace().ProjWorldToScreen(world, GetGame().GetWorld());
		if (screen[2] <= 0)
			return false;

		x = screen[0];
		y = screen[1];
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void Line(int color, vector from, vector to, float width = 2)
	{
		float x1;
		float y1;
		float x2;
		float y2;
		if (!Project(from, x1, y1) || !Project(to, x2, y2))
			return;

		Line2D(color, x1, y1, x2, y2, width);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Line2D(int color, float x1, float y1, float x2, float y2, float width)
	{
		LineDrawCommand line = new LineDrawCommand();
		line.m_Vertices = new array<float>();
		line.m_Vertices.Insert(x1 * s_fScale);
		line.m_Vertices.Insert(y1 * s_fScale);
		line.m_Vertices.Insert(x2 * s_fScale);
		line.m_Vertices.Insert(y2 * s_fScale);
		line.m_fWidth = width;
		line.m_iColor = color;
		s_aCmds.Insert(line);
	}

	//------------------------------------------------------------------------------------------------
	// Filled disc: the size follows the world radius with a minimum so far away markers stay visible.
	static void Dot(int color, vector world, float worldRadius, float minPixels)
	{
		float x;
		float y;
		if (!Project(world, x, y))
			return;

		if (Math.AbsFloat(x) > 20000 || Math.AbsFloat(y) > 20000)
			return;

		float top;
		float topY;
		float radius = minPixels;
		if (Project(world + Vector(0, worldRadius, 0), top, topY))
			radius = Math.Max(Math.AbsFloat(topY - y), minPixels);

		radius = Math.Min(radius, 60);
		PolygonDrawCommand poly = new PolygonDrawCommand();
		poly.m_Vertices = new array<float>();
		for (int i = 0; i < 14; i++)
		{
			float a = i * 0.4487989;
			poly.m_Vertices.Insert((x + Math.Sin(a) * radius) * s_fScale);
			poly.m_Vertices.Insert((y + Math.Cos(a) * radius) * s_fScale);
		}
		poly.m_iColor = color;
		s_aCmds.Insert(poly);
	}

	//------------------------------------------------------------------------------------------------
	static void Arrow(int color, vector from, vector to, float width = 2)
	{
		float x1;
		float y1;
		float x2;
		float y2;
		if (!Project(from, x1, y1) || !Project(to, x2, y2))
			return;

		Line2D(color, x1, y1, x2, y2, width);

		float dx = x1 - x2;
		float dy = y1 - y2;
		float length = Math.Sqrt(dx * dx + dy * dy);
		if (length < 12)
			return;

		dx /= length;
		dy /= length;
		float head = 12;
		Line2D(color, x2, y2, x2 + (dx * 0.8660254 - dy * 0.5) * head, y2 + (dy * 0.8660254 + dx * 0.5) * head, width);
		Line2D(color, x2, y2, x2 + (dx * 0.8660254 + dy * 0.5) * head, y2 + (dy * 0.8660254 - dx * 0.5) * head, width);
	}

	//------------------------------------------------------------------------------------------------
	static void Text(string text, vector world, int color, float size)
	{
		float x;
		float y;
		if (!Project(world, x, y) || !s_wHost)
			return;

		if (s_iTextUsed >= MAX_TEXTS)
			return;

		if (s_iTextUsed >= s_aTexts.Count())
		{
			WorkspaceWidget ws = GetGame().GetWorkspace();
			TextWidget created = TextWidget.Cast(ws.CreateWidget(WidgetType.TextWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOWRAP, Color.White, 1, s_wHost));
			if (!created)
				return;

			created.SetExactFontSize(size);
			s_aTexts.Insert(created);
		}

		TextWidget label = s_aTexts[s_iTextUsed];
		s_iTextUsed++;
		if (!label)
			return;

		label.SetVisible(true);
		label.SetText(text);
		label.SetColorInt(color);
		label.SetExactFontSize(size);
		FrameSlot.SetPos(label, x + 10, y - size);
		FrameSlot.SetSize(label, 240, size * 1.6);
	}
}
