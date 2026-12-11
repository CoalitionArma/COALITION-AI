//! Suppression tree nodes without a suppression volume.
//!
//! SuppressBehavior.bt reads the volume from the soldier's suppress behavior once, when the tree starts, into a tree
//! variable that doesn't keep the volume alive. Vanilla ends a suppress behavior from outside the tree (the group
//! changes or drops the cluster it suppresses, SCR_AICombatComponent.SetGroupSuppressClusterState), and this mod does
//! it more often: a banzai charge or a fall back stops cluster suppression for the whole group at once
//! (SCR_AIGroupUtilityComponent.ShouldSuppressCluster). The tree keeps running until the soldier's next behavior
//! evaluation, and can tick once more after the ended behavior and its volume are gone. Vanilla's nodes then raise
//! "No suppression volume provided!" as a script error and fail.
//!
//! Here they fail without the error: the Soldier tree restarts the behavior's tree or moves to the next behavior,
//! as it does after the error. A suppress behavior that is still going on with no volume at all is failed, so the
//! soldier doesn't stay in it doing nothing.
class CAI_SuppressionVolumeGuard
{
	//------------------------------------------------------------------------------------------------
	//! Called by a suppression node which got no volume. Fails the soldier's suppress behavior if it has none either.
	static void OnVolumeMissing(AIAgent owner)
	{
		SCR_ChimeraAIAgent agent = SCR_ChimeraAIAgent.Cast(owner);
		if (!agent || !agent.m_UtilityComponent)
			return;

		SCR_AISuppressBehavior behavior = SCR_AISuppressBehavior.Cast(agent.m_UtilityComponent.GetExecutedAction());
		if (!behavior || behavior.m_SuppressionVolume.m_Value)
			return;

		EAIActionState state = behavior.GetActionState();
		if (state == EAIActionState.COMPLETED || state == EAIActionState.FAILED)
			return;

		Print(string.Format("[COALITION AI] %1 has a suppress behavior without a suppression volume, ending it.", owner), LogLevel.WARNING);
		behavior.Fail();
	}
}

modded class SCR_AIGetSuppressionVolumeCenterPosition : AITaskScripted
{
	//------------------------------------------------------------------------------------------------
	override ENodeResult EOnTaskSimulate(AIAgent owner, float dt)
	{
		SCR_AISuppressionVolumeBase volume;
		GetVariableIn(SUPPRESSION_VOLUME, volume);
		if (volume)
			return super.EOnTaskSimulate(owner, dt);

		CAI_SuppressionVolumeGuard.OnVolumeMissing(owner);
		return ENodeResult.FAIL;
	}
}

modded class SCR_AIGetSuppressionVolumeLine : AITaskScripted
{
	//------------------------------------------------------------------------------------------------
	override ENodeResult EOnTaskSimulate(AIAgent owner, float dt)
	{
		SCR_AISuppressionVolumeBase volume;
		GetVariableIn(SUPPRESSION_VOLUME_PORT, volume);
		if (volume)
			return super.EOnTaskSimulate(owner, dt);

		CAI_SuppressionVolumeGuard.OnVolumeMissing(owner);
		return ENodeResult.FAIL;
	}
}
