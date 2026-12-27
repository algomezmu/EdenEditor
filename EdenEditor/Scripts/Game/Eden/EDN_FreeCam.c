// Eden editor free camera: fly with the manual-camera input actions, look around while the
// look button (right mouse by default) is held. Driven by EDN_EdenGameMode every frame.

class EDN_FreeCam
{
	protected const float LOOK_SENSITIVITY = 0.12;
	protected const float MIN_SPEED = 2;
	protected const float MAX_SPEED = 2000;
	protected const float BOOST_FACTOR = 4;

	protected CameraBase m_Camera;
	protected float m_fYaw;
	protected float m_fPitch;
	protected float m_fSpeed = 40;
	protected vector m_vPos;
	protected float m_fDebugTimer;
	protected bool m_bLooking;
	protected int m_iLastX;
	protected int m_iLastY;

	//------------------------------------------------------------------------------------------------
	void EDN_FreeCam(CameraBase camera, vector position, float yaw, float pitch)
	{
		m_Camera = camera;
		m_vPos = position;
		m_fYaw = yaw;
		m_fPitch = pitch;
		Apply();
	}

	//------------------------------------------------------------------------------------------------
	CameraBase GetCamera()
	{
		return m_Camera;
	}

	//------------------------------------------------------------------------------------------------
	vector GetPosition()
	{
		return m_vPos;
	}

	//------------------------------------------------------------------------------------------------
	// Moves the camera so that it looks at the point from that distance, in the direction it already looks.
	void Focus(vector point, float distance)
	{
		m_fPitch = Math.Clamp(m_fPitch, -60, -15);
		vector mat[4];
		Math3D.AnglesToMatrix(Vector(m_fYaw, m_fPitch, 0), mat);
		m_vPos = point - mat[2] * distance;
		Apply();
	}

	//------------------------------------------------------------------------------------------------
	void Update(float timeSlice)
	{
		InputManager input = GetGame().GetInputManager();
		if (!input || !m_Camera)
			return;

		input.ActivateContext("ManualCameraContext");

		// Right mouse held: dragging left / right / up / down rotates the view. Movement is WASD.
		// The cursor position is used instead of the relative mouse actions: in the editor menu
		// MouseYRel stays at 0, so vertical look would never work.
		if (input.GetActionValue("ManualCameraRotate") > 0.5)
		{
			int cx, cy;
			WidgetManager.GetMousePos(cx, cy);
			if (m_bLooking)
			{
				m_fYaw += (cx - m_iLastX) * LOOK_SENSITIVITY;
				m_fPitch -= (cy - m_iLastY) * LOOK_SENSITIVITY;
				m_fPitch = Math.Clamp(m_fPitch, -89, 89);
			}
			m_iLastX = cx;
			m_iLastY = cy;
			m_bLooking = true;
		}
		else
		{
			m_bLooking = false;
		}

		// Speed (mouse wheel adjusts, shift boosts). With Alt held the wheel moves the camera up / down.
		float wheel = input.GetActionValue("ManualCameraSpeedAdjust");
		if (wheel != 0 && EDN_EdenUI.WheelOverUi())
			wheel = 0;
		if (input.GetActionValue("ManualCameraModifier") > 0.5)
		{
			m_vPos[1] = m_vPos[1] + wheel * Math.Max(m_fSpeed * 0.15, 2);
			wheel = 0;
		}
		else if (wheel != 0)
		{
			m_fSpeed = Math.Clamp(m_fSpeed * Math.Pow(1.15, wheel), MIN_SPEED, MAX_SPEED);
		}

		float speed = m_fSpeed;
		if (input.GetActionValue("ManualCameraSpeedBoost") > 0.5)
			speed *= BOOST_FACTOR;

		// Move relative to the view direction
		float forward = input.GetActionValue("ManualCameraMoveLongitudinal");
		float lateral = input.GetActionValue("ManualCameraMoveLateral");
		float vertical = input.GetActionValue("ManualCameraMoveVertical");
		if (input.GetActionValue("ManualCameraTeleportPlayer") > 0.5)
			vertical += 1;	// Space = up

		vector transform[4];
		m_Camera.GetWorldTransform(transform);
		vector move = transform[2] * forward + transform[0] * lateral + Vector(0, vertical, 0);
		m_vPos = m_vPos + move * (speed * timeSlice);

		Apply();

		m_fDebugTimer += timeSlice;
		if (m_fDebugTimer > 2 && (forward != 0 || lateral != 0 || vertical != 0 || wheel != 0 || input.GetActionValue("ManualCameraRotate") > 0.5))
		{
			m_fDebugTimer = 0;
			Print(string.Format("[EDEN] FreeCam fwd=%1 lat=%2 vert=%3 wheel=%4 speed=%5 pos=%6 yaw=%7 pitch=%8", forward, lateral, vertical, wheel, m_fSpeed, m_vPos, m_fYaw, m_fPitch), LogLevel.NORMAL);
		}
	}

	protected void Apply()
	{
		m_Camera.SetAngles(Vector(m_fPitch, m_fYaw, 0));
		m_Camera.SetOrigin(m_vPos);
	}
}
