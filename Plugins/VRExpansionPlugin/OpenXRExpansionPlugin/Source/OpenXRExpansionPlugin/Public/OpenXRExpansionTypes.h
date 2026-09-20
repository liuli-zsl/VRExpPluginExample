// Fill out your copyright notice in the Description page of Project Settings. 中文对照：请在项目设置的描述页面填写版权声明。

#pragma once
#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Animation/BoneReference.h"
#include "UObject/Object.h"
#include "Engine/EngineTypes.h"

#include "OpenXRExpansionTypes.generated.h"

// 蓝图结果分支：表示蓝图函数执行成功或失败的结果分支。
// This makes a lot of the blueprint functions cleaner 中文对照：这会让许多蓝图函数更加简洁。
UENUM()
enum class EBPXRResultSwitch : uint8
{
	// 成功分支：表示操作执行成功。
	// On Success 中文对照：成功时。
	OnSucceeded,
	// 失败分支：表示操作执行失败。
	// On Failure 中文对照：失败时。
	OnFailed
};

// VR 骨骼手索引：标识骨骼手数据所属的左手或右手。
UENUM(BlueprintType)
enum class EVRSkeletalHandIndex : uint8
{
	// 左手动作索引：标识左手的骨骼动作数据。
	EActionHandIndex_Left = 0,
	// 右手动作索引：标识右手的骨骼动作数据。
	EActionHandIndex_Right
};

// XR 手部关节类型：定义 OpenXR 手部骨架中各关节的固定索引。
UENUM(BlueprintType)
enum class EXRHandJointType : uint8
{
	// 手掌关节：标识手掌中心关节。
	OXR_HAND_JOINT_PALM_EXT = 0,
	// 手腕关节：标识手腕关节。
	OXR_HAND_JOINT_WRIST_EXT = 1,
	// 拇指掌骨关节：标识拇指掌骨关节。
	OXR_HAND_JOINT_THUMB_METACARPAL_EXT = 2,
	// 拇指近端关节：标识拇指近端关节。
	OXR_HAND_JOINT_THUMB_PROXIMAL_EXT = 3,
	// 拇指远端关节：标识拇指远端关节。
	OXR_HAND_JOINT_THUMB_DISTAL_EXT = 4,
	// 拇指指尖关节：标识拇指末端关节。
	OXR_HAND_JOINT_THUMB_TIP_EXT = 5,
	// 食指掌骨关节：标识食指掌骨关节。
	OXR_HAND_JOINT_INDEX_METACARPAL_EXT = 6,
	// 食指近端关节：标识食指近端关节。
	OXR_HAND_JOINT_INDEX_PROXIMAL_EXT = 7,
	// 食指中间关节：标识食指中间关节。
	OXR_HAND_JOINT_INDEX_INTERMEDIATE_EXT = 8,
	// 食指远端关节：标识食指远端关节。
	OXR_HAND_JOINT_INDEX_DISTAL_EXT = 9,
	// 食指指尖关节：标识食指末端关节。
	OXR_HAND_JOINT_INDEX_TIP_EXT = 10,
	// 中指掌骨关节：标识中指掌骨关节。
	OXR_HAND_JOINT_MIDDLE_METACARPAL_EXT = 11,
	// 中指近端关节：标识中指近端关节。
	OXR_HAND_JOINT_MIDDLE_PROXIMAL_EXT = 12,
	// 中指中间关节：标识中指中间关节。
	OXR_HAND_JOINT_MIDDLE_INTERMEDIATE_EXT = 13,
	// 中指远端关节：标识中指远端关节。
	OXR_HAND_JOINT_MIDDLE_DISTAL_EXT = 14,
	// 中指指尖关节：标识中指末端关节。
	OXR_HAND_JOINT_MIDDLE_TIP_EXT = 15,
	// 无名指掌骨关节：标识无名指掌骨关节。
	OXR_HAND_JOINT_RING_METACARPAL_EXT = 16,
	// 无名指近端关节：标识无名指近端关节。
	OXR_HAND_JOINT_RING_PROXIMAL_EXT = 17,
	// 无名指中间关节：标识无名指中间关节。
	OXR_HAND_JOINT_RING_INTERMEDIATE_EXT = 18,
	// 无名指远端关节：标识无名指远端关节。
	OXR_HAND_JOINT_RING_DISTAL_EXT = 19,
	// 无名指指尖关节：标识无名指末端关节。
	OXR_HAND_JOINT_RING_TIP_EXT = 20,
	// 小指掌骨关节：标识小指掌骨关节。
	OXR_HAND_JOINT_LITTLE_METACARPAL_EXT = 21,
	// 小指近端关节：标识小指近端关节。
	OXR_HAND_JOINT_LITTLE_PROXIMAL_EXT = 22,
	// 小指中间关节：标识小指中间关节。
	OXR_HAND_JOINT_LITTLE_INTERMEDIATE_EXT = 23,
	// 小指远端关节：标识小指远端关节。
	OXR_HAND_JOINT_LITTLE_DISTAL_EXT = 24,
	// 小指指尖关节：标识小指末端关节。
	OXR_HAND_JOINT_LITTLE_TIP_EXT = 25,
	// 最大枚举值：作为手部关节枚举的上限占位值。
	OXR_HAND_JOINT_MAX_ENUM_EXT = 0xFF
};

