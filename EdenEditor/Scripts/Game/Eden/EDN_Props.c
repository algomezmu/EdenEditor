// Objects that the game does not send over the network. Most props and many structures have no active RplComponent: the
// server makes them, and nobody else would see or touch them. The server tells every player where they are, and each
// player's own game makes a copy at that place.

class EDN_Prop
{
	int m_iId;
	IEntity m_Entity;		// server: the real one. Client: the copy
	bool m_bPlain;			// the game does not send it
	vector m_vPos;
	vector m_vAngles;
	string m_sLine;			// "id;prefab;x;y;z;yaw;pitch;roll"
}

// Server: a player and what he still has to be told.
class EDN_PropReader
{
	int m_iPlayer;
	float m_fWait = 3;		// his game has to be ready first
	ref array<string> m_aQueue = {};
}

class EDN_Props
{
	protected static const float LOOK_EVERY = 0.4;
	protected static const float SEND_EVERY = 0.1;
	protected static const int MESSAGES = 4;		// per player each time
	protected static const int CHUNK = 600;

	protected static ref map<int, ref EDN_Prop> s_mProps = new map<int, ref EDN_Prop>();
	protected static ref array<ref EDN_PropReader> s_aReaders = {};
	protected static float s_fLook;
	protected static float s_fSend;

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_mProps.Clear();
		s_aReaders.Clear();
		s_fLook = 0;
		s_fSend = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Server
	//------------------------------------------------------------------------------------------------
	static void ServerFrame(float timeSlice)
	{
		if (!Replication.IsRunning())
			return;

		s_fLook += timeSlice;
		if (s_fLook >= LOOK_EVERY)
		{
			s_fLook = 0;
			FindReaders();
			LookAround();
		}

		s_fSend += timeSlice;
		if (s_fSend < SEND_EVERY)
			return;

		foreach (EDN_PropReader reader : s_aReaders)
		{
			if (reader.m_fWait > 0)
			{
				reader.m_fWait -= s_fSend;
				continue;
			}
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(reader.m_iPlayer));
			for (int i = 0; pc && i < MESSAGES && !reader.m_aQueue.IsEmpty(); i++)
			{
				pc.EDN_SendProps(reader.m_aQueue[0]);
				reader.m_aQueue.RemoveOrdered(0);
			}
		}
		s_fSend = 0;
	}

	//------------------------------------------------------------------------------------------------
	// Who came in gets everything, who left is forgotten.
	protected static void FindReaders()
	{
		array<int> ids = {};
		GetGame().GetPlayerManager().GetPlayers(ids);
		for (int r = s_aReaders.Count() - 1; r >= 0; r--)
		{
			if (ids.Find(s_aReaders[r].m_iPlayer) < 0)
				s_aReaders.Remove(r);
		}

		foreach (int id : ids)
		{
			PlayerController pc = GetGame().GetPlayerManager().GetPlayerController(id);
			if (!pc || pc == GetGame().GetPlayerController())
				continue;

			bool known;
			foreach (EDN_PropReader old : s_aReaders)
			{
				if (old.m_iPlayer == id)
					known = true;
			}
			if (known)
				continue;

			EDN_PropReader reader = new EDN_PropReader();
			reader.m_iPlayer = id;
			array<string> all = {};
			foreach (int number, EDN_Prop prop : s_mProps)
			{
				if (prop.m_bPlain)
					all.Insert(prop.m_sLine);
			}
			Queue(reader, all);
			s_aReaders.Insert(reader);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Another player with the number of somebody who left starts from the beginning.
	static void Forget(int playerId)
	{
		for (int r = s_aReaders.Count() - 1; r >= 0; r--)
		{
			if (s_aReaders[r].m_iPlayer == playerId)
				s_aReaders.Remove(r);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void LookAround()
	{
		array<string> news = {};
		map<int, bool> seen = new map<int, bool>();
		for (int i = 0; i < EDN_Scenario.Count(); i++)
		{
			EDN_Item item = EDN_Scenario.Get(i);
			if (item.m_iCat != EDN_ECat.OBJECT || !item.m_Entity)
				continue;

			seen.Set(item.m_iId, true);
			vector pos = item.m_Entity.GetOrigin();
			vector angles = item.m_Entity.GetYawPitchRoll();
			EDN_Prop prop;
			if (!s_mProps.Find(item.m_iId, prop))
			{
				prop = new EDN_Prop();
				prop.m_iId = item.m_iId;
				s_mProps.Set(item.m_iId, prop);
			}
			else if (prop.m_Entity == item.m_Entity && prop.m_vPos == pos && prop.m_vAngles == angles)
				continue;

			bool wasPlain = prop.m_bPlain;
			prop.m_Entity = item.m_Entity;
			prop.m_vPos = pos;
			prop.m_vAngles = angles;
			prop.m_bPlain = !item.m_Entity.FindComponent(RplComponent);
			if (!prop.m_bPlain)
			{
				if (wasPlain)
					news.Insert(item.m_iId.ToString());
				continue;
			}

			string line = string.Format("%1;%2;%3;%4;%5;%6;%7;%8", item.m_iId, item.m_sPrefab, pos[0], pos[1], pos[2], angles[0], angles[1], angles[2]);
			if (wasPlain && line == prop.m_sLine)
				continue;

			prop.m_sLine = line;
			news.Insert(line);
		}

		array<int> gone = {};
		foreach (int id, EDN_Prop old : s_mProps)
		{
			if (seen.Contains(id))
				continue;

			gone.Insert(id);
			if (old.m_bPlain)
				news.Insert(id.ToString());
		}
		foreach (int lost : gone)
		{
			s_mProps.Remove(lost);
		}

		if (news.IsEmpty())
			return;

		foreach (EDN_PropReader reader : s_aReaders)
		{
			Queue(reader, news);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Whole lines only: every message can be read by itself.
	protected static void Queue(notnull EDN_PropReader reader, notnull array<string> lines)
	{
		string text;
		foreach (string line : lines)
		{
			if (!text.IsEmpty() && text.Length() + line.Length() > CHUNK)
			{
				reader.m_aQueue.Insert(text);
				text = string.Empty;
			}
			text += line + "\n";
		}
		if (!text.IsEmpty())
			reader.m_aQueue.Insert(text);
	}

	//------------------------------------------------------------------------------------------------
	// Client
	//------------------------------------------------------------------------------------------------
	static void Receive(string text)
	{
		array<string> lines = {};
		text.Split("\n", lines, true);
		foreach (string line : lines)
		{
			array<string> parts = {};
			line.Split(";", parts, false);
			int id = parts[0].ToInt();
			EDN_Prop prop;
			if (s_mProps.Find(id, prop))
			{
				Remove(prop.m_Entity);
				s_mProps.Remove(id);
			}
			if (id <= 0 || parts.Count() < 8)
				continue;

			Resource res = EDN_Names.Load(parts[1]);
			if (!res || !res.IsValid())
				continue;

			EntitySpawnParams params = new EntitySpawnParams();
			params.TransformMode = ETransformMode.WORLD;
			vector mat[4];
			Math3D.AnglesToMatrix(Vector(parts[5].ToFloat(), parts[6].ToFloat(), parts[7].ToFloat()), mat);
			mat[3] = Vector(parts[2].ToFloat(), parts[3].ToFloat(), parts[4].ToFloat());
			Math3D.MatrixCopy(mat, params.Transform);

			prop = new EDN_Prop();
			prop.m_iId = id;
			prop.m_Entity = GetGame().SpawnEntityPrefabLocal(res, GetGame().GetWorld(), params);
			s_mProps.Set(id, prop);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void Remove(IEntity entity)
	{
		if (!entity)
			return;

		if (BaseGameEntity.Cast(entity))
			EDN_Scenario.DeleteEntity(entity);
		else
			SCR_EntityHelper.DeleteEntityAndChildren(entity);
	}
}

modded class SCR_PlayerController
{
	// Server -> a player: objects that he has to make himself (see EDN_Props).
	void EDN_SendProps(string text)
	{
		Rpc(EDN_RpcProps, text);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void EDN_RpcProps(string text)
	{
		EDN_Props.Receive(text);
	}
}
