// Copyright 1998-2016 Epic Games, Inc. All Rights Reserved. 中文对照：版权所有 1998-2016 Epic Games, Inc.，保留所有权利。

#include "Misc/OptionalRepSkeletalMeshActor.h"
#include UE_INLINE_GENERATED_CPP_BY_NAME(OptionalRepSkeletalMeshActor)

#include "TimerManager.h"
#include "Net/UnrealNetwork.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsReplication.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#if WITH_PUSH_MODEL
#include "Net/Core/PushModel/PushModel.h"
#endif

// 非复制球形组件构造函数：建立仅用于物理的已复制球形组件默认状态。
UNoRepSphereComponent::UNoRepSphereComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 组件配置：启用组件复制、关闭 Tick，并设置球体半径与仅物理碰撞响应。
	this->SetIsReplicatedByDefault(true);
	this->PrimaryComponentTick.bCanEverTick = false;
	SphereRadius = 4.0f;
	SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	//SetAllMassScale(0.0f); Engine hates calling this in constructor 中文对照：引擎不允许在构造函数中调用此设置。


	// 质量配置：覆盖刚体质量并将质量设置为零。
	BodyInstance.bOverrideMass = true; 
	BodyInstance.SetMassOverride(0.f);
}

// 获取生命周期复制属性：注册移动复制标记并将组件变换限制为初始复制。
void UNoRepSphereComponent::GetLifetimeReplicatedProps(TArray< class FLifetimeProperty >& OutLifetimeProps) const
{
	// 父类注册：先保留球形组件继承的复制属性配置。
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// For std properties 中文对照：用于标准属性。
	// 推送复制配置：以变更通知和推送模型注册移动复制标记。
	FDoRepLifetimeParams PushModelParams{ COND_None, REPNOTIFY_OnChanged, /*bIsPushBased=*/true };

	DOREPLIFETIME_WITH_PARAMS_FAST(UNoRepSphereComponent, bReplicateMovement, PushModelParams);

	// 变换复制限制：将附加关系和相对变换属性调整为仅初始复制。
	RESET_REPLIFETIME_CONDITION_PRIVATE_PROPERTY(USceneComponent, AttachParent, COND_InitialOnly);
	RESET_REPLIFETIME_CONDITION_PRIVATE_PROPERTY(USceneComponent, AttachSocketName, COND_InitialOnly);
	RESET_REPLIFETIME_CONDITION_PRIVATE_PROPERTY(USceneComponent, AttachChildren, COND_InitialOnly);
	RESET_REPLIFETIME_CONDITION_PRIVATE_PROPERTY(USceneComponent, RelativeLocation, COND_InitialOnly);
	RESET_REPLIFETIME_CONDITION_PRIVATE_PROPERTY(USceneComponent, RelativeRotation, COND_InitialOnly);
	RESET_REPLIFETIME_CONDITION_PRIVATE_PROPERTY(USceneComponent, RelativeScale3D, COND_InitialOnly);
	//DISABLE_REPLICATED_PRIVATE_PROPERTY(AActor, AttachmentReplication);
}

// 设置复制移动状态：保存新状态并在推送模型启用时标记属性为脏。
void UNoRepSphereComponent::SetReplicateMovement(bool bNewReplicateMovement)
{
	// 状态更新：写入新的移动复制开关。
	bReplicateMovement = bNewReplicateMovement;
#if WITH_PUSH_MODEL
	// 推送模型通知：使新的移动复制状态进入后续网络复制。
	MARK_PROPERTY_DIRTY_FROM_NAME(UNoRepSphereComponent, bReplicateMovement, this);
#endif
}

// 复制前处理：执行父类组件的复制前准备。
void UNoRepSphereComponent::PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker)
{
	Super::PreReplication(ChangedPropertyTracker);

}

// 执行 Tick：通过组件 Tick 辅助器调用目标组件的结束物理处理。
void FSkeletalMeshComponentEndPhysicsTickFunctionVR::ExecuteTick(float DeltaTime, enum ELevelTick TickType, ENamedThreads::Type CurrentThread, const FGraphEventRef& MyCompletionGraphEvent)
{
	//QUICK_SCOPE_CYCLE_COUNTER(FSkeletalMeshComponentEndPhysicsTickFunction_ExecuteTick);
	//CSV_SCOPED_TIMING_STAT_EXCLUSIVE(Physics);

	// Tick 转发：以当前目标组件为上下文执行结束物理回调。
	FActorComponentTickFunction::ExecuteTickHelper(TargetVR, /*bTickInEditor=*/ false, DeltaTime, TickType, [this](float DilatedTime)
		{
			TargetVR->EndPhysicsTickComponentVR(*this);
		});
}

// 诊断消息：返回目标组件完整名称或空目标占位信息。
FString FSkeletalMeshComponentEndPhysicsTickFunctionVR::DiagnosticMessage()
{
	// 目标检查：存在目标组件时把其完整名称加入结束物理 Tick 标识。
	if (TargetVR)
	{
		return TargetVR->GetFullName() + TEXT("[EndPhysicsTickVR]");
	}
	// 空目标结果：返回用于诊断未绑定目标的固定文本。
	return TEXT("<NULL>[EndPhysicsTick]");
}

// 诊断上下文：返回 VR 骨骼网格结束物理 Tick 的固定上下文名称。
FName FSkeletalMeshComponentEndPhysicsTickFunctionVR::DiagnosticContext(bool bDetailed)
{
	return FName(TEXT("SkeletalMeshComponentEndPhysicsTickVR"));
}


// 反向缩放物理骨骼网格组件构造函数：初始化移动复制、物理代理复制和结束物理 Tick。
UInversePhysicsSkeletalMeshComponent::UInversePhysicsSkeletalMeshComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 复制配置：默认启用移动复制、关闭原结束物理 Tick，并停止向自主代理复制物理。
	bReplicateMovement = true;
	this->EndPhysicsTickFunction.bCanEverTick = false;
	bReplicatePhysicsToAutonomousProxy = false;

	// 专用 Tick 配置：在物理结束组启用并默认启动修复用 Tick。
	EndPhysicsTickFunctionVR.TickGroup = TG_EndPhysics;
	EndPhysicsTickFunctionVR.bCanEverTick = true;
	EndPhysicsTickFunctionVR.bStartWithTickEnabled = true;
}

