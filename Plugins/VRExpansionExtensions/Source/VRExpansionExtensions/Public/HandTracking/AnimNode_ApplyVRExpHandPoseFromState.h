// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BoneControllers/AnimNode_SkeletalControlBase.h"
#include "HandTracking/VRExpHandPoseAnimNodeRuntime.h"
#include "HandTracking/VRExpHandPoseTypes.h"
#include "AnimNode_ApplyVRExpHandPoseFromState.generated.h"

/** Applies externally supplied hand-tracking data using the supplied pose configuration. */
USTRUCT(BlueprintInternalUseOnly)
struct VREXPANSIONEXTENSIONS_API FAnimNode_ApplyVRExpHandPoseFromState : public FAnimNode_SkeletalControlBase
{
	GENERATED_BODY()

public:
	FAnimNode_ApplyVRExpHandPoseFromState();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hand Pose", meta = (PinShownByDefault, DisplayName = "Hand Tracking State"))
	FVRExpHandPoseInputState HandTrackingState;

	/** Defines how HandKeyLocations and HandKeyRotations are interpreted. This takes precedence over FXRHandTrackingState::XRSpaceType. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hand Pose", meta = (PinShownByDefault, DisplayName = "Input Space"))
	EVRExpHandPoseInputSpace InputSpace;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hand Pose", meta = (PinShownByDefault, DisplayName = "Hand Config"))
	FVRExpHandPoseConfig HandConfig;

	// FAnimNode_Base
	virtual bool HasPreUpdate() const override { return true; }
	virtual void PreUpdate(const UAnimInstance* InAnimInstance) override;

	// FAnimNode_SkeletalControlBase
	virtual void EvaluateSkeletalControl_AnyThread(
		FComponentSpacePoseContext& Output,
		TArray<FBoneTransform>& OutBoneTransforms) override;
	virtual bool IsValidToEvaluate(const USkeleton* Skeleton, const FBoneContainer& RequiredBones) override;
	virtual void InitializeBoneReferences(const FBoneContainer& RequiredBones) override;

private:
	FVRExpHandPoseAnimNodeRuntime RuntimeState;
	FTransform CachedMeshWorldTransform;
	bool bHasValidMeshWorldTransform;
};
