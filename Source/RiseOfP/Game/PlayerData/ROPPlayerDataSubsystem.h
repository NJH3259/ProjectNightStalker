// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <CoreMinimal.h>
#include <Subsystems/GameInstanceSubsystem.h>
#include <Interfaces/IHttpRequest.h>
#include "ROPPlayerDataSubsystem.generated.h"

class FJsonObject;

/* 저장소에 두는 플레이어 한 명의 데이터 */
struct FROPPlayerSaveData
{
    /* 보유 에르고 */
    int32 Ergo = 0;

    /* 인벤토리 (보유 아이템, 장착 슬롯, 활성 슬롯). 내용은 인벤토리 쪽이 만들고 읽는다 */
    TSharedPtr<FJsonObject> Inventory;
};

/* 불러오기 결과. Failed를 NewPlayer로 다루면 기존 데이터를 시작 아이템으로 덮어쓰게 된다 */
enum class EROPPlayerDataLoadResult : uint8
{
    /* 저장된 데이터가 있음 */
    Loaded,
    /* 저장소에 없는 플레이어 */
    NewPlayer,
    /* 응답 없음, 거절, 잘못된 내용. 이 플레이어는 저장하면 안 된다 */
    Failed,
};

/* 불러오기 완료 콜백. SaveData는 Loaded일 때만 값이 있다 */
DECLARE_DELEGATE_TwoParams(FROPOnPlayerDataLoaded, EROPPlayerDataLoadResult /* Result */, const FROPPlayerSaveData& /* SaveData */);

/* 저장 완료 콜백 */
DECLARE_DELEGATE_OneParam(FROPOnPlayerDataSaved, bool /* bSuccess */);

/**
 * 플레이어 데이터 저장소(Supabase) 통신 창구
 *
 * 데디케이티드 서버의 GameInstance에만 생긴다 (클라이언트는 저장소에 직접 접근하지 않는다).
 *  - LoadPlayerData : 플레이어 ID로 불러오기
 *  - SavePlayerData : 플레이어 ID로 전체 저장 (있으면 덮어쓰기)
 * 둘 다 바로 반환하고, 결과는 나중에 게임 스레드에서 콜백으로 온다.
 *
 * 주소와 비밀키는 환경 변수 ROP_SUPABASE_URL, ROP_SUPABASE_SECRET_KEY에서 읽는다. ini나 실행 인자에 적지 않는다.
 * 환경 변수가 없으면 IsAvailable()이 false이고 요청은 모두 실패로 끝난다.
 */
UCLASS()
class RISEOFP_API UROPPlayerDataSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

#pragma region[Parent Functions Override]
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
#pragma endregion

#pragma region[Member Functions]
public:
    /* WorldContextObject가 속한 GameInstance의 서브시스템 반환. 데디케이티드 서버가 아니면 nullptr */
    static UROPPlayerDataSubsystem* Get(const UObject* WorldContextObject);

    /* 저장소 주소와 비밀키가 준비되었는지 */
    bool IsAvailable() const { return !TableUrl.IsEmpty(); }

    /* 불러오기 요청. 콜백은 요청한 객체가 사라져도 안전하도록 CreateUObject / CreateWeakLambda로 만든다 */
    void LoadPlayerData(const FString& PlayerId, FROPOnPlayerDataLoaded OnLoaded);

    /* 저장 요청. 불러오기가 Loaded 또는 NewPlayer로 끝난 플레이어만 저장할 것 */
    void SavePlayerData(const FString& PlayerId, const FROPPlayerSaveData& SaveData, FROPOnPlayerDataSaved OnSaved);

    /* 접속 허락 전에 불러와 보관한다. 성공, 실패와 상관없이 끝나면 OnReady를 부른다 */
    void PrepareLogin(const FString& PlayerId, TFunction<void()> OnReady);

    /* PrepareLogin의 결과를 꺼낸다 (한 번 꺼내면 사라진다). 보관한 것이 없으면 Failed */
    EROPPlayerDataLoadResult TakePreparedLogin(const FString& PlayerId, FROPPlayerSaveData& OutSaveData);

private:
    /* 남은 요청을 모두 보낼 때까지 잠시 기다린다 (서버 종료) */
    void FlushRequests();

    /* 환경 변수에서 주소와 비밀키를 읽는다 */
    void ReadConnectionSettings();

    /* 인증 헤더를 넣은 요청 생성 */
    FHttpRequestRef CreateRequest(const FString& Verb, const FString& Url) const;

    /* 같은 플레이어의 요청은 앞 요청이 끝난 뒤에 보낸다 (저장 순서가 뒤바뀌거나, 저장 중에 옛 값을 불러오지 않게) */
    void EnqueueRequest(const FString& PlayerId, const FHttpRequestRef& Request);

    /* 요청 하나가 끝남. 줄에서 빼고 다음 요청을 보낸다 */
    void FinishRequest(const FString& PlayerId);

    /* 응답 내용을 저장 데이터로 변환 */
    static EROPPlayerDataLoadResult ParseLoadResponse(const FHttpResponsePtr& Response, FROPPlayerSaveData& OutSaveData);

    /* 응답이 성공(2xx)인지. 아니면 이유를 로그로 남긴다 */
    static bool CheckResponse(const TCHAR* Action, const FString& PlayerId, const FHttpResponsePtr& Response, bool bConnected);
#pragma endregion

private:
    /* player_data 표의 주소. 비어 있으면 저장 기능 꺼짐 */
    FString TableUrl;

    /* 저장소 비밀키. 로그에 남기지 말 것 */
    FString SecretKey;

    /* 플레이어별 요청 줄. 맨 앞이 지금 보낸 요청 */
    TMap<FString, TArray<FHttpRequestRef>> RequestQueues;

    /* 접속 허락을 받고 아직 들어오지 않은 플레이어의 불러오기 결과 */
    TMap<FString, TPair<EROPPlayerDataLoadResult, FROPPlayerSaveData>> PreparedLogins;
};
