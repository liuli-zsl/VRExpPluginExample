// Fill out your copyright notice in the Description page of Project Settings. 中文对照：请在项目设置的描述页面中填写版权声明。
#include "OpenXRHandPoseComponent.h"
#include UE_INLINE_GENERATED_CPP_BY_NAME(OpenXRHandPoseComponent)

#include "Net/UnrealNetwork.h"
#include "MotionControllerComponent.h"
#include "OpenXRExpansionFunctionLibrary.h"
#include "Engine/NetSerialization.h"
#include "Net/Core/PushModel/PushModel.h"

#include "XRMotionControllerBase.h" // for GetHandEnumForSourceName() 中文对照：用于调用 GetHandEnumForSourceName()。
//#include "EngineMinimal.h"

// 手部姿势组件构造：配置组件逐帧更新、网络复制、平滑和手势检测的默认值。
UOpenXRHandPoseComponent::UOpenXRHandPoseComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 逐帧更新配置：允许组件逐帧采集、复制或平滑手部骨骼数据。
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;

	// 默认状态：设置复制频率并启用平滑和手势检测。
	ReplicationRateForSkeletalAnimations = 10.f;
	bReplicateSkeletalData = false;
	bSmoothReplicatedSkeletalData = true;
	SkeletalNetUpdateCount = 0.f;
	bDetectGestures = true;
	SetIsReplicatedByDefault(true);
	bGetMockUpPoseForDebugging = false;
}

// 获取生命周期复制属性：注册左右手骨骼复制字段并跳过数据所有者。
void UOpenXRHandPoseComponent::GetLifetimeReplicatedProps(TArray< class FLifetimeProperty > & OutLifetimeProps) const
{
	// 父类注册：先保留场景对象组件已定义的复制属性。
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 复制参数：使用推送模型，并避免把骨骼数据回传给直接采集姿势的所有者。
	FDoRepLifetimeParams SkipOwnerParams;
	SkipOwnerParams.Condition = COND_SkipOwner;
	SkipOwnerParams.bIsPushBased = true;

	// Skipping the owner with this as the owner will use the controllers location directly 中文对照：跳过所有者，因为所有者会直接使用控制器位置。
	DOREPLIFETIME_WITH_PARAMS_FAST(UOpenXRHandPoseComponent, LeftHandRep, SkipOwnerParams);
	DOREPLIFETIME_WITH_PARAMS_FAST(UOpenXRHandPoseComponent, RightHandRep, SkipOwnerParams);
}

// 服务器接收骨骼变换实现：将客户端提交的数据写入匹配手部并标记复制属性更新。
void UOpenXRHandPoseComponent::Server_SendSkeletalTransforms_Implementation(const FBPXRSkeletalRepContainer& SkeletalInfo)
{
	// 目标查找：定位与传入复制容器目标手一致的骨骼动作。
	for (int i = 0; i < HandSkeletalActions.Num(); i++)
	{
		if (HandSkeletalActions[i].TargetHand == SkeletalInfo.TargetHand)
		{
			// 分手处理：分别更新左手或右手的本地动作、复制容器和平滑状态。
			if (SkeletalInfo.TargetHand == EVRSkeletalHandIndex::EActionHandIndex_Left)
			{
				// 左手平滑准备：覆盖动作数据前保存当前骨骼快照。
				if (bSmoothReplicatedSkeletalData)
				{
					LeftHandRepManager.PreCopyNewData(HandSkeletalActions[i], ReplicationRateForSkeletalAnimations, bUseExponentialSmoothing);
				}

				// 左手数据应用：还原压缩数据并更新服务器上的左手复制字段。
				FBPXRSkeletalRepContainer::CopyReplicatedTo(SkeletalInfo, HandSkeletalActions[i]);
				LeftHandRep = SkeletalInfo;
#if WITH_PUSH_MODEL
				MARK_PROPERTY_DIRTY_FROM_NAME(UOpenXRHandPoseComponent, LeftHandRep, this);
#endif

				// 左手平滑启动：将新快照登记为后续插值目标。
				if (bSmoothReplicatedSkeletalData)
				{
					LeftHandRepManager.NotifyNewData(HandSkeletalActions[i], ReplicationRateForSkeletalAnimations, bUseExponentialSmoothing);
				}
			}
			else
			{
				// 右手平滑准备：覆盖动作数据前保存当前骨骼快照。
				if (bSmoothReplicatedSkeletalData)
				{
					RightHandRepManager.PreCopyNewData(HandSkeletalActions[i], ReplicationRateForSkeletalAnimations, bUseExponentialSmoothing);
				}

				// 右手数据应用：还原压缩数据并更新服务器上的右手复制字段。
				FBPXRSkeletalRepContainer::CopyReplicatedTo(SkeletalInfo, HandSkeletalActions[i]);
				RightHandRep = SkeletalInfo;
#if WITH_PUSH_MODEL
				MARK_PROPERTY_DIRTY_FROM_NAME(UOpenXRHandPoseComponent, RightHandRep, this);
#endif

				// 右手平滑启动：将新快照登记为后续插值目标。
				if (bSmoothReplicatedSkeletalData)
				{
					RightHandRepManager.NotifyNewData(HandSkeletalActions[i], ReplicationRateForSkeletalAnimations, bUseExponentialSmoothing);
				}
			}

			break;
		}
	}
}