// VR OpenXR 骨架类型：指定内置手部骨架命名方案或自定义映射方案。
UENUM(BlueprintType)
enum class EVROpenXRSkeletonType : uint8
{
	// UE4 默认右手骨架：选择 UE4 默认右手骨骼命名方案。
	// UE4 Skeletal Right hand 中文对照：UE4 骨骼右手。
	OXR_SkeletonType_UE4Default_Right,
	// UE4 默认左手骨架：选择 UE4 默认左手骨骼命名方案。
	// UE4 Skeletal Left hand 中文对照：UE4 骨骼左手。
	OXR_SkeletonType_UE4Default_Left,

	// OpenVR 默认右手骨架：选择 OpenVR 默认右手骨骼命名方案。
	// OpenVR Skeletal Right hand 中文对照：OpenVR 骨骼右手。
	OXR_SkeletonType_OpenVRDefault_Right,

	// OpenVR 默认左手骨架：选择 OpenVR 默认左手骨骼命名方案。
	// OpenVR Skeletal Left hand 中文对照：OpenVR 骨骼左手。
	OXR_SkeletonType_OpenVRDefault_Left,

	// UE5 默认右手骨架：选择 UE5 默认右手骨骼命名方案。
	// UE5 Skeletal Right hand 中文对照：UE5 骨骼右手。
	OXR_SkeletonType_UE5Default_Right,
	// UE5 默认左手骨架：选择 UE5 默认左手骨骼命名方案。
	// UE5 Skeletal Left hand 中文对照：UE5 骨骼左手。
	OXR_SkeletonType_UE5Default_Left,

	// OpenXR 默认右手骨架：选择 OpenXR 默认右手骨骼命名方案。
	// OpenXR Skeletal Right hand 中文对照：OpenXR 骨骼右手。
	OXR_SkeletonType_OpenXRDefault_Right,
	// OpenXR 默认左手骨架：选择 OpenXR 默认左手骨骼命名方案。
	// OpenXR Skeletal Left hand 中文对照：OpenXR 骨骼左手。
	OXR_SkeletonType_OpenXRDefault_Left,

	// 自定义骨架：使用调用方提供的骨骼映射。
	OXR_SkeletonType_Custom
};



// OpenXR 动作骨骼数据：保存单只手的跟踪骨骼、手指弯曲度及运行状态。
USTRUCT(BlueprintType, Category = "VRExpansionFunctions|OpenXR|HandSkeleton")
struct OPENXREXPANSIONPLUGIN_API FBPOpenXRActionSkeletalData
{
	GENERATED_BODY()
public:

	// 目标手：指定该骨骼数据对应的左手或右手。
	UPROPERTY(EditAnywhere, NotReplicated, BlueprintReadWrite, Category = Default)
		EVRSkeletalHandIndex TargetHand;

	// 世界缩放覆盖值：非零时替代引擎当前世界缩放并应用到跟踪数据。
	// A world scale override that will replace the engines current value and force into the tracked data if non zero 中文对照：非零时，该世界缩放覆盖值会替代引擎当前值并强制写入跟踪数据。
	UPROPERTY(EditAnywhere, NotReplicated, BlueprintReadWrite, Category = Default)
		float WorldScaleOverride;

	// 允许网格形变：控制骨骼数据是否允许驱动网格形变。
	UPROPERTY(EditAnywhere, NotReplicated, BlueprintReadWrite, Category = Default)
		bool bAllowDeformingMesh;

