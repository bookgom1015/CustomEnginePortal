#ifndef __PORTALPHYSICSHANDLECOMPONENT_INL__
#define __PORTALPHYSICSHANDLECOMPONENT_INL__

bool UPortalPhysicsHandleComponent::IsGrabbing() const
{
	return GetGrabbedComponent() != nullptr;
}

float UPortalPhysicsHandleComponent::GetGrabDistance() const
{
	return GrabDistance;
}

float UPortalPhysicsHandleComponent::GetMaxLiftMass() const
{
	return MaxLiftMass;
}

float UPortalPhysicsHandleComponent::GetTraceRadius() const
{
	return TraceRadius;
}

#endif // __PORTALPHYSICSHANDLECOMPONENT_INL__