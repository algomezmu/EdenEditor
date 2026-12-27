// Dedicated server: the admin edits on his own client and talks to the server through his player controller.

enum EDN_ECmd
{
	HELLO,		// the editor started on this client
	START,
	STOP,
	JOIN,		// play as a normal player (starts the mission when needed)
	LEAVE,		// back from JOIN to the editor
	PLAYAS,		// take over the unit with item number "arg"
	EXITPLAY,	// back from PLAY AS to the editor
	CLEAN,		// remove what is left on the map (units of old runs, saved by the server)
	LOOK,		// where the editor camera is and what is selected
	CHANGE,		// a chunk of what the editor changed
	CHANGED,	// all of change number "arg" was sent
	NAME,		// name of the mission
	FIRE,		// fires the effect with number "arg" now
	CLEARFX		// removes the smoke and what the effects left
}

class EDN_ArsenalEntry
{
	vector m_vPos;
	ref array<string> m_aPrefabs = {};
}

// Items every arsenal box of the mission offers, found by position. The server fills it when the mission
// starts and sends it to every player (and to players who join later); clients keep their copy.
class EDN_ArsenalSync
{
	protected static ref array<ref EDN_ArsenalEntry> s_aEntries = {};
	protected static ref array<string> s_aIncoming = {};

	//------------------------------------------------------------------------------------------------
	static void Set(vector pos, array<string> prefabs)
	{
		foreach (EDN_ArsenalEntry old : s_aEntries)
		{
			if (vector.DistanceSq(old.m_vPos, pos) < 1)
			{
				old.m_aPrefabs.Copy(prefabs);
				return;
			}
		}

		EDN_ArsenalEntry entry = new EDN_ArsenalEntry();
		entry.m_vPos = pos;
		entry.m_aPrefabs.Copy(prefabs);
		s_aEntries.Insert(entry);
	}

	//------------------------------------------------------------------------------------------------
	static bool Find(IEntity arsenal, out array<string> prefabs)
	{
		if (!arsenal)
			return false;

		vector pos = arsenal.GetOrigin();
		foreach (EDN_ArsenalEntry entry : s_aEntries)
		{
			if (vector.DistanceSq(entry.m_vPos, pos) < 1)
			{
				prefabs = entry.m_aPrefabs;
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Server: a box offers these items from now on.
	static void Publish(vector pos, array<string> prefabs)
	{
		Set(pos, prefabs);

		array<int> ids = {};
		GetGame().GetPlayerManager().GetPlayers(ids);
		foreach (int id : ids)
		{
			SendEntry(id, pos, prefabs);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Server: the mission ended, every client forgets the lists.
	static void Reset()
	{
		s_aEntries.Clear();

		array<int> ids = {};
		GetGame().GetPlayerManager().GetPlayers(ids);
		foreach (int id : ids)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(id));
			if (pc && pc != GetGame().GetPlayerController())
				pc.EDN_SendArsenal(vector.Zero, null);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Server: a player who joined after the start gets every list.
	static void SendAll(int playerId)
	{
		foreach (EDN_ArsenalEntry entry : s_aEntries)
		{
			SendEntry(playerId, entry.m_vPos, entry.m_aPrefabs);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void SendEntry(int playerId, vector pos, array<string> prefabs)
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (pc && pc != GetGame().GetPlayerController())
			pc.EDN_SendArsenal(pos, prefabs);
	}

	//------------------------------------------------------------------------------------------------
	// Client: one item of a list arrives (count 0 = forget everything).
	static void Receive(vector pos, int index, int count, string prefab)
	{
		if (count <= 0)
		{
			s_aEntries.Clear();
			return;
		}

		if (index == 0)
			s_aIncoming.Clear();

		s_aIncoming.Insert(prefab);
		if (index == count - 1)
			Set(pos, s_aIncoming);
	}
}

modded class SCR_PlayerController
{
	// Server -> a player: the items an arsenal box at "pos" offers (null = forget all lists).
	void EDN_SendArsenal(vector pos, array<string> prefabs)
	{
		if (!prefabs)
		{
			Rpc(EDN_RpcArsenal, pos, 0, 0, string.Empty);
			return;
		}

		int count = prefabs.Count();
		for (int i = 0; i < count; i++)
		{
			Rpc(EDN_RpcArsenal, pos, i, count, prefabs[i]);
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void EDN_RpcArsenal(vector pos, int index, int count, string prefab)
	{
		EDN_ArsenalSync.Receive(pos, index, count, prefab);
	}

	// Editor client -> server.
	void EDN_Send(int cmd, int arg, string text)
	{
		Rpc(EDN_RpcAsk, cmd, arg, text);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void EDN_RpcAsk(int cmd, int arg, string text)
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (mode)
			mode.ServerCommand(GetPlayerId(), cmd, arg, text);
	}

	// Server -> the editor client: where the units are now (see EDN_Live).
	void EDN_SendPlaces(string text)
	{
		Rpc(EDN_RpcPlaces, text);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void EDN_RpcPlaces(string text)
	{
		EDN_Live.ReadPlaces(text);
	}

	// Server -> a player who joined late: smoke that is still burning.
	void EDN_SendSmoke(int id, int kind, vector pos)
	{
		Rpc(EDN_RpcSmoke, id, kind, pos);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void EDN_RpcSmoke(int id, int kind, vector pos)
	{
		EDN_Effects.StartSmoke(id, kind, pos, true);
	}

	// Server -> the editor client: what the mission is doing (see EDN_EdenGameMode.OnServerState).
	void EDN_Reply(int state, int run, string text)
	{
		Rpc(EDN_RpcState, state, run, text);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void EDN_RpcState(int state, int run, string text)
	{
		EDN_EdenGameMode mode = EDN_EdenGameMode.GetEden();
		if (mode)
			mode.OnServerState(state, run, text);
	}

	// Server -> an editor client: the mission and the other editors (see EDN_Team).
	void EDN_Tell(int kind, int arg, string text)
	{
		Rpc(EDN_RpcTell, kind, arg, text);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void EDN_RpcTell(int kind, int arg, string text)
	{
		EDN_Team.Hear(kind, arg, text);
	}
}