	// 左右镜像：控制是否镜像骨骼以便将单侧手部网格用于另一只手。
	// If true then the bones will be mirrored from left/right, to allow you to swap a hand mesh to the other hand 中文对照：为真时在左右手之间镜像骨骼，以便将一侧手部网格换用到另一侧。
	UPROPERTY(EditAnywhere, NotReplicated, BlueprintReadWrite, Category = Default)
		bool bMirrorLeftRight;

	// 手指弯曲度：保存各手指的近似弯曲值。
	// List of aproximated curls for each finger 中文对照：各手指近似弯曲值的列表。
	UPROPERTY(BlueprintReadOnly, NotReplicated, Transient, Category = Default)
		TArray<float> FingerCurls;

	// 骨骼变换：保存当前手部各骨骼的跟踪变换。
	UPROPERTY(BlueprintReadOnly, NotReplicated, Transient, Category = Default)
		TArray<FTransform> SkeletalTransforms;

	// UE4 手部复制节省：控制是否按缺少掌骨的旧 UE4 骨架省略掌骨复制数据。
	// If true we will assume that the target skeleton does not have the metacarpal bones and we will not replicate them 中文对照：为真时假定目标骨架没有掌骨，因此不复制这些骨骼。
	// Only really used for the old UE4 skeleton 中文对照：主要仅用于旧版 UE4 骨架。
	UPROPERTY(EditAnywhere, NotReplicated, BlueprintReadWrite, Category = Default)
		bool bEnableUE4HandRepSavings;

	//UPROPERTY(BlueprintReadOnly, NotReplicated, Transient, Category = Default)
		//TArray<FTransform> OldSkeletalTransforms;

	// 附加变换：保存将手指骨骼旋回 X 正方向所需的校正变换。
	// The rotation required to rotate the finger bones back to X+ 中文对照：将手指骨骼旋转回 X 正方向所需的旋转。
	// The animation node attempts to auto calculate it, if you have a non standard hand you may need to fill 中文对照：动画节点会尝试自动计算；如果使用非标准手部骨架，可能需要手动填写。
	// This in by yourself 中文对照：需要自行填写此值。
	UPROPERTY(EditAnywhere, NotReplicated, BlueprintReadWrite, Category = Default)
		FTransform AdditionTransform;

	// 有效数据标记：记录当前容器是否包含有效的手部跟踪数据。
	UPROPERTY(NotReplicated, BlueprintReadOnly, Category = Default)
		bool bHasValidData;

	// 上一个手势名称：保存最近一次检测到的手势名称。
	FName LastHandGesture;
	// 上一个手势索引：保存最近一次检测到的手势在手势集合中的索引。
	int32 LastHandGestureIndex;

	// OpenXR 动作骨骼数据构造函数：建立右手骨骼数据容器的默认状态。
	FBPOpenXRActionSkeletalData()
	{
		//bGetTransformsInParentSpace = false;
		// 默认状态：初始化校正变换、缩放选项、目标手、有效性和手势记录。
		AdditionTransform = FTransform::Identity;// FTransform(FRotator(180.f, 0.f, -90.f), FVector::ZeroVector, FVector(1.f));//FTransform(FRotator(0.f, 90.f, 90.f), FVector::ZeroVector, FVector(1.f));
		WorldScaleOverride = 0.0f;
		bAllowDeformingMesh = true;
		bMirrorLeftRight = false;
		bEnableUE4HandRepSavings = false;
		TargetHand = EVRSkeletalHandIndex::EActionHandIndex_Right;
		bHasValidData = false;
		LastHandGestureIndex = INDEX_NONE;
		LastHandGesture = NAME_None;
	}
};

// OpenXR 骨骼配对：关联 OpenXR 手部关节与目标骨架中的骨骼。
USTRUCT(BlueprintType, Category = "VRExpansionFunctions|SteamVR|HandSkeleton")
struct OPENXREXPANSIONPLUGIN_API FBPOpenXRSkeletalPair
{
	GENERATED_BODY()
public:

	// OpenXR 骨骼：指定作为映射源的 OpenXR 手部关节。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Default")
		EXRHandJointType OpenXRBone;

	// 目标骨骼：指定目标骨架中接收映射的骨骼名称。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Default")
		FName BoneToTarget;

	// 待构建骨骼引用：缓存目标骨骼的动画骨骼引用。
	FBoneReference ReferenceToConstruct;
	// 父级骨骼引用：缓存目标骨骼父级在紧凑姿势中的索引。
	FCompactPoseBoneIndex ParentReference;
	// 重定向旋转：保存源关节到目标骨骼之间的旋转校正。
	FQuat RetargetRot;

