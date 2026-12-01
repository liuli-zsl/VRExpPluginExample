// Fill out your copyright notice in the Description page of Project Settings.

#include "HandTracking/AnimNode_ApplyVRExpHandPoseFromState.h"

#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "HandTracking/VRExpHandPoseRuntimeUtils.h"

FAnimNode_ApplyVRExpHandPoseFromState::FAnimNode_ApplyVRExpHandPoseFromState()
	: InputSpace(EVRExpHandPoseInputSpace::WorldSpace)
	, CachedMeshWorldTransform(FTransform::Identity)
	, bHasValidMeshWorldTransform(false)
{
}

void FAnimNode_ApplyVRExpHandPoseFromState::PreUpdate(const UAnimInstance* InAnimInstance)
{
	bHasValidMeshWorldTransform = false;
	CachedMeshWorldTransform = FTransform::Identity;

	if (!IsValid(InAnimInstance))
	{
		return;
	}

	const USkeletalMeshComponent* SkeletalMeshComponent = InAnimInstance->GetSkelMeshComponent();
	if (!IsValid(SkeletalMeshComponent))
	{
		return;
	}

	CachedMeshWorldTransform = FVRExpHandPoseRuntimeUtils::SanitizePoseComponentWorldTransform(
		SkeletalMeshComponent->GetComponentTransform());
	bHasValidMeshWorldTransform = !CachedMeshWorldTransform.ContainsNaN()
		&& CachedMeshWorldTransform.GetRotation().IsNormalized();
}

void FAnimNode_ApplyVRExpHandPoseFromState::InitializeBoneReferences(const FBoneContainer& RequiredBones)
{
	RuntimeState.InitializeBoneReferences(RequiredBones, HandConfig.BoneMappings);
}

bool FAnimNode_ApplyVRExpHandPoseFromState::IsValidToEvaluate(
	const USkeleton* Skeleton,
	const FBoneContainer& RequiredBones)
{
	(void)Skeleton;
	return RuntimeState.IsValidToEvaluate(RequiredBones, HandConfig.BoneMappings);
}

void FAnimNode_ApplyVRExpHandPoseFromState::EvaluateSkeletalControl_AnyThread(
	FComponentSpacePoseContext& Output,
	TArray<FBoneTransform>& OutBoneTransforms)
{
	if (!bHasValidMeshWorldTransform)
	{
		return;
	}

	TArray<FTransform> WorldTransforms;
	EVRExpHandType HandType;
	if (!FVRExpHandPoseRuntimeUtils::BuildWorldTransformsFromHandTrackingState(
		HandTrackingState,
		InputSpace,
		CachedMeshWorldTransform,
		WorldTransforms,
		HandType))
	{
		return;
	}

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
