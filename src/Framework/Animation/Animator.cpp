#include "Animator.h"

Engine::Animation::Animator::Animator()
	: m_currentTime(0.0f)
	, m_isLoop(true)
	, m_currentDuration(0.0f)
	, m_isBlending(false)
	, m_blendDuration(0.0f)
	, m_blendTimer(0.0f)
	, m_prevTime(0.0f)
	, m_prevIsLoop(true)
{
}

Engine::Animation::Animator::~Animator()
{
}

void Engine::Animation::Animator::InitPose(const Model* pModel)
{
	if (!pModel) return;

	const auto& nodes = pModel->GetNodes();

	m_nodeLocalMatrices.resize(nodes.size());
	m_tempPrevMatrices.resize(nodes.size());

	for (size_t i = 0; i < nodes.size(); ++i)
	{
		const auto& node = nodes[i];

		const auto S = DirectX::SimpleMath::Matrix::CreateScale(node.Scale);
		const auto R = DirectX::SimpleMath::Matrix::CreateFromQuaternion(node.Rotation);
		const auto T = DirectX::SimpleMath::Matrix::CreateTranslation(node.Translation);

		m_nodeLocalMatrices[i] = S * R * T;
	}
}

void Engine::Animation::Animator::Play(const std::string& animName, bool loop)
{
	m_isPlaying = true;
	m_resetPoseOnStop = false;

	m_currentAnimName	= animName;
	m_currentTime		= 0.0f;
	m_isLoop			= loop;
	m_isBlending		= false;
}

void Engine::Animation::Animator::CrossFade(const std::string& animName, float fadeDuration, bool loop)
{
	m_isPlaying = true;
	m_resetPoseOnStop = false;

	// 同じアニメーションならリターン
	if (m_currentAnimName == animName) return;

	// 現在のアニメーションを記録
	m_prevAnimName	= m_currentAnimName;
	m_prevTime		= m_currentTime;
	m_prevIsLoop	= m_isLoop;

	// 指定のアニメーションに切り替え
	m_currentAnimName = animName;
	m_currentTime	  = 0.0f;
	m_isLoop		  = loop;

	// クロスフェード情報を設定
	m_isBlending	= true;
	m_blendDuration = fadeDuration;
	m_blendTimer	= 0.0f;
}

void Engine::Animation::Animator::Pause()
{
	m_isPlaying = false;
}

void Engine::Animation::Animator::Resume()
{
	m_isPlaying = true;
	m_resetPoseOnStop = false;
}

void Engine::Animation::Animator::Stop()
{
	m_isPlaying = false;

	m_currentTime = 0.0f;
	m_prevTime = 0.0f;

	m_isBlending = false;
	m_blendTimer = 0.0f;

	m_resetPoseOnStop = true;
}

void Engine::Animation::Animator::Update(const Model* pModel)
{
	if (!pModel) return;

	// Stop()が呼ばれた場合は先頭のポーズを計算する
	if (m_resetPoseOnStop)
	{
		EvaluateAnimation(pModel, m_currentAnimName, 0.0f, m_isLoop, m_nodeLocalMatrices);

		m_resetPoseOnStop = false;
		return;
	}

	// 停止中は再生時間・ポーズを変更しない
	if (!m_isPlaying) return;

	// モデルからノード配列を取得
	const auto& nodes = pModel->GetNodes();

	// ノードのローカル行列配列をノードのサイズに合わせる
	if (m_nodeLocalMatrices.size() != nodes.size())
	{
		InitPose(pModel);
	}

	// アニメションが無ければその姿勢を維持
	if (m_currentAnimName.empty()) return;

	// デルタタイムを取得
	float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	// 再生速度を反映したデルタタイム
	float animDeltaTime = deltaTime * m_playbackSpeed;

	// 現在の秒数を再生速度を反映したデルタタイムを使って加算
	m_currentTime += animDeltaTime;
	EvaluateAnimation(pModel, m_currentAnimName, m_currentTime,m_isLoop, m_nodeLocalMatrices);

	if (!m_nodeLocalMatrices.empty()) {
		DirectX::SimpleMath::Vector3 p, s; DirectX::SimpleMath::Quaternion r;
		m_nodeLocalMatrices[0].Decompose(s, r, p);
	}

	if (m_isBlending)
	{
		m_blendTimer += deltaTime;
		m_prevTime	 += animDeltaTime;

		if (m_blendTimer >= m_blendDuration)
		{
			m_isBlending = false;
		}
		else
		{
			float t = m_blendTimer / m_blendDuration;
			EvaluateAnimation(pModel, m_prevAnimName, m_prevTime,m_prevIsLoop, m_tempPrevMatrices);

			for (size_t i = 0; i < nodes.size(); ++i)
			{
				DirectX::SimpleMath::Vector3    pos1, pos2, scale1, scale2;
				DirectX::SimpleMath::Quaternion rot1, rot2;

				m_tempPrevMatrices[i].Decompose(scale1, rot1, pos1);
				m_nodeLocalMatrices[i].Decompose(scale2, rot2, pos2);

				DirectX::SimpleMath::Vector3	blendPos	= DirectX::SimpleMath::Vector3::Lerp(pos1, pos2, t);
				DirectX::SimpleMath::Vector3	blendScale  = DirectX::SimpleMath::Vector3::Lerp(scale1, scale2, t);
				DirectX::SimpleMath::Quaternion blendRot	= DirectX::SimpleMath::Quaternion::Slerp(rot1, rot2, t);

				DirectX::SimpleMath::Matrix T = DirectX::SimpleMath::Matrix::CreateTranslation(blendPos);
				DirectX::SimpleMath::Matrix R = DirectX::SimpleMath::Matrix::CreateFromQuaternion(blendRot);
				DirectX::SimpleMath::Matrix S = DirectX::SimpleMath::Matrix::CreateScale(blendScale);

				m_nodeLocalMatrices[i] = S * R * T;
			}
		}
	}
}