// 骨骼变换服务端校验：接受当前远程过程调用提交的骨骼复制容器。
bool UOpenXRHandPoseComponent::Server_SendSkeletalTransforms_Validate(const FBPXRSkeletalRepContainer& SkeletalInfo)
{
	return true;
}

// 动画代理更新前处理：把姿势组件中的骨骼动作复制到动画代理快照。
void FOpenXRAnimInstanceProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	// 父类更新：先执行动画代理的标准更新前流程。
	Super::PreUpdate(InAnimInstance, DeltaSeconds);

	// 组件读取：确认动画实例类型并取得其所属手部姿势组件。
	if (UOpenXRAnimInstance* OwningInstance = Cast<UOpenXRAnimInstance>(InAnimInstance))
	{
		if (OwningInstance->OwningPoseComp)
		{
			// 数组同步：数量变化时重建快照，否则逐项覆盖以复用现有数组。
			if (HandSkeletalActionData.Num() != OwningInstance->OwningPoseComp->HandSkeletalActions.Num())
			{
				HandSkeletalActionData.Empty(OwningInstance->OwningPoseComp->HandSkeletalActions.Num());

				for(FBPOpenXRActionSkeletalData& actionInfo : OwningInstance->OwningPoseComp->HandSkeletalActions)
				{
					HandSkeletalActionData.Add(actionInfo);
				}
			}
			else
			{
				for (int i = 0; i < OwningInstance->OwningPoseComp->HandSkeletalActions.Num(); ++i)
				{
					HandSkeletalActionData[i] = OwningInstance->OwningPoseComp->HandSkeletalActions[i];
				}
			}
		}
	}
}

// 动画实例代理构造：把指定动画实例交给父级代理初始化。
FOpenXRAnimInstanceProxy::FOpenXRAnimInstanceProxy(UAnimInstance* InAnimInstance)
	: FAnimInstanceProxy(InAnimInstance)
{
}

// 组件开始运行：调用父类进入游戏流程。
void UOpenXRHandPoseComponent::BeginPlay()
{
	/*if (UMotionControllerComponent * MotionParent = Cast<UMotionControllerComponent>(GetAttachParent()))
	{
		EControllerHand HandType;
		if (!FXRMotionControllerBase::GetHandEnumForSourceName(MotionParent->MotionSource, HandType))
		{
			HandType = EControllerHand::Left;
		}

		for (int i = 0; i < HandSkeletalActions.Num(); i++)
		{
			if (HandType == EControllerHand::Left || HandType == EControllerHand::AnyHand)
				HandSkeletalActions[i].SkeletalData.TargetHand = EVRSkeletalHandIndex::EActionHandIndex_Left;
			else
				HandSkeletalActions[i].SkeletalData.TargetHand = EVRSkeletalHandIndex::EActionHandIndex_Right;
		}

	}*/

	// 父类启动：执行场景对象组件的标准开始运行初始化。
	Super::BeginPlay();
}

