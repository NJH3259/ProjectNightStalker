// Fill out your copyright notice in the Description page of Project Settings.

#include "ROPPlayerDataSubsystem.h"
#include <Dom/JsonObject.h>
#include <Engine/Engine.h>
#include <Engine/GameInstance.h>
#include <Engine/World.h>
#include <GenericPlatform/GenericPlatformHttp.h>
#include <HAL/IConsoleManager.h>
#include <HAL/PlatformMisc.h>
#include <HttpManager.h>
#include <HttpModule.h>
#include <Interfaces/IHttpResponse.h>
#include <Serialization/JsonReader.h>
#include <Serialization/JsonSerializer.h>
#include <Serialization/JsonWriter.h>
#include <GlobalDefines/ROPLogDefines.h>

#if !UE_BUILD_SHIPPING
namespace
{
    /* 시험용 콘솔 명령. 데디케이티드 서버 콘솔 창에서 쓴다. 실제 플레이어를 건드리지 않도록 ID 앞에 test_를 붙인다 */
    FAutoConsoleCommandWithWorldAndArgs GROPPlayerDataTestSaveCommand(
        TEXT("ROP.PlayerData.TestSave"),
        TEXT("저장소에 시험 값을 저장. 예 : ROP.PlayerData.TestSave juyeon 100"),
        FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
        {
            UROPPlayerDataSubsystem* Subsystem = UROPPlayerDataSubsystem::Get(World);
            if (!Subsystem || Args.Num() < 2)
            {
                UE_LOG(LogROPGame, Warning, TEXT("[PlayerData] TestSave : dedicated server only, args = <Id> <Ergo>"));
                return;
            }

            const FString PlayerId = TEXT("test_") + Args[0];

            const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
            Entry->SetStringField(TEXT("item_id"), TEXT("DA_RoseSword"));
            Entry->SetNumberField(TEXT("quantity"), 1);

            FROPPlayerSaveData SaveData;
            SaveData.Ergo = FCString::Atoi(*Args[1]);
            SaveData.Inventory = MakeShared<FJsonObject>();
            SaveData.Inventory->SetArrayField(TEXT("entries"), { MakeShared<FJsonValueObject>(Entry) });

            Subsystem->SavePlayerData(PlayerId, SaveData, FROPOnPlayerDataSaved::CreateLambda([PlayerId](bool bSuccess)
            {
                UE_LOG(LogROPGame, Display, TEXT("[PlayerData] TestSave %s : %s"), *PlayerId, bSuccess ? TEXT("Success") : TEXT("Failed"));
            }));
        }));

    FAutoConsoleCommandWithWorldAndArgs GROPPlayerDataTestLoadCommand(
        TEXT("ROP.PlayerData.TestLoad"),
        TEXT("저장소에서 시험 값을 불러오기. 예 : ROP.PlayerData.TestLoad juyeon"),
        FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
        {
            UROPPlayerDataSubsystem* Subsystem = UROPPlayerDataSubsystem::Get(World);
            if (!Subsystem || Args.IsEmpty())
            {
                UE_LOG(LogROPGame, Warning, TEXT("[PlayerData] TestLoad : dedicated server only, args = <Id>"));
                return;
            }

            const FString PlayerId = TEXT("test_") + Args[0];
            Subsystem->LoadPlayerData(PlayerId, FROPOnPlayerDataLoaded::CreateLambda([PlayerId](EROPPlayerDataLoadResult Result, const FROPPlayerSaveData& SaveData)
            {
                switch (Result)
                {
                    case EROPPlayerDataLoadResult::Loaded:
                    {
                        const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
                        SaveData.Inventory->TryGetArrayField(TEXT("entries"), Entries);
                        UE_LOG(LogROPGame, Display, TEXT("[PlayerData] TestLoad %s : Loaded, Ergo[%d], Entries[%d]"),
                            *PlayerId, SaveData.Ergo, Entries ? Entries->Num() : 0);
                        break;
                    }
                    case EROPPlayerDataLoadResult::NewPlayer:
                    {
                        UE_LOG(LogROPGame, Display, TEXT("[PlayerData] TestLoad %s : NewPlayer"), *PlayerId);
                        break;
                    }
                    case EROPPlayerDataLoadResult::Failed:
                    {
                        UE_LOG(LogROPGame, Display, TEXT("[PlayerData] TestLoad %s : Failed"), *PlayerId);
                        break;
                    }
                }
            }));
        }));
}
#endif

