// 3D preview of a palette entry. Characters and groups are drawn by the game's own item preview (it knows how to
// dress a character); everything else is spawned in a small separate world with a camera fitted to its size, so
// nothing of the preview exists on the map.
class EDN_Preview
{
	protected static ref SharedItemRef s_World;
	protected static IEntity s_Entity;
	protected static string s_sPrefab;		// what the preview world holds now
	protected static string s_sShown;		// what the widgets show now
	protected static float s_fDistance = 3;
	protected static float s_fZoom = 1;
	protected static vector s_vCenter;
	protected static float s_fYaw = 35;
	protected static RenderTargetWidget s_wRender;
	protected static RenderTargetWidget s_wBox;		// the picture of a window; it comes before the one of the panel
	protected static ItemPreviewWidget s_wItem;

	protected static const ResourceName WORLD_PREFAB = "{5F3A1C2B9D7E4A71}Prefabs/Eden/EDN_PreviewWorld.et";
	protected static const float TURN_SPEED = 25;	// degrees per second

	//------------------------------------------------------------------------------------------------
	// Creates the picture widgets in a panel. Called again whenever the interface is rebuilt.
	static void Attach(Widget parent, float x, float y, float w, float h)
	{
		WorkspaceWidget ws = GetGame().GetWorkspace();
		s_wRender = RenderTargetWidget.Cast(ws.CreateWidget(WidgetType.RenderTargetWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 6, parent));
		s_wItem = ItemPreviewWidget.Cast(ws.CreateWidget(GameWidgetType.ItemPreviewWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.BLEND | WidgetFlags.IGNORE_CURSOR, Color.White, 6, parent));
		if (s_wRender)
		{
			FrameSlot.SetPos(s_wRender, x, y);
			FrameSlot.SetSize(s_wRender, w, h);
			s_wRender.SetVisible(false);
		}
		if (s_wItem)
		{
			FrameSlot.SetPos(s_wItem, x + (w - h) * 0.5, y);
			FrameSlot.SetSize(s_wItem, h, h);
			s_wItem.SetVisible(false);
		}
		s_sShown = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	// A picture of a prop inside a window. It holds the preview world until CloseBox.
	static void ShowBox(Widget parent, float x, float y, float w, float h, string prefab)
	{
		s_wBox = null;
		if (!LoadEntity(prefab))
			return;

		s_wBox = RenderTargetWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.RenderTargetWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR, Color.White, 6, parent));
		if (!s_wBox)
			return;

