// Fill out your copyright notice in the Description page of Project Settings.


#include "ROPItemPickup.h"


// Sets default values
AROPItemPickup::AROPItemPickup()
{
    // Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;
}

// Called when the game starts or when spawned
void AROPItemPickup::BeginPlay()
{
    Super::BeginPlay();
    
}

// Called every frame
void AROPItemPickup::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

