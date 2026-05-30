// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "DaMouAnimNotifyState_ParryWindow.generated.h"

/**
 * 弹反窗口 AnimNotifyState（ADR-0003 §Decision）。
 *
 * 用法：美术在攻击/招式动画里拖一条 ParryWindow 区间 notify，
 *   NotifyBegin 时把所在 Actor 的 UDaMouParryComponent 切到"窗口开启"
 *   NotifyEnd   时切回"窗口关闭"
 *
 * 时间戳用 World->GetTimeSeconds()，与 ParryComponent::EvaluateParry 的语义一致
 *   （弹反输入 InputTimeSec 也是 World 时间），不依赖动画播放速率。
 *
 * 设计约定（ADR-0003 §帧率独立性 + Story-003 ACR）：
 *   - 当前阶段：弹反窗口生命周期 = MeshComp->GetOwner() 上的 ParryComponent。
 *     单 Actor 自身防御模型（玩家自己的招式带可弹反窗口）。
 *   - 未来扩展：接入 Target 系统后，可以加 UPROPERTY(EditAnywhere) bTargetIsOwner，
 *     false 时从 Owner 上的"目标接口"取真正持有 ParryComponent 的 Actor。
 *
 * 找不到 ParryComponent 时只静默忽略，不写警告：动画师把 notify 拖到
 * 不带 ParryComponent 的 Actor 上是常见误用，运行时不应崩。
 */
UCLASS(meta = (DisplayName = "DaMou Parry Window"))
class DAMOUCOMBAT_API UDaMouAnimNotifyState_ParryWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UDaMouAnimNotifyState_ParryWindow();

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp,
	                         UAnimSequenceBase* Animation,
	                         float TotalDuration,
	                         const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp,
	                       UAnimSequenceBase* Animation,
	                       const FAnimNotifyEventReference& EventReference) override;

#if WITH_EDITOR
	virtual FString GetNotifyName_Implementation() const override;
#endif
};