// 复制前处理：根据移动复制开关动态控制组件相对变换属性的复制活跃状态。
void UInversePhysicsSkeletalMeshComponent::PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker)
{
	// 父类注册：先执行骨骼网格组件继承的复制前准备。
	Super::PreReplication(ChangedPropertyTracker);

	// Don't replicate if set to not do it 中文对照：设置为不复制时，不复制这些属性。
	// 相对变换控制：统一切换位置、旋转和缩放复制状态。
	DOREPLIFETIME_ACTIVE_OVERRIDE_FAST(USceneComponent, RelativeLocation, bReplicateMovement);
	DOREPLIFETIME_ACTIVE_OVERRIDE_FAST(USceneComponent, RelativeRotation, bReplicateMovement);
	DOREPLIFETIME_ACTIVE_OVERRIDE_FAST(USceneComponent, RelativeScale3D, bReplicateMovement);
}


// 设置复制移动状态：保存新状态并在推送模型启用时标记属性为脏。
void UInversePhysicsSkeletalMeshComponent::SetReplicateMovement(bool bNewReplicateMovement)
{
	// 状态更新：写入新的移动复制开关。
	bReplicateMovement = bNewReplicateMovement;
#if WITH_PUSH_MODEL
	// 推送模型通知：使新的移动复制状态进入后续网络复制。
	MARK_PROPERTY_DIRTY_FROM_NAME(UInversePhysicsSkeletalMeshComponent, bReplicateMovement, this);
#endif
}

// 结束物理 Tick 处理：同步刚体到组件并在需要时混合物理骨骼姿势。
void UInversePhysicsSkeletalMeshComponent::EndPhysicsTickComponentVR(FSkeletalMeshComponentEndPhysicsTickFunctionVR& ThisTickFunction)
{
	//IMPORTANT! 中文对照：重要事项。
	//
	// The decision on whether to use EndPhysicsTickComponent or not is made by ShouldRunEndPhysicsTick() 中文对照：是否使用结束物理 Tick 组件由运行条件检查函数决定。
	// Any changes that are made to EndPhysicsTickComponent that affect whether it should be run or not 中文对照：对结束物理 Tick 组件的修改可能影响其运行条件。
	// have to be reflected in ShouldRunEndPhysicsTick() as well 中文对照：也必须同步反映到运行条件检查函数中。

	// if physics is disabled on dedicated server, no reason to be here.  中文对照：如果专用服务器禁用了物理，则无需继续处理。
	// 专用服务器检查：完成骨骼变换后提前结束未启用物理的专用服务器路径。
	if (!bEnablePhysicsOnDedicatedServer && IsRunningDedicatedServer())
	{
		FinalizeBoneTransform();
		return;
	}

	// 刚体同步：组件已注册且物理模拟处于唤醒状态时，将刚体状态同步回组件。
	if (IsRegistered() && IsSimulatingPhysics() && RigidBodyIsAwake())
	{
		// 同步通知：启用通知时先触发刚体同步回调。
		if (bNotifySyncComponentToRBPhysics)
		{
			OnSyncComponentToRBPhysics();
		}

		SyncComponentToRBPhysics();
	}

	// this used to not run if not rendered, but that causes issues such as bounds not updated 中文对照：过去未渲染时不会运行此逻辑，但这会造成包围盒未更新等问题。
	// causing it to not rendered, at the end, I think we should blend body positions 中文对照：这会反过来导致对象无法渲染，因此最终仍应混合刚体位置。
	// for example if you're only simulating, this has to happen all the time 中文对照：例如仅进行模拟时，此过程仍必须持续执行。
	// whether looking at it or not, otherwise 中文对照：无论对象是否处于视野内；否则会出现问题。
	// @todo better solution is to check if it has moved by changing SyncComponentToRBPhysics to return true if anything modified 中文对照：更好的方案是让刚体同步函数在发生修改时返回 true，以检查对象是否移动。
	// and run this if that is true or rendered 中文对照：随后仅在发生修改或对象已渲染时运行此过程。
	// that will at least reduce the chance of mismatch 中文对照：这样至少可以降低状态不匹配的概率。
	// generally if you move your actor position, this has to happen to approximately match their bounds 中文对照：通常移动 Actor 位置后必须执行此过程，才能使其包围盒大致匹配。
	// 物理姿势混合：需要混合物理骨骼且组件已注册时执行内部混合。
	if (ShouldBlendPhysicsBones())
	{
		if (IsRegistered())
		{
			BlendInPhysicsInternalVR(ThisTickFunction);
		}
	}
}