#pragma region[Parent Functions Override]
bool UROPPlayerDataSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    /* 서버 전용. PIE의 데디케이티드 서버도 포함한다 */
    const UGameInstance* GameInstance = Cast<UGameInstance>(Outer);
    return GameInstance && GameInstance->IsDedicatedServerInstance() && Super::ShouldCreateSubsystem(Outer);
}

void UROPPlayerDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    ReadConnectionSettings();
}

void UROPPlayerDataSubsystem::Deinitialize()
{
    /* 종료하면서 부른 저장이 끝날 때까지 기다린다 */
    FlushRequests();

    Super::Deinitialize();
}
#pragma endregion

#pragma region[Member Functions]
UROPPlayerDataSubsystem* UROPPlayerDataSubsystem::Get(const UObject* WorldContextObject)
{
    const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
    const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    return GameInstance ? GameInstance->GetSubsystem<UROPPlayerDataSubsystem>() : nullptr;
}

void UROPPlayerDataSubsystem::LoadPlayerData(const FString& PlayerId, FROPOnPlayerDataLoaded OnLoaded)
{
    if (!IsAvailable() || PlayerId.IsEmpty())
    {
        UE_LOG(LogROPGame, Warning, TEXT("[PlayerData] Load skipped : Available[%d], PlayerId[%s]"), IsAvailable(), *PlayerId);
        OnLoaded.ExecuteIfBound(EROPPlayerDataLoadResult::Failed, FROPPlayerSaveData());
        return;
    }

    const FHttpRequestRef Request = CreateRequest(TEXT("GET"),
        FString::Printf(TEXT("%s?select=ergo,inventory&player_id=eq.%s"), *TableUrl, *FGenericPlatformHttp::UrlEncode(PlayerId)));

    Request->OnProcessRequestComplete().BindWeakLambda(this, [this, PlayerId, OnLoaded](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnected)
    {
        FinishRequest(PlayerId);

        FROPPlayerSaveData SaveData;
        EROPPlayerDataLoadResult Result = EROPPlayerDataLoadResult::Failed;
        if (CheckResponse(TEXT("Load"), PlayerId, Response, bConnected))
        {
            Result = ParseLoadResponse(Response, SaveData);
            if (Result == EROPPlayerDataLoadResult::Failed)
            {
                UE_LOG(LogROPGame, Error, TEXT("[PlayerData] Load failed : unexpected response content, PlayerId[%s]"), *PlayerId);
            }
        }

        OnLoaded.ExecuteIfBound(Result, SaveData);
    });

    EnqueueRequest(PlayerId, Request);
}

