// Editing with several people. The machine that runs the game (a dedicated server or the player who hosts) has the good copy
// of the mission. Every editor gets it when he comes in, sends what he changes and receives what the others change.
//
//  - Dedicated server: every logged in admin is an editor. The server keeps the mission as text, also when nobody is there.
//  - Hosted game: the host is an editor, and he says which of the other players are (EDITORS button).
//
// What an editor has selected is his, so that nobody moves or deletes it at the same time. Who needs it clicks it a second
// time and takes it: the last one who picked an object has it.

enum EDN_ETell
{
	TEXT,		// a chunk of the text of the next message
	WELCOME,	// you are an editor; "arg" is the block of numbers for the objects that you make
	FULL,		// the whole mission
	EDIT,		// what another editor changed
	CONFIRM,	// your changes up to number "arg" arrived
	PEERS,		// where the other editors are and what they have selected
	NAME,		// name of the mission
	NOTE,		// a line for the status bar
	ALLOW,		// hosted game: the host lets you edit
	CLOSE		// you are not an editor any more
}

// Server: a player on another machine who edits the mission.
class EDN_Editor
{
	int m_iPlayer;
	string m_sName;
	int m_iSlot;
	string m_sText;			// text received so far
	string m_sLook;			// "x,y,z;selected,selected,"
	string m_sTold;			// what he was told about the others
	bool m_bPlays;			// in the game as a normal player
	bool m_bJoin;			// wants to play as soon as the mission runs
	bool m_bReady;			// has received the mission
	IEntity m_Soldier;		// his soldier while he looks around with the editor camera
	IEntity m_Possessed;	// PLAY AS
	float m_fDead;
}

// Another editor, as this editor sees him.
class EDN_Peer
{
	int m_iPlayer;
	string m_sName;
	bool m_bPlays;
	vector m_vCam;
	string m_sLook;
	ref array<int> m_aSel = {};
	ref map<int, int> m_mSince = new map<int, int>();	// object -> when he picked it, by the clock of this machine
	int m_iTick;			// last time that he did something
}

class EDN_Team
{
	static const int BLOCK = 100000;			// numbers per editor
	protected static const int CHUNK = 600;
	protected static const int MAX_SELECTED = 80;
	protected static const int IDLE_MS = 120000;	// who does nothing for this long holds nothing
	protected static const int SAME_MS = 1500;		// two who pick an object this close together did it at the same time
	protected static const int ASK_MS = 6000;		// time for the second click that takes an object

	// Server
	protected static ref array<ref EDN_Editor> s_aEditors = {};
	protected static ref array<int> s_aAllowed = {};
	protected static ref EDN_Board s_Board = new EDN_Board();	// dedicated server: the mission
	protected static ref EDN_Board s_Start;						// and as it was at START
	protected static bool s_bWasPlaying;
	protected static float s_fLook;
	protected static float s_fCheck;
	protected static string s_sName;