// 组件逐帧更新：本地采集、检测并发送手部姿势，远端则平滑复制骨骼。
void UOpenXRHandPoseComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction *ThisTickFunction)
{
	// 远端处理：非本地所有者仅消费已复制的数据并推进骨骼平滑。
	if (!IsLocallyControlled())
	{
		if (bReplicateSkeletalData)
		{
			// Handle bone lerping here if we are replicating 中文对照：如果正在复制，则在此处理骨骼插值。
			for (FBPOpenXRActionSkeletalData& actionInfo : HandSkeletalActions)
			{
				if (bSmoothReplicatedSkeletalData)
				{
					if (actionInfo.TargetHand == EVRSkeletalHandIndex::EActionHandIndex_Left)
					{
						LeftHandRepManager.UpdateManager(DeltaTime, actionInfo, this);
					}
					else
					{
						RightHandRepManager.UpdateManager(DeltaTime, actionInfo, this);
					}
				}
			}			
		}
	}
	else // Get data and process 中文对照：获取并处理数据。
	{
		// 发送节流：按配置频率决定本帧是否生成压缩骨骼快照。
		bool bGetCompressedTransforms = false;
		if (bReplicateSkeletalData && HandSkeletalActions.Num() > 0)
		{
			SkeletalNetUpdateCount += DeltaTime;
			if (SkeletalNetUpdateCount >= (1.0f / ReplicationRateForSkeletalAnimations))
			{
				SkeletalNetUpdateCount = 0.0f;
				bGetCompressedTransforms = true;
			}
		}

		// 本地采集：逐手获取最新开放式扩展现实姿势，并在发送时机同步有效骨骼数据。
		for (FBPOpenXRActionSkeletalData& actionInfo : HandSkeletalActions)
		{
			if (UOpenXRExpansionFunctionLibrary::GetOpenXRHandPose(actionInfo, this, bGetMockUpPoseForDebugging))
			{
				if (bGetCompressedTransforms)
				{
					if (GetNetMode() == NM_Client)
					{
						if (actionInfo.bHasValidData)
						{
							FBPXRSkeletalRepContainer ContainerSend;
							ContainerSend.CopyForReplication(actionInfo);
							Server_SendSkeletalTransforms(ContainerSend);
						}
					}
					else
					{
						if (actionInfo.bHasValidData)
						{
							if (actionInfo.TargetHand == EVRSkeletalHandIndex::EActionHandIndex_Left)
								LeftHandRep.CopyForReplication(actionInfo);
							else
								RightHandRep.CopyForReplication(actionInfo);
						}
					}
				}
			}

			// 手势识别：仅对有效骨骼数据和非空手势数据库执行匹配。
			if (bDetectGestures && actionInfo.bHasValidData && actionInfo.SkeletalTransforms.Num() > 0 && GesturesDB != nullptr && GesturesDB->Gestures.Num() > 0)
			{
				DetectCurrentPose(actionInfo);
			}
		}
	}
	
	// 父类更新：在完成手部数据处理后继续组件的标准逐帧更新流程。
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

// 保存当前姿势：将指定手的五个指尖转换为手腕相对位置并写入手势数据库。
bool UOpenXRHandPoseComponent::SaveCurrentPose(FName RecordingName, EVRSkeletalHandIndex HandToSave)
{

	// 输入校验：没有配置任何手部骨骼动作时无法保存姿势。
	if (!HandSkeletalActions.Num())
		return false;

	// Default to the first hand element so that single length arrays work as is. 中文对照：默认使用第一个手部元素，使单元素数组可直接工作。
	FBPOpenXRActionSkeletalData* HandSkeletalAction = nullptr;

	// Now check for the specific passed in hand if this is a multi hand 中文对照：如果存在多只手，则查找传入的指定手。
	for (int i = 0; i < HandSkeletalActions.Num(); ++i)
	{
		if (HandSkeletalActions[i].TargetHand == HandToSave)
		{
			HandSkeletalAction = &HandSkeletalActions[i];
			break;
		}
	}

	// 姿势校验：目标手不存在、数据无效或骨骼数量不足时结束保存。
	if (!HandSkeletalAction || !HandSkeletalAction->bHasValidData || HandSkeletalAction->SkeletalTransforms.Num() < EHandKeypointCount)
		return false;

	if (GesturesDB)
	{
		// 手势记录准备：创建五指样本并建立指尖到骨骼数组的索引映射。
		FOpenXRGesture NewGesture;

		int32 FingerMap[5] =
		{
			(int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_TIP_EXT,
			(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_TIP_EXT,
			(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_TIP_EXT,
			(int32)EXRHandJointType::OXR_HAND_JOINT_RING_TIP_EXT,
			(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_TIP_EXT
		};

		FVector WristLoc = FVector::ZeroVector;

		// 手腕基准：左手沿右轴镜像，以统一左右手手势的比较空间。
		if (HandToSave == EVRSkeletalHandIndex::EActionHandIndex_Left)
		{
			WristLoc = HandSkeletalAction->SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT].GetLocation().MirrorByVector(FVector::RightVector);
		}
		else
		{
			WristLoc = HandSkeletalAction->SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT].GetLocation();
		}

		// 指尖归一：计算五个指尖相对手腕的位置，左手同时执行镜像。
		for (int i = 0; i < 5; ++i)
		{
			if (HandToSave == EVRSkeletalHandIndex::EActionHandIndex_Left)
			{				
				NewGesture.FingerValues[i] = FOpenXRGestureFingerPosition(HandSkeletalAction->SkeletalTransforms[FingerMap[i]].GetLocation().MirrorByVector(FVector::RightVector) - WristLoc, (EXRHandJointType)FingerMap[i]);
			}
			else
			{
				NewGesture.FingerValues[i] = FOpenXRGestureFingerPosition(HandSkeletalAction->SkeletalTransforms[FingerMap[i]].GetLocation() - WristLoc, (EXRHandJointType)FingerMap[i]);
			}
		}

		// 数据保存：设置记录名称并追加到手势数据库。
		NewGesture.Name = RecordingName;
		GesturesDB->Gestures.Add(NewGesture);

		return true;
	}

	// 保存失败：未配置手势数据库时返回失败。
	return false;
}


// 蓝图检测当前姿势：在手势数据库中查找与当前五指相对位置匹配的记录。
bool UOpenXRHandPoseComponent::K2_DetectCurrentPose(UPARAM(ref) FBPOpenXRActionSkeletalData& SkeletalAction, FOpenXRGesture & GestureOut)
{
	// 数据库校验：没有可匹配手势时直接返回失败。
	if (!GesturesDB || GesturesDB->Gestures.Num() < 1)
		return false;

	int32 FingerMap[5] =
	{
		(int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_TIP_EXT,
		(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_TIP_EXT,
		(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_TIP_EXT,
		(int32)EXRHandJointType::OXR_HAND_JOINT_RING_TIP_EXT,
		(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_TIP_EXT
	};

	FVector WristLoc = FVector::ZeroVector;

	// 手腕基准：左手沿右轴镜像，以便与统一方向记录的手势比较。
	if (SkeletalAction.TargetHand == EVRSkeletalHandIndex::EActionHandIndex_Left)
	{
		WristLoc = SkeletalAction.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT].GetLocation().MirrorByVector(FVector::RightVector);
	}
	else
	{
		WristLoc = SkeletalAction.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT].GetLocation();
	}

	// Early fill in an array to keep from performing math for each gesture 中文对照：提前填充数组，避免为每个手势重复计算。
	TArray<FVector> CurrentTips;
	CurrentTips.AddUninitialized(5);
	for (int i = 0; i < 5; ++i)
	{
		if (SkeletalAction.TargetHand == EVRSkeletalHandIndex::EActionHandIndex_Left)
		{
			CurrentTips[i] = SkeletalAction.SkeletalTransforms[FingerMap[i]].GetLocation().MirrorByVector(FVector::RightVector) - WristLoc;
		}
		else
		{
			CurrentTips[i] = SkeletalAction.SkeletalTransforms[FingerMap[i]].GetLocation() - WristLoc;
		}
	}

	// 手势遍历：逐条比较五个指尖位置，命中后输出完整手势记录。
	for (const FOpenXRGesture& Gesture : GesturesDB->Gestures)
	{
		// If not enough indexs to match curl values, or if this gesture requires finger splay and the controller can't do it 中文对照：索引数量不足以匹配弯曲值，或手势要求控制器无法提供的手指张开数据时跳过。
		if (Gesture.FingerValues.Num() < 5 || SkeletalAction.SkeletalTransforms.Num() < EHandKeypointCount)
			continue;

		bool bDetectedPose = true;
		for (int i = 0; i < 5; ++i)
		{
			FVector GestureV = Gesture.FingerValues[i].Value;
			FVector CurrentV = CurrentTips[i];
			FVector Difference = GestureV - CurrentV;

			if (!Gesture.FingerValues[i].Value.Equals(CurrentTips[i], Gesture.FingerValues[i].Threshold))
			{
				bDetectedPose = false;
				break;
			}
		}

		if (bDetectedPose)
		{
			GestureOut = Gesture;
			return true;
		}
	}

	// 匹配失败：所有已知手势均未满足阈值时返回失败。
	return false;
}

// 检测当前姿势：匹配当前五指位置并维护手势开始、切换和结束事件。
bool UOpenXRHandPoseComponent::DetectCurrentPose(FBPOpenXRActionSkeletalData &SkeletalAction)
{
	// 输入校验：要求存在手势记录且当前动作包含完整手部骨骼。
	if (!GesturesDB || GesturesDB->Gestures.Num() < 1 || SkeletalAction.SkeletalTransforms.Num() < EHandKeypointCount)
		return false;

	FTransform BoneTransform = FTransform::Identity;

	int32 FingerMap[5] =
	{
		(int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_TIP_EXT,
		(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_TIP_EXT,
		(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_TIP_EXT,
		(int32)EXRHandJointType::OXR_HAND_JOINT_RING_TIP_EXT,
		(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_TIP_EXT
	};

	FVector WristLoc = FVector::ZeroVector;

	// 手腕基准：左手沿右轴镜像，使左右手进入相同的手势比较空间。
	if (SkeletalAction.TargetHand == EVRSkeletalHandIndex::EActionHandIndex_Left)
	{
		WristLoc = SkeletalAction.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT].GetLocation().MirrorByVector(FVector::RightVector);
	}
	else
	{
		WristLoc = SkeletalAction.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT].GetLocation();
	}

	// Early fill in an array to keep from performing math for each gesture 中文对照：提前填充数组，避免为每个手势重复计算。
	TArray<FVector> CurrentTips;
	CurrentTips.AddUninitialized(5);
	for (int i = 0; i < 5; ++i)
	{
		if (SkeletalAction.TargetHand == EVRSkeletalHandIndex::EActionHandIndex_Left)
		{
			CurrentTips[i] = SkeletalAction.SkeletalTransforms[FingerMap[i]].GetLocation().MirrorByVector(FVector::RightVector) - WristLoc;
		}
		else
		{
			CurrentTips[i] = SkeletalAction.SkeletalTransforms[FingerMap[i]].GetLocation() - WristLoc;
		}
	}

	// 手势遍历：逐条检查五个指尖的相对位置是否落在各自阈值内。
	for (auto GestureIterator = GesturesDB->Gestures.CreateConstIterator(); GestureIterator; ++GestureIterator)
	{
		const FOpenXRGesture &Gesture = *GestureIterator;

		// If not enough indexs to match curl values, or if this gesture requires finger splay and the controller can't do it 中文对照：索引数量不足以匹配弯曲值，或手势要求控制器无法提供的手指张开数据时跳过。
		if (Gesture.FingerValues.Num() < 5 || SkeletalAction.SkeletalTransforms.Num() < EHandKeypointCount)
			continue;

		bool bDetectedPose = true;
		for (int i = 0; i < 5; ++i)
		{
			if (Gesture.FingerValues[i].Threshold <= 0.0f)
				continue;

			if (!Gesture.FingerValues[i].Value.Equals(CurrentTips[i], Gesture.FingerValues[i].Threshold))
			{
				bDetectedPose = false;
				break;
			}
		}

		if (bDetectedPose)
		{
			// 手势状态切换：新命中与上一手势不同时先结束旧手势，再记录并广播新手势。
			if (SkeletalAction.LastHandGesture != Gesture.Name)
			{
				if (SkeletalAction.LastHandGesture != NAME_None)
					OnGestureEnded.Broadcast(SkeletalAction.LastHandGesture, SkeletalAction.LastHandGestureIndex, SkeletalAction.TargetHand);

				SkeletalAction.LastHandGesture = Gesture.Name;
				SkeletalAction.LastHandGestureIndex = GestureIterator.GetIndex();
				OnNewGestureDetected.Broadcast(SkeletalAction.LastHandGesture, SkeletalAction.LastHandGestureIndex, SkeletalAction.TargetHand);

				return true;
			}
			else
				return false; // Same gesture 中文对照：仍是同一个手势。
		}
	}

	// 手势结束：当前没有任何匹配时清理上一手势并广播结束事件。
	if (SkeletalAction.LastHandGesture != NAME_None)
	{
		OnGestureEnded.Broadcast(SkeletalAction.LastHandGesture, SkeletalAction.LastHandGestureIndex, SkeletalAction.TargetHand);
		SkeletalAction.LastHandGesture = NAME_None;
		SkeletalAction.LastHandGestureIndex = INDEX_NONE;
	}

	return false;
}

// 变换插值管理器构造：初始化首次复制、插值和更新计时状态。
UOpenXRHandPoseComponent::FTransformLerpManager::FTransformLerpManager()
{
	bReplicatedOnce = false;
	bLerping = false;
	UpdateCount = 0.0f;
	UpdateRate = 0.0f;
}

// 拷贝新数据前处理：在线性平滑模式下保存覆盖前的骨骼快照。
void UOpenXRHandPoseComponent::FTransformLerpManager::PreCopyNewData(FBPOpenXRActionSkeletalData& ActionInfo, int NetUpdateRate, bool bExponentialSmoothing)
{
	// 起点缓存：指数平滑会逐帧更新起点，只有线性模式在覆盖前复制完整快照。
	if (!bExponentialSmoothing)
	{
		if (ActionInfo.SkeletalTransforms.Num())
		{
			OldTransforms = ActionInfo.SkeletalTransforms;
		}
	}
}

// 新数据通知：记录复制间隔和目标快照，并在首次快照后启动平滑。
void UOpenXRHandPoseComponent::FTransformLerpManager::NotifyNewData(FBPOpenXRActionSkeletalData& ActionInfo, int NetUpdateRate, bool bExponentialSmoothing)
{
	// 周期换算：将每秒网络更新次数转换为单次平滑使用的时间间隔。
	UpdateRate = (1.0f / NetUpdateRate);

	// 后续快照：保存新目标，并把动作恢复到旧快照以等待逐帧插值。
	if (bReplicatedOnce)
	{
		bLerping = true;
		UpdateCount = 0.0f;
		NewTransforms = ActionInfo.SkeletalTransforms;

		ActionInfo.SkeletalTransforms = OldTransforms;

	}
	else
	{
		// 首次快照：指数平滑模式保存初始基准，随后标记已完成首次复制。
		if (bExponentialSmoothing)
		{
			OldTransforms = ActionInfo.SkeletalTransforms;
		}

		bReplicatedOnce = true;
	}
}

// 更新插值管理器：计算本帧插值系数并平滑所有已复制的手部骨骼。
void UOpenXRHandPoseComponent::FTransformLerpManager::UpdateManager(float DeltaTime, FBPOpenXRActionSkeletalData& ActionInfo, UOpenXRHandPoseComponent* ParentComp)
{
	// 数据校验：当前动作无效或没有插值起点时不更新。
	if (!ActionInfo.bHasValidData || !OldTransforms.Num())
		return;

	if (bLerping)
	{	
		// 平滑模式：线性模式按复制周期累计，指数模式按帧时间和速度收敛。
		bool bExponentialSmoothing = ParentComp->bUseExponentialSmoothing;
		float LerpVal = 0.0f;

		if (!bExponentialSmoothing || ParentComp->InterpolationSpeed <= 0.f)
		{
			UpdateCount += DeltaTime;

			// Keep LerpVal 中文对照：保留插值系数。
			LerpVal = FMath::Clamp(UpdateCount / UpdateRate, 0.0f, 1.0f);
		}
		else
		{
			LerpVal = FMath::Clamp(DeltaTime * ParentComp->InterpolationSpeed, 0.f, 1.f);
		}

		if (!bExponentialSmoothing && LerpVal >= 1.0f)
		{
			// 线性插值完成：停止插值并直接应用完整目标快照。
			bLerping = false;
			UpdateCount = 0.0f;
			ActionInfo.SkeletalTransforms = NewTransforms;
		}
		else
		{
			// 数量校验：根据掌骨节省选项确认目标与当前骨骼数组可安全逐项混合。
			int32 BoneCountAdjustment = 6 + (ActionInfo.bEnableUE4HandRepSavings ? 4 : 0);
			if ((NewTransforms.Num() < (EHandKeypointCount - BoneCountAdjustment)) || (NewTransforms.Num() != ActionInfo.SkeletalTransforms.Num()))
			{
				return;
			}

			// 骨骼混合：手掌保持单位变换，其余已复制关节按手指顺序进行平滑。
			ActionInfo.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_PALM_EXT] = FTransform::Identity;
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT, ActionInfo, LerpVal, bExponentialSmoothing);

			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_METACARPAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_PROXIMAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_DISTAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			//BlendBone((uint8)EVROpenXRBones::eBone_Thumb3, ActionInfo, LerpVal); // Technically can be projected instead of blended 中文对照：技术上可以通过推算得到，而不必进行混合。

			if (!ActionInfo.bEnableUE4HandRepSavings)
			{
				BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_METACARPAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			}
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_PROXIMAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_INTERMEDIATE_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_DISTAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			//BlendBone((uint8)EVROpenXRBones::eBone_IndexFinger4, ActionInfo, LerpVal); // Technically can be projected instead of blended 中文对照：技术上可以通过推算得到，而不必进行混合。

			if (!ActionInfo.bEnableUE4HandRepSavings)
			{
				BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_METACARPAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			}
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_PROXIMAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_INTERMEDIATE_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_DISTAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			//BlendBone((uint8)EVROpenXRBones::eBone_IndexFinger4, ActionInfo, LerpVal); // Technically can be projected instead of blended 中文对照：技术上可以通过推算得到，而不必进行混合。

			if (!ActionInfo.bEnableUE4HandRepSavings)
			{
				BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_RING_METACARPAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			}
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_RING_PROXIMAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_RING_INTERMEDIATE_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_RING_DISTAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			//BlendBone((uint8)EVROpenXRBones::eBone_IndexFinger4, ActionInfo, LerpVal); // Technically can be projected instead of blended 中文对照：技术上可以通过推算得到，而不必进行混合。

			if (!ActionInfo.bEnableUE4HandRepSavings)
			{
				BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_METACARPAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			}
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_PROXIMAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_INTERMEDIATE_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			BlendBone((int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_DISTAL_EXT, ActionInfo, LerpVal, bExponentialSmoothing);
			//BlendBone((uint8)EVROpenXRBones::eBone_IndexFinger4, ActionInfo, LerpVal); // Technically can be projected instead of blended 中文对照：技术上可以通过推算得到，而不必进行混合。

			// These are copied from the 3rd joints as they use the same transform but a different root 中文对照：这些骨骼从第三关节复制，因为它们使用相同变换但根节点不同。
			// Don't want to waste cpu time blending these 中文对照：不希望浪费 CPU 时间对这些骨骼进行混合。
			//ActionInfo.SkeletalTransforms[(uint8)EVROpenXRBones::eBone_Aux_Thumb] = ActionInfo.SkeletalData.SkeletalTransforms[(uint8)EVROpenXRBones::eBone_Thumb2];
			//ActionInfo.SkeletalTransforms[(uint8)EVROpenXRBones::eBone_Aux_IndexFinger] = ActionInfo.SkeletalData.SkeletalTransforms[(uint8)EVROpenXRBones::eBone_IndexFinger3];
			//ActionInfo.SkeletalTransforms[(uint8)EVROpenXRBones::eBone_Aux_MiddleFinger] = ActionInfo.SkeletalData.SkeletalTransforms[(uint8)EVROpenXRBones::eBone_MiddleFinger3];
			//ActionInfo.SkeletalTransforms[(uint8)EVROpenXRBones::eBone_Aux_RingFinger] = ActionInfo.SkeletalData.SkeletalTransforms[(uint8)EVROpenXRBones::eBone_RingFinger3];
			//ActionInfo.SkeletalTransforms[(uint8)EVROpenXRBones::eBone_Aux_PinkyFinger] = ActionInfo.SkeletalData.SkeletalTransforms[(uint8)EVROpenXRBones::eBone_PinkyFinger3];
		}
	}
}

// 复制用数据拷贝：从完整动作中提取网络所需的手腕和非指尖关节变换。
void FBPXRSkeletalRepContainer::CopyForReplication(FBPOpenXRActionSkeletalData& Other)
{
	// 元数据复制：始终保存目标手，无有效姿势数据时停止处理。
	TargetHand = Other.TargetHand;

	if (!Other.bHasValidData)
		return;

	// 复制选项：同步网格变形和旧版掌骨节省设置。
	bAllowDeformingMesh = Other.bAllowDeformingMesh;
	bEnableUE4HandRepSavings = Other.bEnableUE4HandRepSavings;

	// Instead of doing this, we likely need to lerp but this is for testing 中文对照：不应直接这样处理，可能需要插值；此代码仅用于测试。
	//SkeletalTransforms = Other.SkeletalData.SkeletalTransforms;

	// 骨骼数量校验：输入不完整时清空待复制变换，避免发送残留数据。
	if (Other.SkeletalTransforms.Num() < EHandKeypointCount)
	{
		SkeletalTransforms.Empty();
		return;
	}

	int32 BoneCountAdjustment = 6 + (bEnableUE4HandRepSavings ? 4 : 0);

	// 缓冲区准备：按是否省略掌骨调整网络变换数组的固定长度。
	if (SkeletalTransforms.Num() != EHandKeypointCount - BoneCountAdjustment)
	{
		SkeletalTransforms.Reset(EHandKeypointCount - BoneCountAdjustment); // Minus bones we don't need 中文对照：减去不需要的骨骼。
		SkeletalTransforms.AddUninitialized(EHandKeypointCount - BoneCountAdjustment);
	}

	int32 idx = 0;
	// Root is always identity 中文对照：根骨骼始终为单位变换。
	//SkeletalTransforms[0] = Other.SkeletalData.SkeletalTransforms[(uint8)EVROpenInputBones::eBone_Root]; // This has no pos right? Need to skip pos on it 中文对照：这里没有位置，对吗？需要跳过它的位置。
	// 关节提取：按固定网络顺序写入手腕以及拇指到小指的非指尖关节。
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT];
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_METACARPAL_EXT];
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_PROXIMAL_EXT];
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_DISTAL_EXT];

	if (!bEnableUE4HandRepSavings)
	{
		SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_METACARPAL_EXT];
	}
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_PROXIMAL_EXT];
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_INTERMEDIATE_EXT];
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_DISTAL_EXT];

	if (!bEnableUE4HandRepSavings)
	{
		SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_METACARPAL_EXT];
	}
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_PROXIMAL_EXT];
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_INTERMEDIATE_EXT];
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_DISTAL_EXT];

	if (!bEnableUE4HandRepSavings)
	{
		SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_RING_METACARPAL_EXT];
	}
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_RING_PROXIMAL_EXT];
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_RING_INTERMEDIATE_EXT];
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_RING_DISTAL_EXT];

	if (!bEnableUE4HandRepSavings)
	{
		SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_METACARPAL_EXT];
	}
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_PROXIMAL_EXT];
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_INTERMEDIATE_EXT];
	SkeletalTransforms[idx++] = Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_DISTAL_EXT];
}