void Engine::Animation::Animator::CalculateGlobalMatrices(const Model* pModel, std::vector<DirectX::SimpleMath::Matrix>& outGlobalMatrices)
{
	const auto& nodes = pModel->GetNodes();

	if (outGlobalMatrices.size() != nodes.size())
	{
		outGlobalMatrices.resize(nodes.size());
	}

	// 各ノードを巡回してグローバル行列を計算
	for (size_t i = 0; i < nodes.size(); ++i)
	{
		int parentIndex = nodes[i].Parent;

		if (parentIndex >= 0)
		{
			outGlobalMatrices[i] = m_nodeLocalMatrices[i] * outGlobalMatrices[parentIndex];
		}
		else
		{
			outGlobalMatrices[i] = m_nodeLocalMatrices[i];
		}
	}
}

void Engine::Animation::Animator::EvaluateAnimation(const Model* pModel, const std::string& animName, float time,bool isLoop, std::vector<DirectX::SimpleMath::Matrix>& outMatrices)
{
	const auto& nodes		= pModel->GetNodes();
	const auto& animations  = pModel->GetAnimations();

	for (size_t i = 0; i < nodes.size(); ++i)
	{
		DirectX::SimpleMath::Matrix T = DirectX::SimpleMath::Matrix::CreateTranslation(nodes[i].Translation);
		DirectX::SimpleMath::Matrix R = DirectX::SimpleMath::Matrix::CreateFromQuaternion(nodes[i].Rotation);
		DirectX::SimpleMath::Matrix S = DirectX::SimpleMath::Matrix::CreateScale(nodes[i].Scale);
		outMatrices[i] = S * R * T;
	}

	const ResAnimationData* pTargetAnim = nullptr;
	for (const auto& anim : animations)
	{
		if (anim.Name == animName)
		{
			pTargetAnim = &anim;
			break;
		}
	}

	if (!pTargetAnim) return;

	m_currentDuration = pTargetAnim->Duration;

	float evalTime = time;
	if (evalTime > pTargetAnim->Duration && pTargetAnim->Duration > 0.0f)
	{
		if (isLoop)
		{
			evalTime = std::fmod(evalTime, pTargetAnim->Duration);
		}
		else
		{
			evalTime = std::min(evalTime, pTargetAnim->Duration);
		}
	}

	int appliedChannelCount = 0;

	for (const auto& channel : pTargetAnim->Channels)
	{
		if (channel.NodeIndex < 0 || channel.NodeIndex >= nodes.size())continue;

		const auto& keys = channel.Sampler.Keyframes;
		if (keys.empty()) continue;

		size_t frame0 = 0, frame1 = 0;
		for (size_t i = 0; i < keys.size() - 1; ++i)
		{
			if (evalTime >= keys[i] && evalTime <= keys[i + 1])
			{
				frame0 = i;
				frame1 = i + 1;
				break;
			}
		}

		float t = 0.0f;
		if (keys[frame1] > keys[frame0])
		{
			t = (evalTime - keys[frame0]) / (keys[frame1] - keys[frame0]);
		}

		DirectX::SimpleMath::Vector3	pos, scale;
		DirectX::SimpleMath::Quaternion rot;
		outMatrices[channel.NodeIndex].Decompose(scale, rot, pos);

		if (channel.Target == ResAnimChannel::TargetType::Translation)
		{
			pos = DirectX::SimpleMath::Vector3::Lerp(channel.Sampler.Translations[frame0], channel.Sampler.Translations[frame1], t);
			if (channel.NodeIndex != 0) {
				appliedChannelCount++;
			}
		}
		else if (channel.Target == ResAnimChannel::TargetType::Rotation)
		{
			rot = DirectX::SimpleMath::Quaternion::Slerp(channel.Sampler.Rotations[frame0], channel.Sampler.Rotations[frame1], t);
		}
		else if (channel.Target == ResAnimChannel::TargetType::Scale)
		{
			scale = DirectX::SimpleMath::Vector3::Lerp(channel.Sampler.Scales[frame0], channel.Sampler.Scales[frame1], t);
		}

		DirectX::SimpleMath::Matrix T = DirectX::SimpleMath::Matrix::CreateTranslation(pos);
		DirectX::SimpleMath::Matrix R = DirectX::SimpleMath::Matrix::CreateFromQuaternion(rot);
		DirectX::SimpleMath::Matrix S = DirectX::SimpleMath::Matrix::CreateScale(scale);
		outMatrices[channel.NodeIndex] = S * R * T;
	}
}