	// Every editor
	protected static ref array<ref EDN_Peer> s_aPeers = {};
	protected static ref map<int, int> s_mHeld = new map<int, int>();	// object -> index of who has it
	protected static ref map<int, int> s_mMine = new map<int, int>();	// object -> when this editor picked it
	protected static ref map<int, int> s_mAsked = new map<int, int>();	// object of somebody else -> first click on it
	protected static int s_iSlot;
	protected static string s_sText;
	protected static string s_sToldName;
	protected static bool s_bForeignName;
	protected static float s_fSendLook;
	protected static string s_sSentLook;

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_aEditors.Clear();
		s_aAllowed.Clear();
		s_Board.Clear();
		s_Start = null;
		s_bWasPlaying = false;
		s_sName = string.Empty;
		s_aPeers.Clear();
		s_mHeld.Clear();
		s_mMine.Clear();
		s_mAsked.Clear();
		s_iSlot = 0;
		s_sText = string.Empty;
		s_sToldName = string.Empty;
		s_bForeignName = false;
		s_sSentLook = string.Empty;
		EDN_Live.Reset();
	}

	//------------------------------------------------------------------------------------------------
	// A dedicated server.
	static bool NoScreen()
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		return mode && mode.IsHeadless();
	}

	//------------------------------------------------------------------------------------------------
	// Numbers
	//------------------------------------------------------------------------------------------------
	// Every editor numbers his objects from his own block: two of them never use the same number.
	static int FirstNumber()
	{
		return s_iSlot * BLOCK + 1;
	}

	//------------------------------------------------------------------------------------------------
	// The next free number after this one came in.
	static int NextNumber(int next, int used)
	{
		next = Math.Max(next, FirstNumber());
		if (used >= next && used < FirstNumber() + BLOCK - 1)
			return used + 1;
		return next;
	}

	//------------------------------------------------------------------------------------------------
	// Server
	//------------------------------------------------------------------------------------------------
	static EDN_Board Board()
	{
		return s_Board;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsAllowed(int playerId)
	{
		return s_aAllowed.Find(playerId) >= 0;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Editor FindEditor(int playerId)
	{
		foreach (EDN_Editor editor : s_aEditors)
		{
			if (editor.m_iPlayer == playerId)
				return editor;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static void GetEditors(notnull array<EDN_Editor> result)
	{
		foreach (EDN_Editor editor : s_aEditors)
		{
			result.Insert(editor);
		}
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Editor Enter(int playerId)
	{
		EDN_Editor editor = FindEditor(playerId);
		if (editor)
			return editor;

		editor = new EDN_Editor();
		editor.m_iPlayer = playerId;
		editor.m_sName = CleanName(GetGame().GetPlayerManager().GetPlayerName(playerId));
		editor.m_iSlot = 1;
		bool taken = true;
		while (taken)
		{
			taken = false;
			foreach (EDN_Editor other : s_aEditors)
			{
				if (other.m_iSlot == editor.m_iSlot)
					taken = true;
			}
			if (taken)
				editor.m_iSlot++;
		}
		s_aEditors.Insert(editor);
		return editor;
	}

	//------------------------------------------------------------------------------------------------
	protected static string CleanName(string name)
	{
		name.Replace("|", " ");
		name.Replace("\n", " ");
		if (name.IsEmpty())
			name = "Editor";
		return name;
	}

	//------------------------------------------------------------------------------------------------
	// He gets the mission and the numbers for his objects.
	static void Welcome(notnull EDN_Editor editor)
	{
		editor.m_sTold = string.Empty;
		editor.m_bReady = true;
		Tell(editor, EDN_ETell.WELCOME, editor.m_iSlot, string.Empty);
		SendName(editor);
		SendAll(editor);
		EDN_Live.ForgetPlaces();
		TellOthers(editor, "%1 is editing too.");
	}

	//------------------------------------------------------------------------------------------------
	static void Leave(notnull EDN_Editor editor)
	{
		TellOthers(editor, "%1 stopped editing.");
		s_aEditors.RemoveItem(editor);
	}

	//------------------------------------------------------------------------------------------------
	// A line in the status bar of everybody else.
	static void TellOthers(EDN_Editor editor, string text)
	{
		string name = HostName();
		if (editor)
			name = editor.m_sName;

		foreach (EDN_Editor other : s_aEditors)
		{
			if (other != editor)
				Tell(other, EDN_ETell.NOTE, 0, text + "|" + name);
		}
		if (editor && !NoScreen())
			EDN_Interact.SetStatus(string.Format(EDN_Lang.Tr(text), name));
	}

	//------------------------------------------------------------------------------------------------
	protected static string HostName()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return "Host";
		return CleanName(GetGame().GetPlayerManager().GetPlayerName(pc.GetPlayerId()));
	}

	//------------------------------------------------------------------------------------------------
	static void Tell(notnull EDN_Editor editor, int kind, int arg, string text)
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (!mode)
			return;

		int length = text.Length();
		int pos = 0;
		while (length - pos > CHUNK)
		{
			int cut = EDN_EdenGameMode.CutPoint(text, pos, CHUNK);
			mode.TellEditor(editor.m_iPlayer, EDN_ETell.TEXT, 0, text.Substring(pos, cut - pos));
			pos = cut;
		}
		mode.TellEditor(editor.m_iPlayer, kind, arg, text.Substring(pos, length - pos));
	}

	//------------------------------------------------------------------------------------------------
	static void SendAll(notnull EDN_Editor editor)
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		string text;
		if (mode && mode.IsHeadless())
		{
			text = s_Board.Text();
		}
		else
		{
			EDN_Board now = new EDN_Board();
			now.SetCurrent();
			text = now.Text();
		}
		Tell(editor, EDN_ETell.FULL, 0, text);
	}

	//------------------------------------------------------------------------------------------------
	protected static void SendName(notnull EDN_Editor editor)
	{
		string name = s_sName;
		if (!NoScreen())
			name = EDN_Scenario.GetName();
		Tell(editor, EDN_ETell.NAME, 0, name);
	}

	//------------------------------------------------------------------------------------------------
	static void SetName(EDN_Editor from, string name)
	{
		s_sName = name;
		if (!NoScreen())
			ReadName(name);
		foreach (EDN_Editor other : s_aEditors)
		{
			if (other != from)
				SendName(other);
		}
	}

	//------------------------------------------------------------------------------------------------
	static void Relay(notnull array<ref EDN_Change> changes, EDN_Editor from)
	{
		if (s_aEditors.IsEmpty())
			return;

		string text = EDN_Board.Pack(EDN_Live.s_iRun, changes);
		foreach (EDN_Editor other : s_aEditors)
		{
			if (other != from && other.m_bReady)
				Tell(other, EDN_ETell.EDIT, 0, text);
		}
	}

	//------------------------------------------------------------------------------------------------
	// An editor sent everything of one action.
	static void Received(notnull EDN_Editor from, int sequence)
	{
		string text = from.m_sText;
		from.m_sText = string.Empty;
		array<ref EDN_Change> changes = {};
		int run = EDN_Board.Unpack(text, changes);
		bool playing = EDN_Scenario.IsPlaying();
		bool late = run != EDN_Live.s_iRun;

		Tell(from, EDN_ETell.CONFIRM, sequence, string.Empty);

		// Made during a mission that has ended in the meantime: it goes away like everything else of that run.
		if (late && !playing)
		{
			SendAll(from);
			return;
		}

		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (mode && mode.IsHeadless())
		{
			s_Board.Apply(changes);
			if (late && s_Start)
				s_Start.Apply(changes);
			if (playing || mode.IsStarting())
				EDN_Scenario.Merge(changes);
		}
		else
		{
			if (late)
				EDN_History.AddToStart(changes);
			EDN_Live.ApplyOther(changes);
		}
		Relay(changes, from);
		Print(string.Format("[EDEN] Team: %1 changed %2 objects", from.m_sName, changes.Count()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	// Dedicated server: the mission starts from the good copy, and goes back to it at the end.
	static void KeepStart()
	{
		s_Start = new EDN_Board();
		s_Start.Copy(s_Board);
	}

	//------------------------------------------------------------------------------------------------
	protected static void BackToStart()
	{
		if (s_Start)
		{
			// The hour stays as it was set last (see EDN_History.KeepSky).
			s_Start.Put(EDN_Sky.NUMBER, s_Board.Line(EDN_Sky.NUMBER), EDN_Board.FIRST);
			s_Board.Copy(s_Start);
		}
		s_Start = null;
	}

	//------------------------------------------------------------------------------------------------
	static void SendPlaces(string text)
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		foreach (EDN_Editor editor : s_aEditors)
		{
			if (mode && editor.m_bReady)
				mode.TellPlaces(editor.m_iPlayer, text);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Server, every frame.
	static void ServerFrame(notnull EDN_EdenGameMode mode, float timeSlice)
	{
		// START and STOP can come from anybody, or from a trigger: this is the one place that tells the editors.
		bool playing = EDN_Scenario.IsPlaying();
		if (playing != s_bWasPlaying)
		{
			s_bWasPlaying = playing;
			if (!playing)
				BackToStart();
			EDN_Live.ForgetPlaces();
			foreach (EDN_Editor told : s_aEditors)
			{
				mode.TellState(told, string.Empty);
				if (!playing)
					SendAll(told);
			}
		}
		if (s_aEditors.IsEmpty() && s_aPeers.IsEmpty())
			return;

		if (playing)
			EDN_Live.SendPlaces(timeSlice);

		s_fCheck += timeSlice;
		if (s_fCheck > 1)
		{
			s_fCheck = 0;
			array<EDN_Editor> all = {};
			GetEditors(all);
			foreach (EDN_Editor editor : all)
			{
				if (!mode.MayEdit(editor.m_iPlayer))
					mode.DropEditor(editor);
			}
		}

		s_fLook += timeSlice;
		if (s_fLook < 0.4)
			return;

		s_fLook = 0;
		string host;
		if (!NoScreen())
			host = PeerLine(0, HostName(), !mode.IsEditing(), MyLook(mode));
		foreach (EDN_Editor reader : s_aEditors)
		{
			string text = host;
			foreach (EDN_Editor other : s_aEditors)
			{
				if (other != reader && other.m_bReady)
					text += PeerLine(other.m_iPlayer, other.m_sName, other.m_bPlays || other.m_Possessed, other.m_sLook);
			}
			if (text == reader.m_sTold)
				continue;

			reader.m_sTold = text;
			Tell(reader, EDN_ETell.PEERS, 0, text);
		}

		if (NoScreen())
			return;

		string mine;
		foreach (EDN_Editor guest : s_aEditors)
		{
			if (guest.m_bReady)
				mine += PeerLine(guest.m_iPlayer, guest.m_sName, guest.m_bPlays || guest.m_Possessed, guest.m_sLook);
		}
		ReadPeers(mine);
	}

	//------------------------------------------------------------------------------------------------
	protected static string PeerLine(int playerId, string name, bool plays, string look)
	{
		int state = 0;
		if (plays)
			state = 1;
		return string.Format("%1|%2|%3|%4\n", playerId, state, look, name);
	}

	//------------------------------------------------------------------------------------------------
	// Hosted game: the host lets a player edit, or not any more.
	static void Allow(int playerId, bool allow)
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (!mode || !Replication.IsServer())
			return;

		if (allow)
		{
			if (!IsAllowed(playerId))
				s_aAllowed.Insert(playerId);
			mode.TellEditor(playerId, EDN_ETell.ALLOW, 1, string.Empty);
			return;
		}

		s_aAllowed.RemoveItem(playerId);
		EDN_Editor editor = FindEditor(playerId);
		if (editor)
			mode.DropEditor(editor);
		else
			mode.TellEditor(playerId, EDN_ETell.CLOSE, 0, string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// Every editor
	//------------------------------------------------------------------------------------------------
	static void Hear(int kind, int arg, string text)
	{
		if (kind == EDN_ETell.TEXT)
		{
			s_sText += text;
			return;
		}

		string whole = s_sText + text;
		s_sText = string.Empty;
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (!mode)
			return;

		switch (kind)
		{
			case EDN_ETell.WELCOME:
				s_iSlot = arg;
				EDN_Live.ForgetWaiting();
				EDN_Scenario.UseNumbers();
				break;
			case EDN_ETell.FULL:
				EDN_Live.ApplyAll(whole);
				break;
			case EDN_ETell.EDIT:
				array<ref EDN_Change> changes = {};
				EDN_Board.Unpack(whole, changes);
				EDN_Live.ApplyOther(changes);
				break;
			case EDN_ETell.CONFIRM:
				EDN_Live.Confirm(arg);
				break;
			case EDN_ETell.PEERS:
				ReadPeers(whole);
				break;
			case EDN_ETell.NAME:
				ReadName(whole);
				break;
			case EDN_ETell.NOTE:
				int cut = whole.IndexOf("|");
				if (cut > 0)
					EDN_Interact.SetStatus(string.Format(EDN_Lang.Tr(whole.Substring(0, cut)), whole.Substring(cut + 1, whole.Length() - cut - 1)));
				break;
			case EDN_ETell.ALLOW:
				mode.SetAllowed(true);
				break;
			case EDN_ETell.CLOSE:
				mode.SetAllowed(false);
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void ReadName(string name)
	{
		s_sToldName = name;
		if (name == EDN_Scenario.GetName())
			return;

		EDN_Scenario.SetName(name);
		s_bForeignName = !name.IsEmpty();
		EDN_Interact.MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	// The name comes from somebody else: SAVE asks first, because a file of this name on this computer can be another mission.
	static bool HasForeignName()
	{
		return s_bForeignName;
	}

	//------------------------------------------------------------------------------------------------
	static void OwnName()
	{
		s_bForeignName = false;
	}

	//------------------------------------------------------------------------------------------------
	// "id|state|x,y,z;selected,selected,|name"
	protected static void ReadPeers(string text)
	{
		array<string> lines = {};
		text.Split("\n", lines, true);
		array<ref EDN_Peer> peers = {};
		bool changed = lines.Count() != s_aPeers.Count();
		foreach (string line : lines)
		{
			array<string> parts = {};
			line.Split("|", parts, false);
			if (parts.Count() < 4)
				continue;

			EDN_Peer peer = FindPeer(parts[0].ToInt());
			if (!peer)
			{
				peer = new EDN_Peer();
				peer.m_iPlayer = parts[0].ToInt();
				peer.m_iTick = System.GetTickCount();
				changed = true;
			}
			bool plays = parts[1] == "1";
			if (plays != peer.m_bPlays || peer.m_sName != parts[3])
				changed = true;
			peer.m_bPlays = plays;
			peer.m_sName = parts[3];
			if (peer.m_sLook != parts[2])
			{
				peer.m_sLook = parts[2];
				peer.m_iTick = System.GetTickCount();
				ReadLook(peer);
			}
			peers.Insert(peer);
		}

		s_aPeers.Clear();
		foreach (EDN_Peer kept : peers)
		{
			s_aPeers.Insert(kept);
		}
		HoldAgain();
		if (changed)
			EDN_Interact.MarkDirty();
	}

	//------------------------------------------------------------------------------------------------
	protected static void ReadLook(notnull EDN_Peer peer)
	{
		map<int, int> before = new map<int, int>();
		before.Copy(peer.m_mSince);
		peer.m_mSince.Clear();
		peer.m_aSel.Clear();
		array<string> halves = {};
		peer.m_sLook.Split(";", halves, false);
		if (halves.IsEmpty())
			return;

		array<string> at = {};
		halves[0].Split(",", at, true);
		if (at.Count() >= 3)
			peer.m_vCam = Vector(at[0].ToFloat(), at[1].ToFloat(), at[2].ToFloat());
		if (halves.Count() < 2)
			return;

		array<string> ids = {};
		halves[1].Split(",", ids, true);
		foreach (string id : ids)
		{
			int number = id.ToInt();
			int since;
			if (!before.Find(number, since))
				since = System.GetTickCount();
			peer.m_aSel.Insert(number);
			peer.m_mSince.Set(number, since);
		}
	}

	//------------------------------------------------------------------------------------------------
	// When each selected object was picked.
	protected static void NoteMine()
	{
		array<int> gone = {};
		foreach (int old, int tick : s_mMine)
		{
			if (!EDN_Scenario.IsSelected(old))
				gone.Insert(old);
		}
		foreach (int lost : gone)
		{
			s_mMine.Remove(lost);
		}

		array<EDN_Item> items = {};
		EDN_Scenario.GetSelectedItems(items);
		foreach (EDN_Item item : items)
		{
			if (!s_mMine.Contains(item.m_iId))
				s_mMine.Set(item.m_iId, System.GetTickCount());
		}
	}

	//------------------------------------------------------------------------------------------------
	// Who has what: the last one who picked it. When two of them did it in the same moment, the one with the lower number.
	protected static void HoldAgain()
	{
		NoteMine();
		s_mHeld.Clear();
		int now = System.GetTickCount();
		int me = 0;
		PlayerController pc = GetGame().GetPlayerController();
		if (pc && !Replication.IsServer())
			me = pc.GetPlayerId();

		foreach (int i, EDN_Peer peer : s_aPeers)
		{
			if (peer.m_bPlays || now - peer.m_iTick > IDLE_MS)
				continue;

			foreach (int id : peer.m_aSel)
			{
				if (EDN_Scenario.IsSelected(id))
				{
					int later = peer.m_mSince.Get(id) - s_mMine.Get(id);
					bool same = Math.AbsInt(later) < SAME_MS;
					if (EDN_Interact.IsDragging() || !same && later < 0 || same && peer.m_iPlayer > me)
						continue;

					EDN_Scenario.Deselect(id);
					s_mMine.Remove(id);
					EDN_Interact.SetStatus(string.Format(EDN_Lang.Tr("%1 has that object now."), peer.m_sName));
				}
				s_mHeld.Set(id, i);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static EDN_Peer FindPeer(int playerId)
	{
		foreach (EDN_Peer peer : s_aPeers)
		{
			if (peer.m_iPlayer == playerId)
				return peer;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static int PeerCount()
	{
		return s_aPeers.Count();
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Peer GetPeer(int index)
	{
		return s_aPeers[index];
	}

	//------------------------------------------------------------------------------------------------
	static bool IsHeld(int id)
	{
		return Holder(id) != null;
	}

	//------------------------------------------------------------------------------------------------
	static EDN_Peer Holder(int id)
	{
		int index;
		if (!s_mHeld.Find(id, index) || index >= s_aPeers.Count())
			return null;
		if (System.GetTickCount() - s_aPeers[index].m_iTick > IDLE_MS)
			return null;
		return s_aPeers[index];
	}

	//------------------------------------------------------------------------------------------------
	// False, with a message, when somebody else has the object. The second click takes it.
	static bool MayTake(int id)
	{
		EDN_Peer holder = Holder(id);
		if (!holder)
			return true;

		int now = System.GetTickCount();
		int asked;
		if (s_mAsked.Find(id, asked) && now - asked < ASK_MS)
		{
			// The clicks of a double click are one.
			if (now - asked < 400)
				return false;

			s_mAsked.Remove(id);
			s_mMine.Set(id, now);
			s_mHeld.Remove(id);
			EDN_Interact.SetStatus(string.Format(EDN_Lang.Tr("You took the object from %1."), holder.m_sName));
			return true;
		}

		s_mAsked.Set(id, now);
		EDN_Interact.SetStatus(string.Format(EDN_Lang.Tr("%1 is working on that object. Click it again to take it."), holder.m_sName));
		return false;
	}

	//------------------------------------------------------------------------------------------------
	static int PeerColor(int index)
	{
		switch (index % 4)
		{
			case 0: return ARGB(255, 255, 90, 220);
			case 1: return ARGB(255, 90, 255, 230);
			case 2: return ARGB(255, 170, 255, 80);
		}
		return ARGB(255, 255, 150, 90);
	}

	//------------------------------------------------------------------------------------------------
	protected static string MyLook(notnull EDN_EdenGameMode mode)
	{
		vector at = mode.CameraPos();
		string text = string.Format("%1,%2,%3;", Math.Round(at[0]), Math.Round(at[1]), Math.Round(at[2]));
		array<EDN_Item> items = {};
		if (mode.IsEditing())
			EDN_Scenario.GetSelectedItems(items);
		foreach (int i, EDN_Item item : items)
		{
			if (i >= MAX_SELECTED)
				break;
			text += item.m_iId.ToString() + ",";
		}
		return text;
	}

	//------------------------------------------------------------------------------------------------
	// Editor, every frame that the editor is on screen.
	static void EditorFrame(notnull EDN_EdenGameMode mode, float timeSlice)
	{
		NoteMine();
		string name = EDN_Scenario.GetName();
		if (name != s_sToldName)
		{
			s_sToldName = name;
			if (Replication.IsServer())
				SetName(null, name);
			else
				mode.SendToServer(EDN_ECmd.NAME, 0, name);
		}

		if (Replication.IsServer())
			return;

		s_fSendLook += timeSlice;
		if (s_fSendLook < 0.4)
			return;

		// The server has to know what the camera looks at, or it sends nothing from there: it is told again and again.
		s_fSendLook = 0;
		string look = MyLook(mode);
		if (look == s_sSentLook && !EDN_Scenario.IsPlaying() && !EDN_Scenario.IsGuest())
			return;

		s_sSentLook = look;
		mode.SendToServer(EDN_ECmd.LOOK, 0, look);
	}

	//------------------------------------------------------------------------------------------------
	// Where the others are and what they work on.
	static void Draw()
	{
		foreach (int i, EDN_Peer peer : s_aPeers)
		{
			if (peer.m_bPlays)
				continue;

			int color = PeerColor(i);
			EDN_Canvas.Dot(color, peer.m_vCam, 0.6, 7);
			EDN_Canvas.Text(peer.m_sName, peer.m_vCam + Vector(0, 1.2, 0), color, 18);
			bool named = false;
			foreach (int id : peer.m_aSel)
			{
				EDN_Item item = EDN_Scenario.Find(id);
				if (!item || !IsHeld(id))
					continue;

				vector foot = EDN_Scenario.At(item) + Vector(0, 0.3, 0);
				vector previous = foot + Vector(0, 0, 1.6);
				for (int p = 1; p <= 16; p++)
				{
					float a = p * 0.3926991;
					vector next = foot + Vector(Math.Sin(a) * 1.6, 0, Math.Cos(a) * 1.6);
					EDN_Canvas.Line(color, previous, next, 3);
					previous = next;
				}
				if (!named)
					EDN_Canvas.Text(peer.m_sName, EDN_Scenario.MarkerPos(item) + Vector(0, 1, 0), color, 16);
				named = true;
			}
		}
	}
}