// 复制数据还原：把网络容器中的裁剪骨骼数据扩展回完整手部骨骼数组。
void FBPXRSkeletalRepContainer::CopyReplicatedTo(const FBPXRSkeletalRepContainer& Container, FBPOpenXRActionSkeletalData& Other)
{
	// 容器校验：网络变换数量不足时清空目标并标记数据无效。
	int32 BoneCountAdjustment = 6 + (Container.bEnableUE4HandRepSavings ? 4 : 0);
	if (Container.SkeletalTransforms.Num() < (EHandKeypointCount - BoneCountAdjustment))
	{
		Other.SkeletalTransforms.Empty();
		Other.bHasValidData = false;
		return;
	}

	// 复制选项还原：同步网格变形和旧版掌骨节省设置。
	Other.bAllowDeformingMesh = Container.bAllowDeformingMesh;
	Other.bEnableUE4HandRepSavings = Container.bEnableUE4HandRepSavings;

	// Instead of doing this, we likely need to lerp but this is for testing 中文对照：不应直接这样处理，可能需要插值；此代码仅用于测试。
	//Other.SkeletalData.SkeletalTransforms = Container.SkeletalTransforms;

	// 完整数组准备：确保目标动作具有容纳全部开放式扩展现实手部关节的缓冲区。
	if (Other.SkeletalTransforms.Num() != EHandKeypointCount)
	{ 
		Other.SkeletalTransforms.Reset(EHandKeypointCount);
		Other.SkeletalTransforms.AddUninitialized(EHandKeypointCount);
	}

	int32 idx = 0;

	// Only fill in the ones that we care about 中文对照：只填充实际需要的骨骼。
	// 关节还原：手掌与未传输的指尖使用单位变换，其余关节按网络顺序写回。
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_PALM_EXT] = FTransform::Identity; // Always identity 中文对照：始终为单位变换。
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT] = Container.SkeletalTransforms[idx++];

	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_METACARPAL_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_PROXIMAL_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_DISTAL_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_THUMB_TIP_EXT] = FTransform::Identity;

	// 掌骨还原：复制数据包含掌骨时写回网络值，否则使用单位变换补位。
	if (!Container.bEnableUE4HandRepSavings)
	{
		Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_METACARPAL_EXT] = Container.SkeletalTransforms[idx++];
	}
	else
	{
		Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_METACARPAL_EXT] = FTransform::Identity;
	}
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_PROXIMAL_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_INTERMEDIATE_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_DISTAL_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_INDEX_TIP_EXT] = FTransform::Identity;

	if (!Container.bEnableUE4HandRepSavings)
	{
		Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_METACARPAL_EXT] = Container.SkeletalTransforms[idx++];
	}
	else
	{
		Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_METACARPAL_EXT] = FTransform::Identity;
	}
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_PROXIMAL_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_INTERMEDIATE_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_DISTAL_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_MIDDLE_TIP_EXT] = FTransform::Identity;

	if (!Container.bEnableUE4HandRepSavings)
	{
		Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_RING_METACARPAL_EXT] = Container.SkeletalTransforms[idx++];
	}
	else
	{
		Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_RING_METACARPAL_EXT] = FTransform::Identity;
	}
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_RING_PROXIMAL_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_RING_INTERMEDIATE_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_RING_DISTAL_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_RING_TIP_EXT] = FTransform::Identity;

	if (!Container.bEnableUE4HandRepSavings)
	{
		Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_METACARPAL_EXT] = Container.SkeletalTransforms[idx++];
	}
	else
	{
		Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_METACARPAL_EXT] = FTransform::Identity;
	}
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_PROXIMAL_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_INTERMEDIATE_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_DISTAL_EXT] = Container.SkeletalTransforms[idx++];
	Other.SkeletalTransforms[(int32)EXRHandJointType::OXR_HAND_JOINT_LITTLE_TIP_EXT] = FTransform::Identity;

	// 有效状态：完整还原网络骨骼后标记目标动作可用。
	Other.bHasValidData = true;
}