// 内部物理混合：验证骨骼资源和物理条件后执行同步物理骨骼混合与动画收尾。
void UInversePhysicsSkeletalMeshComponent::BlendInPhysicsInternalVR(FTickFunction& ThisTickFunction)
{
	check(IsInGameThread());

	// Can't do anything without a SkeletalMesh 中文对照：没有骨骼网格资源时无法继续处理。
	// 资源校验：缺少蒙皮资源时提前返回。
	if (!GetSkinnedAsset())
	{
		return;
	}

	// We now have all the animations blended together and final relative transforms for each bone. 中文对照：此时所有动画已混合，并得到每根骨骼的最终相对变换。
	// If we don't have or want any physics, we do nothing. 中文对照：如果没有刚体或未启用物理，则不执行任何处理。
	// 物理条件检查：仅在存在刚体且碰撞启用物理时继续混合。
	if (Bodies.Num() > 0 && CollisionEnabledHasPhysics(GetCollisionEnabled()))
	{
		//HandleExistingParallelEvaluationTask(/*bBlockOnTask = */ true, /*bPerformPostAnimEvaluation =*/ true);
		// start parallel work 中文对照：启动并行工作。
		//check(!IsValidRef(ParallelAnimationEvaluationTask));

		const bool bParallelBlend = false;// !!CVarUseParallelBlendPhysics.GetValueOnGameThread() && FApp::ShouldUseThreadingForPerformance();
		// 混合路径选择：当前禁用并行混合，保留并行分支结构供后续恢复。
		if (bParallelBlend)
		{
			/*SwapEvaluationContextBuffers();

			ParallelAnimationEvaluationTask = TGraphTask<FParallelBlendPhysicsTask>::CreateTask().ConstructAndDispatchWhenReady(this);

			// set up a task to run on the game thread to accept the results 中文对照：设置在游戏线程运行的任务以接收结果。
			FGraphEventArray Prerequistes;
			Prerequistes.Add(ParallelAnimationEvaluationTask);

			check(!IsValidRef(ParallelBlendPhysicsCompletionTask));
			ParallelBlendPhysicsCompletionTask = TGraphTask<FParallelBlendPhysicsCompletionTask>::CreateTask(&Prerequistes).ConstructAndDispatchWhenReady(this);

			ThisTickFunction.GetCompletionHandle()->DontCompleteUntil(ParallelBlendPhysicsCompletionTask);*/
		}
		else
		{
			// 同步混合：执行反向缩放修复版物理骨骼混合并完成动画更新。
			PRAGMA_DISABLE_DEPRECATION_WARNINGS
				PerformBlendPhysicsBonesVR(RequiredBones, GetEditableComponentSpaceTransforms(),  BoneSpaceTransforms);
			PRAGMA_ENABLE_DEPRECATION_WARNINGS
				FinalizeAnimationUpdateVR();
		}
	}
}

// 完成动画更新：提交骨骼变换并刷新依赖骨骼姿势的组件与渲染状态。
void UInversePhysicsSkeletalMeshComponent::FinalizeAnimationUpdateVR()
{
	//SCOPE_CYCLE_COUNTER(STAT_FinalizeAnimationUpdate);

	// Flip bone buffer and send 'post anim' notification 中文对照：翻转骨骼缓冲区并发送动画后通知。
	// 骨骼提交：完成当前骨骼变换更新。
	FinalizeBoneTransform();

	// 子组件条件：物理模拟未负责更新子组件时，补充刷新通过插槽附加的子组件。
	if (!bSimulationUpdatesChildTransforms || !IsSimulatingPhysics())	//If we simulate physics the call to MoveComponent already updates the children transforms. If we are confident that animation will not be needed this can be skipped. TODO: this should be handled at the scene component layer 中文对照：模拟物理时，移动组件调用已更新子组件变换；若能确认不再需要动画则可跳过，此逻辑应由场景组件层处理。
	{
		//SCOPE_CYCLE_COUNTER(STAT_FinalizeAnimationUpdate_UpdateChildTransforms);

		// Update Child Transform - The above function changes bone transform, so will need to update child transform 中文对照：更新子组件变换——上述函数改变了骨骼变换，因此需要刷新子组件变换。
		// But only children attached to us via a socket. 中文对照：但只更新通过插槽附加到当前组件的子组件。
		UpdateChildTransforms(EUpdateTransformFlags::OnlyUpdateIfUsingSocket);
	}

	// 重叠刷新：启用动画完成重叠更新时重新计算重叠状态。
	if (bUpdateOverlapsOnAnimationFinalize)
	{
		//SCOPE_CYCLE_COUNTER(STAT_FinalizeAnimationUpdate_UpdateOverlaps);

		// animation often change overlap.  中文对照：动画经常会改变重叠状态。
		UpdateOverlaps();
	}

	// update bounds 中文对照：更新包围范围。
	// *NOTE* This is a private var, I have to remove it for this temp fix 中文对照：注意，此变量为私有变量，因此在该临时修复中必须移除此判断。
	/*if (bSkipBoundsUpdateWhenInterpolating)
	{
		if (AnimEvaluationContext.bDoEvaluation)
		{
			//SCOPE_CYCLE_COUNTER(STAT_FinalizeAnimationUpdate_UpdateBounds);
			// Cached local bounds are now out of date 中文对照：缓存的局部包围范围现已过期。
			InvalidateCachedBounds();

			UpdateBounds();
		}
	}
	else*/
	{
		//SCOPE_CYCLE_COUNTER(STAT_FinalizeAnimationUpdate_UpdateBounds);
		// Cached local bounds are now out of date 中文对照：缓存的局部包围范围现已过期。
		// 包围范围刷新：使局部包围范围缓存失效并立即重新计算。
		InvalidateCachedBounds();

		UpdateBounds();
	}

	// Need to send new bounds to  中文对照：需要发送新的包围范围。
	// 渲染变换通知：标记渲染变换已变更以传播新的包围范围。
	MarkRenderTransformDirty();

	// New bone positions need to be sent to render thread 中文对照：需要将新的骨骼位置发送到渲染线程。
	// 动态数据通知：标记渲染动态数据已变更。
	MarkRenderDynamicDataDirty();

	// If we have any Slave Components, they need to be refreshed as well. 中文对照：如果存在任何从属组件，也需要同步刷新。
	// 跟随组件刷新：更新所有依赖当前骨骼姿势的跟随组件。
	RefreshFollowerComponents();
}