void UROPPlayerDataSubsystem::SavePlayerData(const FString& PlayerId, const FROPPlayerSaveData& SaveData, FROPOnPlayerDataSaved OnSaved)
{
    if (!IsAvailable() || PlayerId.IsEmpty() || !SaveData.Inventory.IsValid())
    {
        UE_LOG(LogROPGame, Warning, TEXT("[PlayerData] Save skipped : Available[%d], PlayerId[%s], Inventory[%d]"),
            IsAvailable(), *PlayerId, SaveData.Inventory.IsValid());
        OnSaved.ExecuteIfBound(false);
        return;
    }

    /* 부른 시점의 값을 바로 문자열로 만든다 (줄에서 기다리는 동안 값이 바뀌어도 영향 없음) */
    const TSharedRef<FJsonObject> Row = MakeShared<FJsonObject>();
    Row->SetStringField(TEXT("player_id"), PlayerId);
    Row->SetNumberField(TEXT("ergo"), SaveData.Ergo);
    Row->SetObjectField(TEXT("inventory"), SaveData.Inventory);

    FString Body;
    FJsonSerializer::Serialize(Row, TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Body));

    const FHttpRequestRef Request = CreateRequest(TEXT("POST"), TableUrl + TEXT("?on_conflict=player_id"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json; charset=utf-8"));
    /* 같은 player_id가 있으면 덮어쓰고, 저장한 내용은 돌려받지 않는다 */
    Request->SetHeader(TEXT("Prefer"), TEXT("resolution=merge-duplicates,return=minimal"));
    Request->SetContentAsString(Body);

    Request->OnProcessRequestComplete().BindWeakLambda(this, [this, PlayerId, OnSaved](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnected)
    {
        FinishRequest(PlayerId);

        OnSaved.ExecuteIfBound(CheckResponse(TEXT("Save"), PlayerId, Response, bConnected));
    });

    EnqueueRequest(PlayerId, Request);
}

void UROPPlayerDataSubsystem::PrepareLogin(const FString& PlayerId, TFunction<void()> OnReady)
{
    PreparedLogins.Remove(PlayerId);

    LoadPlayerData(PlayerId, FROPOnPlayerDataLoaded::CreateWeakLambda(this,
        [this, PlayerId, OnReady = MoveTemp(OnReady)](EROPPlayerDataLoadResult Result, const FROPPlayerSaveData& SaveData)
    {
        PreparedLogins.Add(PlayerId, { Result, SaveData });
        OnReady();
    }));
}

EROPPlayerDataLoadResult UROPPlayerDataSubsystem::TakePreparedLogin(const FString& PlayerId, FROPPlayerSaveData& OutSaveData)
{
    TPair<EROPPlayerDataLoadResult, FROPPlayerSaveData> Prepared;
    if (!PreparedLogins.RemoveAndCopyValue(PlayerId, Prepared))
    {
        return EROPPlayerDataLoadResult::Failed;
    }

    OutSaveData = Prepared.Value;
    return Prepared.Key;
}

void UROPPlayerDataSubsystem::FlushRequests()
{
    constexpr double MaxWaitSeconds = 5.0;
    constexpr float TickSeconds = 0.01f;

    const double EndTime = FPlatformTime::Seconds() + MaxWaitSeconds;
    while (!RequestQueues.IsEmpty() && FPlatformTime::Seconds() < EndTime)
    {
        /* 완료 콜백(FinishRequest)이 이 안에서 불려 다음 요청을 보낸다 */
        FHttpModule::Get().GetHttpManager().Tick(TickSeconds);
        FPlatformProcess::Sleep(TickSeconds);
    }

    for (const TPair<FString, TArray<FHttpRequestRef>>& Queue : RequestQueues)
    {
        UE_LOG(LogROPGame, Error, TEXT("[PlayerData] %d request(s) not finished at shutdown : %s"), Queue.Value.Num(), *Queue.Key);
    }
    RequestQueues.Reset();
}

void UROPPlayerDataSubsystem::ReadConnectionSettings()
{
    FString ProjectUrl = FPlatformMisc::GetEnvironmentVariable(TEXT("ROP_SUPABASE_URL")).TrimStartAndEnd();
    const FString Key = FPlatformMisc::GetEnvironmentVariable(TEXT("ROP_SUPABASE_SECRET_KEY")).TrimStartAndEnd();

    if (ProjectUrl.IsEmpty() || Key.IsEmpty())
    {
        UE_LOG(LogROPGame, Log, TEXT("[PlayerData] Disabled : ROP_SUPABASE_URL or ROP_SUPABASE_SECRET_KEY is not set."));
        return;
    }

    /* 비밀키가 암호화되지 않은 통신으로 나가지 않게 한다 (같은 PC의 시험 서버만 예외) */
    if (!ProjectUrl.StartsWith(TEXT("https://")) && !ProjectUrl.StartsWith(TEXT("http://localhost:")))
    {
        UE_LOG(LogROPGame, Error, TEXT("[PlayerData] Disabled : ROP_SUPABASE_URL must start with https://"));
        return;
    }

    while (ProjectUrl.RemoveFromEnd(TEXT("/")))
    {
    }

    SecretKey = Key;
    TableUrl = ProjectUrl + TEXT("/rest/v1/player_data");

    UE_LOG(LogROPGame, Log, TEXT("[PlayerData] Enabled : %s"), *TableUrl);
}

FHttpRequestRef UROPPlayerDataSubsystem::CreateRequest(const FString& Verb, const FString& Url) const
{
    constexpr float TimeoutSeconds = 10.0f;

    const FHttpRequestRef Request = FHttpModule::Get().CreateRequest();
    Request->SetVerb(Verb);
    Request->SetURL(Url);
    Request->SetTimeout(TimeoutSeconds);
    Request->SetHeader(TEXT("User-Agent"), TEXT("RiseOfPServer/1.0"));
    Request->SetHeader(TEXT("apikey"), SecretKey);

    return Request;
}

void UROPPlayerDataSubsystem::EnqueueRequest(const FString& PlayerId, const FHttpRequestRef& Request)
{
    TArray<FHttpRequestRef>& Queue = RequestQueues.FindOrAdd(PlayerId);
    Queue.Add(Request);

    /* 보내지 못해도 완료 콜백은 불린다 → 반환값은 보지 않는다 */
    if (Queue.Num() == 1)
    {
        Request->ProcessRequest();
    }
}

void UROPPlayerDataSubsystem::FinishRequest(const FString& PlayerId)
{
    TArray<FHttpRequestRef>* Queue = RequestQueues.Find(PlayerId);
    if (!Queue || Queue->IsEmpty())
    {
        return;
    }

    Queue->RemoveAt(0);
    if (Queue->IsEmpty())
    {
        RequestQueues.Remove(PlayerId);
        return;
    }

    /* ProcessRequest 안에서 바로 완료되면 줄이 바뀔 수 있으므로 복사해 둔다 */
    const FHttpRequestRef NextRequest = (*Queue)[0];
    NextRequest->ProcessRequest();
}

EROPPlayerDataLoadResult UROPPlayerDataSubsystem::ParseLoadResponse(const FHttpResponsePtr& Response, FROPPlayerSaveData& OutSaveData)
{
    /* 조건에 맞는 줄의 배열이 온다. 없는 플레이어면 빈 배열 */
    TArray<TSharedPtr<FJsonValue>> Rows;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Response->GetContentAsString()), Rows))
    {
        return EROPPlayerDataLoadResult::Failed;
    }

    if (Rows.IsEmpty())
    {
        return EROPPlayerDataLoadResult::NewPlayer;
    }

    const TSharedPtr<FJsonObject>* Row = nullptr;
    const TSharedPtr<FJsonObject>* Inventory = nullptr;
    int32 Ergo = 0;
    if (!Rows[0].IsValid() || !Rows[0]->TryGetObject(Row)
        || !(*Row)->TryGetNumberField(TEXT("ergo"), Ergo)
        || !(*Row)->TryGetObjectField(TEXT("inventory"), Inventory))
    {
        return EROPPlayerDataLoadResult::Failed;
    }

    OutSaveData.Ergo = Ergo;
    OutSaveData.Inventory = *Inventory;
    return EROPPlayerDataLoadResult::Loaded;
}

bool UROPPlayerDataSubsystem::CheckResponse(const TCHAR* Action, const FString& PlayerId, const FHttpResponsePtr& Response, bool bConnected)
{
    if (!bConnected || !Response.IsValid())
    {
        UE_LOG(LogROPGame, Error, TEXT("[PlayerData] %s failed : no response, PlayerId[%s]"), Action, *PlayerId);
        return false;
    }

    if (!EHttpResponseCodes::IsOk(Response->GetResponseCode()))
    {
        UE_LOG(LogROPGame, Error, TEXT("[PlayerData] %s failed : HTTP %d, PlayerId[%s], %s"),
            Action, Response->GetResponseCode(), *PlayerId, *Response->GetContentAsString().Left(300));
        return false;
    }

    return true;
}
#pragma endregion
