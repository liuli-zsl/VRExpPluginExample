// Fill out your copyright notice in the Description page of Project Settings. 中文对照：请在项目设置的描述页面中填写版权声明。

#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Engine/Texture.h"
#include "Engine/EngineTypes.h"
#include "HeadMountedDisplayTypes.h"
//#include "Runtime/Launch/Resources/Version.h"

#include "Animation/AnimInstanceProxy.h"
#include "OpenXRExpansionTypes.h"
#include "Engine/DataAsset.h"

#include "OpenXRHandPoseComponent.generated.h"

// 骨骼复制容器：保存手部骨骼网络传输所需的状态和压缩变换。
USTRUCT(BlueprintType, Category = "VRExpansionFunctions|OpenXR|HandSkeleton")
struct OPENXREXPANSIONPLUGIN_API FBPXRSkeletalRepContainer
{
	GENERATED_BODY()
public:

	// 目标手：标识这组骨骼数据属于左手还是右手。
	UPROPERTY(Transient, NotReplicated)
		EVRSkeletalHandIndex TargetHand;

	// 允许网格变形：控制网络数据是否包含骨骼平移分量。
	UPROPERTY(Transient, NotReplicated)
		bool bAllowDeformingMesh;

	// If true we will skip sending the 4 metacarpal bones that ue4 doesn't need, (STEAMVR skeletons need this disabled!) 中文对照：启用后跳过发送 UE4 不需要的四根掌骨，SteamVR 骨骼必须禁用此选项。
	// Only really used for the older UE4 skeleton 中文对照：主要用于较旧的 UE4 骨骼。
	// 启用旧版手部复制节省：控制是否从网络数据中省略四根掌骨。
	UPROPERTY(Transient, NotReplicated)
		bool bEnableUE4HandRepSavings;

	// 骨骼变换：保存经过裁剪并用于网络复制的手部骨骼变换。
	UPROPERTY(Transient, NotReplicated)
		TArray<FTransform> SkeletalTransforms;

	// 骨骼数量：记录容器中的骨骼数量信息。
	UPROPERTY(Transient, NotReplicated)
		uint8 BoneCount;


	// 骨骼复制容器构造：初始化目标手、复制选项和骨骼数量。
	FBPXRSkeletalRepContainer()
	{
		TargetHand = EVRSkeletalHandIndex::EActionHandIndex_Left;
		bAllowDeformingMesh = false;
		bEnableUE4HandRepSavings = false;
		BoneCount = 0;
	}

	// 是否具有有效数据：判断容器中是否存在至少一个骨骼变换。
	bool bHasValidData()
	{
		// 有效性判断：以骨骼变换数组是否非空作为有效数据条件。
		return SkeletalTransforms.Num() > 0;
	}

	// 复制用数据拷贝：从完整手部骨骼数据中提取网络复制所需内容。
	void CopyForReplication(FBPOpenXRActionSkeletalData& Other);
	// 复制数据还原：将网络复制容器还原到完整手部骨骼数据中。
	static void CopyReplicatedTo(const FBPXRSkeletalRepContainer& Container, FBPOpenXRActionSkeletalData& Other);

	// 网络序列化：按复制选项压缩读写手部骨骼状态和变换。
	bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess);
};

// 骨骼复制容器结构操作特征：声明该结构使用自定义网络序列化。
template<>
struct TStructOpsTypeTraits< FBPXRSkeletalRepContainer > : public TStructOpsTypeTraitsBase2<FBPXRSkeletalRepContainer>
{
	enum
	{
		WithNetSerializer = true
	};
};

// 手势手指位置：描述一个手指关节的相对位置及匹配阈值。
USTRUCT(BlueprintType, Category = "VRGestures")
struct OPENXREXPANSIONPLUGIN_API FOpenXRGestureFingerPosition
{
	GENERATED_BODY()
public:

