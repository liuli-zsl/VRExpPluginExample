// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AnimGraphNode_SkeletalControlBase.h"
#include "HandTracking/AnimNode_ApplyVRExpHandPoseFromState.h"
#include "AnimGraphNode_ApplyVRExpHandPoseFromState.generated.h"

UCLASS()
class VREXPANSIONEXTENSIONSEDITOR_API UAnimGraphNode_ApplyVRExpHandPoseFromState : public UAnimGraphNode_SkeletalControlBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Settings")
	FAnimNode_ApplyVRExpHandPoseFromState Node;

	virtual void Serialize(FArchive& Ar) override;
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FText GetTooltipText() const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FString GetNodeCategory() const override;
	virtual void ValidateAnimNodeDuringCompilation(USkeleton* ForSkeleton, FCompilerResultsLog& MessageLog) override;

protected:
	virtual FText GetControllerDescription() const override;
	virtual const FAnimNode_SkeletalControlBase* GetNode() const override { return &Node; }
};