	// OpenXR 骨骼配对默认构造函数：创建以手腕为源且尚未指定目标的映射项。
	FBPOpenXRSkeletalPair() :
		ParentReference(INDEX_NONE)
	{
		// 默认映射：初始化源关节、目标名称和旋转校正。
		OpenXRBone = EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT;
		BoneToTarget = NAME_None;
		RetargetRot = FQuat::Identity;
	}

	// OpenXR 骨骼配对参数构造函数：根据源关节和目标骨骼名称建立映射项。
	FBPOpenXRSkeletalPair(EXRHandJointType Bone, FString TargetBone) :
		ParentReference(INDEX_NONE)
	{
		// 映射初始化：记录源关节与目标骨骼，并同步待构建引用和旋转校正。
		OpenXRBone = Bone;
		BoneToTarget = FName(*TargetBone);
		ReferenceToConstruct.BoneName = BoneToTarget;
		RetargetRot = FQuat::Identity;
	}

	// 整数相等运算符：比较目标骨骼缓存的紧凑姿势索引是否等于给定索引。
	FORCEINLINE bool operator==(const int32& Other) const
	{
		return ReferenceToConstruct.CachedCompactPoseIndex.GetInt() == Other;
		//return ReferenceToConstruct.BoneIndex == Other;
	}
};

// OpenXR 骨骼映射数据：保存骨架类型、骨骼配对及其反向索引和初始化状态。
USTRUCT(BlueprintType, Category = "VRExpansionFunctions|SteamVR|HandSkeleton")
struct OPENXREXPANSIONPLUGIN_API FBPOpenXRSkeletalMappingData
{
	GENERATED_BODY()
public:

	// 骨骼配对集合：保存 OpenXR 关节到目标骨骼的映射项。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Default")
		TArray<FBPOpenXRSkeletalPair> BonePairs;

	// 反向骨骼配对映射：按 OpenXR 关节索引保存其对应的骨骼配对索引。
	TArray<int32> ReverseBonePairMap;

	// 合并 UE4 缺失骨骼：控制是否将 OpenVR 骨架缺少的骨骼变换合并到 UE4 骨架。
	// Merge the transforms of bones that are missing from the OpenVR skeleton to the UE4 one. 中文对照：将 OpenVR 骨架中缺失骨骼的变换合并到 UE4 骨架。
	// This should be always enabled for UE4 skeletons generally. 中文对照：通常应对 UE4 骨架始终启用此选项。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Default")
		bool bMergeMissingBonesUE4;

	// 目标手：指定要获取的手部数据，使用内置骨骼映射时由映射构建过程自动设置。
	// The hand data to get, if not using a custom bone mapping then this value will be auto filled 中文对照：要获取的手部数据；未使用自定义骨骼映射时会自动填写此值。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Default")
		EVRSkeletalHandIndex TargetHand;

	// 调整四元数：保存骨架映射使用的整体旋转校正。
	FQuat AdjustmentQuat;
	// 初始化标记：记录骨骼映射是否已经完成初始化。
	bool bInitialized;

	// 上次初始化名称：保存最近一次初始化所使用的名称。
	FName LastInitializedName;
	// 上次初始化骨架：保存最近一次初始化所使用的骨架类型。
	EVROpenXRSkeletonType LastInitializedSkeleton;

	// 清除映射：重置初始化状态、校正数据及所有骨骼映射集合。
	void ClearMapping()
	{
		// 状态重置：清除初始化标记、名称、旋转校正和骨架类型记录。
		bInitialized = false;
		LastInitializedName = NAME_None;
		AdjustmentQuat = FQuat::Identity;
		LastInitializedSkeleton = EVROpenXRSkeletonType::OXR_SkeletonType_Custom;

		// 集合清理：移除正向骨骼配对及其反向索引。
		BonePairs.Empty();
		ReverseBonePairMap.Empty();
	}

