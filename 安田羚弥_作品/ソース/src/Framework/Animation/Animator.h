#pragma once

namespace Engine::Animation
{
	class Animator
	{
	public:
		
		Animator();
		~Animator();

		void InitPose(const Model* pModel);

		// 即座にアニメーションを切り替える
		void Play(const std::string& animName, bool loop = true);

		// 指定した秒数を掛けて滑らかに遷移する
		void CrossFade(const std::string& animName, float fadeDuration, bool loop = true);

		// 再生・停止
		void Pause();
		void Resume();
		void Stop();
		bool IsPlaying() const
		{
			return m_isPlaying;
		}

		// アニメーションの更新
		void Update(const Model* pModel);

		// 再生速度
		void SetPlaybackSpeed(float speed)
		{
			m_playbackSpeed = speed;
		}
		float GetPlaybackSpeed() const
		{
			return m_playbackSpeed;
		}

		// ノードのローカル行列
		const std::vector<DirectX::SimpleMath::Matrix>& GetLocalMatrices() const
		{
			return m_nodeLocalMatrices;
		}

		// 各ノードのグローバル行列を算出
		void CalculateGlobalMatrices(const Model* pModel, std::vector<DirectX::SimpleMath::Matrix>& outGlobalMatrices);

		// アニメーションが終了したかを返す
		bool IsFinished() const
		{
			if (m_isLoop) return false;

			return m_currentTime >= m_currentDuration;
		}

	private:

		// １つのアニメーションの特定時間のポーズを計算する関数
		void EvaluateAnimation(const Model* pModel, const std::string& animName, float time,bool isLoop, std::vector<DirectX::SimpleMath::Matrix>& outMatrices);

		// 現在のアニメーション状態
		std::string m_currentAnimName;
		float		m_currentTime;
		bool		m_isLoop;
		float		m_currentDuration;

		// 再生状態
		bool m_isPlaying = false;

		// Stop() 後に先頭のポーズへ戻す
		bool m_resetPoseOnStop = false;

		// クロスフェード用状態管理
		bool  m_isBlending;
		float m_blendDuration;
		float m_blendTimer;

		std::string m_prevAnimName;
		float		m_prevTime;
		bool		m_prevIsLoop;

		// 再生速度
		float m_playbackSpeed = 1.0f;

		// 各ノードの計算結果を保存する用
		std::vector<DirectX::SimpleMath::Matrix> m_nodeLocalMatrices;

		// ブレンド計算用一時バッファ
		std::vector<DirectX::SimpleMath::Matrix> m_tempPrevMatrices;
	};
}