// 获取焊接刚体：收集当前组件及附加子组件中符合条件的焊接或自动焊接刚体。
void UInversePhysicsSkeletalMeshComponent::GetWeldedBodies(TArray<FBodyInstance*>& OutWeldedBodies, TArray<FName>& OutLabels, bool bIncludingAutoWeld)
{
	// 物理资源获取：用于将刚体索引转换为对应的骨骼标签。
	UPhysicsAsset* PhysicsAsset = GetPhysicsAsset();

	// 当前组件遍历：筛选焊接刚体，并为每个结果追加对应标签或空标签。
	for (int32 BodyIdx = 0; BodyIdx < Bodies.Num(); ++BodyIdx)
	{
		FBodyInstance* BI = Bodies[BodyIdx];
		if (BI && (BI->WeldParent != nullptr || (bIncludingAutoWeld && BI->bAutoWeld)))
		{
			OutWeldedBodies.Add(BI);
			if (PhysicsAsset)
			{
				if (UBodySetup* PhysicsAssetBodySetup = PhysicsAsset->SkeletalBodySetups[BodyIdx].Get())
				{
					OutLabels.Add(PhysicsAssetBodySetup->BoneName);
				}
				else
				{
					OutLabels.Add(NAME_None);
				}
			}
			else
			{
				OutLabels.Add(NAME_None);
			}

		}
	}

	// 子组件递归：继续从附加的图元组件中收集焊接刚体。
	for (USceneComponent* Child : GetAttachChildren())
	{
		if (UPrimitiveComponent* PrimChild = Cast<UPrimitiveComponent>(Child))
		{
			PrimChild->GetWeldedBodies(OutWeldedBodies, OutLabels, bIncludingAutoWeld);
		}
	}
}

// 获取刚体实例：按根骨骼或指定骨骼查找刚体，并按需替换为组件主体的焊接父实例。
FBodyInstance* UInversePhysicsSkeletalMeshComponent::GetBodyInstance(FName BoneName, bool bGetWelded, int32) const
{
	// 查找准备：获取物理资源并初始化空刚体结果。
	UPhysicsAsset* const PhysicsAsset = GetPhysicsAsset();
	FBodyInstance* BodyInst = NULL;

	// 资源校验：仅在物理资源有效时执行骨骼到刚体的查找。
	if (PhysicsAsset != NULL)
	{
		// A name of NAME_None indicates 'root body' 中文对照：名称为空表示根刚体。
		// 根刚体查找：空骨骼名称时使用根刚体索引。
		if (BoneName == NAME_None)
		{
			if (Bodies.IsValidIndex(RootBodyData.BodyIndex))
			{
				BodyInst = Bodies[RootBodyData.BodyIndex];
			}
		}
		// otherwise, look for the body 中文对照：否则查找指定刚体。
		// 指定骨骼查找：通过物理资源获取骨骼对应的刚体索引。
		else
		{
			int32 BodyIndex = PhysicsAsset->FindBodyIndex(BoneName);
			if (Bodies.IsValidIndex(BodyIndex))
			{
				BodyInst = Bodies[BodyIndex];
			}
		}

		// 焊接结果选择：请求焊接刚体且组件主体存在焊接父级时返回该父实例。
		BodyInst = (bGetWelded && BodyInstance.WeldParent) ? BodyInstance.WeldParent : BodyInst;
	}

	// 查找结果：返回找到的刚体实例或空指针。
	return BodyInst;
}

// 资源世界骨骼变换：缓存单根骨骼的世界变换及其更新状态。
struct FAssetWorldBoneTM
{
	// 世界变换：保存不应包含缩放的骨骼世界变换。
	FTransform	TM;			// Should never contain scaling. 中文对照：不应包含缩放。
	// 更新状态：记录当前缓存矩阵是否已经更新。
	bool bUpToDate;			// If this equals PhysAssetUpdateNum, then the matrix is up to date. 中文对照：如果该值等于物理资源更新编号，则矩阵已是最新状态。
};

// 资源世界骨骼变换数组：使用内存栈分配器保存骨骼世界变换缓存。
typedef TArray<FAssetWorldBoneTM, TMemStackAllocator<alignof(FAssetWorldBoneTM)>> TAssetWorldBoneTMArray;

// 更新世界骨骼变换：递归构建指定骨骼及其父级的世界空间变换缓存。
void UpdateWorldBoneTMVR(TAssetWorldBoneTMArray& WorldBoneTMs, const TArray<FTransform>& InBoneSpaceTransforms, int32 BoneIndex, USkeletalMeshComponent* SkelComp, const FTransform& LocalToWorldTM, const FVector& Scale3D)
{
	// If its already up to date - do nothing 中文对照：如果已经是最新状态，则不执行任何操作。
	// 缓存检查：目标骨骼变换已更新时提前返回。
	if (WorldBoneTMs[BoneIndex].bUpToDate)
	{
		return;
	}

	// 父级变换解析：根骨骼使用组件变换，其他骨骼递归确保父级缓存有效。
	FTransform ParentTM, RelTM;
	if (BoneIndex == 0)
	{
		// If this is the root bone, we use the mesh component LocalToWorld as the parent transform. 中文对照：如果这是根骨骼，则使用网格组件的局部到世界变换作为父级变换。
		ParentTM = LocalToWorldTM;
	}
	else
	{
		// If not root, use our cached world-space bone transforms. 中文对照：如果不是根骨骼，则使用缓存的世界空间骨骼变换。
		int32 ParentIndex = SkelComp->GetSkeletalMeshAsset()->GetRefSkeleton().GetParentIndex(BoneIndex);
		UpdateWorldBoneTMVR(WorldBoneTMs, InBoneSpaceTransforms, ParentIndex, SkelComp, LocalToWorldTM, Scale3D);
		ParentTM = WorldBoneTMs[ParentIndex].TM;
	}

	// 目标骨骼更新：缩放局部位移，与父级变换组合后写入缓存并标记有效。
	if (InBoneSpaceTransforms.IsValidIndex(BoneIndex))
	{
		RelTM = InBoneSpaceTransforms[BoneIndex];
		RelTM.ScaleTranslation(Scale3D);

		WorldBoneTMs[BoneIndex].TM = RelTM * ParentTM;
		WorldBoneTMs[BoneIndex].bUpToDate = true;
	}
}

