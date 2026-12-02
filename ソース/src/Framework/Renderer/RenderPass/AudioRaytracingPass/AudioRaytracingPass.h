#pragma once

// =================================
// Forward Declarations
// =================================
class FrameResource;
class RaytracingManager;

// ==========================
// AudioRaytracingPass class
// ==========================
class AudioRaytracingPass
{
public:

	// １回のレイの最大反射回数
	static const int MaxTraceNum = 8;

	// 聴覚判定で使用する音の伝達情報
	struct HearingStimulus
	{
		DirectX::SimpleMath::Vector3 SoundPos;	// 音源の位置
		DirectX::SimpleMath::Vector3 HeardPos;	// 音が届いたと判定された位置

		DirectX::SimpleMath::Vector3 SoundPath[MaxTraceNum];	// 音源から到達位置までの伝達経路
		uint32_t					 PathCount;					// 有効な伝達経路の点数

		float PerceivedVolume;	// 到達位置で知覚される音量
		float Confidence;		// 聴覚判定の信頼度
	};

	AudioRaytracingPass(ID3D12Device5* pDevice, ID3D12RootSignature* globalRootSig);
	~AudioRaytracingPass();

	// 音響レイトレ実行
	bool Execute(ID3D12GraphicsCommandList6* pCmdList, FrameResource* pCurrFrameResource,const RaytracingManager& rayManager);

	// フレーム単位で使用するリソースをリセット
	void Reset(FrameResource* pCurrFrameResource);

	// GPUで計算した音響レイトレの結果をCPU側へ取得
	void FetchResult();

	// 音源情報を登録
	void SetAudioSourceData(const DirectX::SimpleMath::Vector3& pos, float vol, const DirectX::SimpleMath::Vector3& dir, float ConeAng,const DirectX::SimpleMath::Color& color,const std::shared_ptr<Sound>& sound);

	// 音源ライン情報をクリア
	void ClearData()
	{
		m_lineData.clear();
	}

	// 現在登録されている音源数を取得
	uint32_t GetSourceCount() const
	{
		return m_sourceCount;
	}

	// 音源ごとのレイの数を取得
	UINT32 GetRaysPerSource() const
	{
		return m_raysPerSource;
	}

	// GPUが書き込む音響レイトレの結果バッファを取得
	Buffer* GetAudioRayResultBuffer() const
	{
		return m_audioRayResultBuffer.get();
	}

	// 音響レイトレの結果バッファのSRVディスクリプタインデックスを取得
	uint32_t GetAudioRayResultBufferIdx() const
	{
		if (!m_audioRayResultBuffer)
		{
			return UINT32_MAX;
		}

		return m_audioRayResultBuffer->GetSRVDescriptorIndex();
	}

	// 指定フレームの音源データバッファのSRVディスクリプタインデックスを取得
	uint32_t GetAudioSourceBufferIdx(uint32_t frameIndex) const
	{
		return m_audioSourceDataBuffer[frameIndex].GetSRVDescriptorIndex();
	}

	// 最後に処理した音源一覧から、指定インデックスのサウンドを取得
	std::shared_ptr<Sound> GetLastSourceSound(uint32_t sourceIndex) const
	{
		if (sourceIndex >= m_lastSourceSounds.size()) return nullptr;

		return m_lastSourceSounds[sourceIndex];
	}

private:

	// レイトレーシング用パイプラインステートオブジェクト作成
	void CreateRaytracingPipelineState(ID3D12RootSignature* globalRootSig, D3D12_SHADER_BYTECODE csoData);

	// シェーダーバインディングテーブル(SBT)を構築
	void BuildShaderBindingTable();

	// 音響レイトレを実行するフレーム間隔
	static constexpr uint32_t AUDIO_RT_INTERVAL = 3;

	// レイトレ実行タイミングを管理するフレームカウンター
	uint32_t m_audioRTFrameCounter = 0;

	// レイトレーシングで扱うレイの上限
	int m_maxRayCount = 1000;