// 网络序列化：压缩读写目标手、复制选项以及裁剪后的骨骼旋转和平移。
bool FBPXRSkeletalRepContainer::NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess)
{
	// 状态序列化：写入目标手、变形选项、掌骨节省选项和有效数据标记。
	bOutSuccess = true;

	Ar.SerializeBits(&TargetHand, 1);
	Ar.SerializeBits(&bAllowDeformingMesh, 1);
	Ar.SerializeBits(&bEnableUE4HandRepSavings, 1);

	int32 BoneCountAdjustment = 6 + (bEnableUE4HandRepSavings ? 4 : 0);
	uint8 TransformCount = EHandKeypointCount - BoneCountAdjustment;

	bool bHasValidData = SkeletalTransforms.Num() >= TransformCount;
	Ar.SerializeBits(&bHasValidData, 1);

	//Ar << TransformCount;

	// 读取准备：反序列化时重置目标数组容量以接收本次网络变换。
	if (Ar.IsLoading())
	{
		SkeletalTransforms.Reset(TransformCount);
	}

	FVector Position = FVector::ZeroVector;
	FRotator Rot = FRotator::ZeroRotator;

	// 变换序列化：逐骨骼压缩旋转，并按网格变形选项选择性压缩平移。
	if (bHasValidData)
	{
		for (int i = 0; i < TransformCount; i++)
		{
			if (Ar.IsSaving())
			{
				if (bAllowDeformingMesh)
					Position = SkeletalTransforms[i].GetLocation();

				Rot = SkeletalTransforms[i].Rotator();
			}

			if (bAllowDeformingMesh)
				bOutSuccess &= SerializePackedVector<10, 11>(Position, Ar);

			Rot.SerializeCompressed(Ar); // Short? 10 bit? 中文对照：是短整型还是 10 位？

			// 读取还原：依据是否包含平移构造完整变换并追加到骨骼数组。
			if (Ar.IsLoading())
			{
				if (bAllowDeformingMesh)
					SkeletalTransforms.Add(FTransform(Rot, Position));
				else
					SkeletalTransforms.Add(FTransform(Rot));
			}
		}
	}

	// 序列化结果：返回累计的压缩向量读写状态。
	return bOutSuccess;
}

