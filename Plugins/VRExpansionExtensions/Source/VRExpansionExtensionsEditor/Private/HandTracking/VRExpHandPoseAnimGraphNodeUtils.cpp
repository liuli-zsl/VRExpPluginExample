// Fill out your copyright notice in the Description page of Project Settings.

#include "HandTracking/VRExpHandPoseAnimGraphNodeUtils.h"

#include "Animation/Skeleton.h"
#include "EdGraph/EdGraphNode.h"
#include "Kismet2/CompilerResultsLog.h"

#define LOCTEXT_NAMESPACE "VRExpAnimGraphNodeApplyHandPose"

namespace
{
FVector GetAxisVector(EVRExpHandBoneAxis Axis)
{
	switch (Axis)
	{
	case EVRExpHandBoneAxis::X:
		return FVector::ForwardVector;
	case EVRExpHandBoneAxis::Y:
		return FVector::RightVector;
	case EVRExpHandBoneAxis::Z:
		return FVector::UpVector;
	case EVRExpHandBoneAxis::NegativeX:
		return -FVector::ForwardVector;
	case EVRExpHandBoneAxis::NegativeY:
		return -FVector::RightVector;
	case EVRExpHandBoneAxis::NegativeZ:
		return -FVector::UpVector;
	default:
		return FVector::ForwardVector;
	}
}

bool HasValidAxisPair(const FVRExpHandBoneAxisSettings& AxisSettings)
{
	return FMath::Abs(FVector::DotProduct(
		GetAxisVector(AxisSettings.ForwardAxis),
		GetAxisVector(AxisSettings.UpAxis))) <= 1.0f - KINDA_SMALL_NUMBER;
}
}

void VRExpHandPoseAnimGraphNodeUtils::ValidateHandConfig(
	const FText& ConfigLabel,
	const FVRExpHandPoseConfig& Config,
	USkeleton* ForSkeleton,
	FCompilerResultsLog& MessageLog,
	UEdGraphNode* GraphNode)
{
	TMap<FName, EHandKeypoint> FirstKeypointByBone;
	int32 MappedBoneCount = 0;
	if (Config.ComponentRotationAdjustment.bEnableAxisAdjustment
		&& !HasValidAxisPair(Config.ComponentRotationAdjustment.AxisSettings))
	{
		MessageLog.Warning(
			*FText::Format(
				LOCTEXT("InvalidComponentRotationAxes", "@@ - {0}: Component Rotation Adjustment has parallel Forward and Up axes; its axis adjustment will be ignored."),
				ConfigLabel).ToString(),
			GraphNode);
	}

	for (const TPair<EHandKeypoint, FVRExpHandBoneMapping>& MappingPair : Config.BoneMappings)
	{
		const FVRExpHandBoneMapping& Mapping = MappingPair.Value;
		if (Mapping.BoneName.IsNone())
		{
			continue;
		}

		++MappedBoneCount;
		if (ForSkeleton && !ForSkeleton->HasAnyFlags(RF_NeedPostLoad)
			&& ForSkeleton->GetReferenceSkeleton().FindBoneIndex(Mapping.BoneName) == INDEX_NONE)
		{
			MessageLog.Error(
				*FText::Format(
					LOCTEXT("MissingMappedBone", "@@ - {0}: mapped bone '{1}' was not found in the target Skeleton."),
					ConfigLabel,
					FText::FromName(Mapping.BoneName)).ToString(),
				GraphNode);
		}

		if (FirstKeypointByBone.Contains(Mapping.BoneName))
		{
			MessageLog.Error(
				*FText::Format(
					LOCTEXT("DuplicateMappedBone", "@@ - {0}: bone '{1}' is mapped by more than one hand keypoint."),
					ConfigLabel,
					FText::FromName(Mapping.BoneName)).ToString(),
				GraphNode);
		}
		else
		{
			FirstKeypointByBone.Add(Mapping.BoneName, MappingPair.Key);
		}

		if (Mapping.RotationAdjustment.bEnableAxisAdjustment
			&& !HasValidAxisPair(Mapping.RotationAdjustment.AxisSettings))
		{
			MessageLog.Warning(
				*FText::Format(
					LOCTEXT("InvalidMappedBoneAxes", "@@ - {0}: bone '{1}' has parallel Forward and Up axes; its axis adjustment will be ignored."),
					ConfigLabel,
					FText::FromName(Mapping.BoneName)).ToString(),
				GraphNode);
		}
	}

	if (MappedBoneCount == 0)
	{
		MessageLog.Warning(
			*FText::Format(
				LOCTEXT("EmptyBoneMappings", "@@ - {0} has no mapped hand keypoints; that hand passes through the input pose."),
				ConfigLabel).ToString(),
			GraphNode);
	}
}

#undef LOCTEXT_NAMESPACE
