// Fill out your copyright notice in the Description page of Project Settings.

#include "HandTracking/AnimGraphNode_ApplyVRExpHandPose.h"

#include "EdGraph/EdGraphPin.h"
#include "HandTracking/VRExpHandPoseAnimGraphNodeUtils.h"
#include "Kismet2/CompilerResultsLog.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "VRExpAnimGraphNodeApplyHandPose"

void UAnimGraphNode_ApplyVRExpHandPose::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);

	if (Ar.IsLoading())
	{
		const UScriptStruct* NodeStruct = FAnimNode_ApplyVRExpHandPose::StaticStruct();
		ShowPinForProperties.RemoveAll([NodeStruct](const FOptionalPinFromProperty& OptionalPin)
		{
			return FindFProperty<FProperty>(NodeStruct, OptionalPin.PropertyName) == nullptr;
		});
	}
}

FText UAnimGraphNode_ApplyVRExpHandPose::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return GetControllerDescription();
}

FText UAnimGraphNode_ApplyVRExpHandPose::GetTooltipText() const
{
	return LOCTEXT(
		"ApplyVRExpHandPoseTooltip",
		"Applies the selected hand's tracking snapshot using the supplied Hand Config. It modifies bones only and never moves, hides, or scales the skeletal mesh component.");
}

FLinearColor UAnimGraphNode_ApplyVRExpHandPose::GetNodeTitleColor() const
{
	return FLinearColor(0.10f, 0.55f, 0.85f);
}

FString UAnimGraphNode_ApplyVRExpHandPose::GetNodeCategory() const
{
	return TEXT("VRExp|Hand Tracking");
}

void UAnimGraphNode_ApplyVRExpHandPose::ValidateAnimNodeDuringCompilation(
	USkeleton* ForSkeleton,
	FCompilerResultsLog& MessageLog)
{
	const FName HandConfigPropertyName = GET_MEMBER_NAME_CHECKED(FAnimNode_ApplyVRExpHandPose, HandConfig);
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

FText UAnimGraphNode_ApplyVRExpHandPose::GetControllerDescription() const
{
	return LOCTEXT("ApplyVRExpHandPose", "Apply VRExp Hand Pose");
}

#undef LOCTEXT_NAMESPACE
