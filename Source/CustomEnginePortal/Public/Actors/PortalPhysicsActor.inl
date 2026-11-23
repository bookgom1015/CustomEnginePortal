#ifndef __PORTALPHYSICSACTOR_INL__
#define __PORTALPHYSICSACTOR_INL__

bool APortalPhysicsActor::IsGrabbed() const
{ 
	return bIsGrabbed; 
}

void APortalPhysicsActor::SetIsGrabbed(bool bNewIsGrabbed)
{ 
	bIsGrabbed = bNewIsGrabbed; 
}

bool APortalPhysicsActor::CanGrab() const
{
	return bCanGrab;
}

UStaticMeshComponent* APortalPhysicsActor::GetStaticMeshComponent() const
{
	return StaticMeshComponent;
}

#endif // __PORTALPHYSICSACTOR_INL__