// 执行物理骨骼混合：在保留负缩放方向的前提下，将模拟刚体姿势混合到骨骼变换数组。
void UInversePhysicsSkeletalMeshComponent::PerformBlendPhysicsBonesVR(const TArray<FBoneIndexType>& InRequiredBones, TArray<FTransform>& InOutComponentSpaceTransforms, TArray<FTransform>& InOutBoneSpaceTransforms)
{
	//SCOPE_CYCLE_COUNTER(STAT_BlendInPhysics);
	// Get drawscale from Owner (if there is one) 中文对照：从所有者获取绘制缩放值（如果存在）。
	// 缩放准备：读取组件总缩放并计算其逐分量倒数供物理位置转换使用。
	FVector TotalScale3D = GetComponentTransform().GetScale3D();
	FVector RecipScale3D = TotalScale3D.Reciprocal();

	// 物理资源校验：获取并确认当前组件具有有效物理资源。
	UPhysicsAsset* const PhysicsAsset = GetPhysicsAsset();
	check(PhysicsAsset);

	// 姿势数据校验：组件空间变换为空时无需混合。
	if (InOutComponentSpaceTransforms.Num() == 0)
	{
		return;
	}

	// Get the scene, and do nothing if we can't get one. 中文对照：获取物理场景；无法获取时不执行任何处理。
	// 物理场景获取：从当前世界取得物理场景。
	FPhysScene* PhysScene = nullptr;
	if (GetWorld() != nullptr)
	{
		PhysScene = GetWorld()->GetPhysicsScene();
	}

	// 场景校验：没有物理场景时提前返回。
	if (PhysScene == nullptr)
	{
		return;
	}

	// 临时内存作用域：在当前函数结束时统一释放内存栈上的临时分配。
	FMemMark Mark(FMemStack::Get());
	// Make sure scratch space is big enough. 中文对照：确保暂存空间足够大。
	// 世界变换缓存：按组件空间骨骼数量创建并清零临时缓存。
	TAssetWorldBoneTMArray WorldBoneTMs;
	WorldBoneTMs.AddZeroed(InOutComponentSpaceTransforms.Num());

	// 组件变换准备：复制当前组件变换用于骨骼世界空间计算。
	FTransform LocalToWorldTM = GetComponentTransform();

	// PhysAnim.cpp - PerformBlendPhysicsBones 中文对照：来源于物理动画实现中的物理骨骼混合函数。
	// This fixes the simulated inversed scaled skeletal mesh bug 中文对照：此修改修复模拟负缩放骨骼网格的错误。
	// 负缩放修正：仅保留缩放符号并规范化旋转，避免原实现清除负缩放方向。
	LocalToWorldTM.SetScale3D(LocalToWorldTM.GetScale3D().GetSignVector());
	LocalToWorldTM.NormalizeRotation();

	// Original implementation stomps negative scale values 中文对照：原始实现会覆盖负缩放值。
	//LocalToWorldTM.RemoveScaling();

	// 刚体临时配对：定义刚体实例与变换的组合类型。
	struct FBodyTMPair
	{
		// 刚体实例：保存待配对的物理刚体。
		FBodyInstance* BI;
		// 刚体变换：保存与刚体实例配对的变换。
		FTransform TM;
	};

	// 物理读取作用域：在物理读锁内遍历所需骨骼并混合刚体状态。
	FPhysicsCommand::ExecuteRead(this, [&]()
		{
			// 根缩放更新标记：确保仅在首次有效物理混合后修正缩放倒数。
			bool bSetParentScale = false;
			// 模拟根刚体状态：判断根刚体是否有效并正在模拟物理。
			const bool bSimulatedRootBody = Bodies.IsValidIndex(RootBodyData.BodyIndex) && Bodies[RootBodyData.BodyIndex]->IsInstanceSimulatingPhysics();
			// 新组件到世界变换：根刚体模拟时采用刚体计算结果，否则使用单位变换。
			const FTransform NewComponentToWorld = bSimulatedRootBody ? GetComponentTransformFromBodyInstance(Bodies[RootBodyData.BodyIndex]) : FTransform::Identity;

			// For each bone - see if we need to provide some data for it. 中文对照：逐个检查骨骼，判断是否需要为其提供数据。
			// 所需骨骼遍历：依次处理动画更新要求的每根骨骼。
			for (int32 i = 0; i < InRequiredBones.Num(); i++)
			{
				int32 BoneIndex = InRequiredBones[i];

				// See if this is a physics bone.. 中文对照：检查该骨骼是否具有物理刚体。
				// 刚体索引查找：通过参考骨架名称查找物理资源中的对应刚体。
				int32 BodyIndex = PhysicsAsset->FindBodyIndex(GetSkeletalMeshAsset()->GetRefSkeleton().GetBoneName(BoneIndex));
				// need to update back to physics so that physics knows where it was after blending 中文对照：需要回写物理状态，使物理系统知道混合后的刚体位置。
				FBodyInstance* PhysicsAssetBodyInstance = nullptr;

				// If so - get its world space matrix and its parents world space matrix and calc relative atom. 中文对照：如果存在，则获取其世界空间矩阵和父级世界空间矩阵，并计算相对骨骼变换。
				// 物理骨骼处理：仅对物理资源中存在的刚体索引读取和混合模拟状态。
				if (BodyIndex != INDEX_NONE)
				{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
					// tracking down TTP 280421. Remove this if this doesn't happen.  中文对照：用于追踪 TTP 280421；如果问题不再出现则移除此检查。
					// 开发构建校验：刚体索引无效时记录物理资源信息并跳过当前骨骼。
					if (!ensure(Bodies.IsValidIndex(BodyIndex)))
					{
						UE_LOG(LogPhysics, Warning, TEXT("%s(Mesh %s, PhysicsAsset %s)"),
							*GetName(), *GetNameSafe(GetSkeletalMeshAsset()), *GetNameSafe(PhysicsAsset));
						UE_LOG(LogPhysics, Warning, TEXT(" - # of BodySetup (%d), # of Bodies (%d), Invalid BodyIndex(%d)"),
							PhysicsAsset->SkeletalBodySetups.Num(), Bodies.Num(), BodyIndex);
						continue;
					}
#endif
					PhysicsAssetBodyInstance = Bodies[BodyIndex];

					//if simulated body copy back and blend with animation 中文对照：如果刚体正在模拟，则回写并与动画混合。
					// 模拟刚体检查：仅处理当前正在模拟物理的刚体实例。
					if (PhysicsAssetBodyInstance->IsInstanceSimulatingPhysics())
					{
						// 物理世界变换：在读锁内获取刚体的世界空间变换。
						FTransform PhysTM = PhysicsAssetBodyInstance->GetUnrealWorldTransform_AssumesLocked();

						// Store this world-space transform in cache. 中文对照：将该世界空间变换存入缓存。
						WorldBoneTMs[BoneIndex].TM = PhysTM;
						WorldBoneTMs[BoneIndex].bUpToDate = true;

						// 混合权重选择：强制物理混合时使用完整权重，否则使用刚体自身权重。
						float UsePhysWeight = (bBlendPhysics) ? 1.f : PhysicsAssetBodyInstance->PhysicsBlendWeight;

						// if the body instance is disabled, then we want to use the animation transform and ignore the physics one 中文对照：如果刚体实例已禁用，则使用动画变换并忽略物理变换。
						if (PhysicsAssetBodyInstance->IsPhysicsDisabled())
						{
							UsePhysWeight = 0.0f;
						}

						// Find this bones parent matrix. 中文对照：查找该骨骼的父级矩阵。
						FTransform ParentWorldTM;

						// if we wan't 'full weight' we just find  中文对照：如果需要非零物理权重，则继续查找并构建父级变换。
						// 有效权重处理：仅在物理权重大于零时计算并混合物理骨骼姿势。
						if (UsePhysWeight > 0.f)
						{
							// 骨骼空间校验：缺少骨骼空间变换时跳过当前骨骼。
							if (!(ensure(InOutBoneSpaceTransforms.Num())))
							{
								continue;
							}

							if (BoneIndex == 0)
							{
								ParentWorldTM = LocalToWorldTM;
							}
							else
							{
								// If not root, get parent TM from cache (making sure its up-to-date). 中文对照：如果不是根骨骼，则从缓存获取父级变换并确保其为最新状态。
								int32 ParentIndex = GetSkeletalMeshAsset()->GetRefSkeleton().GetParentIndex(BoneIndex);
								UpdateWorldBoneTMVR(WorldBoneTMs, InOutBoneSpaceTransforms, ParentIndex, this, LocalToWorldTM, TotalScale3D);
								ParentWorldTM = WorldBoneTMs[ParentIndex].TM;
							}


							// Then calc rel TM and convert to atom. 中文对照：随后计算相对变换并转换为骨骼变换单元。
							// 相对姿势构建：移除物理相对变换缩放，并按组件缩放还原局部位置。
							FTransform RelTM = PhysTM.GetRelativeTransform(ParentWorldTM);
							RelTM.RemoveScaling();
							FQuat RelRot(RelTM.GetRotation());
							FVector RelPos = RecipScale3D * RelTM.GetLocation();
							FTransform PhysAtom = FTransform(RelRot, RelPos, InOutBoneSpaceTransforms[BoneIndex].GetScale3D());

							// Now blend in this atom. See if we are forcing this bone to always be blended in 中文对照：现在混合该骨骼变换，并考虑是否强制此骨骼始终参与混合。
							// 姿势混合：按物理权重将物理骨骼变换混入动画骨骼空间变换。
							InOutBoneSpaceTransforms[BoneIndex].Blend(InOutBoneSpaceTransforms[BoneIndex], PhysAtom, UsePhysWeight);

							// 根缩放修正：首次混合后把根骨骼缩放纳入总缩放及其倒数。
							if (!bSetParentScale)
							{
								//We must update RecipScale3D based on the atom scale of the root 中文对照：必须根据根骨骼变换单元的缩放更新缩放倒数。
								TotalScale3D *= InOutBoneSpaceTransforms[0].GetScale3D();
								RecipScale3D = TotalScale3D.Reciprocal();
								bSetParentScale = true;
							}

						}
					}
				}

				// 组件空间索引校验：目标骨骼超出组件空间变换数组时跳过。
				if (!(ensure(BoneIndex < InOutComponentSpaceTransforms.Num())))
				{
					continue;
				}

				// Update SpaceBases entry for this bone now 中文对照：现在更新该骨骼的组件空间变换条目。
				// 组件空间更新：根骨骼直接使用局部姿势，其他骨骼按模拟状态选择组合方式。
				if (BoneIndex == 0)
				{
					if (!(ensure(InOutBoneSpaceTransforms.Num())))
					{
						continue;
					}
					InOutComponentSpaceTransforms[0] = InOutBoneSpaceTransforms[0];
				}
				else
				{
					if (bLocalSpaceKinematics || BodyIndex == INDEX_NONE || Bodies[BodyIndex]->IsInstanceSimulatingPhysics())
					{
						// 骨骼空间索引校验：缺少当前骨骼局部变换时跳过。
						if (!(ensure(BoneIndex < InOutBoneSpaceTransforms.Num())))
						{
							continue;
						}
						const int32 ParentIndex = GetSkeletalMeshAsset()->GetRefSkeleton().GetParentIndex(BoneIndex);
						InOutComponentSpaceTransforms[BoneIndex] = InOutBoneSpaceTransforms[BoneIndex] * InOutComponentSpaceTransforms[ParentIndex];

						/**
						* Normalize rotations. 中文对照：规范化旋转。
						* We want to remove any loss of precision due to accumulation of error. 中文对照：需要消除误差累积导致的精度损失。
						* i.e. A componentSpace transform is the accumulation of all of its local space parents. The further down the chain, the greater the error. 中文对照：组件空间变换由全部局部空间父级累积得到，骨骼链越深误差越大。
						* SpaceBases are used by external systems, we feed this to Physics, send this to gameplay through bone and socket queries, etc. 中文对照：组件空间变换会被外部系统使用，例如传给物理系统，或通过骨骼与插槽查询提供给游戏逻辑。
						* So this is a good place to make sure all transforms are normalized. 中文对照：因此这里适合确保所有变换的旋转均已规范化。
						*/
						InOutComponentSpaceTransforms[BoneIndex].NormalizeRotation();
					}
					else if (bSimulatedRootBody)
					{
						// 刚体相对变换：根刚体模拟时，将当前刚体世界变换转换到新的组件空间。
						InOutComponentSpaceTransforms[BoneIndex] = Bodies[BodyIndex]->GetUnrealWorldTransform_AssumesLocked().GetRelativeTransform(NewComponentToWorld);
					}
				}
			}
		});	//end scope for read lock 中文对照：物理读锁作用域结束。

}

