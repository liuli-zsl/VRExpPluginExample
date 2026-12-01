// Fill out your copyright notice in the Description page of Project Settings.

#include "HandTracking/AnimNode_ApplyVRExpHandPose.h"

#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "HandTracking/VRExpHandPoseRuntimeUtils.h"
#include "HandTracking/VRExpHandTrackingSubsystem.h"

namespace
{
bool CopyTrackedHandSnapshot(
	const UVRExpHandTrackingSubsystem& Subsystem,
	EVRExpHandType HandType,
	TArray<FTransform>& OutTransforms)
{
	OutTransforms.Reset();

	FVRExpTrackedHandState HandState;
	if (!Subsystem.GetTrackedHandState(HandType, HandState))
	{
		return false;
	}

	const int32 WristIndex = FVRExpHandPoseRuntimeUtils::GetHandKeypointIndex(EHandKeypoint::Wrist);
	if (!HandState.HandKeyTransforms.IsValidIndex(WristIndex)
		|| HandState.HandKeyTransforms[WristIndex].ContainsNaN())
	{
		return false;
	}

	OutTransforms = MoveTemp(HandState.HandKeyTransforms);
	return true;
}
}

FAnimNode_ApplyVRExpHandPose::FAnimNode_ApplyVRExpHandPose()
	: HandType(EVRExpHandType::HandLeft)
	, CachedMeshWorldTransform(FTransform::Identity)
	, bHasValidLeftPoseSnapshot(false)
	, bHasValidRightPoseSnapshot(false)
{
}

void FAnimNode_ApplyVRExpHandPose::PreUpdate(const UAnimInstance* InAnimInstance)
{
	bHasValidLeftPoseSnapshot = false;
	bHasValidRightPoseSnapshot = false;
	CachedLeftWorldTransforms.Reset();
	CachedRightWorldTransforms.Reset();
	CachedMeshWorldTransform = FTransform::Identity;

	if (!IsValid(InAnimInstance))
	{
		return;
	}

	const USkeletalMeshComponent* SkeletalMeshComponent = InAnimInstance->GetSkelMeshComponent();
	const UWorld* World = IsValid(SkeletalMeshComponent) ? SkeletalMeshComponent->GetWorld() : nullptr;
	const UVRExpHandTrackingSubsystem* Subsystem = IsValid(World)
		? World->GetSubsystem<UVRExpHandTrackingSubsystem>()
		: nullptr;
	if (!IsValid(Subsystem))
	{
		return;
	}

	CachedMeshWorldTransform = FVRExpHandPoseRuntimeUtils::SanitizePoseComponentWorldTransform(
		SkeletalMeshComponent->GetComponentTransform());
	if (CachedMeshWorldTransform.ContainsNaN())
	{
		CachedMeshWorldTransform = FTransform::Identity;
		return;
	}

	bHasValidLeftPoseSnapshot = CopyTrackedHandSnapshot(
		*Subsystem,
		EVRExpHandType::HandLeft,
		CachedLeftWorldTransforms);
	bHasValidRightPoseSnapshot = CopyTrackedHandSnapshot(
		*Subsystem,
		EVRExpHandType::HandRight,
		CachedRightWorldTransforms);
}

void FAnimNode_ApplyVRExpHandPose::InitializeBoneReferences(const FBoneContainer& RequiredBones)
{
	RuntimeState.InitializeBoneReferences(RequiredBones, HandConfig.BoneMappings);
}

bool FAnimNode_ApplyVRExpHandPose::IsValidToEvaluate(
	const USkeleton* Skeleton,
	const FBoneContainer& RequiredBones)
{
	(void)Skeleton;
	return RuntimeState.IsValidToEvaluate(RequiredBones, HandConfig.BoneMappings);
}

void FAnimNode_ApplyVRExpHandPose::EvaluateSkeletalControl_AnyThread(
	FComponentSpacePoseContext& Output,
	TArray<FBoneTransform>& OutBoneTransforms)
{
	const bool bUseLeftHand = HandType == EVRExpHandType::HandLeft;
	if ((bUseLeftHand && !bHasValidLeftPoseSnapshot)
		|| (!bUseLeftHand && !bHasValidRightPoseSnapshot))
	{
		return;
	}

	const TArray<FTransform>& WorldTransforms = bUseLeftHand
		? CachedLeftWorldTransforms
		: CachedRightWorldTransforms;

	RuntimeState.EvaluateSkeletalControl(
		Output,
		OutBoneTransforms,
		WorldTransforms,
		CachedMeshWorldTransform,
		HandType,
		HandConfig.TransformApplicationMode,
		HandConfig.bApplyWristBone,
		HandConfig.ComponentRotationAdjustment,
		FVRExpHandPoseRuntimeUtils::MakeRuntimeMirrorSettings(HandConfig.PoseMirrorSettings));
}