	// The Finger index, not editable 中文对照：手指关节索引，不可编辑。
	// 手指关节类型：标识该位置样本对应的手部关节。
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "VRGesture")
		EXRHandJointType IndexType;

	// The locational value of this element 0.f - 1.f 中文对照：该元素的位置值范围为 0.f 到 1.f。
	// 位置值：保存该关节相对手腕的位置样本。
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "VRGesture")
		FVector Value;

	// The threshold within which this finger value will be detected as matching (1.0 would be always matching, IE: finger doesn't count) 中文对照：手指值在该阈值内会被判定为匹配，1.0 表示始终匹配，即忽略该手指。
	// 匹配阈值：限定当前关节位置与记录值之间允许的偏差。
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "VRGesture", meta = (ClampMin = "0.0", ClampMax = "100.0", UIMin = "0.0", UIMax = "100.0"))
		float Threshold;

	// 手指位置构造：使用指定关节、位置和默认阈值创建样本。
	FOpenXRGestureFingerPosition(FVector TipLoc, EXRHandJointType Type)
	{
		IndexType = Type;
		Value = TipLoc;
		Threshold = 5.0f;
	}
	// 手指位置默认构造：创建默认的食指指尖零位置样本。
	FOpenXRGestureFingerPosition()
	{
		IndexType = EXRHandJointType::OXR_HAND_JOINT_INDEX_TIP_EXT;
		Value = FVector(0.f);
		Threshold = 5.0f;
	}
};

// 手势记录：保存手势名称和五个指尖的相对位置样本。
USTRUCT(BlueprintType, Category = "VRGestures")
struct OPENXREXPANSIONPLUGIN_API FOpenXRGesture
{
	GENERATED_BODY()
public:

	// Name of the recorded gesture 中文对照：已记录手势的名称。
	// 手势名称：标识这条已记录的手势。
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "VRGesture")
		FName Name;

	// Samples in the recorded gesture 中文对照：已记录手势中的样本。
	// 手指位置样本：保存五个指尖用于手势匹配的位置和阈值。
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "VRGesture")
		TArray<FOpenXRGestureFingerPosition> FingerValues;

	// 手势记录构造：初始化五个指尖样本并清空手势名称。
	FOpenXRGesture()
	{
		InitPoseValues();
		Name = NAME_None;
	}

	// 初始化姿势值：按拇指到小指的顺序创建五个指尖零位置样本。
	void InitPoseValues()
	{
		// 样本填充：为五个指尖依次添加默认位置和关节类型。
		FingerValues.Add(FOpenXRGestureFingerPosition(FVector::ZeroVector, EXRHandJointType::OXR_HAND_JOINT_THUMB_TIP_EXT));
		FingerValues.Add(FOpenXRGestureFingerPosition(FVector::ZeroVector, EXRHandJointType::OXR_HAND_JOINT_INDEX_TIP_EXT));
		FingerValues.Add(FOpenXRGestureFingerPosition(FVector::ZeroVector, EXRHandJointType::OXR_HAND_JOINT_MIDDLE_TIP_EXT));
		FingerValues.Add(FOpenXRGestureFingerPosition(FVector::ZeroVector, EXRHandJointType::OXR_HAND_JOINT_RING_TIP_EXT));
		FingerValues.Add(FOpenXRGestureFingerPosition(FVector::ZeroVector, EXRHandJointType::OXR_HAND_JOINT_LITTLE_TIP_EXT));
	}
};

/**
* Items Database DataAsset, here we can save all of our game items 中文对照：物品数据库数据资产，可在此保存全部游戏物品。
*/
// 手势数据库：以数据资产形式保存可识别的手势记录集合。
UCLASS(BlueprintType, Category = "VRGestures")
class OPENXREXPANSIONPLUGIN_API UOpenXRGestureDatabase : public UDataAsset
{
	GENERATED_BODY()
public:

	// Gestures in this database 中文对照：该数据库中的手势。
	// 手势集合：保存可供姿势检测匹配的手势记录。
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "VRGestures")
		TArray <FOpenXRGesture> Gestures;

	// 手势数据库构造：创建空的手势数据资产实例。
	UOpenXRGestureDatabase()
	{
	}
};

