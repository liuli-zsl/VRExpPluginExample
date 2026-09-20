// Fill out your copyright notice in the Description page of Project Settings. 中文对照：请在项目设置的描述页面填写版权声明。

#pragma once

#include "CoreMinimal.h"
#include "GripMotionControllerComponent.h"
//#include "Engine/Engine.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/ActorChannel.h"
#include "OptionalRepSkeletalMeshActor.generated.h"

// 非复制球形组件：提供可独立控制移动复制的临时球形组件实现。
// Temp comp to avoid some engine issues, exists only until a bug fix happens 中文对照：用于规避部分引擎问题的临时组件，仅保留到相关错误修复为止。
UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent, ChildCanTick), ClassGroup = (VRExpansionPlugin))
class VREXPANSIONPLUGIN_API UNoRepSphereComponent : public USphereComponent
{
	GENERATED_BODY()

public:
	// 非复制球形组件构造函数：初始化组件并接收对象初始化器。
	UNoRepSphereComponent(const FObjectInitializer& ObjectInitializer);

protected:
	// 复制移动标记：控制组件相对变换是否参与网络复制。
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "Component Replication")
		bool bReplicateMovement;
public:
	// 获取复制移动状态：返回组件当前是否复制移动。
	bool GetReplicateMovement() { return bReplicateMovement; }
	// 设置复制移动状态：更新组件是否复制移动并同步推送模型脏标记。
	void SetReplicateMovement(bool bNewReplicateMovement);

	// 复制前处理：在组件属性复制前执行父类准备逻辑。
	virtual void PreReplication(IRepChangedPropertyTracker& ChangedPropertyTracker) override;
};

// 骨骼网格物理结束 Tick 函数：在物理阶段结束时驱动反向缩放骨骼网格组件完成同步。
/**
* A component specifically for being able to turn off movement replication in the component at will 中文对照：专门用于按需关闭组件移动复制的组件。
* Has the upside of also being a blueprintable base since UE4 doesn't allow that with std ones 中文对照：同时可作为蓝图基类，因为 UE4 的标准组件不允许这样使用。
*/

USTRUCT()
struct FSkeletalMeshComponentEndPhysicsTickFunctionVR : public FTickFunction
{
	GENERATED_USTRUCT_BODY()

		// 目标 VR 组件：保存结束物理 Tick 要驱动的骨骼网格组件。
		UInversePhysicsSkeletalMeshComponent* TargetVR;

	// 执行 Tick：在结束物理 Tick 中调用目标组件的物理结束处理。
	virtual void ExecuteTick(float DeltaTime, enum ELevelTick TickType, ENamedThreads::Type CurrentThread, const FGraphEventRef& MyCompletionGraphEvent) override;

	// 诊断消息：返回 Tick 目标组件的诊断名称。
	virtual FString DiagnosticMessage() override;

	// 诊断上下文：返回该 Tick 函数使用的诊断上下文名称。
	virtual FName DiagnosticContext(bool bDetailed) override;

};
// Tick 函数结构体特征：声明物理结束 Tick 函数结构体不可复制。
template<>
struct TStructOpsTypeTraits<FSkeletalMeshComponentEndPhysicsTickFunctionVR> : public TStructOpsTypeTraitsBase2<FSkeletalMeshComponentEndPhysicsTickFunctionVR>
{
	enum
	{
		// 允许复制标记：禁止复制该 Tick 函数结构体。
		WithCopy = false
	};
};

// 反向缩放物理骨骼网格组件：修正负缩放骨骼网格的物理混合并允许控制移动复制。
// A base skeletal mesh component that has been added to temp correct an engine bug with inversed scale and physics 中文对照：为临时修正反向缩放与物理相关引擎错误而添加的基础骨骼网格组件。
UCLASS(Blueprintable, meta = (ChildCanTick, BlueprintSpawnableComponent), ClassGroup = (VRExpansionPlugin))
class VREXPANSIONPLUGIN_API UInversePhysicsSkeletalMeshComponent : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	// 反向缩放物理骨骼网格组件构造函数：初始化复制和结束物理 Tick 的默认状态。
	UInversePhysicsSkeletalMeshComponent(const FObjectInitializer& ObjectInitializer);

protected:
	// 复制移动标记：控制组件相对变换是否参与网络复制。
	// Overrides the default of : true and allows for controlling it like in an actor, should be default of off normally with grippable components 中文对照：覆盖默认的 true，使其可像 Actor 一样控制；对于可抓取组件通常应默认关闭。
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "Component Replication")
		bool bReplicateMovement;