// 注册结束物理 Tick：使专用 Tick 的注册状态与请求一致，并建立物理结束先决条件。
void UInversePhysicsSkeletalMeshComponent::RegisterEndPhysicsTick(bool bRegister)
{
	// For testing if the engine fix is live yet or not 中文对照：用于测试引擎修复是否已经生效。
	//return Super::RegisterEndPhysicsTick(bRegister);

	// 状态变化检查：仅在请求状态与当前注册状态不一致时执行注册变更。
	if (bRegister != EndPhysicsTickFunctionVR.IsTickFunctionRegistered())
	{
		// 注册路径：请求启用时先建立组件 Tick 函数。
		if (bRegister)
		{
			if (SetupActorComponentTickFunction(&EndPhysicsTickFunctionVR))
			{
				// 目标绑定：将专用 Tick 指向当前骨骼网格组件。
				EndPhysicsTickFunctionVR.TargetVR = this;
				// Make sure our EndPhysicsTick gets called after physics simulation is finished 中文对照：确保当前结束物理 Tick 在物理模拟完成后调用。
				// Tick 先决条件：存在世界时依赖世界结束物理 Tick。
				UWorld* World = GetWorld();
				if (World != nullptr)
				{
					EndPhysicsTickFunctionVR.AddPrerequisite(World, World->EndPhysicsTickFunction);
				}
			}
		}
		else
		{
			// 注销路径：请求关闭时移除专用结束物理 Tick。
			EndPhysicsTickFunctionVR.UnRegisterTickFunction();
		}
	}
}