// 检测到手势委托：通知新手势的名称、索引和目标手。
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOpenXRGestureDetected, const FName &, GestureDetected, int32, GestureIndex, EVRSkeletalHandIndex, ActionHandType);
// 手势结束委托：通知已结束手势的名称、索引和目标手。
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOpenXRGestureEnded, const FName &, GestureEnded, int32, GestureIndex, EVRSkeletalHandIndex, ActionHandType);

// 手部姿势组件：采集手部骨骼数据，执行网络复制、平滑和手势识别。
UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent))
class OPENXREXPANSIONPLUGIN_API UOpenXRHandPoseComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// 手部姿势组件构造：配置组件逐帧更新、复制、平滑和手势检测的默认状态。
	UOpenXRHandPoseComponent(const FObjectInitializer& ObjectInitializer);

	// Says whether we should run gesture detection 中文对照：指示是否运行手势检测。
	// 检测手势开关：控制逐帧更新中是否对有效手部数据执行手势识别。
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "VRGestures")
		bool bDetectGestures;

	// 设置手势检测：更新是否执行手势识别的开关。
	UFUNCTION(BlueprintCallable, Category = "VRGestures")
		void SetDetectGestures(bool bNewDetectGestures)
	{
		// 状态更新：保存调用方传入的手势检测开关。
		bDetectGestures = bNewDetectGestures;
	}

	// 新手势检测事件：向蓝图广播新识别出的手势信息。
	UPROPERTY(BlueprintAssignable, Category = "VRGestures")
		FOpenXRGestureDetected OnNewGestureDetected;

	// 手势结束事件：向蓝图广播上一手势结束的信息。
	UPROPERTY(BlueprintAssignable, Category = "VRGestures")
		FOpenXRGestureEnded OnGestureEnded;

	// Known sequences 中文对照：已知序列。
	// 手势数据库：提供保存和检测手势时使用的已知手势集合。
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "VRGestures")
		UOpenXRGestureDatabase *GesturesDB;
	 
	// 保存当前姿势：将指定手的五个指尖相对位置记录到手势数据库。
	UFUNCTION(BlueprintCallable, Category = "VRGestures")
		bool SaveCurrentPose(FName RecordingName, EVRSkeletalHandIndex HandToSave = EVRSkeletalHandIndex::EActionHandIndex_Right);

	// 蓝图检测当前姿势：将输入骨骼姿势与数据库匹配并输出命中的手势。
	UFUNCTION(BlueprintCallable, Category = "VRGestures", meta = (DisplayName = "DetectCurrentPose"))
		bool K2_DetectCurrentPose(UPARAM(ref) FBPOpenXRActionSkeletalData& SkeletalAction, FOpenXRGesture & GestureOut);

	// This version throws events 中文对照：此版本会触发事件。
	// 检测当前姿势：匹配手势并维护上一手势状态及开始、结束事件。
	bool DetectCurrentPose(FBPOpenXRActionSkeletalData& SkeletalAction);

	// Need this as I can't think of another way for an actor component to make sure it isn't on the server 中文对照：需要此检查，因为没有想到其他方式让 Actor Component 确认自身不在服务器上。
	// 是否本地控制：依据所属场景对象的本地网络所有权判断是否由本机驱动。
	inline bool IsLocallyControlled() const
	{
//#if ENGINE_MAJOR_VERSION > 4 || (ENGINE_MAJOR_VERSION == 4 && ENGINE_MINOR_VERSION >= 22)
		// 所有权判断：读取组件所属场景对象并返回其本地网络所有权状态。
		const AActor* MyOwner = GetOwner();
		return MyOwner->HasLocalNetOwner();
//#else
		// I like epics new authority check more than mine 中文对照：相比自定义检查，更倾向于 Epic 的新权限检查。
	/*	const AActor* MyOwner = GetOwner();
		const APawn* MyPawn = Cast<APawn>(MyOwner);

		return MyPawn ? MyPawn->IsLocallyControlled() : (MyOwner && MyOwner->GetLocalRole() == ENetRole::ROLE_Authority);*/
//#endif
	}

	// Using tick and not timers because skeletal components tick anyway, kind of a waste to make another tick by adding a timer over that 中文对照：使用 Tick 而非定时器，因为骨骼组件本来就会 Tick，再添加定时器会产生额外开销。
	// 组件逐帧更新：处理本地手部采集与发送，或远端复制骨骼的平滑更新。
	void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction *ThisTickFunction) override;


	//virtual void OnUnregister() override;
	// 开始运行：执行组件进入游戏时的父类初始化流程。
	virtual void BeginPlay() override;

	// 调试模拟姿势开关：控制手部姿势采集是否使用调试模拟数据。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SkeletalData|Actions")
		bool bGetMockUpPoseForDebugging;

	// 手部骨骼动作集合：保存各目标手当前采集或复制得到的骨骼动作数据。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SkeletalData|Actions")
		TArray<FBPOpenXRActionSkeletalData> HandSkeletalActions;

	// 左手复制数据：保存由服务器复制并通过通知函数应用的左手骨骼数据。
	UPROPERTY(Replicated, Transient, ReplicatedUsing = OnRep_SkeletalTransformLeft)
		FBPXRSkeletalRepContainer LeftHandRep;

	// 右手复制数据：保存由服务器复制并通过通知函数应用的右手骨骼数据。
	UPROPERTY(Replicated, Transient, ReplicatedUsing = OnRep_SkeletalTransformRight)
		FBPXRSkeletalRepContainer RightHandRep;

	// 发送骨骼变换到服务器：提交指定手的压缩骨骼复制容器。
	UFUNCTION(Unreliable, Server, WithValidation)
		void Server_SendSkeletalTransforms(const FBPXRSkeletalRepContainer& SkeletalInfo);

	// 左手位置插值标记：记录左手位置是否处于插值状态。
	bool bLerpingPositionLeft;
	// 右手位置插值标记：记录右手位置是否处于插值状态。
	bool bLerpingPositionRight;

	// 变换插值管理器：缓存相邻复制帧并平滑更新手部骨骼变换。
	struct FTransformLerpManager
	{
		// 已接收首次复制标记：区分初始快照与后续可插值更新。
		bool bReplicatedOnce;
		// 插值进行标记：指示当前是否正在平滑到新骨骼快照。
		bool bLerping;
		// 更新累计时间：累计当前线性插值周期已经过的时间。
		float UpdateCount;
		// 更新间隔：保存由网络更新频率换算出的单次插值周期。
		float UpdateRate;
		// 旧骨骼变换：保存当前插值的起始骨骼快照。
		TArray<FTransform> OldTransforms;
		// 新骨骼变换：保存当前插值的目标骨骼快照。
		TArray<FTransform> NewTransforms;

		// 变换插值管理器构造：初始化复制、插值和计时状态。
		FTransformLerpManager();
		// 拷贝新数据前处理：在线性平滑模式下保存当前骨骼快照作为插值起点。
		void PreCopyNewData(FBPOpenXRActionSkeletalData& ActionInfo, int NetUpdateRate, bool bExponentialSmoothing);
		// 新数据通知：记录目标快照并启动后续平滑更新。
		void NotifyNewData(FBPOpenXRActionSkeletalData& ActionInfo, int NetUpdateRate, bool bExponentialSmoothing);

		// 混合单根骨骼：在旧快照与新快照之间混合指定骨骼变换。
		FORCEINLINE void BlendBone(uint8 BoneToBlend, FBPOpenXRActionSkeletalData& ActionInfo, float& LerpVal, bool bExponentialSmoothing)
		{
			// 骨骼混合：用当前插值系数更新指定骨骼的输出变换。
			ActionInfo.SkeletalTransforms[BoneToBlend].Blend(OldTransforms[BoneToBlend], NewTransforms[BoneToBlend], LerpVal);

			if (bExponentialSmoothing)
			{
				// Saving base back out for exponential 中文对照：保存新的基准值供指数平滑继续使用。
				OldTransforms[BoneToBlend] = ActionInfo.SkeletalTransforms[BoneToBlend];
			}
		}

		// 更新插值管理器：依据平滑模式和时间推进所有需要复制的骨骼变换。
		void UpdateManager(float DeltaTime, FBPOpenXRActionSkeletalData& ActionInfo, UOpenXRHandPoseComponent * ParentComp);

	}; 
	
	// 左手复制管理器：负责左手网络骨骼快照的平滑过渡。
	FTransformLerpManager LeftHandRepManager;
	// 右手复制管理器：负责右手网络骨骼快照的平滑过渡。
	FTransformLerpManager RightHandRepManager;

	// 左手骨骼复制通知：将新左手复制数据写入动作并启动可选平滑。
	UFUNCTION()
	virtual void OnRep_SkeletalTransformLeft()
	{
		// 目标查找：在动作集合中寻找与左手复制容器相同的目标手。
		for (int i = 0; i < HandSkeletalActions.Num(); i++)
		{
			if (HandSkeletalActions[i].TargetHand == LeftHandRep.TargetHand)
			{
				// 平滑准备：在覆盖动作数据前缓存当前骨骼快照。
				if (bSmoothReplicatedSkeletalData)
				{
					LeftHandRepManager.PreCopyNewData(HandSkeletalActions[i], ReplicationRateForSkeletalAnimations, bUseExponentialSmoothing);
				}

				// 数据应用：将压缩复制数据还原到匹配的左手动作。
				FBPXRSkeletalRepContainer::CopyReplicatedTo(LeftHandRep, HandSkeletalActions[i]);
				
				// 平滑启动：以新快照作为目标初始化后续插值。
				if (bSmoothReplicatedSkeletalData)
				{
					LeftHandRepManager.NotifyNewData(HandSkeletalActions[i], ReplicationRateForSkeletalAnimations, bUseExponentialSmoothing);
				}

				break;
			}
		}
	}

	// 右手骨骼复制通知：将新右手复制数据写入动作并启动可选平滑。
	UFUNCTION()
	virtual void OnRep_SkeletalTransformRight()
	{
		// 目标查找：在动作集合中寻找与右手复制容器相同的目标手。
		for (int i = 0; i < HandSkeletalActions.Num(); i++)
		{
			if (HandSkeletalActions[i].TargetHand == RightHandRep.TargetHand)
			{
				// 平滑准备：在覆盖动作数据前缓存当前骨骼快照。
				if (bSmoothReplicatedSkeletalData)
				{
					RightHandRepManager.PreCopyNewData(HandSkeletalActions[i], ReplicationRateForSkeletalAnimations, bUseExponentialSmoothing);
				}

				// 数据应用：将压缩复制数据还原到匹配的右手动作。
				FBPXRSkeletalRepContainer::CopyReplicatedTo(RightHandRep, HandSkeletalActions[i]);
				
				// 平滑启动：以新快照作为目标初始化后续插值。
				if (bSmoothReplicatedSkeletalData)
				{
					RightHandRepManager.NotifyNewData(HandSkeletalActions[i], ReplicationRateForSkeletalAnimations, bUseExponentialSmoothing);
				}
				break;
			}
		}
	}

	// If we should replicate the skeletal transform data 中文对照：是否复制骨骼变换数据。
	// 复制骨骼数据开关：控制手部骨骼变换是否通过网络同步。
	UPROPERTY(EditAnywhere, Category = SkeletalData)
		bool bReplicateSkeletalData;

	// If true we will lerp between updates of the skeletal mesh transforms and smooth the result 中文对照：启用后会在骨骼网格变换更新之间插值以平滑结果。
	// 平滑复制骨骼开关：控制远端骨骼快照之间是否进行插值。
	UPROPERTY(EditAnywhere, Category = SkeletalData)
		bool bSmoothReplicatedSkeletalData;

	// If true then we will use exponential smoothing with buffered correction 中文对照：启用后使用带缓冲修正的指数平滑。
	// 指数平滑开关：控制骨骼复制使用指数平滑还是按更新周期线性插值。
	UPROPERTY(EditAnywhere, Category = "SkeletalData", meta = (editcondition = "bSmoothReplicatedSkeletalData"))
		bool bUseExponentialSmoothing = false;

	// Timestep of smoothing translation 中文对照：平滑平移的时间步长。
	// 插值速度：控制指数平滑模式下每帧向目标骨骼变换收敛的速度。
	UPROPERTY(EditAnywhere, Category = "SkeletalData", meta = (editcondition = "bUseExponentialSmoothing"))
		float InterpolationSpeed = 25.0f;
	
	// 骨骼动画复制频率：指定每秒生成并发送骨骼网络快照的次数。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = SkeletalData)
		float ReplicationRateForSkeletalAnimations;

	// Used in Tick() to accumulate before sending updates, didn't want to use a timer in this case, also used for remotes to lerp position 中文对照：在 Tick 中累计到发送更新的时机，以避免使用定时器，也用于远端位置插值。
	// 骨骼网络更新累计时间：累计本地骨骼快照距离下次发送的时间。
	float SkeletalNetUpdateCount;
	// Used in Tick() to accumulate before sending updates, didn't want to use a timer in this case, also used for remotes to lerp position 中文对照：在 Tick 中累计到发送更新的时机，以避免使用定时器，也用于远端位置插值。
	// 骨骼更新累计时间：保存骨骼更新流程使用的累计时间。
	float SkeletalUpdateCount;
};	