	// 构建反向映射：生成从 OpenXR 关节索引到骨骼配对索引的查找表。
	void ConstructReverseMapping()
	{
		// 索引表初始化：按有效手部关节数量分配反向映射并将所有索引清零。
		int32 MaxElements = ((uint8)EXRHandJointType::OXR_HAND_JOINT_LITTLE_TIP_EXT) + 1;
		ReverseBonePairMap.Empty(MaxElements);
		ReverseBonePairMap.AddUninitialized(MaxElements);
		FMemory::Memset(ReverseBonePairMap.GetData(), 0, MaxElements * sizeof(int32));


		// 反向索引构建：遍历骨骼配对，以源关节编号记录对应的配对索引。
		for (int i = 0; i < BonePairs.Num(); ++i)
		{
			// Just in case someone messed up the mapping file 中文对照：用于防范映射文件配置错误。
			if (i < MaxElements)
			{
				ReverseBonePairMap[(uint8)BonePairs[i].OpenXRBone] = i;
			}
		}
	}

	// 构建默认映射：根据骨架类型选择内置映射并配置缺失骨骼合并策略。
	void ConstructDefaultMappings(EVROpenXRSkeletonType SkeletonType, bool bSkipRootBone)
	{
		// 骨架类型分派：调用匹配的默认映射构建函数，并设置对应的 UE4 缺失骨骼处理选项。
		switch (SkeletonType)
		{

		case EVROpenXRSkeletonType::OXR_SkeletonType_OpenVRDefault_Left:
		case EVROpenXRSkeletonType::OXR_SkeletonType_OpenVRDefault_Right:
		{
			// OpenVR 映射：使用 OpenVR 命名方案且不合并 UE4 缺失骨骼。
			bMergeMissingBonesUE4 = false;
			SetDefaultOpenVRInputs(SkeletonType, bSkipRootBone);
		}break;
		case EVROpenXRSkeletonType::OXR_SkeletonType_UE4Default_Left:
		case EVROpenXRSkeletonType::OXR_SkeletonType_UE4Default_Right:
		{
			// UE4 映射：使用 UE4 命名方案并启用缺失骨骼合并。
			bMergeMissingBonesUE4 = true;
			SetDefaultUE4Inputs(SkeletonType, bSkipRootBone);
		}break;
		case EVROpenXRSkeletonType::OXR_SkeletonType_UE5Default_Left:
		case EVROpenXRSkeletonType::OXR_SkeletonType_UE5Default_Right:
		{
			// UE5 映射：使用 UE5 命名方案且不合并 UE4 缺失骨骼。
			bMergeMissingBonesUE4 = false;
			SetDefaultUE5Inputs(SkeletonType, bSkipRootBone);
		}break;
		case EVROpenXRSkeletonType::OXR_SkeletonType_OpenXRDefault_Left:
		case EVROpenXRSkeletonType::OXR_SkeletonType_OpenXRDefault_Right:
		{
			// OpenXR 映射：使用 OpenXR 命名方案且不合并 UE4 缺失骨骼。
			bMergeMissingBonesUE4 = false;
			SetDefaultOpenXRInputs(SkeletonType, bSkipRootBone);
		}break;
		}
	}