// 组件 Tick：更新物理与布料 Tick 注册，推进父类 Tick，并在安全时派发动画事件。
void UInversePhysicsSkeletalMeshComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	//CSV_SCOPED_TIMING_STAT_EXCLUSIVE(Animation);

	// 物理 Tick 条件：要求当前环境允许物理，并且正在模拟唤醒刚体或需要混合物理骨骼。
	bool bShouldRunPhysTick = (bEnablePhysicsOnDedicatedServer || !IsNetMode(NM_DedicatedServer)) && // Early out if we are on a dedicated server and not running physics. 中文对照：专用服务器未运行物理时提前排除。
		((IsSimulatingPhysics() && RigidBodyIsAwake()) || ShouldBlendPhysicsBones());

	// 辅助 Tick 注册：依据主 Tick 和物理、布料需求更新对应 Tick 函数状态。
	RegisterEndPhysicsTick(PrimaryComponentTick.IsTickFunctionRegistered() && bShouldRunPhysTick);
	//UpdateEndPhysicsTickRegisteredState();
	RegisterClothTick(PrimaryComponentTick.IsTickFunctionRegistered() && ShouldRunClothTick());
	//UpdateClothTickRegisteredState();


	// If we are suspended, we will not simulate clothing, but as clothing is simulated in local space 中文对照：暂停时不会模拟布料，但布料使用相对于根骨骼的局部空间。
	// relative to a root bone we need to extract simulation positions as this bone could be animated. 中文对照：且该空间相对于可能被动画驱动的根骨骼，因此仍需提取模拟位置。
	/*if (bClothingSimulationSuspended && this->GetClothingSimulation() && this->GetClothingSimulation()->ShouldSimulate())
	{
		//CSV_SCOPED_TIMING_STAT(Animation, Cloth);

		this->GetClothingSimulation()->GetSimulationData(CurrentSimulationData, this, Cast<USkeletalMeshComponent>(MasterPoseComponent.Get()));
	}*/

	// 父类 Tick：跳过当前覆盖层，调用更上层实现推进组件更新。
	Super::Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 径向力清理：父类 Tick 后清空待处理的径向力集合。
	PendingRadialForces.Reset();

	// Update bOldForceRefPose 中文对照：更新旧的强制参考姿势状态。
	bOldForceRefPose = bForceRefpose;


	// Tick 组配置：读取动画延迟设置和物理依赖，并计算候选结束组。
	static const auto CVarAnimationDelaysEndGroup = IConsoleManager::Get().FindTConsoleVariableDataInt(TEXT("tick.AnimationDelaysEndGroup"));
	/** Update the end group and tick priority 中文对照：更新结束 Tick 组和 Tick 优先级。 */
	const bool bDoLateEnd = CVarAnimationDelaysEndGroup->GetValueOnGameThread() > 0;
	const bool bRequiresPhysics = EndPhysicsTickFunctionVR.IsTickFunctionRegistered();
	const ETickingGroup EndTickGroup = bDoLateEnd && !bRequiresPhysics ? TG_PostPhysics : TG_PrePhysics;
	if (ThisTickFunction)
	{
		// 结束组设置：将当前 Tick 的结束组固定到物理后阶段。
		ThisTickFunction->EndTickGroup = TG_PostPhysics;// EndTickGroup;

		// Note that if animation is so long that we are blocked in EndPhysics we may want to reduce the priority. However, there is a risk that this function will not go wide early enough. 中文对照：如果动画耗时过长导致结束物理阶段阻塞，可能需要降低优先级；但这也可能使任务无法足够早地并行展开。
		// This requires profiling and is very game dependent so cvar for now makes sense 中文对照：该行为需要性能分析且高度依赖具体游戏，因此当前使用控制台变量较为合理。

		// 高优先级设置：根据控制台变量变化同步当前 Tick 及其先决任务的优先级。
		static const auto CVarHiPriSkinnedMeshesTicks = IConsoleManager::Get().FindTConsoleVariableDataInt(TEXT("tick.HiPriSkinnedMeshes"));
		bool bDoHiPri = CVarHiPriSkinnedMeshesTicks->GetValueOnGameThread() > 0;
		if (ThisTickFunction->bHighPriority != bDoHiPri)
		{
			ThisTickFunction->SetPriorityIncludingPrerequisites(bDoHiPri);
		}
	}

	// If we are waiting for ParallelEval to complete or if we require Physics,  中文对照：如果正在等待并行动画求值完成，或当前需要物理，则延后动画收尾处理。
	// then FinalizeBoneTransform will be called and Anim events will be dispatched there.  中文对照：则会调用骨骼变换收尾，并在那里派发动画事件。
	// We prefer doing it there so these events are triggered once we have a new updated pose. 中文对照：优先在那里处理，以便仅在获得新姿势后触发这些事件。
	// Note that it's possible that FinalizeBoneTransform has already been called here if not using ParallelUpdate. 中文对照：未使用并行更新时，骨骼变换收尾可能已经在此之前调用。
	// or it's possible that it hasn't been called at all if we're skipping Evaluate due to not being visible. 中文对照：如果因为不可见而跳过求值，也可能尚未调用该函数。
	// ConditionallyDispatchQueuedAnimEvents will catch that and only Dispatch events if not already done. 中文对照：条件派发函数会处理这些情况，并且只派发尚未派发的事件。
	// 动画事件派发：没有并行求值且不依赖物理时，在当前 Tick 内派发排队事件。
	if (!IsRunningParallelEvaluation() && !bRequiresPhysics)
	{
		/////////////////////////////////////////////////////////////////////////////
		// Notify / Event Handling! 中文对照：通知与事件处理。
		// This can do anything to our component (including destroy it)  中文对照：此调用可能对组件执行任何操作，包括销毁组件。
		// Any code added after this point needs to take that into account 中文对照：在此位置之后添加的任何代码都必须考虑这一点。
		/////////////////////////////////////////////////////////////////////////////

		ConditionallyDispatchQueuedAnimEvents();
	}
}