public:
	// 获取复制移动状态：返回组件当前是否复制移动。
	bool GetReplicateMovement() { return bReplicateMovement; }
	// 设置复制移动状态：更新组件是否复制移动并同步推送模型脏标记。
	void SetReplicateMovement(bool bNewReplicateMovement);


	// This is all overrides to fix the skeletal mesh inverse simulation bug 中文对照：以下覆盖实现全部用于修复骨骼网格反向缩放模拟错误。
	// WILL BE REMOVED LATER when the engine is fixed 中文对照：引擎修复后将移除这些实现。
	// 物理结束 Tick 函数：保存组件专用的结束物理 Tick 配置和目标。
	FSkeletalMeshComponentEndPhysicsTickFunctionVR EndPhysicsTickFunctionVR;
	friend struct FSkeletalMeshComponentEndPhysicsTickFunctionVR;
	// 结束物理 Tick 处理：同步刚体、混合物理骨骼并完成骨骼变换。
	void EndPhysicsTickComponentVR(FSkeletalMeshComponentEndPhysicsTickFunctionVR& ThisTickFunction);
	// 内部物理混合：在满足物理条件时将刚体结果混合进骨骼姿势。
	void BlendInPhysicsInternalVR(FTickFunction& ThisTickFunction);
	// 完成动画更新：提交骨骼变换并刷新子组件、重叠、包围盒和渲染数据。
	void FinalizeAnimationUpdateVR();

	// Weld Fix until epic fixes it #TODO: check back in on this and remove and the asset include when epic fixes it 中文对照：焊接修复将在 Epic 修复后移除，同时应移除相关资源包含。
	// 获取焊接刚体：收集当前组件及附加子组件中的焊接刚体与标签。
	virtual void GetWeldedBodies(TArray<FBodyInstance*>& OutWeldedBodies, TArray<FName>& OutLabels, bool bIncludingAutoWeld) override;
	// 获取刚体实例：按骨骼名称查找刚体，并可返回组件主体的焊接父实例。
	virtual FBodyInstance* GetBodyInstance(FName BoneName = NAME_None, bool bGetWelded = true, int32 Index = INDEX_NONE) const override;

	// 计算包围范围：以绝对缩放计算骨骼网格包围范围以规避反向缩放问题。
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override
	{
		// Get rid of inverse issues 中文对照：消除反向缩放问题。
		// 缩放修正：复制局部到世界变换，并把缩放转换为绝对值。
		FTransform newLocalToWorld = LocalToWorld;
		newLocalToWorld.SetScale3D(newLocalToWorld.GetScale3D().GetAbs());

		// 包围范围计算：使用修正后的变换调用父类实现。
		return Super::CalcBounds(newLocalToWorld);
	}

	// 获取局部包围范围：返回组件缓存的局部包围范围。
	UFUNCTION(BlueprintPure, Category = "VRExpansionFunctions")
	FBoxSphereBounds GetLocalBounds() const
	{
		return this->GetCachedLocalBounds();
	}

	// 执行物理骨骼混合：将模拟刚体变换混合到骨骼局部与组件空间姿势中。
	void PerformBlendPhysicsBonesVR(const TArray<FBoneIndexType>& InRequiredBones, TArray<FTransform>& InOutComponentSpaceTransforms, TArray<FTransform>& InOutBoneSpaceTransforms);
	// 注册结束物理 Tick：按需要注册或注销组件专用的结束物理 Tick。
	virtual void RegisterEndPhysicsTick(bool bRegister) override;
	// 组件 Tick：更新结束物理与布料 Tick 状态并派发动画事件。
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	// END INVERSED MESH FIX 中文对照：反向缩放网格修复结束。

	// 复制前处理：根据移动复制开关动态启用组件相对变换复制。
	virtual void PreReplication(IRepChangedPropertyTracker & ChangedPropertyTracker) override;

};

// 可选复制可抓取骨骼网格 Actor：允许忽略附加或物理复制并使用反向缩放修复组件。
/**
*
*  A class specifically for turning off default physics replication with a skeletal mesh and fixing an 中文对照：该类专门用于关闭骨骼网格的默认物理复制，并修复相关问题。
*  engine bug with inversed scale on skeletal meshes. Generally used for the physical hand setup. 中文对照：具体修复骨骼网格反向缩放的引擎错误，通常用于物理手部配置。
*/
UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent, ChildCanTick), ClassGroup = (VRExpansionPlugin))
class VREXPANSIONPLUGIN_API AOptionalRepGrippableSkeletalMeshActor : public ASkeletalMeshActor
{
	GENERATED_BODY()

public:
	// 可选复制可抓取骨骼网格 Actor 构造函数：使用反向缩放修复组件并初始化复制忽略选项。
	AOptionalRepGrippableSkeletalMeshActor(const FObjectInitializer& ObjectInitializer);

	// 忽略附加复制：控制是否将 Actor 的附加关系限制为仅初始复制。
	// Skips the attachment replication 中文对照：跳过附加复制。
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "Replication")
		bool bIgnoreAttachmentReplication;

	// 忽略物理复制：控制是否跳过移动复制回调和网络物理状态接收。
	// Skips the physics replication 中文对照：跳过物理复制。
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "Replication")
		bool bIgnorePhysicsReplication;

	// Fix bugs with replication and bReplicateMovement 中文对照：修复复制与移动复制标记相关的错误。
	// 移动复制回调：按物理复制忽略选项决定是否执行父类移动复制处理。
	virtual void OnRep_ReplicateMovement() override;
	// 接收网络物理状态：按物理复制忽略选项决定是否执行父类物理状态接收。
	virtual void PostNetReceivePhysicState() override;
};