// 动画实例开始运行：从当前网格场景对象或其上级场景对象查找手部姿势组件。
void UOpenXRAnimInstance::NativeBeginPlay()
{
	// 父类启动：先执行动画实例的标准开始运行流程。
	Super::NativeBeginPlay();

	// 所有者获取：取得动画网格所属场景对象并准备查找姿势组件。
	AActor* Owner = GetOwningComponent()->GetOwner();
	UActorComponent* HandPoseComp = nullptr;

	// 组件查找：优先查找直接所有者，未命中时再查找其上级场景对象。
	if (Owner)
	{
		HandPoseComp = Owner->GetComponentByClass(UOpenXRHandPoseComponent::StaticClass());

		if (!HandPoseComp)
		{
			// We are also checking owner->owner in case hand mesh is in a sub actor 中文对照：同时检查所有者的所有者，以处理手部网格位于子 Actor 中的情况。
			if (Owner->GetOwner())
			{
				HandPoseComp = Owner->GetOwner()->GetComponentByClass(UOpenXRHandPoseComponent::StaticClass());
			}
		}
	}

	// 查找结果校验：没有姿势组件时保持未绑定并结束初始化。
	if (!HandPoseComp)
	{
		return;
	}

	// 组件缓存：确认类型后保存姿势组件引用供动画代理读取。
	if (UOpenXRHandPoseComponent* HandComp = Cast<UOpenXRHandPoseComponent>(HandPoseComp))
	{
		OwningPoseComp = HandComp;
	}
}