		FrameSlot.SetPos(s_wBox, x, y);
		FrameSlot.SetSize(s_wBox, w, h);
		BaseWorld shown = s_World.GetRef();
		s_wBox.SetWorld(shown, 0);
		s_fZoom = 1.4;	// the picture is as tall as it is wide
		PlaceCamera();
	}

	//------------------------------------------------------------------------------------------------
	static void CloseBox()
	{
		s_wBox = null;
		s_sShown = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	static void Detach()
	{
		s_wBox = null;
		s_wRender = null;
		s_wItem = null;
		s_sShown = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	// The preview world is freed when the editor closes.
	static void Free()
	{
		Detach();
		s_Entity = null;
		s_World = null;
		s_sPrefab = string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	static void Zoom(float wheel)
	{
		s_fZoom = Math.Clamp(s_fZoom * Math.Pow(0.88, wheel), 0.3, 3);
		PlaceCamera();
	}

	//------------------------------------------------------------------------------------------------
	// prefab: full resource name; empty hides the picture. Returns false when nothing can be drawn.
	static bool Show(string prefab, int cat)
	{
		if (prefab == s_sShown || s_wBox)
			return true;

		s_sShown = prefab;
		if (s_wRender)
			s_wRender.SetVisible(false);
		if (s_wItem)
			s_wItem.SetVisible(false);
		if (prefab.IsEmpty())
			return true;

		if (cat == EDN_ECat.UNIT || cat == EDN_ECat.GROUP)
			return ShowCharacter(prefab, cat);

		if (!s_wRender || !LoadEntity(prefab))
			return false;

		BaseWorld shown = s_World.GetRef();
		s_wRender.SetWorld(shown, 0);
		s_wRender.SetVisible(true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Prefabs of the members of a group.
	static void GroupMembers(string prefab, notnull array<ResourceName> members)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return;

		IEntitySource source = SCR_BaseContainerTools.FindEntitySource(res);
		if (source)
			source.Get("m_aUnitPrefabSlots", members);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool ShowCharacter(string prefab, int cat)
	{
		if (cat == EDN_ECat.GROUP)
		{
			array<ResourceName> members = {};
			GroupMembers(prefab, members);
			if (members.IsEmpty())
				return false;
			prefab = members[0];
		}

		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (!world || !s_wItem)
			return false;

		ItemPreviewManagerEntity manager = world.GetItemPreviewManager();
		if (!manager)
			return false;

		manager.SetPreviewItemFromPrefab(s_wItem, prefab, null, true);
		s_wItem.SetVisible(true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool LoadEntity(string prefab)
	{
		if (prefab == s_sPrefab)
			return s_Entity != null;

		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return false;

		if (!s_World)
		{
			s_World = BaseWorld.CreateWorld("Preview", "EDN_Preview");
			BaseWorld created = s_World.GetRef();
			if (!created)
				return false;

			created.SetCameraType(0, CameraType.PERSPECTIVE);
			created.SetCameraNearPlane(0, 0.02);
			created.SetCameraFarPlane(0, 2000);
			created.SetCameraVerticalFOV(0, 40);
			Resource light = Resource.Load(WORLD_PREFAB);
			if (light && light.IsValid())
				GetGame().SpawnEntityPrefabLocal(light, created);
		}

		BaseWorld world = s_World.GetRef();
		if (!world)
			return false;

		if (s_Entity)
			SCR_EntityHelper.DeleteEntityAndChildren(s_Entity);

		s_sPrefab = prefab;
		s_Entity = BuildMeshes(res, world);
		if (!s_Entity)
			return false;

		vector mins;
		vector maxs;
		Bounds(s_Entity, mins, maxs);
		s_vCenter = (mins + maxs) * 0.5;
		s_fDistance = Math.Max(vector.Distance(mins, maxs) * 0.95, 0.25);
		s_fZoom = 1;
		s_fYaw = 35;
		PlaceCamera();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Copies only the meshes of the prefab and its parts: no vehicle, physics or script code of the object runs in
	// the preview world (deleting a complete vehicle there closes the game).
	protected static IEntity BuildMeshes(Resource res, BaseWorld world)
	{
		array<ref SCR_BasePreviewEntry> entries = SCR_PrefabPreviewEntity.GetPreviewEntriesFromPrefab(res);
		if (!entries || entries.IsEmpty())
			return null;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		IEntity root = GetGame().SpawnEntity(GenericEntity, world, params);
		if (!root)
			return null;

		// The colour of many props is only another material on the same mesh.
		ResourceName mainMesh;
		string colours;
		SCR_Global.GetModelAndRemapFromResource(res.GetResource().GetResourceName(), mainMesh, colours);

		array<IEntity> parts = {};
		bool any;
		foreach (int i, SCR_BasePreviewEntry entry : entries)
		{
			EntitySpawnParams partParams = new EntitySpawnParams();
			partParams.TransformMode = ETransformMode.WORLD;
			entry.LoadTransform(partParams.Transform);
			if (i == 0)
				partParams.Transform[3] = vector.Zero;
			if (entry.m_Shape == EPreviewEntityShape.MESH && entry.GetScale() > 0)
				Math3D.MatrixScale(partParams.Transform, entry.GetScale());

			IEntity part = GetGame().SpawnEntity(GenericEntity, world, partParams);
			parts.Insert(part);
			if (!part)
				continue;

			if (entry.m_Shape == EPreviewEntityShape.MESH && !entry.m_Mesh.IsEmpty())
			{
				Resource mesh = Resource.Load(entry.m_Mesh);
				if (mesh && mesh.IsValid())
				{
					VObject object = mesh.GetResource().ToVObject();
					if (object)
					{
						if (entry.m_Mesh == mainMesh)
							part.SetObject(object, colours);
						else
							part.SetObject(object, string.Empty);
						any = true;
					}
				}
			}

			IEntity parent = root;
			if (entry.m_iParentID >= 0 && entry.m_iParentID < i && parts[entry.m_iParentID])
				parent = parts[entry.m_iParentID];

			// A part that hangs from a bone (wheel, glass): its place is relative to that bone.
			vector local[4];
			Math3D.MatrixCopy(partParams.Transform, local);
			if (!entry.m_iPivotID.IsEmpty() && parent.GetAnimation())
			{
				vector bone[4];
				if (parent.GetAnimation().GetBoneMatrix(parent.GetAnimation().GetBoneIndex(entry.m_iPivotID), bone))
					Math3D.MatrixMultiply4(bone, partParams.Transform, local);
			}
			parent.AddChild(part, -1, EAddChildFlags.NONE);
			part.SetLocalTransform(local);
		}

		root.Update();
		if (any)
			return root;

		SCR_EntityHelper.DeleteEntityAndChildren(root);
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// Box around the entity and everything attached to it.
	protected static void Bounds(IEntity entity, out vector mins, out vector maxs)
	{
		entity.GetWorldBounds(mins, maxs);
		AddBounds(entity.GetChildren(), mins, maxs);
	}

	//------------------------------------------------------------------------------------------------
	protected static void AddBounds(IEntity child, inout vector mins, inout vector maxs)
	{
		while (child)
		{
			if (child.GetVObject())
			{
				vector childMins;
				vector childMaxs;
				child.GetWorldBounds(childMins, childMaxs);
				for (int i = 0; i < 3; i++)
				{
					mins[i] = Math.Min(mins[i], childMins[i]);
					maxs[i] = Math.Max(maxs[i], childMaxs[i]);
				}
			}
			AddBounds(child.GetChildren(), mins, maxs);
			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void PlaceCamera()
	{
		if (!s_World)
			return;

		BaseWorld world = s_World.GetRef();
		if (!world)
			return;

		vector mat[4];
		Math3D.AnglesToMatrix(Vector(s_fYaw, -18, 0), mat);
		mat[3] = s_vCenter - mat[2] * (s_fDistance * s_fZoom);
		world.SetCameraEx(0, mat);
	}

	//------------------------------------------------------------------------------------------------
	// Every frame: the object turns slowly.
	static void Update(float timeSlice)
	{
		if (!s_World || (!s_wBox && (!s_wRender || !s_wRender.IsVisible())))
			return;

		s_fYaw = Math.Repeat(s_fYaw + TURN_SPEED * timeSlice, 360);
		PlaceCamera();
	}
}
