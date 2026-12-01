// Fill out your copyright notice in the Description page of Project Settings.

#include "HandTracking/AnimGraphNode_ApplyVRExpHandPoseFromState.h"

#include "EdGraph/EdGraphPin.h"
#include "HandTracking/VRExpHandPoseAnimGraphNodeUtils.h"
#include "Kismet2/CompilerResultsLog.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "VRExpAnimGraphNodeApplyHandPoseFromState"

void UAnimGraphNode_ApplyVRExpHandPoseFromState::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);

	if (Ar.IsLoading())
	{
		const UScriptStruct* NodeStruct = FAnimNode_ApplyVRExpHandPoseFromState::StaticStruct();
		ShowPinForProperties.RemoveAll([NodeStruct](const FOptionalPinFromProperty& OptionalPin)
		{
			return FindFProperty<FProperty>(NodeStruct, OptionalPin.PropertyName) == nullptr;
		});
	}
}

FText UAnimGraphNode_ApplyVRExpHandPoseFromState::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return GetControllerDescription();
}

FText UAnimGraphNode_ApplyVRExpHandPoseFromState::GetTooltipText() const
{
	return LOCTEXT(
		"ApplyVRExpHandPoseFromStateTooltip",
		"Applies an externally supplied XR hand-tracking state using the supplied Hand Config. Input Space defines whether the keypoints are in world or skeletal-mesh component space.");
}

FLinearColor UAnimGraphNode_ApplyVRExpHandPoseFromState::GetNodeTitleColor() const
{
	return FLinearColor(0.10f, 0.55f, 0.85f);
}

FString UAnimGraphNode_ApplyVRExpHandPoseFromState::GetNodeCategory() const
{
	return TEXT("VRExp|Hand Tracking");
}

void UAnimGraphNode_ApplyVRExpHandPoseFromState::ValidateAnimNodeDuringCompilation(
	USkeleton* ForSkeleton,
	FCompilerResultsLog& MessageLog)
{
	const FName HandConfigPropertyName = GET_MEMBER_NAME_CHECKED(FAnimNode_ApplyVRExpHandPoseFromState, HandConfig);
	const UEdGraphPin* HandConfigPin = FindPin(HandConfigPropertyName);
	const bool bHandConfigIsDriven = HasBinding(HandConfigPropertyName)
		|| (HandConfigPin != nullptr && !HandConfigPin->LinkedTo.IsEmpty());
	if (!bHandConfigIsDriven)
	{
		VRExpHandPoseAnimGraphNodeUtils::ValidateHandConfig(
			LOCTEXT("HandConfigLabel", "Hand Config"),
			Node.HandConfig,
			ForSkeleton,
			MessageLog,
			this);
	}

	Super::ValidateAnimNodeDuringCompilation(ForSkeleton, MessageLog);
}

FText UAnimGraphNode_ApplyVRExpHandPoseFromState::GetControllerDescription() const
{
	return LOCTEXT("ApplyVRExpHandPoseFromState", "Apply VRExp Hand Pose From State");
}

#undef LOCTEXT_NAMESPACE
