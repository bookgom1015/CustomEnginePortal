
#ifndef __PORTAL_INL__
#define __PORTAL_INL__

APortalPlayer* APortal::GetPortalOwner() const { return PortalOwner.Get(); }
EPortalSlot APortal::GetPortalSlot() const { return PortalSlot; }

FTransform APortal::GetPortalTransform() const { return GetActorTransform(); }

bool APortal::IsLinked() const { return LinkedPortal != nullptr; }
APortal* APortal::GetLinkedPortal() const { return LinkedPortal.Get(); }
void APortal::SetLinkedPortal(APortal* const InLinkedPortal) { LinkedPortal = InLinkedPortal; }

uint32 APortal::GetCurrentFrameIndex() const { return FrameCount % 2; }
uint32 APortal::GetPreviousFrameIndex() const { return (FrameCount + 1) % 2; }

TSet<TWeakObjectPtr<AActor>> APortal::GetInsideTriggerBoxActors() const { return InsideTriggerBoxActors; }
bool APortal::IsActorInsideTriggerBox(const AActor* Actor) const { return InsideTriggerBoxActors.Contains(Actor); }

#endif // __PORTAL_INL__