// 获取生命周期复制属性：注册组件移动复制标记的推送模型配置。
void UInversePhysicsSkeletalMeshComponent::GetLifetimeReplicatedProps(TArray< class FLifetimeProperty > & OutLifetimeProps) const
{
	// 父类注册：先保留骨骼网格组件继承的复制属性配置。
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// For std properties 中文对照：用于标准属性。
	// 推送复制配置：以变更通知和推送模型注册移动复制标记。
	FDoRepLifetimeParams PushModelParams{ COND_None, REPNOTIFY_OnChanged, /*bIsPushBased=*/true };

	DOREPLIFETIME_WITH_PARAMS_FAST(UInversePhysicsSkeletalMeshComponent, bReplicateMovement, PushModelParams);
}

// 可选复制可抓取骨骼网格 Actor 构造函数：替换默认骨骼网格组件并初始化复制忽略选项。
AOptionalRepGrippableSkeletalMeshActor::AOptionalRepGrippableSkeletalMeshActor(const FObjectInitializer& ObjectInitializer) :
	Super(ObjectInitializer.SetDefaultSubobjectClass<UInversePhysicsSkeletalMeshComponent>(TEXT("SkeletalMeshComponent0")))
{
	// 默认复制策略：初始状态不忽略附加复制和物理复制。
	bIgnoreAttachmentReplication = false;
	bIgnorePhysicsReplication = false;
}

// 获取生命周期复制属性：以仅初始条件注册两个复制忽略选项并调整附加复制条件。
void AOptionalRepGrippableSkeletalMeshActor::GetLifetimeReplicatedProps(TArray< class FLifetimeProperty >& OutLifetimeProps) const
{
	// 父类注册：先保留骨骼网格 Actor 继承的复制属性配置。
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// For properties with special conditions 中文对照：用于具有特殊条件的属性。
	// 初始复制配置：以变更通知和推送模型仅在初始阶段复制两个忽略选项。
	FDoRepLifetimeParams PushModelParamsWithCondition{ COND_InitialOnly, REPNOTIFY_OnChanged, /*bIsPushBased=*/true };

	DOREPLIFETIME_WITH_PARAMS_FAST(AOptionalRepGrippableSkeletalMeshActor, bIgnoreAttachmentReplication, PushModelParamsWithCondition);
	DOREPLIFETIME_WITH_PARAMS_FAST(AOptionalRepGrippableSkeletalMeshActor, bIgnorePhysicsReplication, PushModelParamsWithCondition);

	// 附加复制条件：启用忽略选项时将引擎附加复制属性限制为初始复制。
	if (bIgnoreAttachmentReplication)
	{
		RESET_REPLIFETIME_CONDITION_PRIVATE_PROPERTY(AActor, AttachmentReplication, COND_InitialOnly);
	}
	//DISABLE_REPLICATED_PRIVATE_PROPERTY(AActor, AttachmentReplication);
}

// 移动复制回调：忽略物理复制时跳过父类移动复制处理。
void AOptionalRepGrippableSkeletalMeshActor::OnRep_ReplicateMovement()
{
	// 忽略检查：启用物理复制忽略选项时提前返回。
	if (bIgnorePhysicsReplication)
	{
		return;
	}

	// 默认处理：未忽略时继续执行父类移动复制回调。
	Super::OnRep_ReplicateMovement();
}

// 接收网络物理状态：忽略物理复制时跳过父类网络物理状态处理。
void AOptionalRepGrippableSkeletalMeshActor::PostNetReceivePhysicState()
{
	// 忽略检查：启用物理复制忽略选项时提前返回。
	if (bIgnorePhysicsReplication)
	{
		return;
	}

	// 默认处理：未忽略时继续执行父类网络物理状态处理。
	Super::PostNetReceivePhysicState();
}