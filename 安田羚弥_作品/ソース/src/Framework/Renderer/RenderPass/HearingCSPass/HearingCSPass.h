#pragma once

class AudioRaytracingPass;

// =================================
// HearingCSPass class
// =================================
class HearingCSPass
{
public:

	HearingCSPass();
	~HearingCSPass();

	// 初期化処理
	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager);

	// 描画処理
	void Execute(
		ID3D12GraphicsCommandList6* pCmdList,
		FrameResource* pCurrFrameResource,
		AudioRaytracingPass* pARTPass);

	// GPUで計算した結果をCPU側に取得
	void FetchResult(AudioRaytracingPass* pARTPass);

	// リソースの状態をリセット
	void Reset(FrameResource* pCurrFrameResource);

	// 聴覚判定の対象を登録
	void AddHearingTarget(GameObject* pObj, float hearingRadius);

	// 聴覚判定の対象を削除
	void ClearHearingTargets();

private:

	// 聴覚対象のデータ
	struct HearingTargetData
	{
		DirectX::SimpleMath::Vector3 Position;		// 対象の位置
		float						 HearingRadius;	// 音を聞き取れる範囲
	};

	// 聴覚判定の結果
	struct HearingSoundGPU
	{
		uint32_t SoundIndex;			// 対応する音のインデックス
		float    PerceivedVolume;		// リスナーが知覚する音量

		DirectX::SimpleMath::Vector3  SoundPos;	// 音源の位置
		DirectX::SimpleMath::Vector3  HeardPos; // 音が届いたと判定された位置

		uint32_t					  PathCount;	// 音源からの音の伝達経路の点数
		DirectX::SimpleMath::Vector3  SoundPath[8];	// 音の伝達経路
	};

	// １つの聴覚対象に対するGPUの計算結果
	struct HearingResult
	{
		uint32_t	    HeardCount;	// 聞こえた音の数
		HearingSoundGPU Sounds[2];	// 取得する音の情報
	};

	// 聴覚判定用のコンピュートシェーダーを実行
	void DispatchComputeShader(
		ID3D12GraphicsCommandList6* pCmdList,
		FrameResource* pCurrFrameResource,
		AudioRaytracingPass* pRaytracingPass,
		uint32_t sourceCount,
		uint32_t listenerCount,
		uint32_t raysPerSource);

	// GPUの計算結果をCPU側に読み戻すバッファを必要に応じて確保する
	void EnsureReadbackBuffer();

	// 同時に登録できる聴覚対象の最大数
	static constexpr uint32_t MAX_HEARING_TARGET_COUNT = 64;

	// シェーダー登録用変数
	PipelineState*							m_pPSO		= nullptr;
	Engine::RootSignature::RootSignature*	m_pRootSig	= nullptr;

	// 聴覚対象とそのGUID保管変数
	std::vector<HearingTargetData>  m_hearingTargets;		// GPUへ送信する聴覚対象
	std::vector<Engine::Util::Guid> m_hearingTargetGuids;	// 聴覚対象とオブジェクトを紐づけるGUID
	std::vector<Engine::Util::Guid> m_lastListenerGuids;	// GPU計算した際の聴覚対象のGUID一覧

	// GPU送受信用バッファ
	std::shared_ptr<Buffer> m_hearingTargetBuffer;	// 送信用バッファ
	std::shared_ptr<Buffer> m_hearingResultBuffer;	// 受信用バッファ

	// GPUから読み取る用のReadback Buffer
	ComPtr<ID3D12Resource> m_readbackBuffer;

	// GPU計算した際の登録されていた聴覚対象の数
	uint32_t			   m_lastListenerCount = 0;

	// 新しい計算結果が取得可能かどうかのフラグ
	bool m_hasNewResult = false;
};