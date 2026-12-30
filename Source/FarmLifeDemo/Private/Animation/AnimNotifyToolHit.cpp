// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/AnimNotifyToolHit.h"
#include "Animation/ActiveMontageInstanceScope.h"
#include "Animation/AnimNotifyQueue.h"
#include "Components/SkeletalMeshComponent.h"
#include "FarmLifeDemo/FarmLifeDemoCharacter.h"
#include "Plot/FarmActionComponent.h"

void UAnimNotifyToolHit::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	auto* Character = MeshComp ? Cast<AFarmLifeDemoCharacter>(MeshComp->GetOwner()) : nullptr;
	if (!Character || Character->GetMesh() != MeshComp) return;

	const auto* Context = EventReference.GetContextData<UE::Anim::FAnimNotifyMontageInstanceContext>();
	Character->FarmActions->Hit(Context ? Context->MontageInstanceID : INDEX_NONE);
}

FString UAnimNotifyToolHit::GetNotifyName_Implementation() const
{
	return TEXT("ToolHit");
}