// 动画实例代理：在动画更新前从手部姿势组件复制骨骼动作数据。
USTRUCT()
struct OPENXREXPANSIONPLUGIN_API FOpenXRAnimInstanceProxy : public FAnimInstanceProxy
{
public:
	GENERATED_BODY()

		// 动画实例代理默认构造：创建未绑定动画实例的代理。
		FOpenXRAnimInstanceProxy() {}
		// 动画实例代理构造：使用指定动画实例初始化父级代理。
		FOpenXRAnimInstanceProxy(UAnimInstance* InAnimInstance);

		/** Called before update so we can copy any data we need 中文对照：在更新前调用，以便复制所需数据。 */
		// 更新前处理：从所属手部姿势组件同步最新骨骼动作快照。
		virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;

public:

	// 目标手：标识动画代理当前处理的手部类型。
	EVRSkeletalHandIndex TargetHand;
	// 手部骨骼动作数据：保存供动画线程读取的手部动作副本。
	TArray<FBPOpenXRActionSkeletalData> HandSkeletalActionData;

};

// 动画实例：连接手部姿势组件并向动画代理提供骨骼动作数据。
UCLASS(transient, Blueprintable, hideCategories = AnimInstance, BlueprintType)
class OPENXREXPANSIONPLUGIN_API UOpenXRAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:

	// 所属姿势组件：引用为当前动画实例提供手部骨骼数据的组件。
	UPROPERTY(transient)
		UOpenXRHandPoseComponent * OwningPoseComp;

	// 动画实例代理：保存该动画实例对应的代理对象。
	FOpenXRAnimInstanceProxy AnimInstanceProxy;

	// 创建动画实例代理：为当前动画实例分配手部姿势专用代理。
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override
	{
		// 代理创建：使用当前动画实例构造并返回新的代理对象。
		return new FOpenXRAnimInstanceProxy(this);
		//return &AnimInstanceProxy;
	}

	// 动画实例开始运行：查找并缓存为当前手部网格提供数据的姿势组件。
	virtual void NativeBeginPlay() override;

	//virtual void NativeInitializeAnimation() override;

	// 初始化自定义骨骼映射：根据当前骨架缓存映射骨骼及其父骨骼索引。
	UFUNCTION(BlueprintCallable, Category = "BoneMappings")
	void InitializeCustomBoneMapping(UPARAM(ref) FBPOpenXRSkeletalMappingData & SkeletalMappingData);


};