	// 设置默认 OpenVR 输入：按 OpenVR 手部骨骼命名生成指定手侧的关节映射。
	void SetDefaultOpenVRInputs(EVROpenXRSkeletonType cSkeletonType, bool bSkipRootBone)
	{
		// Don't map anything if the end user already has 中文对照：如果用户已经提供映射，则不再生成任何映射。
		if (BonePairs.Num())
			return;

		// 手侧解析：根据骨架类型确定目标手以及骨骼名称使用的左右侧后缀。
		bool bIsRightHand = cSkeletonType != EVROpenXRSkeletonType::OXR_SkeletonType_OpenVRDefault_Left;
		FString HandDelimiterS = !bIsRightHand ? "l" : "r";
		const TCHAR* HandDelimiter = *HandDelimiterS;

		TargetHand = bIsRightHand ? EVRSkeletalHandIndex::EActionHandIndex_Right : EVRSkeletalHandIndex::EActionHandIndex_Left;

		// Default OpenVR bones mapping 中文对照：默认 OpenVR 骨骼映射。
		//if (!bSkipRootBone)
		//{
			//BonePairs.Add(FBPOpenVRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_PALM_EXT, FString::Printf(TEXT("Root"), HandDelimiter)));
		//}

		//if (!bSkipRootBone)
		// 手腕映射：将 OpenXR 手腕关节关联到 OpenVR 手腕骨骼。
		{
			BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT, FString::Printf(TEXT("wrist_%s"), HandDelimiter)));
		}


		// 拇指映射：依次建立掌骨、近端、远端和指尖关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_METACARPAL_EXT, FString::Printf(TEXT("finger_thumb_0_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_PROXIMAL_EXT, FString::Printf(TEXT("finger_thumb_1_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_DISTAL_EXT, FString::Printf(TEXT("finger_thumb_2_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_TIP_EXT, FString::Printf(TEXT("finger_thumb_%s_end"), HandDelimiter)));


		// 食指映射：依次建立掌骨到指尖的各级关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_METACARPAL_EXT, FString::Printf(TEXT("finger_index_meta_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_PROXIMAL_EXT, FString::Printf(TEXT("finger_index_0_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_INTERMEDIATE_EXT, FString::Printf(TEXT("finger_index_1_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_DISTAL_EXT, FString::Printf(TEXT("finger_index_2_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_TIP_EXT, FString::Printf(TEXT("finger_index_%s_end"), HandDelimiter)));


		// 中指映射：依次建立掌骨到指尖的各级关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_METACARPAL_EXT, FString::Printf(TEXT("finger_middle_meta_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_PROXIMAL_EXT, FString::Printf(TEXT("finger_middle_0_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_INTERMEDIATE_EXT, FString::Printf(TEXT("finger_middle_1_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_DISTAL_EXT, FString::Printf(TEXT("finger_middle_2_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_TIP_EXT, FString::Printf(TEXT("finger_middle_%s_end"), HandDelimiter)));


		// 无名指映射：依次建立掌骨到指尖的各级关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_METACARPAL_EXT, FString::Printf(TEXT("finger_ring_meta_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_PROXIMAL_EXT, FString::Printf(TEXT("finger_ring_0_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_INTERMEDIATE_EXT, FString::Printf(TEXT("finger_ring_1_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_DISTAL_EXT, FString::Printf(TEXT("finger_ring_2_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_TIP_EXT, FString::Printf(TEXT("finger_ring_%s_end"), HandDelimiter)));


		// 小指映射：依次建立掌骨到指尖的各级关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_METACARPAL_EXT, FString::Printf(TEXT("finger_pinky_meta_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_PROXIMAL_EXT, FString::Printf(TEXT("finger_pinky_0_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_INTERMEDIATE_EXT, FString::Printf(TEXT("finger_pinky_1_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_DISTAL_EXT, FString::Printf(TEXT("finger_pinky_2_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_TIP_EXT, FString::Printf(TEXT("finger_pinky_%s_end"), HandDelimiter)));

		// Aux bones share the final knuckles location / rotation 中文对照：辅助骨骼共用末端指关节的位置和旋转。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_DISTAL_EXT, FString::Printf(TEXT("finger_thumb_%s_aux"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_DISTAL_EXT, FString::Printf(TEXT("finger_index_%s_aux"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_DISTAL_EXT, FString::Printf(TEXT("finger_middle_%s_aux"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_DISTAL_EXT, FString::Printf(TEXT("finger_ring_%s_aux"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_DISTAL_EXT, FString::Printf(TEXT("finger_pinky_%s_aux"), HandDelimiter)));
	}

	// 设置默认 UE4 输入：按 UE4 手部骨骼命名生成指定手侧的关节映射。
	void SetDefaultUE4Inputs(EVROpenXRSkeletonType cSkeletonType, bool bSkipRootBone)
	{
		// Don't map anything if the end user already has 中文对照：如果用户已经提供映射，则不再生成任何映射。
		if (BonePairs.Num())
			return;

		// 手侧解析：根据骨架类型确定目标手以及骨骼名称使用的左右侧后缀。
		bool bIsRightHand = cSkeletonType != EVROpenXRSkeletonType::OXR_SkeletonType_UE4Default_Left;
		FString HandDelimiterS = !bIsRightHand ? "l" : "r";
		const TCHAR* HandDelimiter = *HandDelimiterS;

		TargetHand = bIsRightHand ? EVRSkeletalHandIndex::EActionHandIndex_Right : EVRSkeletalHandIndex::EActionHandIndex_Left;

		// Default ue4 skeleton hand to the OpenVR bones, skipping the extra joint and the aux joints 中文对照：将默认 UE4 手部骨架映射到 OpenVR 骨骼，并跳过额外关节和辅助关节。
		//if (!bSkipRootBone)
		// 手腕映射：将 OpenXR 手腕关节关联到 UE4 手部根骨骼。
		{
			BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT, FString::Printf(TEXT("hand_%s"), HandDelimiter)));
		}

		// 食指映射：建立近端、中间和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_PROXIMAL_EXT, FString::Printf(TEXT("index_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_INTERMEDIATE_EXT, FString::Printf(TEXT("index_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_DISTAL_EXT, FString::Printf(TEXT("index_03_%s"), HandDelimiter)));

		// 中指映射：建立近端、中间和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_PROXIMAL_EXT, FString::Printf(TEXT("middle_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_INTERMEDIATE_EXT, FString::Printf(TEXT("middle_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_DISTAL_EXT, FString::Printf(TEXT("middle_03_%s"), HandDelimiter)));

		// 小指映射：建立近端、中间和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_PROXIMAL_EXT, FString::Printf(TEXT("pinky_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_INTERMEDIATE_EXT, FString::Printf(TEXT("pinky_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_DISTAL_EXT, FString::Printf(TEXT("pinky_03_%s"), HandDelimiter)));

		// 无名指映射：建立近端、中间和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_PROXIMAL_EXT, FString::Printf(TEXT("ring_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_INTERMEDIATE_EXT, FString::Printf(TEXT("ring_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_DISTAL_EXT, FString::Printf(TEXT("ring_03_%s"), HandDelimiter)));

		// 拇指映射：建立掌骨、近端和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_METACARPAL_EXT, FString::Printf(TEXT("thumb_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_PROXIMAL_EXT, FString::Printf(TEXT("thumb_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_DISTAL_EXT, FString::Printf(TEXT("thumb_03_%s"), HandDelimiter)));

	}

	// 设置默认 UE5 输入：按 UE5 手部骨骼命名生成指定手侧的关节映射。
	void SetDefaultUE5Inputs(EVROpenXRSkeletonType cSkeletonType, bool bSkipRootBone)
	{
		// Don't map anything if the end user already has 中文对照：如果用户已经提供映射，则不再生成任何映射。
		if (BonePairs.Num())
			return;

		// 手侧解析：根据骨架类型确定目标手以及骨骼名称使用的左右侧后缀。
		bool bIsRightHand = cSkeletonType != EVROpenXRSkeletonType::OXR_SkeletonType_UE5Default_Left;
		FString HandDelimiterS = !bIsRightHand ? "l" : "r";
		const TCHAR* HandDelimiter = *HandDelimiterS;

		TargetHand = bIsRightHand ? EVRSkeletalHandIndex::EActionHandIndex_Right : EVRSkeletalHandIndex::EActionHandIndex_Left;

		// Default ue5 skeleton hand to the OpenVR bones, skipping the extra joint and the aux joints 中文对照：将默认 UE5 手部骨架映射到 OpenVR 骨骼，并跳过额外关节和辅助关节。
		//if (!bSkipRootBone)
		// 手腕映射：将 OpenXR 手腕关节关联到 UE5 手部根骨骼。
		{
			BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT, FString::Printf(TEXT("hand_%s"), HandDelimiter)));
		}

		// There are inner and outer wrist elements to this, going to be anoying to map that to a single wrist index.... 中文对照：该骨架包含内外侧手腕元素，将它们映射到单一手腕索引会较为麻烦。
		//OXR_HAND_JOINT_WRIST_EXT = 1,

		// 食指映射：建立近端、中间和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_PROXIMAL_EXT, FString::Printf(TEXT("index_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_INTERMEDIATE_EXT, FString::Printf(TEXT("index_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_DISTAL_EXT, FString::Printf(TEXT("index_03_%s"), HandDelimiter)));

		// 中指映射：建立近端、中间和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_PROXIMAL_EXT, FString::Printf(TEXT("middle_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_INTERMEDIATE_EXT, FString::Printf(TEXT("middle_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_DISTAL_EXT, FString::Printf(TEXT("middle_03_%s"), HandDelimiter)));

		// 小指映射：建立近端、中间和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_PROXIMAL_EXT, FString::Printf(TEXT("pinky_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_INTERMEDIATE_EXT, FString::Printf(TEXT("pinky_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_DISTAL_EXT, FString::Printf(TEXT("pinky_03_%s"), HandDelimiter)));

		// 无名指映射：建立近端、中间和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_PROXIMAL_EXT, FString::Printf(TEXT("ring_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_INTERMEDIATE_EXT, FString::Printf(TEXT("ring_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_DISTAL_EXT, FString::Printf(TEXT("ring_03_%s"), HandDelimiter)));

		// 拇指映射：建立掌骨、近端和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_METACARPAL_EXT, FString::Printf(TEXT("thumb_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_PROXIMAL_EXT, FString::Printf(TEXT("thumb_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_DISTAL_EXT, FString::Printf(TEXT("thumb_03_%s"), HandDelimiter)));

	}

	// 设置默认 OpenXR 输入：按 OpenXR 默认方案生成指定手侧的目标骨骼映射。
	void SetDefaultOpenXRInputs(EVROpenXRSkeletonType cSkeletonType, bool bSkipRootBone)
	{
		// Don't map anything if the end user already has 中文对照：如果用户已经提供映射，则不再生成任何映射。
		if (BonePairs.Num())
			return;

		// 手侧解析：根据骨架类型确定目标手以及骨骼名称使用的左右侧后缀。
		bool bIsRightHand = cSkeletonType != EVROpenXRSkeletonType::OXR_SkeletonType_OpenXRDefault_Left;
		FString HandDelimiterS = !bIsRightHand ? "l" : "r";
		const TCHAR* HandDelimiter = *HandDelimiterS;

		TargetHand = bIsRightHand ? EVRSkeletalHandIndex::EActionHandIndex_Right : EVRSkeletalHandIndex::EActionHandIndex_Left;

		// Default ue5 skeleton hand to the OpenVR bones, skipping the extra joint and the aux joints 中文对照：将默认 UE5 手部骨架映射到 OpenVR 骨骼，并跳过额外关节和辅助关节。
		//if (!bSkipRootBone)
		// 手腕映射：将 OpenXR 手腕关节关联到目标手部根骨骼。
		{
			BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_WRIST_EXT, FString::Printf(TEXT("hand_%s"), HandDelimiter)));
		}

		// There are inner and outer wrist elements to this, going to be anoyying to map that to a single wrist index.... 中文对照：该骨架包含内外侧手腕元素，将它们映射到单一手腕索引会较为麻烦。
		//OXR_HAND_JOINT_WRIST_EXT = 1,

		// 食指映射：建立近端、中间和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_PROXIMAL_EXT, FString::Printf(TEXT("index_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_INTERMEDIATE_EXT, FString::Printf(TEXT("index_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_INDEX_DISTAL_EXT, FString::Printf(TEXT("index_03_%s"), HandDelimiter)));

		// 中指映射：建立近端、中间和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_PROXIMAL_EXT, FString::Printf(TEXT("middle_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_INTERMEDIATE_EXT, FString::Printf(TEXT("middle_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_MIDDLE_DISTAL_EXT, FString::Printf(TEXT("middle_03_%s"), HandDelimiter)));

		// 小指映射：建立近端、中间和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_PROXIMAL_EXT, FString::Printf(TEXT("pinky_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_INTERMEDIATE_EXT, FString::Printf(TEXT("pinky_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_LITTLE_DISTAL_EXT, FString::Printf(TEXT("pinky_03_%s"), HandDelimiter)));

		// 无名指映射：建立近端、中间和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_PROXIMAL_EXT, FString::Printf(TEXT("ring_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_INTERMEDIATE_EXT, FString::Printf(TEXT("ring_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_RING_DISTAL_EXT, FString::Printf(TEXT("ring_03_%s"), HandDelimiter)));

		// 拇指映射：建立掌骨、近端和远端关节映射。
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_METACARPAL_EXT, FString::Printf(TEXT("thumb_01_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_PROXIMAL_EXT, FString::Printf(TEXT("thumb_02_%s"), HandDelimiter)));
		BonePairs.Add(FBPOpenXRSkeletalPair(EXRHandJointType::OXR_HAND_JOINT_THUMB_DISTAL_EXT, FString::Printf(TEXT("thumb_03_%s"), HandDelimiter)));

	}

	// OpenXR 骨骼映射数据构造函数：建立未初始化的默认右手映射状态。
	FBPOpenXRSkeletalMappingData()
	{
		// 默认状态：初始化旋转校正、初始化标记、合并选项、目标手和上次初始化记录。
		AdjustmentQuat = FQuat::Identity;
		bInitialized = false;
		bMergeMissingBonesUE4 = false;
		TargetHand = EVRSkeletalHandIndex::EActionHandIndex_Right;
		LastInitializedName = NAME_None;
		LastInitializedSkeleton = EVROpenXRSkeletonType::OXR_SkeletonType_Custom;
	}
};