	// レイ衝突時の保存用構造体
	struct AudioPayload
	{
		float							HitDistance;				// 衝突位置までの距離
		DirectX::SimpleMath::Vector3	HitNormal;					// 反射計算用
		DirectX::SimpleMath::Vector3	HitPosition[MaxTraceNum];   // 起点用
		float							HitVolume[MaxTraceNum];		// 音量用
		uint32_t						IsHit;						// 当たったかどうか

		float Reflectivity; // 反射率
		float Absorption;   // 吸収率

		uint32_t RayDepth;	// 現在の反射・追跡段数
		float	 Volume;	// 現在のレイが保持している音量
	};

	// レイの出力を保存するよう構造体
	struct AudioRayResult
	{
		DirectX::SimpleMath::Vector3 HitPosition[MaxTraceNum];	// レイの伝達経路上の位置情報
		float 						 HitVolume[MaxTraceNum];	// 書く伝達段階における音量
		float						 HitDistance;				// 衝突位置までの距離
		DirectX::SimpleMath::Vector3 HitNormal;					// 衝突面の法線
		uint32_t					 IsHit;						// 衝突の有無
	};

	// 音の情報
	struct AudioSourceData
	{
		DirectX::SimpleMath::Vector3	Position;		// 位置
		float							Volume;			// 音量
		DirectX::SimpleMath::Vector3	Direction;		// 正面の向き
		float							CosConeAngle;	// コーン角度（cosで計算済み）
	};
	std::vector<AudioSourceData> m_audioSourceDataList;									// CPU側で登録された音源情報
	StructuredBuffer			 m_audioSourceDataBuffer[Engine::Config::FrameCount];	// フレームごとの音源データバッファ

	std::vector<std::shared_ptr<Sound>> m_audioSoundList;	// 現在登録されている音源に対応する音源データ
	std::vector<std::shared_ptr<Sound>> m_lastSourceSounds;	// 直近のレイトレ結果と対応する音源データ

	// 描画するラインの情報
	struct LineData
	{
		DirectX::SimpleMath::Vector3 StartPos;		// ラインの始点
		DirectX::SimpleMath::Color   Color;			// 描画色
		float						 BaseVolume;	// 音源の基準音量
	};
	std::vector<LineData> m_lineData;		// 現在のフレームで登録されたデバッグライン情報
	std::vector<LineData> m_lastLineData;	// 前回の処理で保存したデバッグライン情報 

	// リソース関連
	ComPtr<ID3D12Device5>		m_pDevice5;			// デバイス
	ComPtr<ID3D12StateObject>	m_rtStateObject;	// パイプラインステートオブジェクト
	ComPtr<ID3D12RootSignature> m_rtRootSignature;	// ルートシグネチャ

	// GPUが音響レイトレ結果を書き込むバッファ
	std::shared_ptr<Buffer> m_audioRayResultBuffer;		

	// CPU側へ読み戻すためのReadback Buffer
	ComPtr<ID3D12Resource>  m_readbackBuffer;	

	// シェーダーテーブル用
	ComPtr<ID3D12Resource>   m_sbtBuffer;			// バッファ
	D3D12_DISPATCH_RAYS_DESC m_dispatchDesc = {};	// 情報

	// 前回処理した音源数
	uint32_t m_lastSourceCount = 0;

	// 前回処理した音源ごとのレイの数
	uint32_t m_lastRaysPerSource = 0;

	// 新しいGPU計算結果が存在するか
	bool m_hasNewResult = false;

	// 現在登録されている音源
	uint32_t m_sourceCount = 0;

	// 音源ごとに処理するレイの数
	uint32_t m_raysPerSource = 0;

	// デバッグライン描画
	void DrawDebugLines();

	// デバックライン情報
	struct DebugLine
	{
		DirectX::SimpleMath::Vector3 StartPos;	// 開始点
		DirectX::SimpleMath::Vector3 EndPos;	// 終点
		DirectX::SimpleMath::Color Color;		// 色
	};

	// ライン一覧
	std::vector<DebugLine> m_debugLines;

	// デバッグ描画有効フラグ
	bool m_isDebugDrawEnabled = false;

	// ライン描画のステップ数
	int m_rayStepCount = 100;

};