/*void UOpenXRAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	AActor* Owner = GetOwningComponent()->GetOwner();
	UActorComponent* HandPoseComp = nullptr;

	if (Owner)
	{
		HandPoseComp = Owner->GetComponentByClass(UOpenXRHandPoseComponent::StaticClass());

		if (!HandPoseComp)
		{
			// We are also checking owner->owner in case hand mesh is in a sub actor 中文对照：同时检查所有者的所有者，以处理手部网格位于子 Actor 中的情况。
			if (Owner->GetOwner())
			{
				HandPoseComp = Owner->GetOwner()->GetComponentByClass(UOpenXRHandPoseComponent::StaticClass());
			}
		}
	}

	if (!HandPoseComp)
	{
		return;
	}

	if (UOpenXRHandPoseComponent* HandComp = Cast<UOpenXRHandPoseComponent>(HandPoseComp))
	{
		OwningPoseComp = HandComp;
	}
}*/

// 初始化自定义骨骼映射：依据当前骨架缓存目标骨骼和父骨骼的紧凑姿势索引。
void UOpenXRAnimInstance::InitializeCustomBoneMapping(UPARAM(ref) FBPOpenXRSkeletalMappingData& SkeletalMappingData)
{
	// 骨骼资源获取：使用动画实例当前骨架作为引用初始化上下文。
	USkeleton* AssetSkeleton = this->CurrentSkeleton;//RequiredBones.GetSkeletonAsset();

	if (AssetSkeleton)
	{
		// 映射初始化：逐项绑定目标骨骼名称并缓存其紧凑姿势索引。
		FBoneContainer& RequiredBones = this->GetRequiredBones();
		for (FBPOpenXRSkeletalPair& BonePair : SkeletalMappingData.BonePairs)
		{
			// Fill in the bone name for the reference 中文对照：为骨骼引用填入骨骼名称。
			BonePair.ReferenceToConstruct.BoneName = BonePair.BoneToTarget;

			// Init the reference 中文对照：初始化骨骼引用。
			BonePair.ReferenceToConstruct.Initialize(AssetSkeleton);
			BonePair.ReferenceToConstruct.CachedCompactPoseIndex = BonePair.ReferenceToConstruct.GetCompactPoseIndex(RequiredBones);

			if ((BonePair.ReferenceToConstruct.CachedCompactPoseIndex != INDEX_NONE))
			{
				// Get our parent bones index 中文对照：获取父骨骼索引。
				BonePair.ParentReference = RequiredBones.GetParentBoneIndex(BonePair.ReferenceToConstruct.CachedCompactPoseIndex);
			}
		}

		// 资产记录：保存此次初始化使用的骨骼容器资产名称。
		if (UObject* OwningAsset = RequiredBones.GetAsset())
		{
			SkeletalMappingData.LastInitializedName = OwningAsset->GetFName();
		}

		// 初始化完成：标记映射有效并结束处理。
		SkeletalMappingData.bInitialized = true;
		return;
	}

	// 初始化失败：当前没有可用骨架时将映射标记为无效。
	SkeletalMappingData.bInitialized = false;
}